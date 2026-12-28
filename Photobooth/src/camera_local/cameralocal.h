#ifndef CAMERALOCAL_H
#define CAMERALOCAL_H

#include <QObject>
#include <QPixmap>
#include <QString>
#include <QTimer>
#include <QImage>
#include <QUrl>
#include <QCamera>
#include <QImageCapture>
#include <QMediaCaptureSession>
#include <QVideoSink>
#include <QVideoFrame>
#include <QMutex>
#include <QQuickImageProvider>

class CameraLocal : public QObject {
    Q_OBJECT
    Q_PROPERTY(int connectionStatus READ connectionStatus NOTIFY connectionStatusChanged)
    Q_PROPERTY(QString liveViewImage READ liveViewImage NOTIFY liveViewImageChanged)
    Q_PROPERTY(QString lastPhotoPath READ lastPhotoPath NOTIFY lastPhotoPathChanged)
    Q_PROPERTY(QString cameraStatus READ cameraStatus NOTIFY connectionStatusChanged)
    Q_PROPERTY(bool isReadyForNextShot READ isReadyForNextShot NOTIFY isReadyForNextShotChanged)
    Q_PROPERTY(bool isProcessing READ isProcessing NOTIFY isProcessingChanged)

public:
    explicit CameraLocal(QObject *parent = nullptr);
    ~CameraLocal();

    int connectionStatus() const { return m_status; }
    QString liveViewImage() const { return QString::number(m_refreshCount); }
    QString lastPhotoPath() const { return m_lastPhotoPath; }
    QString cameraStatus() const;

    bool isProcessing() const { return m_isProcessing; }
    bool isReadyForNextShot() const { return m_isReadyForNextShot; }

    Q_INVOKABLE void startCamera();
    Q_INVOKABLE void stopCamera();
    Q_INVOKABLE void takePhoto();

    // Tài nguyên ảnh hiện tại và Mutex để bảo vệ
    QImage currentImage;
    QMutex imageMutex;

    QMutex* getMutex() { return &imageMutex; }

signals:
    void connectionStatusChanged();
    void liveViewImageChanged();
    void lastPhotoPathChanged();
    void cameraStopped();

    void isProcessingChanged();
    void isReadyForNextShotChanged();
    void readyForNextShot();

private slots:
    void handleVideoFrameChanged(const QVideoFrame &frame);
    void handleImageSaved(int id, const QString &fileName);
    void handleImageCaptureError(int id, int error, const QString &errorString);

private:
    int m_status = 2; // 0 = connecting, 1 = connected, 2 = error, 3 = disconnected
    int m_refreshCount = 0;
    QString m_lastPhotoPath = "";
    QMutex m_mutex;

    bool m_isProcessing = false;
    bool m_isReadyForNextShot = true;
    bool m_isCapturing = false;

    QCamera *m_camera = nullptr;
    QImageCapture *m_imageCapture = nullptr;
    QMediaCaptureSession *m_captureSession = nullptr;
    QVideoSink *m_videoSink = nullptr;
};

// Class cung cấp hình ảnh liên tục cho "image://live/view" trên QML
class LiveViewImageProvider : public QQuickImageProvider {
public:
    LiveViewImageProvider(CameraLocal *camera);
    QPixmap requestPixmap(const QString &id, QSize *size, const QSize &requestedSize) override;

private:
    CameraLocal *m_camera;
};

#endif // CAMERALOCAL_H
