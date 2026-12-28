#include "cameralocal.h"
#include <QStandardPaths>
#include <QDir>
#include <QDateTime>
#include <QDebug>
#include <QImage>
#include <QMutexLocker>

CameraLocal::CameraLocal(QObject *parent) : QObject(parent)
{
    m_camera = new QCamera(this); // Hoặc DefaultVideoCamera
    m_imageCapture = new QImageCapture(this);
    m_captureSession = new QMediaCaptureSession(this);
    m_videoSink = new QVideoSink(this);

    m_captureSession->setCamera(m_camera);
    m_captureSession->setImageCapture(m_imageCapture);
    m_captureSession->setVideoSink(m_videoSink);

    connect(m_videoSink, &QVideoSink::videoFrameChanged, this, &CameraLocal::handleVideoFrameChanged);

    connect(m_imageCapture, &QImageCapture::imageSaved, this, [this](int id, const QString &fileName) {
        qDebug() << ">>> [LOCAL PHOTO] Photo saved successfully to:" << fileName;

        m_lastPhotoPath = "";
        emit lastPhotoPathChanged();
        m_lastPhotoPath = fileName;
        emit lastPhotoPathChanged();

        m_isProcessing = false;
        m_isCapturing = false;
        emit isProcessingChanged();

        emit readyForNextShot();

        m_isReadyForNextShot = true;
        emit isReadyForNextShotChanged();
    });

    connect(m_imageCapture, &QImageCapture::errorOccurred, this, [this](int id, QImageCapture::Error error, const QString &errorString) {
        qDebug() << ">>> [LOCAL PHOTO] Error taking photo:" << errorString;
        m_isProcessing = false;
        m_isCapturing = false;
        m_isReadyForNextShot = true;
        emit isProcessingChanged();
        emit isReadyForNextShotChanged();
    });
}

CameraLocal::~CameraLocal() {
    stopCamera();
}

void CameraLocal::startCamera()
{
    if (m_status == 1) return;

    m_status = 0;
    emit connectionStatusChanged();

    m_camera->start();

    QTimer::singleShot(500, this, [this]() {
        if (m_camera->isActive()) {
            m_status = 1; // Connected
            qDebug() << ">>> [LOCAL START] Camera ready! Status = 1";
        } else {
            m_status = 2; // Error
            qDebug() << ">>> [LOCAL START] Failed to start camera.";
        }
        emit connectionStatusChanged();
    });
}

void CameraLocal::stopCamera()
{
    if (m_camera && m_camera->isActive()) {
        m_camera->stop();
    }
    m_status = 3; // Disconnected
    emit connectionStatusChanged();
}

void CameraLocal::takePhoto()
{
    if (!m_camera || m_status != 1 || m_isCapturing) {
        qDebug() << ">>> [LOCAL PHOTO] Capture busy or camera not ready";
        return;
    }

    qDebug() << ">>> [LOCAL PHOTO] Taking photo...";

    // 1. Cập nhật các trạng thái (Tương tự logic tại Canon)
    m_isReadyForNextShot = false;
    emit isReadyForNextShotChanged();

    m_isCapturing = true; // Dùng để chặn hàm handleVideoFrameChanged (đứng hình liveview)
    m_isProcessing = true;
    emit isProcessingChanged();

    QString saveDir = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation) + "/Photobooth";
    QDir().mkpath(saveDir);
    QString fileName = QString("IMG_LOCAL_%1.jpg").arg(QDateTime::currentMSecsSinceEpoch());
    QString filePath = saveDir + "/" + fileName;

    m_imageCapture->captureToFile(filePath);
}

void CameraLocal::handleVideoFrameChanged(const QVideoFrame &frame)
{
    if (m_isCapturing) return;

    if (frame.isValid()) {
        QImage img = frame.toImage();
        if (!img.isNull()) {
            QMutexLocker lock(&imageMutex);
            currentImage = img;

            m_refreshCount++;
        }
        emit liveViewImageChanged();
    }
}


void CameraLocal::handleImageSaved(int id, const QString &fileName) {
    Q_UNUSED(id);
    m_lastPhotoPath = QUrl::fromLocalFile(fileName).toString();
    emit lastPhotoPathChanged();
    qDebug() << ">>> [DOWNLOAD] SUCCESS! Image saved to:" << m_lastPhotoPath;
}

void CameraLocal::handleImageCaptureError(int id, int error, const QString &errorString) {
    Q_UNUSED(id);
    Q_UNUSED(error);
    qDebug() << ">>> [PHOTO ERROR]" << errorString;
}

QString CameraLocal::cameraStatus() const {
    switch (m_status) {
    case 0: return "Loading";
    case 1: return "Connected";
    case 2: return "Error";
    case 3: return "Disconnected";
    default: return "Unknown";
    }
}

// ------------------------------------------------------------------
// Triển khai LiveViewImageProvider
// ------------------------------------------------------------------

LiveViewImageProvider::LiveViewImageProvider(CameraLocal *camera)
    : QQuickImageProvider(QQuickImageProvider::Pixmap), m_camera(camera) {}

QPixmap LiveViewImageProvider::requestPixmap(const QString &id, QSize *size, const QSize &requestedSize) {
    Q_UNUSED(id);
    QPixmap pixmap;

    // Khoá luồng để lấy frame ảnh mới nhất một cách an toàn
    if (m_camera) {
        QMutexLocker locker(m_camera->getMutex());
        pixmap = QPixmap::fromImage(m_camera->currentImage);
    }

    // Nếu chưa kịp lấy frame, trả về màn hình đen
    if (pixmap.isNull()) {
        pixmap = QPixmap(640, 480);
        pixmap.fill(Qt::black);
    }

    if (size) {
        *size = pixmap.size();
    }

    // Scale ảnh nếu QML có yêu cầu kích thước cụ thể
    if (requestedSize.isValid()) {
        return pixmap.scaled(requestedSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    }

    return pixmap;
}

