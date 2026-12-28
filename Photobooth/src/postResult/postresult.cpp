#include "postresult.h"
#include "httppostengine.h"
#include "postResultConfig.h"
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMetaObject>
#include <QPointer>
#include <QStandardPaths>
#include <QUrl>
#include <QtDebug>

namespace {

// QML passes "file:///C:/..." URLs, C++ code passes plain paths: accept both.
QString toLocalPath(const QString &pathOrUrl)
{
    const QUrl url(pathOrUrl);
    return url.isLocalFile() ? url.toLocalFile() : pathOrUrl;
}

QUrl endpointUrl(const QString &endpoint)
{
    return QUrl(PostResultConfig::kBaseUrl + endpoint);
}

// ASP.NET serialises property names in camelCase; do not depend on the exact casing.
QJsonValue valueIgnoreCase(const QJsonObject &object, const QString &key)
{
    for (auto it = object.constBegin(); it != object.constEnd(); ++it) {
        if (it.key().compare(key, Qt::CaseInsensitive) == 0)
            return it.value();
    }
    return QJsonValue(QJsonValue::Undefined);
}

QString qrFilePath(int sessionId)
{
    return QStandardPaths::writableLocation(QStandardPaths::TempLocation)
           + QStringLiteral("/photobooth_qr_%1.png").arg(sessionId);
}

}

PostResultHandler::PostResultHandler(HttpPost::HttpPostEngine *engine, QObject *parent)
    : QObject(parent), m_engine(engine)
{
    m_stallTimer.setSingleShot(true);
    m_stallTimer.setInterval(PostResultConfig::kStallTimeoutMs);
    connect(&m_stallTimer, &QTimer::timeout, this, &PostResultHandler::onStallTimeout);
}

PostResultHandler::~PostResultHandler()
{
    removeQrFile();
}

// ---------------------------------------------------------------- Inputs

void PostResultHandler::startSession(const QStringList &photoPaths)
{
    if (m_engine == nullptr) {
        qWarning() << "[Upload] HttpPostEngine is null, session ignored.";
        return;
    }

    Session session;
    session.id = m_nextSessionId++;
    for (const QString &path : photoPaths) {
        if (!path.isEmpty())
            session.photoPaths.append(toLocalPath(path));
    }
    qInfo() << "[Upload] Session" << session.id << "queued with" << session.photoPaths.size() << "photos.";

    // The previous QR belongs to an older session: drop it and wait for this one.
    removeQrFile();
    m_latestSessionId = session.id;
    setUploadState(true, QString(), QString());

    m_sessions.append(session);
    advance();
}

void PostResultHandler::clearQr()
{
    removeQrFile();
    setUploadState(m_uploading, QString(), QString());
}

void PostResultHandler::onFinalImageReady(const QString &imagePath)
{
    resolve(&Session::finalImage, State::Ready, toLocalPath(imagePath), "final image");
}

void PostResultHandler::onVideoReady(const QString &videoPath)
{
    resolve(&Session::video, State::Ready, toLocalPath(videoPath), "merged video");
}

void PostResultHandler::onVideoFailed(const QString &reason)
{
    resolve(&Session::video, State::Failed, reason, "merge failure");
}

void PostResultHandler::onInvoiceSucceeded(const QString &invoiceCode)
{
    if (invoiceCode.isEmpty())
        resolve(&Session::invoice, State::Failed, QStringLiteral("invoiceCode is empty."), "invoice result");
    else
        resolve(&Session::invoice, State::Ready, invoiceCode, "invoice result");
}

void PostResultHandler::onInvoiceFailed(const QString &reason)
{
    resolve(&Session::invoice, State::Failed, reason, "invoice failure");
}

// Events of one kind arrive in the same order as the sessions, so each event
// belongs to the oldest session that is still waiting for it.
void PostResultHandler::resolve(Item Session::*member, State state, const QString &value, const char *name)
{
    for (Session &session : m_sessions) {
        Item &item = session.*member;
        if (item.state != State::Pending)
            continue;
        item.state = state;
        item.value = value;
        advance();
        return;
    }
    qWarning().noquote() << "[Upload] Ignored" << name << "- no session is waiting for it.";
}

