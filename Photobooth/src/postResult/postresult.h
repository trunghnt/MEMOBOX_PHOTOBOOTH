#ifndef POSTRESULT_H
#define POSTRESULT_H

#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QTimer>
#include "iHttppostengine.h"

namespace HttpPost {
class HttpPostEngine;
}

// Uploads one capture session (shots, final print image, merged video) to the
// backend, one file per request and strictly in that order, through
// POST /api/Session/files. The backend answers every request with the link and
// the QR code of the whole session; the QR of the last successful answer is
// published here once the whole sequence has finished.
//
// Every upload needs the invoice code, so a session starts uploading only after
// onInvoiceSucceeded().
class PostResultHandler : public QObject {
    Q_OBJECT
    // True from startSession() until the newest session has finished uploading.
    Q_PROPERTY(bool uploading READ uploading NOTIFY uploadStateChanged)
    // True when the newest session produced a QR code (qrImagePath is then valid).
    Q_PROPERTY(bool qrReady READ qrReady NOTIFY uploadStateChanged)
    // file:/// URL of the QR image to show in QML. Empty until qrReady.
    Q_PROPERTY(QString qrImagePath READ qrImagePath NOTIFY uploadStateChanged)
    // Why no QR was produced (empty while uploading or on success).
    Q_PROPERTY(QString uploadError READ uploadError NOTIFY uploadStateChanged)

public:
    explicit PostResultHandler(HttpPost::HttpPostEngine *engine, QObject *parent = nullptr);
    ~PostResultHandler() override;

    Q_INVOKABLE void startSession(const QStringList &photoPaths);
    // Forget the QR of the newest session (call when leaving the final screen).
    Q_INVOKABLE void clearQr();

    bool uploading() const { return m_uploading; }
    bool qrReady() const { return !m_qrImagePath.isEmpty(); }
    QString qrImagePath() const { return m_qrImagePath; }
    QString uploadError() const { return m_uploadError; }

public slots:
    void onFinalImageReady(const QString &imagePath);
    void onVideoReady(const QString &videoPath);
    void onVideoFailed(const QString &reason);
    void onInvoiceSucceeded(const QString &invoiceCode);
    void onInvoiceFailed(const QString &reason);

signals:
    void uploadStateChanged();

private slots:
    void onStallTimeout();

private:
    enum class Stage { Photos, FinalImage, Video, Done };
    enum class State { Pending, Ready, Failed };

    struct Item {
        State   state = State::Pending;
        QString value;   // Ready: path or code. Failed: reason.
    };

    struct Session {
        int         id        = 0;
        QStringList photoPaths;
        int         nextPhoto = 0;
        Stage       stage     = Stage::Photos;
        bool        busy      = false;   // A request of this session is in flight
        Item        finalImage;
        Item        video;
        Item        invoice;
        QByteArray  qrBase64;            // From the last successful response
        QString     shareUrl;
        QString     firstError;          // First failure, reported when no QR is produced
    };

    void resolve(Item Session::*member, State state, const QString &value, const char *name);
    void advance();
    void postFile(const QString &filePath, const QString &invoiceCode, int timeoutMs, const QString &label);
    HttpPost::PostOptions makeOptions(int timeoutMs, const QString &label);
    void onRequestFinished(const QString &label, const HttpPost::PostResult &result);
    void finishSession(Session &session);
    void removeQrFile();
    void setUploadState(bool uploading, const QString &qrImagePath, const QString &error);

    HttpPost::HttpPostEngine *m_engine;
    QList<Session> m_sessions;   // FIFO, the first element is the active session
    QTimer m_stallTimer;

    int     m_nextSessionId   = 1;
    int     m_latestSessionId = 0;   // Only this session may publish a QR
    bool    m_uploading       = false;
    QString m_qrImagePath;
    QString m_uploadError;
};

#endif // POSTRESULT_H
