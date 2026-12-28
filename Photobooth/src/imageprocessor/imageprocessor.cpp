#include "imageprocessor.h"
#include <QBuffer>
#include <QDir>
#include <QUrl>
#include <QStandardPaths>
#include <QDateTime>
#include <QDebug>
#include <QFont>
#include <QPainterPath>
#include <QtConcurrent/QtConcurrent>
#include <QFutureWatcher>
#include <QImageReader>
#include <QFontDatabase>
#include <QFontMetrics>
#include <algorithm>

namespace {
// Kết quả xử lý ở worker thread: ảnh hoàn chỉnh + đường dẫn file PNG đã lưu
struct FinalResult {
    QImage image;
    QString path;
};

// Thông tin 1 slot được copy sang worker thread (tránh truy cập model từ thread khác)
struct SlotInfo {
    QString path;
    QRect rect;
};

// Footer geometry in frame pixels.
struct Footer {
    bool valid = false;
    QRect qr;
    int dateRight = 0;
    int dateCenterY = 0;
    int fontPx = 60;
    int letterSpacing = 3;
    QColor color;
};

constexpr int kFooterQrMax = 200;   // largest QR side
constexpr int kFooterGap = 30;      // min. gap between the last slot row and the QR
constexpr int kFooterBottom = 40;   // margin below the QR
constexpr int kFooterFontPx = 60;
constexpr int kFooterSpacing = 3;

QString toLocalPath(QString p)
{
    if (p.startsWith("qrc:/")) p.replace(0, 5, ":/");
    else if (p.startsWith("file:///")) p = QUrl(p).toLocalFile();
    return p;
}

// Text colour that contrasts with the background behind the footer band.
QColor footerTextColor(const QImage &bg, const QRect &band)
{
    const QColor light(0xF8, 0xF1, 0xE7);  // warm cream
    const QColor dark(0x4A, 0x2C, 0x2A);   // deep warm brown
    if (bg.isNull() || band.isEmpty()) return dark;   // blank (white) background
    QImage s = bg.copy(band.intersected(bg.rect())).scaled(24, 8, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
                   .convertToFormat(QImage::Format_ARGB32);
    double sum = 0;
    for (int y = 0; y < s.height(); ++y)
        for (int x = 0; x < s.width(); ++x) {
            const QColor c = s.pixelColor(x, y);
            sum += 0.2126 * c.redF() + 0.7152 * c.greenF() + 0.0722 * c.blueF();
        }
    return (sum / (s.width() * s.height())) < 0.5 ? light : dark;
}

Footer computeFooter(const QVector<QRect> &rects, int frameW, int frameH, const QImage &bg)
{
    Footer f;
    if (rects.isEmpty()) return f;
    int xMin = rects.first().left(), xMax = rects.first().right() + 1, yMax = rects.first().bottom() + 1;
    for (const QRect &r : rects) {
        xMin = std::min(xMin, r.left());
        xMax = std::max(xMax, r.right() + 1);
        yMax = std::max(yMax, r.bottom() + 1);
    }
    Q_UNUSED(frameW)
    const int band = frameH - yMax;
    const int side = std::min(kFooterQrMax, band - kFooterGap - kFooterBottom);
    if (side < 60) return f;   // no room under the rects
    const int top = yMax + kFooterGap + (band - kFooterGap - kFooterBottom - side) / 2;
    f.qr = QRect(xMin, top, side, side);
    f.dateRight = xMax;
    f.dateCenterY = top + side / 2;
    f.fontPx = kFooterFontPx;
    f.letterSpacing = kFooterSpacing;
    f.color = footerTextColor(bg, QRect(xMin, yMax, xMax - xMin, band));
    f.valid = true;
    return f;
}

QVector<QRect> slotRects(photoslotmodel *model)
{
    QVector<QRect> v;
    for (int i = 0; i < model->slotCount(); ++i) {
        const QModelIndex idx = model->index(i);
        v.append(QRect(model->data(idx, photoslotmodel::xRole).toInt(),
                       model->data(idx, photoslotmodel::yRole).toInt(),
                       model->data(idx, photoslotmodel::widthRole).toInt(),
                       model->data(idx, photoslotmodel::heightRole).toInt()));
    }
    return v;
}
}

ImageProcessor::ImageProcessor(QObject *parent)
    : QObject(parent)
{
    // Same font file the QML interface uses (FontConfig.qml), so the print matches the UI.
    const int id = QFontDatabase::addApplicationFont(QStringLiteral(":/qt/qml/Photobooth/assets/fonts/Roboto-Bold.ttf"));
    const QStringList families = id >= 0 ? QFontDatabase::applicationFontFamilies(id) : QStringList();
    if (!families.isEmpty()) m_fontFamily = families.first();
    else qWarning() << "ImageProcessor: could not load Roboto-Bold from resources";
}

QVariantMap ImageProcessor::footerLayout(QObject* slotModelObj, const QString& bgPath) const
{
    QVariantMap m;
    m["valid"] = false;
    photoslotmodel* model = qobject_cast<photoslotmodel*>(slotModelObj);
    if (!model) return m;
    const Footer f = computeFooter(slotRects(model), model->frameWidth(), model->frameHeight(),
                                   QImage(toLocalPath(bgPath)));
    if (!f.valid) return m;
    m["valid"] = true;
    m["qrX"] = f.qr.x();
    m["qrY"] = f.qr.y();
    m["qrSize"] = f.qr.width();
    m["dateRight"] = f.dateRight;
    m["dateCenterY"] = f.dateCenterY;
    m["fontPx"] = f.fontPx;
    m["letterSpacing"] = f.letterSpacing;
    m["color"] = f.color.name();
    m["dateText"] = QDateTime::currentDateTime().toString("yyyy - MM - dd");
    m["fontFamily"] = m_fontFamily;
    return m;
}

void ImageProcessor::processAndUpload(QObject* slotModelObj, int framecut, const QString& bgPath, const QString& overlayPath, bool printDate, const QString& qrImagePath)
{
    Q_UNUSED(framecut) // Layout đã nằm trong model
    render(slotModelObj, bgPath, overlayPath, printDate, qrImagePath, RenderTarget::Print);
}

void ImageProcessor::renderForUpload(QObject* slotModelObj, const QString& bgPath, const QString& overlayPath)
{
    render(slotModelObj, bgPath, overlayPath, false, QString(), RenderTarget::Upload);
}

void ImageProcessor::render(QObject* slotModelObj, const QString& bgPath, const QString& overlayPath, bool printDate, const QString& qrImagePath, RenderTarget target)
{
    photoslotmodel* model = qobject_cast<photoslotmodel*>(slotModelObj);
    if (!model) return;

    QString cleanBgPath = bgPath;
    if (cleanBgPath.startsWith("qrc:/")) cleanBgPath.replace("qrc:/", ":/");
    else if (cleanBgPath.startsWith("file:///")) cleanBgPath = QUrl(cleanBgPath).toLocalFile();

    QString cleanOverlayPath = overlayPath;
    if (cleanOverlayPath.startsWith("qrc:/")) cleanOverlayPath.replace("qrc:/", ":/");
    else if (cleanOverlayPath.startsWith("file:///")) cleanOverlayPath = QUrl(cleanOverlayPath).toLocalFile();

    // Tách dữ liệu an toàn ở Main Thread: đường dẫn ảnh và vị trí slot lấy từ model
    QVector<SlotInfo> slotInfos;
    int slotCount = model->slotCount();
    for (int i = 0; i < slotCount; ++i) {
        QModelIndex idx = model->index(i);

        QString rawPath = model->data(idx, photoslotmodel::imageRole).toString();
        QString imgPath = QUrl(rawPath).toLocalFile();
        if(imgPath.isEmpty()) imgPath = rawPath;

        SlotInfo info;
        info.path = imgPath;
        info.rect = QRect(model->data(idx, photoslotmodel::xRole).toInt(),
                          model->data(idx, photoslotmodel::yRole).toInt(),
                          model->data(idx, photoslotmodel::widthRole).toInt(),
                          model->data(idx, photoslotmodel::heightRole).toInt());
        slotInfos.append(info);
    }

    QVector<ColorLayer> currentLayers = m_layers;
    const QString qrPath = toLocalPath(qrImagePath);
    const QString fontFamily = m_fontFamily;
    QVector<QRect> slotRectsCopy;
    for (const SlotInfo &si : slotInfos) slotRectsCopy.append(si.rect);

    auto *watcher = new QFutureWatcher<FinalResult>(this);
    connect(watcher, &QFutureWatcher<FinalResult>::finished, this, [this, watcher, target]() {
        FinalResult result = watcher->result();
        watcher->deleteLater();
        if (target == RenderTarget::Upload) {
            // The upload copy must not replace the image that is shown/printed.
            emit uploadImageReady(result.path);
            return;
        }
        m_currentFinalImage = result.image;
        m_finalImagePath = result.path;
        emit finalImageReady();
        emit printProcessCompleted(m_finalImagePath);
    });

    // Đẩy TẤT CẢ việc xử lý ảnh gốc nặng nề sang Worker Thread
    QFuture<FinalResult> future = QtConcurrent::run([=]() -> FinalResult {
        QImage finalImage(cleanBgPath);
        const QImage bgImage = finalImage;   // clean copy for the footer colour decision
        if (finalImage.isNull()) {
            finalImage = QImage(1200, 1800, QImage::Format_ARGB32);
            finalImage.fill(Qt::white);
        }

        QPainter painter(&finalImage);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setRenderHint(QPainter::SmoothPixmapTransform);

        for (const SlotInfo &info : slotInfos) {
            QImageReader reader(info.path);
            reader.setAutoTransform(true);
            QImage userPhoto = reader.read();
            if (userPhoto.isNull()) continue;

            if (!currentLayers.isEmpty()) {
                userPhoto = ImageFilter::applyLayers(userPhoto, currentLayers);
            }

            // Phóng ảnh phủ kín hole rồi crop chính giữa
            QImage scaledPhoto = userPhoto.scaled(info.rect.size(), Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
            QRect cropRect((scaledPhoto.width() - info.rect.width()) / 2,
                           (scaledPhoto.height() - info.rect.height()) / 2,
                           info.rect.width(),
                           info.rect.height());
            QImage croppedPhoto = scaledPhoto.copy(cropRect);

            painter.drawImage(info.rect.topLeft(), croppedPhoto);
        }

        QImage overlay(cleanOverlayPath);
        if (!overlay.isNull()) painter.drawImage(0, 0, overlay);
        painter.end();

        // QR + date go on top of the overlay, in the band under the slots (same layout as the preview).
        const bool wantQr = !qrPath.isEmpty();
        if (wantQr || printDate) {
            const Footer f = computeFooter(slotRectsCopy, finalImage.width(), finalImage.height(), bgImage);
            if (f.valid) {
                QPainter p(&finalImage);
                p.setRenderHint(QPainter::Antialiasing);
                p.setRenderHint(QPainter::SmoothPixmapTransform);
                if (wantQr) {
                    QImage qr(qrPath);
                    if (!qr.isNull()) p.drawImage(f.qr, qr);
                }
                if (printDate) {
                    QFont font(fontFamily);
                    font.setBold(true);
                    font.setPixelSize(f.fontPx);
                    font.setLetterSpacing(QFont::AbsoluteSpacing, f.letterSpacing);
                    const QString dateStr = QDateTime::currentDateTime().toString("yyyy - MM - dd");
                    const QFontMetrics fm(font);
                    const int w = fm.horizontalAdvance(dateStr);
                    p.setFont(font);
                    p.setPen(f.color);
                    p.drawText(QRect(f.dateRight - w, f.dateCenterY - fm.height() / 2, w, fm.height()),
                               Qt::AlignRight | Qt::AlignVCenter, dateStr);
                }
                p.end();
            }
        }

        // Lưu bản in ngay trong worker thread để không chặn GUI
        const QString shotsPath = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation) + "/Shots";
        QDir dir;
        if (!dir.exists(shotsPath)) dir.mkpath(shotsPath);
        const QString fileName = shotsPath + (target == RenderTarget::Upload ? "/Share_" : "/Print_") + QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss") + ".png";
        finalImage.save(fileName, "PNG");

        return FinalResult{finalImage, "file:///" + fileName};
    });

    watcher->setFuture(future);
}

void ImageProcessor::resetData()
{
    m_qrImagePath.clear();
    m_finalImagePath.clear();
    m_currentFinalImage = QImage();
    emit qrImageReady();
    emit finalImageReady();
}

void ImageProcessor::clearLayers() {
    m_layers.clear();
}

void ImageProcessor::addLayer(const QString &hexColor, qreal opacity, int blendMode) {
    ColorLayer layer;
    layer.color = QColor(hexColor);
    layer.opacity = opacity;
    layer.mode = static_cast<QPainter::CompositionMode>(blendMode);
    m_layers.append(layer);
}
