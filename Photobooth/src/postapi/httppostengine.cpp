#include "httppostengine.h"
#include "boothauth.h"
#include <QCoreApplication>
#include <QFile>
#include <QFileInfo>
#include <QHttpMultiPart>
#include <QHttpPart>
#include <QMetaObject>
#include <QMimeDatabase>
#include <QMimeType>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QThread>
#include <QtDebug>
#include <utility>

namespace HttpPost {

namespace {

void registerMetaTypesOnce()
{
    static const bool registered = []() {
        qRegisterMetaType<HttpPost::PostResult>("HttpPost::PostResult");
        return true;
    }();
    Q_UNUSED(registered)
}

bool isSupportedUrl(const QUrl& url)
{
    if (!url.isValid() || url.host().isEmpty())
        return false;
    return url.scheme().compare(QLatin1String("http"), Qt::CaseInsensitive) == 0
           || url.scheme().compare(QLatin1String("https"), Qt::CaseInsensitive) == 0;
}

QByteArray quoteHeaderParameter(const QString &text)
{
    QByteArray in = text.toUtf8();
    in.replace('\r', QByteArray());
    in.replace('\n', QByteArray());
    in.replace('\\', QByteArray("\\\\"));
    in.replace('"', QByteArray("\\\""));

    QByteArray out;
    out.reserve(in.size() + 2);
    out.append('"');
    out.append(in);
    out.append('"');
    return out;
}

QByteArray guessContentType(const QString &filePath)
{
    const QMimeType mime = QMimeDatabase().mimeTypeForFile(filePath, QMimeDatabase::MatchExtension);
    return mime.name().toUtf8();
}

// Runs on the worker thread right before the request is sent, so the HMAC token
// (single-use nonce, +-60 s validity) is always fresh, even for queued requests.
bool buildRequest(const QUrl &url, const PostOptions &options, const BoothAuth &auth,
                  QNetworkRequest *out, QString *error)
{
    QNetworkRequest request(url);

    if (options.timeoutMs > 0)
        request.setTransferTimeout(options.timeoutMs);

    for (const RawHeader &header : options.headers)
        request.setRawHeader(header.first, header.second);

    if (options.authenticate) {
        if (!auth.isValid()) {
            *error = auth.invalidReason();
            return false;
        }
        request.setRawHeader("Authorization", auth.authorizationValue());
    }

    *out = request;
    return true;
}

}

HttpPostEngine::HttpPostEngine(QThread *workerThread)
    : QObject{nullptr}
{
    registerMetaTypesOnce();

    if (workerThread == nullptr) {
        m_ownedThread = new QThread;
        m_ownedThread->setObjectName(QStringLiteral("HttpPostEngineWorker"));
        workerThread = m_ownedThread;
    } else if (QCoreApplication::instance() != nullptr
               && workerThread == QCoreApplication::instance()->thread()) {
        qWarning() << "HttpPostEngine: the main thread was supplied as worker thread;"
                      " network work will run on the GUI thread.";
    }

    moveToThread(workerThread);

    if (m_ownedThread != nullptr)
        m_ownedThread->start();
}

HttpPostEngine::~HttpPostEngine()
{
    QThread *const engineThread = thread();
    QThread *const callerThread = QThread::currentThread();
    const bool onWorkerThread = (callerThread == engineThread);

    Q_ASSERT_X(!onWorkerThread, "HttpPostEngine::~HttpPostEngine",
               "Do not destroy the engine from its own worker thread.");

    if (onWorkerThread) {
        shutdownOnWorker();
    } else if (engineThread->isRunning()) {
        QMetaObject::invokeMethod(this, [this, callerThread]() {
            shutdownOnWorker();
            moveToThread(callerThread);
        }, Qt::BlockingQueuedConnection);
    } else {
        shutdownOnWorker();
    }
    if (m_ownedThread != nullptr) {
        m_ownedThread->quit();
        if (onWorkerThread) {
            QObject::connect(m_ownedThread, &QThread::finished,
                             m_ownedThread, &QObject::deleteLater);
        } else {
            m_ownedThread->wait();
            delete m_ownedThread;
        }
        m_ownedThread = nullptr;
    }
}

quint64 HttpPostEngine::post(const QUrl &url, const QByteArray &body,
                             const QByteArray &contentType, const PostOptions &options)
{
    const quint64 id = nextRequestId();
    QMetaObject::invokeMethod(this, [this, id, url, body, contentType, options]() {
        startRaw(id, url, body, contentType, options);
    }, Qt::QueuedConnection);
    return id;
}

quint64 HttpPostEngine::postJson(const QUrl &url, const QJsonDocument &document,
                                 const PostOptions &options)
{
    const quint64 id = nextRequestId();
    QMetaObject::invokeMethod(this, [this, id, url, document, options]() {
        startRaw(id, url, document.toJson(QJsonDocument::Compact),
                 QByteArrayLiteral("application/json"), options);
    }, Qt::QueuedConnection);
    return id;
}

quint64 HttpPostEngine::postText(const QUrl &url, const QString &text,
                                 const PostOptions &options)
{
    const quint64 id = nextRequestId();
    QMetaObject::invokeMethod(this, [this, id, url, text, options]() {
        startRaw(id, url, text.toUtf8(), QByteArrayLiteral("text/plain; charset=utf-8"),
                 options);
    }, Qt::QueuedConnection);
    return id;
}

quint64 HttpPostEngine::postValue(const QUrl &url, const QString &key, const QJsonValue &value,
                                  const PostOptions &options)
{
    const quint64 id = nextRequestId();
    QMetaObject::invokeMethod(this, [this, id, url, key, value, options]() {
        if (key.isEmpty()) {
            failImmediately(id, ErrorCode::InvalidRequest,
                            QStringLiteral("postValue: key must not be empty."), options);
            return;
        }
        QJsonObject object;
        object.insert(key, value);
        startRaw(id, url, QJsonDocument(object).toJson(QJsonDocument::Compact),
                 QByteArrayLiteral("application/json"), options);
    }, Qt::QueuedConnection);
    return id;
}

quint64 HttpPostEngine::postBase64Json(const QUrl &url, const QJsonObject &fields,
                                       const QString &base64Key, const QByteArray &rawData,
                                       const PostOptions &options)
{
    const quint64 id = nextRequestId();
    QMetaObject::invokeMethod(this, [this, id, url, fields, base64Key, rawData, options]() {
        startBase64Json(id, url, fields, base64Key, rawData, QString(), options);
    }, Qt::QueuedConnection);
    return id;
}

quint64 HttpPostEngine::postBase64JsonFromFile(const QUrl &url, const QJsonObject &fields,
                                               const QString &base64Key,
                                               const QString &filePath,
                                               const PostOptions &options)
{
    const quint64 id = nextRequestId();
    QMetaObject::invokeMethod(this, [this, id, url, fields, base64Key, filePath, options]() {
        if (filePath.isEmpty()) {
            failImmediately(id, ErrorCode::InvalidRequest,
                            QStringLiteral("postBase64JsonFromFile: filePath must not be empty."),
                            options);
            return;
        }
        startBase64Json(id, url, fields, base64Key, QByteArray(), filePath, options);
    }, Qt::QueuedConnection);
    return id;
}

quint64 HttpPostEngine::postMultipart(const QUrl &url, const QList<MultipartPart> &parts,
                                      const PostOptions &options)
{
    const quint64 id = nextRequestId();
    QMetaObject::invokeMethod(this, [this, id, url, parts, options]() {
        startMultipart(id, url, parts, options);
    }, Qt::QueuedConnection);
    return id;
}

void HttpPostEngine::cancel(quint64 requestId)
{
    QMetaObject::invokeMethod(this, [this, requestId]() {
        cancelOnWorker(requestId);
    }, Qt::QueuedConnection);
}

void HttpPostEngine::cancelAll()
{
    QMetaObject::invokeMethod(this, [this]() {
        const QList<quint64> ids = m_active.keys();
        for (const quint64 id : ids)
            cancelOnWorker(id);
    }, Qt::QueuedConnection);
}

void HttpPostEngine::setAuth(const BoothAuth *auth)
{
    m_auth.store(auth, std::memory_order_release);
}

const BoothAuth *HttpPostEngine::auth() const
{
    const BoothAuth *custom = m_auth.load(std::memory_order_acquire);
    return custom != nullptr ? custom : &BoothAuth::defaultInstance();
}

QNetworkAccessManager *HttpPostEngine::manager()
{
    if (m_manager == nullptr)
        m_manager = new QNetworkAccessManager(this);
    return m_manager;
}

quint64 HttpPostEngine::nextRequestId()
{
    return m_nextRequestId.fetch_add(1, std::memory_order_relaxed);
}

void HttpPostEngine::startRaw(quint64 id, const QUrl &url, const QByteArray &body,
                              const QByteArray &contentType, const PostOptions &options)
{
    if (!isSupportedUrl(url)) {
        failImmediately(id, ErrorCode::InvalidRequest,
                        QStringLiteral("Invalid URL (absolute http/https URL required): %1")
                            .arg(url.toString()),
                        options);
        return;
    }

    QNetworkRequest request;
    QString authError;
    if (!buildRequest(url, options, *auth(), &request, &authError)) {
        failImmediately(id, ErrorCode::InvalidRequest, authError, options);
        return;
    }
    request.setRawHeader("Content-Type",
                         contentType.isEmpty() ? QByteArrayLiteral("application/octet-stream")
                                               : contentType);

    QNetworkReply *reply = manager()->post(request, body);
    track(id, reply, options);
}

void HttpPostEngine::startBase64Json(quint64 id, const QUrl &url, QJsonObject fields,
                                     const QString &base64Key, QByteArray rawData,
                                     const QString &filePath, const PostOptions &options)
{
    if (base64Key.isEmpty()) {
        failImmediately(id, ErrorCode::InvalidRequest,
                        QStringLiteral("Base64 JSON: base64Key must not be empty."), options);
        return;
    }

    if (!filePath.isEmpty()) {
        QFile file(filePath);
        if (!QFileInfo(filePath).isFile() || !file.open(QIODevice::ReadOnly)) {
            failImmediately(id, ErrorCode::FileError,
                            QStringLiteral("Cannot open file: %1").arg(filePath), options);
            return;
        }
        rawData = file.readAll();
        if (file.error() != QFileDevice::NoError || rawData.size() != file.size()) {
            failImmediately(id, ErrorCode::FileError,
                            QStringLiteral("Cannot read file completely: %1").arg(filePath),
                            options);
            return;
        }
    }

    fields.insert(base64Key, QString::fromLatin1(rawData.toBase64()));
    rawData.clear();

    startRaw(id, url, QJsonDocument(fields).toJson(QJsonDocument::Compact),
             QByteArrayLiteral("application/json"), options);
}

void HttpPostEngine::startMultipart(quint64 id, const QUrl &url,
                                    const QList<MultipartPart> &parts,
                                    const PostOptions &options)
{
    if (!isSupportedUrl(url)) {
        failImmediately(id, ErrorCode::InvalidRequest,
                        QStringLiteral("Invalid URL (absolute http/https URL required): %1")
                            .arg(url.toString()),
                        options);
        return;
    }
    if (parts.isEmpty()) {
        failImmediately(id, ErrorCode::InvalidRequest,
                        QStringLiteral("Multipart: at least one part is required."), options);
        return;
    }

    // Built before the parts are opened, so a credential error leaves nothing to clean up.
    QNetworkRequest request;
    QString authError;
    if (!buildRequest(url, options, *auth(), &request, &authError)) {
        failImmediately(id, ErrorCode::InvalidRequest, authError, options);
        return;
    }

    auto *multiPart = new QHttpMultiPart(QHttpMultiPart::FormDataType);

    for (const MultipartPart &part : parts) {
        if (part.name.isEmpty()) {
            delete multiPart;
            failImmediately(id, ErrorCode::InvalidRequest,
                            QStringLiteral("Multipart: part name must not be empty."), options);
            return;
        }

        QHttpPart httpPart;
        QByteArray disposition = QByteArray("form-data; name=") + quoteHeaderParameter(part.name);

        if (part.kind == MultipartPart::Kind::File) {
            const QFileInfo info(part.filePath);
            auto *file = new QFile(part.filePath, multiPart);
            if (!info.isFile() || !file->open(QIODevice::ReadOnly)) {
                const QString message =
                    QStringLiteral("Cannot open file for upload: %1").arg(part.filePath);
                delete multiPart;
                failImmediately(id, ErrorCode::FileError, message, options);
                return;
            }

            const QString fileName = part.fileName.isEmpty() ? info.fileName() : part.fileName;
            disposition += QByteArray("; filename=") + quoteHeaderParameter(fileName);

            httpPart.setRawHeader("Content-Type",
                                  part.contentType.isEmpty() ? guessContentType(part.filePath)
                                                             : part.contentType);
            httpPart.setBodyDevice(file);
        } else {
            if (!part.contentType.isEmpty())
                httpPart.setRawHeader("Content-Type", part.contentType);
            httpPart.setBody(part.data);
        }

        httpPart.setRawHeader("Content-Disposition", disposition);
        multiPart->append(httpPart);
    }

    QNetworkReply *reply = manager()->post(request, multiPart);
    multiPart->setParent(reply);

    track(id, reply, options);
}

void HttpPostEngine::track(quint64 id, QNetworkReply *reply, const PostOptions &options)
{
    ActiveRequest entry;
    entry.reply = reply;
    entry.options = options;
    m_active.insert(id, std::move(entry));

    connect(reply, &QNetworkReply::finished, this, [this, id]() {
        onReplyFinished(id);
    });
    connect(reply, &QNetworkReply::uploadProgress, this, [this, id](qint64 sent, qint64 total) {
        onUploadProgress(id, sent, total);
    });
}

void HttpPostEngine::onUploadProgress(quint64 id, qint64 sent, qint64 total)
{
    const auto it = m_active.constFind(id);
    if (it == m_active.constEnd())
        return;

    const ProgressCallback callback = it->options.onProgress; // Copy: the callback may re-enter.
    if (callback)
        callback(id, sent, total);

    emit uploadProgress(id, sent, total);
}

void HttpPostEngine::onReplyFinished(quint64 id)
{
    const auto it = m_active.find(id);
    if (it == m_active.end())
        return;

    ActiveRequest entry = std::move(it.value());
    m_active.erase(it);

    QNetworkReply *const reply = entry.reply.data();
    if (reply == nullptr)
        return;

    PostResult result;
    result.requestId = id;
    result.httpStatusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    result.body = reply->readAll();
    result.headers = reply->rawHeaderPairs();
    result.networkError = static_cast<int>(reply->error());
    result.errorString = reply->errorString();

    if (reply->error() == QNetworkReply::NoError) {
        result.error = ErrorCode::None;
        result.errorString.clear();
    } else if (entry.cancelRequested) {
        result.error = ErrorCode::Canceled;
    } else if (result.httpStatusCode > 0) {
        result.error = ErrorCode::HttpStatus;
        const QString hint =
            BoothAuth::describeFailure(result.httpStatusCode, reply->rawHeader("Date"));
        if (!hint.isEmpty())
            result.errorString += QStringLiteral(" | ") + hint;
    } else if (reply->error() == QNetworkReply::TimeoutError
               || reply->error() == QNetworkReply::OperationCanceledError) {
        result.error = ErrorCode::Timeout;
    } else {
        result.error = ErrorCode::Network;
    }

    reply->deleteLater();
    deliver(result, entry.options.onFinished);
}

void HttpPostEngine::cancelOnWorker(quint64 id)
{
    const auto it = m_active.find(id);
    if (it == m_active.end())
        return;

    it->cancelRequested = true;
    const QPointer<QNetworkReply> reply = it->reply;
    if (reply)
        reply->abort();
}

void HttpPostEngine::failImmediately(quint64 id, ErrorCode code, const QString &message,
                                     const PostOptions &options)
{
    PostResult result;
    result.requestId = id;
    result.error = code;
    result.errorString = message;
    deliver(result, options.onFinished);
}

void HttpPostEngine::deliver(const PostResult &result, const FinishedCallback &callback)
{
    if (callback)
        callback(result);

    emit finished(result);
}

void HttpPostEngine::shutdownOnWorker()
{
    for (auto it = m_active.begin(); it != m_active.end(); ++it) {
        if (QNetworkReply *reply = it.value().reply.data()) {
            reply->disconnect(this);
            reply->abort();
        }
    }
    m_active.clear();

    delete m_manager;
    m_manager = nullptr;
}

}


