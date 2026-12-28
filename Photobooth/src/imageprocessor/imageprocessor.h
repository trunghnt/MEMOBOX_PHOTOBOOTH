#ifndef IMAGEPROCESSOR_H
#define IMAGEPROCESSOR_H

#include <QObject>
#include <QString>
#include <QImage>
#include <QPainter>
#include <QVariantMap>
#include "photoslotmodel.h"
#include "imagefilter.h"

class ImageProcessor : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString finalImagePath READ finalImagePath NOTIFY finalImageReady)
    Q_PROPERTY(QString qrImagePath READ qrImagePath NOTIFY qrImageReady)

public:
    explicit ImageProcessor(QObject *parent = nullptr);

    // Hàm gọi từ màn hình FinalUI khi bấm CONFIRM
    Q_INVOKABLE void processAndUpload(QObject* slotModelObj, int framecut, const QString& bgPath, const QString& overlayPath, bool printDate, const QString& qrImagePath);

    // Called by FilterScreen on CONFIRM: renders the final image (no date) that is uploaded to the
    // server with the session. Emits uploadImageReady() instead of printProcessCompleted(), so it
    // never starts a print job.
    Q_INVOKABLE void renderForUpload(QObject* slotModelObj, const QString& bgPath, const QString& overlayPath);

    // Footer layout (QR on the left, date on the right, in the band under the photo slots), in
    // frame pixels. Shared by the QML preview and the print render so both always match.
    // Keys: valid, qrX, qrY, qrSize, dateRight, dateCenterY, fontPx, letterSpacing, color,
    //       dateText, fontFamily.
    Q_INVOKABLE QVariantMap footerLayout(QObject* slotModelObj, const QString& bgPath) const;

    Q_INVOKABLE void resetData();

    Q_INVOKABLE void clearLayers();
    Q_INVOKABLE void addLayer(const QString &hexColor, qreal opacity, int blendMode);

    QString finalImagePath() const { return m_finalImagePath; }
    QString qrImagePath() const { return m_qrImagePath; }

signals:
    void finalImageReady();
    void qrImageReady();
    void printProcessCompleted(QString finalSavedPath);
    void uploadImageReady(QString finalSavedPath);

private:
    enum class RenderTarget { Print, Upload };
    void render(QObject* slotModelObj, const QString& bgPath, const QString& overlayPath, bool printDate, const QString& qrImagePath, RenderTarget target);

    QString m_fontFamily = QStringLiteral("Roboto");
    QString m_finalImagePath;
    QString m_qrImagePath;
    QImage m_currentFinalImage;

    QVector<ColorLayer> m_layers;
};

#endif // IMAGEPROCESSOR_H