// ---------------------------------------------------------------- State machine

// Per session: invoice -> shots (one request each) -> final image -> video.
// A missing final image or video is skipped; a failed request never stops the
// ones after it. The session ends when every file has been tried.
void PostResultHandler::advance()
{
    m_stallTimer.stop();

    while (!m_sessions.isEmpty()) {
        Session &session = m_sessions.first();
        if (session.busy)
            return;

        // Session/files needs the invoice code for every file.
        if (session.invoice.state == State::Pending) {
            m_stallTimer.start();
            return;
        }
        if (session.invoice.state == State::Failed) {
            qWarning().noquote() << "[Upload] Session" << session.id
                                 << "NOT uploaded - invoiceCode unavailable:" << session.invoice.value;
            session.firstError = QStringLiteral("Invoice unavailable: %1").arg(session.invoice.value);
            finishSession(session);
            m_sessions.removeFirst();
            continue;
        }
        const QString invoiceCode = session.invoice.value;

        if (session.stage == Stage::Photos) {
            if (session.nextPhoto < session.photoPaths.size()) {
                const int index = session.nextPhoto++;
                session.busy = true;
                postFile(session.photoPaths.at(index), invoiceCode, PostResultConfig::kImageTimeoutMs,
                         QStringLiteral("Photo %1/%2").arg(index + 1).arg(session.photoPaths.size()));
                return;
            }
            session.stage = Stage::FinalImage;
        }

        if (session.stage == Stage::FinalImage) {
            if (session.finalImage.state == State::Pending) {
                m_stallTimer.start();
                return;
            }
            session.stage = Stage::Video;
            if (session.finalImage.state == State::Ready) {
                session.busy = true;
                postFile(session.finalImage.value, invoiceCode, PostResultConfig::kImageTimeoutMs,
                         QStringLiteral("Final image"));
                return;
            }
            qWarning().noquote() << "[Upload] Final image skipped:" << session.finalImage.value;
        }

        if (session.stage == Stage::Video) {
            if (session.video.state == State::Pending) {
                m_stallTimer.start();
                return;
            }
            session.stage = Stage::Done;
            if (session.video.state == State::Ready) {
                session.busy = true;
                postFile(session.video.value, invoiceCode, PostResultConfig::kVideoTimeoutMs,
                         QStringLiteral("Video"));
                return;
            }
            qWarning().noquote() << "[Upload] Video skipped:" << session.video.value;
        }

        // Stage::Done: every file has been tried.
        finishSession(session);
        m_sessions.removeFirst();
    }
}

void PostResultHandler::onStallTimeout()
{
    if (m_sessions.isEmpty())
        return;

    Session &session = m_sessions.first();
    const QString reason = QStringLiteral("Timed out after %1 s without progress.")
                               .arg(PostResultConfig::kStallTimeoutMs / 1000);
    const auto failIfPending = [&reason](Item &item) {
        if (item.state == State::Pending) {
            item.state = State::Failed;
            item.value = reason;
        }
    };

    if (session.invoice.state == State::Pending)
        failIfPending(session.invoice);
    else if (session.stage == Stage::FinalImage)
        failIfPending(session.finalImage);
    else if (session.stage == Stage::Video)
        failIfPending(session.video);
    advance();
}

