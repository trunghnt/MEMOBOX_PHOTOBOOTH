#include "imagefilter.h"
#include "thumbnailprovider.h"
#include <QFileInfo>
#include <QtConcurrent/QtConcurrent>
#include <QDateTime>
#include <QImageReader>
#include <QUuid>
#include <QPointer>
#include <QCoreApplication>

ImageFilter::ImageFilter(QObject *parent) : QObject(parent) {}

QString ImageFilter::originalPath() const { return m_originalPath; }

void ImageFilter::setOriginalPath(const QString &path) {
    if (m_originalPath == path) return;
    m_originalPath = path;

    QString realPath = path;
    if(realPath.startsWith("file://")) {
        realPath = QUrl(realPath).toLocalFile();
    }

    emit originalPathChanged();

    // Đưa toàn bộ việc load ảnh, scale kích thước (chỉ giữ preview nhỏ) vào luồng nền
    QPointer<ImageFilter> self(this);
    QtConcurrent::run([self, realPath]() {
        QImageReader reader(realPath);
        reader.setAutoTransform(true);

        QSize origSize = reader.size();
        // Thu nhỏ cực hạn xuống 400x400 chỉ để show UI mượt mà
        if(origSize.isValid()) {
            reader.setScaledSize(origSize.scaled(400, 400, Qt::KeepAspectRatio));
        }
        QImage img = reader.read();

        // Gửi kết quả về Main Thread an toàn
        // Context là qApp (luôn sống). Đối tượng QML có thể đã bị hủy nên kiểm tra QPointer ở main thread.
        QMetaObject::invokeMethod(QCoreApplication::instance(), [self, img, realPath]() {
            if (!self) return;
            self->m_currentImage = img;

            // Tạo ID Cache và chèn trực tiếp vào bộ nhớ RAM
            QString cacheId = "preview_orig_" + QFileInfo(realPath).fileName();
            if(ThumbnailProvider::instance()) {
                ThumbnailProvider::instance()->insertImage(cacheId, img);
            }

            // Báo cho QML load thông qua image://
            self->m_processedImageUrl = "image://thumbnail/" + cacheId;
            emit self->processedImageUrlChanged();
        });
    });
}

QString ImageFilter::processedImageUrl() const { return m_processedImageUrl; }

void ImageFilter::clearLayers() {
    m_layers.clear();
}

void ImageFilter::addLayer(const QString &hexColor, qreal opacity, int blendMode) {
    ColorLayer layer;
    layer.color = QColor(hexColor);
    layer.opacity = opacity;
    layer.mode = static_cast<QPainter::CompositionMode>(blendMode);
    m_layers.append(layer);
}

QImage ImageFilter::applyLayers(const QImage &src, const QVector<ColorLayer> &layers)
{
    if (src.isNull())
        return src;

    QImage result = src.convertToFormat(QImage::Format_ARGB32_Premultiplied);

    for (const ColorLayer &layer : layers) {
        const int mode = static_cast<int>(layer.mode);
        const qreal opacity = qBound<qreal>(0.0, layer.opacity, 1.0);

        if (!layer.color.isValid() || opacity <= 0.0)
            continue;

        if (mode == kColorizeMode) {
            QImage straight = result.convertToFormat(QImage::Format_ARGB32);

            const int hue = qMax(0, layer.color.hue());
            const int saturation = qBound(
                0, qRound(layer.color.saturation() * opacity), 255);

            for (int y = 0; y < straight.height(); ++y) {
                auto *row = reinterpret_cast<QRgb *>(straight.scanLine(y));
                for (int x = 0; x < straight.width(); ++x) {
                    const QRgb pixel = row[x];
                    const int gray = qGray(pixel);
                    row[x] = QColor::fromHsl(hue, saturation, gray, qAlpha(pixel)).rgba();
                }
            }

            result = straight.convertToFormat(QImage::Format_ARGB32_Premultiplied);
            continue;
        }

        QPainter painter(&result);
        painter.setCompositionMode(layer.mode);
        painter.setOpacity(opacity);
        painter.fillRect(result.rect(), layer.color);
        painter.end();
    }

    return result;
}

void ImageFilter::applyFilter()
{
    if (m_currentImage.isNull())
        return;

    const QImage srcImage = m_currentImage;
    const QVector<ColorLayer> layers = m_layers;

    QPointer<ImageFilter> self(this);
    QtConcurrent::run([self, srcImage, layers]() {
        const QImage resultImage = ImageFilter::applyLayers(srcImage, layers);

        const QString cacheId =
            "preview_filtered_" +
            QUuid::createUuid().toString(QUuid::WithoutBraces);

        if (ThumbnailProvider::instance())
            ThumbnailProvider::instance()->insertImage(cacheId, resultImage);

        QMetaObject::invokeMethod(QCoreApplication::instance(), [self, cacheId]() {
            if (!self) return;
            self->m_processedImageUrl = "image://thumbnail/" + cacheId;
            emit self->processedImageUrlChanged();
        });
    });
}

void ImageFilter::resetToOriginal() {
    if (m_currentImage.isNull()) return;

    // Use QUuid here as well
    QString cacheId = "preview_reset_" + QUuid::createUuid().toString(QUuid::WithoutBraces);
    if(ThumbnailProvider::instance()) {
        ThumbnailProvider::instance()->insertImage(cacheId, m_currentImage);
    }

    m_processedImageUrl = "image://thumbnail/" + cacheId;
    emit processedImageUrlChanged();
}
