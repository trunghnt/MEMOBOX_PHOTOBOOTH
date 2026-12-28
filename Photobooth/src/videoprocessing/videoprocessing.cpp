#include "videoprocessing.h"
#include <QDebug>
#include <QStandardPaths>
#include <QDir>
#include <QFileInfo>
#include <QFile>
#include <QTextStream>
#include <QTimer>
#include <QCoreApplication>
#include <QDir>
#include <QUuid>
#include <QUrl>

VideoWorker::VideoWorker(QObject *parent) : QObject(parent) {}

VideoWorker::~VideoWorker() {
    cleanUpEncoder();
}

// Hàm quản lý bộ nhớ tập trung, tránh rò rỉ RAM
void VideoWorker::cleanUpEncoder() {
    if (m_yuvFrame) {
        av_frame_free(&m_yuvFrame);
        m_yuvFrame = nullptr;
    }
    if (m_swsCtx) {
        sws_freeContext(m_swsCtx);
        m_swsCtx = nullptr;
    }
    if (m_codecCtx) {
        avcodec_free_context(&m_codecCtx);
        m_codecCtx = nullptr;
    }
    if (m_fmtCtx) {
        if (m_fmtCtx->pb) {
            avio_closep(&m_fmtCtx->pb);
        }
        avformat_free_context(m_fmtCtx);
        m_fmtCtx = nullptr;
    }
    m_stream = nullptr;
    m_frameCount = 0;
}

void VideoWorker::startRecording(const QString& tempFilePath, int fps, int w, int h, int bitrate) {
    cleanUpEncoder();

    m_targetW = w;
    m_targetH = h;
    m_fps = fps;
    m_tempFilePath = tempFilePath;

    QByteArray stdPath = m_tempFilePath.toUtf8();

    // Tạo Format Context xuất file MP4
    avformat_alloc_output_context2(&m_fmtCtx, nullptr, "mp4", stdPath.constData());
    if (!m_fmtCtx) {
        emit errorOccurred("Không thể tạo output format context.");
        return;
    }

    // Tìm H.264 Encoder
    const AVCodec* codec = avcodec_find_encoder(AV_CODEC_ID_H264);
    if (!codec) {
        emit errorOccurred("Không tìm thấy H264 Encoder!");
        cleanUpEncoder();
        return;
    }

    // Tạo Stream mới
    m_stream = avformat_new_stream(m_fmtCtx, codec);
    if (!m_stream) {
        emit errorOccurred("Không tạo được Video Stream.");
        cleanUpEncoder();
        return;
    }
    m_stream->id = m_fmtCtx->nb_streams - 1;

    // Khởi tạo Codec Context
    m_codecCtx = avcodec_alloc_context3(codec);
    m_codecCtx->codec_id = codec->id;
    m_codecCtx->bit_rate = bitrate * 1000;
    m_codecCtx->width = w;
    m_codecCtx->height = h;
    m_stream->time_base = AVRational{1, fps};
    m_codecCtx->time_base = m_stream->time_base;
    m_codecCtx->gop_size = 12;
    m_codecCtx->max_b_frames = 0;
    m_codecCtx->pix_fmt = AV_PIX_FMT_YUV420P;

    if (m_fmtCtx->oformat->flags & AVFMT_GLOBALHEADER) {
        m_codecCtx->flags |= AV_CODEC_FLAG_GLOBAL_HEADER;
    }

    // Tối ưu hóa cho realtime encode
    av_opt_set(m_codecCtx->priv_data, "preset", "ultrafast", 0);
    av_opt_set(m_codecCtx->priv_data, "tune", "zerolatency", 0);

    if (avcodec_open2(m_codecCtx, codec, nullptr) < 0) {
        emit errorOccurred("Không thể mở H264 Codec!");
        cleanUpEncoder();
        return;
    }

    avcodec_parameters_from_context(m_stream->codecpar, m_codecCtx);

    // Mở file đầu ra
    if (!(m_fmtCtx->oformat->flags & AVFMT_NOFILE)) {
        if (avio_open(&m_fmtCtx->pb, stdPath.constData(), AVIO_FLAG_WRITE) < 0) {
            emit errorOccurred("Không thể mở file ghi: " + m_tempFilePath);
            cleanUpEncoder();
            return;
        }
    }

    // Ghi Header MP4
    if (avformat_write_header(m_fmtCtx, nullptr) < 0) {
        emit errorOccurred("Lỗi khi ghi header MP4.");
        cleanUpEncoder();
        return;
    }

    // Khởi tạo SwsContext chuyển đổi RGBA sang YUV420P và cấp phát AVFrame
    m_swsCtx = sws_getContext(w, h, AV_PIX_FMT_RGBA,
                              w, h, AV_PIX_FMT_YUV420P,
                              SWS_BILINEAR, nullptr, nullptr, nullptr);

    m_yuvFrame = av_frame_alloc();
    m_yuvFrame->format = AV_PIX_FMT_YUV420P;
    m_yuvFrame->width = w;
    m_yuvFrame->height = h;
    av_frame_get_buffer(m_yuvFrame, 32);

    m_frameCount = 0;
    qDebug() << ">>> [FFmpeg C API] Đã khởi tạo Encoder thành công:" << m_tempFilePath;
}