// Publishes the QR (only for the newest session) and ends the "uploading" state.
void PostResultHandler::finishSession(Session &session)
{
    if (!session.shareUrl.isEmpty())
        qInfo().noquote() << "[Upload] Session" << session.id << "link:" << session.shareUrl;

    if (session.id != m_latestSessionId)
        return;   // A newer session is already in progress and owns the UI state.

    if (session.qrBase64.isEmpty()) {
        const QString error = session.firstError.isEmpty()
                                  ? QStringLiteral("No file was uploaded.") : session.firstError;
        qWarning().noquote() << "[Upload] Session" << session.id << "finished without QR:" << error;
        setUploadState(false, QString(), error);
        return;
    }

    const QByteArray png = QByteArray::fromBase64(session.qrBase64);
    const QString path = qrFilePath(session.id);
    QFile::remove(path);
    QFile file(path);
    if (png.isEmpty() || !file.open(QIODevice::WriteOnly) || file.write(png) != png.size()) {
        const QString error = QStringLiteral("Cannot save the QR image: %1").arg(path);
        qWarning().noquote() << "[Upload]" << error;
        setUploadState(false, QString(), error);
        return;
    }
    file.close();

    qInfo().noquote() << "[Upload] Session" << session.id << "QR ready:" << path;
    setUploadState(false, QUrl::fromLocalFile(path).toString(), QString());
}

void PostResultHandler::removeQrFile()
{
    if (m_latestSessionId > 0)
        QFile::remove(qrFilePath(m_latestSessionId));
}

void PostResultHandler::setUploadState(bool uploading, const QString &qrImagePath, const QString &error)
{
    if (m_uploading == uploading && m_qrImagePath == qrImagePath && m_uploadError == error)
        return;
    m_uploading = uploading;
    m_qrImagePath = qrImagePath;
    m_uploadError = error;
    emit uploadStateChanged();
}

// ---------------------------------------------------------------- Requests

void PostResultHandler::postFile(const QString &filePath, const QString &invoiceCode,
                                 int timeoutMs, const QString &label)
{
    const QList<HttpPost::MultipartPart> parts = {
        HttpPost::MultipartPart::field(PostResultConfig::kInvoiceCodeField, invoiceCode.toUtf8()),
        // Content type is guessed from the extension (.jpg/.png/.mp4), which is also what the backend checks.
        HttpPost::MultipartPart::file(PostResultConfig::kFilesField, filePath)
    };

    m_engine->postMultipart(endpointUrl(PostResultConfig::kSessionFilesEndpoint), parts,
                            makeOptions(timeoutMs, label));
}

HttpPost::PostOptions PostResultHandler::makeOptions(int timeoutMs, const QString &label)
{
    const QPointer<PostResultHandler> guard(this);

    HttpPost::PostOptions options;
    options.timeoutMs = timeoutMs;
    options.onFinished = [guard, label](const HttpPost::PostResult &result) {
        if (!guard)
            return;
        // Runs on the engine worker thread: hop back to this object's thread.
        QMetaObject::invokeMethod(guard.data(), [guard, label, result]() {
            if (guard)
                guard->onRequestFinished(label, result);
        }, Qt::QueuedConnection);
    };
    return options;
}

void PostResultHandler::onRequestFinished(const QString &label, const HttpPost::PostResult &result)
{
    if (m_sessions.isEmpty())
        return;
    Session &session = m_sessions.first();
    session.busy = false;

    if (result.isSuccess()) {
        qInfo().noquote() << "[Upload]" << label << "OK | HTTP" << result.httpStatusCode;

        const QJsonObject body = QJsonDocument::fromJson(result.body).object();
        const QString qr = valueIgnoreCase(body, PostResultConfig::kResponseQrKey).toString();
        if (!qr.isEmpty())
            session.qrBase64 = qr.toLatin1();
        else
            qWarning().noquote() << "[Upload]" << label << "response has no QR code field.";
        const QString url = valueIgnoreCase(body, PostResultConfig::kResponseUrlKey).toString();
        if (!url.isEmpty())
            session.shareUrl = url;
    } else {
        const QString detail = QStringLiteral("%1 | HTTP %2 | %3 | body: %4")
                                   .arg(QLatin1String(HttpPost::toString(result.error)))
                                   .arg(result.httpStatusCode)
                                   .arg(result.errorString, QString::fromUtf8(result.body.left(300)));
        qWarning().noquote() << "[Upload]" << label << "FAILED |" << detail;
        if (session.firstError.isEmpty())
            session.firstError = QStringLiteral("%1 failed: %2").arg(label, detail);
    }

    advance();
}
