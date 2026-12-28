#ifndef VIDEOPROCESSING_H
#define VIDEOPROCESSING_H

#include <QObject>
#include <QThread>
#include <QProcess>
#include <QImage>
#include <QStringList>
#include <QMutex>
#include <QQueue>
#include "CameraControl.h"
#include "cameralocal.h"

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libswscale/swscale.h>
#include <libavutil/imgutils.h>
#include <libavutil/opt.h>
#include <libavutil/mathematics.h>
}

// Worker Class: Dành cho xử lý ngầm, không block UI
class VideoWorker : public QObject {
    Q_OBJECT
public:
    explicit VideoWorker(QObject *parent = nullptr);
    ~VideoWorker();

public slots:
    void startRecording(const QString& tempFilePath, int fps, int w, int h, int bitrate);
    void processFrame(const QImage& img);
    void stopRecording(const QString& finalPhotoPath);
    void mergeVideos(const QStringList& videoPaths, const QString& finalOutput);

signals:
    void recordingStopped(QString savedVideoPath);
    void mergeCompleted(QString finalPath);
    void mergeFailed(QString errorMsg);
    void errorOccurred(QString errorMsg);

private:
    AVFormatContext *m_fmtCtx = nullptr;
    AVCodecContext  *m_codecCtx = nullptr;
    AVStream        *m_stream = nullptr;
    SwsContext      *m_swsCtx = nullptr;
    AVFrame         *m_yuvFrame = nullptr;

    int m_targetW = 1280;
    int m_targetH = 720;
    int m_fps = 24;
    int64_t m_frameCount = 0;
    QString m_tempFilePath;

    void cleanUpEncoder();
};

// Controller Class: Dành cho giao tiếp với QML
class VideoProcessing : public QObject {
    Q_OBJECT
public:
    explicit VideoProcessing(QObject *parent = nullptr);
    ~VideoProcessing();

    Q_INVOKABLE void startRecording(QObject* activeCamera);
    Q_INVOKABLE void stopRecording(const QString& finalPhotoPath);
    Q_INVOKABLE void mergeVideos(const QStringList& videoPaths, const QString& finalOutput);
    Q_INVOKABLE void setVideoQuality(int bitrate, int fps, int width, int height);

signals:
    // Tín hiệu đẩy frame sang Worker
    void enqueueFrame(QImage img);
    void beginWorkerRecord(QString tempFilePath, int fps, int w, int h, int bitrate);
    void endWorkerRecord(QString finalPhotoPath);
    void beginWorkerMerge(QStringList videoPaths, QString finalOutput);

    // Báo về QML
    void videoSaved(QString path);
    void mergeDone(QString path);
    void mergeFailed(QString errorMsg);

private slots:
    void grabFrame();

private:
    QThread m_workerThread;
    VideoWorker *m_worker;
    QObject *m_activeCamera = nullptr; // CameraLocal hoặc CameraControl

    // Cấu hình video
    int m_fps = 24;
    int m_width = 1280;
    int m_height = 720;
    int m_bitrate = 2500;
};

#endif // VIDEOPROCESSING_H