void VideoWorker::processFrame(const QImage& img) {
    if (!m_codecCtx || !m_fmtCtx || !m_swsCtx || !m_yuvFrame) return;

    QImage scaledImg = img.scaled(m_targetW, m_targetH, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
    scaledImg = scaledImg.convertToFormat(QImage::Format_RGBA8888);

    const uint8_t* srcData[1] = { scaledImg.constBits() };
    int srcLinesize[1] = { static_cast<int>(scaledImg.bytesPerLine()) };

    av_frame_make_writable(m_yuvFrame);

    // Chuyển RGBA sang YUV420P bằng libswscale
    sws_scale(m_swsCtx, srcData, srcLinesize, 0, m_targetH,
              m_yuvFrame->data, m_yuvFrame->linesize);

    m_yuvFrame->pts = m_frameCount++;

    // Mã hóa frame
    if (avcodec_send_frame(m_codecCtx, m_yuvFrame) >= 0) {
        AVPacket* pkt = av_packet_alloc();
        while (avcodec_receive_packet(m_codecCtx, pkt) == 0) {
            av_packet_rescale_ts(pkt, m_codecCtx->time_base, m_stream->time_base);
            pkt->stream_index = m_stream->index;
            av_interleaved_write_frame(m_fmtCtx, pkt);
            av_packet_unref(pkt);
        }
        av_packet_free(&pkt);
    }
}

void VideoWorker::stopRecording(const QString& finalPhotoPath) {
    if (m_codecCtx && m_fmtCtx) {
        avcodec_send_frame(m_codecCtx, nullptr);

        AVPacket* pkt = av_packet_alloc();
        while (avcodec_receive_packet(m_codecCtx, pkt) == 0) {
            av_packet_rescale_ts(pkt, m_codecCtx->time_base, m_stream->time_base);
            pkt->stream_index = m_stream->index;
            av_interleaved_write_frame(m_fmtCtx, pkt);
            av_packet_unref(pkt);
        }
        av_packet_free(&pkt);

        av_write_trailer(m_fmtCtx);
    }

    cleanUpEncoder();

    QString photoLocalPath = finalPhotoPath;
    const QUrl photoUrl(finalPhotoPath);

    if (photoUrl.isLocalFile()) {
        photoLocalPath = photoUrl.toLocalFile();
    } else {
        photoLocalPath = QDir::fromNativeSeparators(finalPhotoPath);
    }

    const QFileInfo photoInfo(photoLocalPath);
    const QString folderPath = photoInfo.absolutePath();
    const QString baseName = photoInfo.completeBaseName();

    if (folderPath.isEmpty() || baseName.isEmpty()) {
        const QString error = "Final path error: " + finalPhotoPath;
        qWarning() << error;
        emit errorOccurred(error);
        return;
    }

    QString finalVideoPath;
    do {
        const QString uniqueId =
            QUuid::createUuid().toString(QUuid::WithoutBraces);
        const QString fileName =
            baseName + "_video_" + uniqueId + ".mp4";

        finalVideoPath = QDir(folderPath).filePath(fileName);
    } while (QFile::exists(finalVideoPath));

    if (!QFile::rename(m_tempFilePath, finalVideoPath)) {
        if (!QFile::copy(m_tempFilePath, finalVideoPath)) {
            QFile::remove(finalVideoPath);

            const QString error = "Cannot save video: " + finalVideoPath;
            qWarning() << error;
            emit errorOccurred(error);
            return;
        }

        QFile::remove(m_tempFilePath);
    }

    qDebug() << ">>> [FFmpeg C API] Video processing completed:" << finalVideoPath;
    emit recordingStopped(QUrl::fromLocalFile(finalVideoPath).toString());
}

namespace {

// Appends the video stream of one file to the output. Returns an error text, empty on success.
QString appendVideoFile(const QString& inputUrl, const QByteArray& outPath,
                        AVFormatContext* outFmtCtx, AVStream*& outStream, bool& headerWritten,
                        int64_t& ptsOffset, int64_t& dtsOffset)
{
    const QByteArray inBytes = QUrl(inputUrl).toLocalFile().toUtf8();

    AVFormatContext* inFmtCtx = nullptr;
    if (avformat_open_input(&inFmtCtx, inBytes.constData(), nullptr, nullptr) < 0)
        return QStringLiteral("Cannot open input: ") + inputUrl;

    if (avformat_find_stream_info(inFmtCtx, nullptr) < 0) {
        avformat_close_input(&inFmtCtx);
        return QStringLiteral("Cannot read stream info: ") + inputUrl;
    }

    int videoIdx = -1;
    for (unsigned int i = 0; i < inFmtCtx->nb_streams; ++i) {
        if (inFmtCtx->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_VIDEO) {
            videoIdx = i;
            break;
        }
    }
    if (videoIdx == -1) {
        avformat_close_input(&inFmtCtx);
        return QStringLiteral("No video stream in: ") + inputUrl;
    }

    AVStream* inStream = inFmtCtx->streams[videoIdx];

    if (!headerWritten) {
        outStream = avformat_new_stream(outFmtCtx, nullptr);
        if (!outStream) {
            avformat_close_input(&inFmtCtx);
            return QStringLiteral("Cannot create output stream.");
        }
        avcodec_parameters_copy(outStream->codecpar, inStream->codecpar);
        outStream->codecpar->codec_tag = 0;
        outStream->time_base = inStream->time_base;

        if (!(outFmtCtx->oformat->flags & AVFMT_NOFILE)
            && avio_open(&outFmtCtx->pb, outPath.constData(), AVIO_FLAG_WRITE) < 0) {
            avformat_close_input(&inFmtCtx);
            return QStringLiteral("Cannot open output file.");
        }
        if (avformat_write_header(outFmtCtx, nullptr) < 0) {
            avformat_close_input(&inFmtCtx);
            return QStringLiteral("Cannot write output header.");
        }
        headerWritten = true;
    }

    QString error;
    AVPacket* pkt = av_packet_alloc();
    int64_t lastPts = 0;
    int64_t lastDts = 0;

    while (av_read_frame(inFmtCtx, pkt) >= 0) {
        if (pkt->stream_index == videoIdx) {
            pkt->stream_index = outStream->index;
            av_packet_rescale_ts(pkt, inStream->time_base, outStream->time_base);

            lastPts = pkt->pts;
            lastDts = pkt->dts;

            pkt->pts += ptsOffset;
            pkt->dts += dtsOffset;
            if (pkt->pts < pkt->dts) pkt->pts = pkt->dts;

            if (av_interleaved_write_frame(outFmtCtx, pkt) < 0 && error.isEmpty())
                error = QStringLiteral("Cannot write packet from: ") + inputUrl;
        }
        av_packet_unref(pkt);
    }
    av_packet_free(&pkt);

    ptsOffset += lastPts + 1;
    dtsOffset += lastDts + 1;

    avformat_close_input(&inFmtCtx);
    return error;
}

}

void VideoWorker::mergeVideos(const QStringList& videoPaths, const QString& finalOutput) {
    const QString localOutput = QUrl(finalOutput).toLocalFile();
    const QByteArray outPathBytes = localOutput.toUtf8();

    AVFormatContext* outFmtCtx = nullptr;
    AVStream* outStream = nullptr;
    int64_t ptsOffset = 0;
    int64_t dtsOffset = 0;
    bool headerWritten = false;
    QString error;   // Non-empty means the merge failed

    if (videoPaths.isEmpty()) {
        error = QStringLiteral("No input video to merge.");
    } else if (localOutput.isEmpty()) {
        error = QStringLiteral("Invalid output path: ") + finalOutput;
    } else {
        avformat_alloc_output_context2(&outFmtCtx, nullptr, nullptr, outPathBytes.constData());
        if (!outFmtCtx)
            error = QStringLiteral("Cannot create output context: ") + finalOutput;
    }

    for (int i = 0; error.isEmpty() && i < videoPaths.size(); ++i) {
        error = appendVideoFile(videoPaths.at(i), outPathBytes, outFmtCtx, outStream,
                                headerWritten, ptsOffset, dtsOffset);
    }

    bool fileCreated = false;
    if (outFmtCtx) {
        const bool ownsFile = !(outFmtCtx->oformat->flags & AVFMT_NOFILE);
        if (headerWritten)
            av_write_trailer(outFmtCtx);
        if (ownsFile && outFmtCtx->pb) {
            fileCreated = true;
            avio_closep(&outFmtCtx->pb);
        }
        avformat_free_context(outFmtCtx);
    }

    if (!error.isEmpty()) {
        qWarning() << ">>> [FFmpeg C API] Merge failed:" << error;
        if (fileCreated)
            QFile::remove(localOutput);   // Do not leave a partial video behind
        emit mergeFailed(error);
        return;
    }

    qDebug() << ">>> [FFmpeg C API] Đã ghép thành công video:" << finalOutput;
    emit mergeCompleted(finalOutput);
}

VideoProcessing::VideoProcessing(QObject *parent) : QObject(parent) {
    m_worker = new VideoWorker();
    m_worker->moveToThread(&m_workerThread);

    // Kênh điều khiển qua lại
    connect(this, &VideoProcessing::beginWorkerRecord, m_worker, &VideoWorker::startRecording);
    connect(this, &VideoProcessing::enqueueFrame, m_worker, &VideoWorker::processFrame);
    connect(this, &VideoProcessing::endWorkerRecord, m_worker, &VideoWorker::stopRecording);
    connect(this, &VideoProcessing::beginWorkerMerge, m_worker, &VideoWorker::mergeVideos);

    connect(m_worker, &VideoWorker::recordingStopped, this, &VideoProcessing::videoSaved);
    connect(m_worker, &VideoWorker::mergeCompleted, this, &VideoProcessing::mergeDone);
    connect(m_worker, &VideoWorker::mergeFailed,    this, &VideoProcessing::mergeFailed);

    m_workerThread.start();
}

VideoProcessing::~VideoProcessing() {
    m_workerThread.quit();
    m_workerThread.wait();
}

void VideoProcessing::setVideoQuality(int bitrate, int fps, int width, int height) {
    m_bitrate = bitrate;
    m_fps = fps;
    m_width = width;
    m_height = height;
}

void VideoProcessing::startRecording(QObject* activeCamera) {
    m_activeCamera = activeCamera;

    // File tạm thời trong thời gian chờ ảnh xử lý
    QString tempPath = QStandardPaths::writableLocation(QStandardPaths::TempLocation) + "/temp_bts.mp4";
    emit beginWorkerRecord(tempPath, m_fps, m_width, m_height, m_bitrate);

    // Bắt đầu lắng nghe Frame liên tục từ camera
    connect(m_activeCamera, SIGNAL(liveViewImageChanged()), this, SLOT(grabFrame()));
}

void VideoProcessing::grabFrame() {
    /*if (!m_activeCamera) return;

    QImage frameImg;
    CameraControl* canonCam = qobject_cast<CameraControl*>(m_activeCamera);
    CameraLocal* localCam = qobject_cast<CameraLocal*>(m_activeCamera);

    if (canonCam) {
        QMutexLocker locker(&canonCam->imageMutex);
        frameImg = canonCam->currentImage;
    } else if (localCam) {
        QMutexLocker locker(localCam->getMutex());
        frameImg = localCam->currentPixmap.toImage();
    }

    if (!frameImg.isNull()) {
        emit enqueueFrame(frameImg); // Bắn frame sang luồng phụ
    }*/

    if (!m_activeCamera) return;

    QImage frameImg;
    CameraControl* canonCam = qobject_cast<CameraControl*>(m_activeCamera);
    CameraLocal* localCam = qobject_cast<CameraLocal*>(m_activeCamera);

    if (canonCam) {
        QMutexLocker locker(&canonCam->imageMutex);
        frameImg = canonCam->currentImage.copy();
    } else if (localCam) {
        QMutexLocker locker(localCam->getMutex());
        frameImg = localCam->currentImage.copy();
    }

    if (!frameImg.isNull()) {
        emit enqueueFrame(frameImg); // Bắn frame sang luồng phụ FFmpeg an toàn
    }
}

void VideoProcessing::stopRecording(const QString& finalPhotoPath) {
    if (m_activeCamera) {
        disconnect(m_activeCamera, SIGNAL(liveViewImageChanged()), this, SLOT(grabFrame()));
    }
    emit endWorkerRecord(finalPhotoPath);
}

void VideoProcessing::mergeVideos(const QStringList& videoPaths, const QString& finalOutput) {
    emit beginWorkerMerge(videoPaths, finalOutput);
}
