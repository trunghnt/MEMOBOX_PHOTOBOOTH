#include "getapiclient.h"
#include "boothauth.h"
#include <QJsonParseError>
#include <QMetaObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QStringList>
#include <chrono>
#include <limits>

namespace {

// Hands a result to its callback on the thread that owns `target`.
template <typename T>
void deliverTo(QObject *target, const std::function<void(ApiResult<T>)> &callback, const ApiResult<T> &result)
{
    if (!callback)
        return;
    QMetaObject::invokeMethod(target, [callback, result]() { callback(result); }, Qt::QueuedConnection);
}

}

GetApiClient::GetApiClient(QString baseUrl, QObject *parent)
    : QObject(parent), m_baseUrl(std::move(baseUrl)), m_worker(new QObject)
{
    m_thread.setObjectName(QStringLiteral("GetApiClientWorker"));
    m_worker->moveToThread(&m_thread);
    m_thread.start();
}

GetApiClient::~GetApiClient()
{
    if (m_thread.isRunning()) {
        // The manager (and with it every pending reply) must die on its own thread.
        QMetaObject::invokeMethod(m_worker, [this]() {
            delete m_nam;
            m_nam = nullptr;
        }, Qt::BlockingQueuedConnection);
        m_thread.quit();
        m_thread.wait();
    }
    // Results still queued for this object are discarded together with it.
    delete m_worker;
}

void GetApiClient::run(const QString &path, const QUrlQuery &query, WorkerHandler handler)
{
    // Configuration is copied here, on the owning thread, so the worker never reads shared state.
    QUrl url(m_baseUrl + path);
    url.setQuery(query);
    const int timeoutMs = m_timeoutMs;
    const BoothAuth *auth = m_auth != nullptr ? m_auth : &BoothAuth::defaultInstance();

    QMetaObject::invokeMethod(m_worker, [this, url, timeoutMs, auth, handler = std::move(handler)]() {
        startOnWorker(url, timeoutMs, auth, handler);
    }, Qt::QueuedConnection);
}

void GetApiClient::startOnWorker(const QUrl &url, int timeoutMs, const BoothAuth *auth, const WorkerHandler &handler)
{
    // Signing happens here, right before sending: the token holds a single-use nonce
    // and is valid for +-60 s only, so it must not be prepared earlier.
    if (!auth->isValid()) {
        ApiResult<QByteArray> result;
        result.errorKind = ApiError::Auth;
        result.error = auth->invalidReason();
        handler(result);
        return;
    }

    if (m_nam == nullptr)
        m_nam = new QNetworkAccessManager(m_worker);

    QNetworkRequest request(url);
    request.setRawHeader("Accept", "application/json");
    request.setRawHeader("Authorization", auth->authorizationValue());
    request.setTransferTimeout(std::chrono::milliseconds(timeoutMs));

    QNetworkReply *reply = m_nam->get(request);
    connect(reply, &QNetworkReply::finished, m_worker, [reply, handler]() {
        ApiResult<QByteArray> result;
        result.httpStatus = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        if (reply->error() == QNetworkReply::NoError) {
            result.value = reply->readAll();
        } else {
            result.errorKind = ApiError::Network;
            result.error = QStringLiteral("HTTP %1 - %2").arg(result.httpStatus).arg(reply->errorString());
            const QString hint = BoothAuth::describeFailure(result.httpStatus, reply->rawHeader("Date"));
            if (!hint.isEmpty())
                result.error += QStringLiteral(" | ") + hint;
        }
        reply->deleteLater();
        handler(result);
    });
}

void GetApiClient::getRaw(const QString &path, const QUrlQuery &query, RawCallback callback)
{
    run(path, query, [this, cb = std::move(callback)](ApiResult<QByteArray> raw) {
        deliverTo<QByteArray>(this, cb, raw);
    });
}

void GetApiClient::getJson(const QString &path, const QUrlQuery &query, JsonCallback callback)
{
    // Parsing (can be large: frame payloads carry base64 images) stays off the GUI thread.
    run(path, query, [this, cb = std::move(callback)](ApiResult<QByteArray> raw) {
        deliverTo<QJsonDocument>(this, cb, toJson(std::move(raw)));
    });
}

void GetApiClient::getItems(const QString &path, const QUrlQuery &query, const char *itemsKey, ItemsCallback callback)
{
    const QString key = QString::fromLatin1(itemsKey ? itemsKey : "");
    run(path, query, [this, key, cb = std::move(callback)](ApiResult<QByteArray> raw) {
        deliverTo<QJsonArray>(this, cb, toItems(toJson(std::move(raw)), key));
    });
}

void GetApiClient::getField(const QString &path, const QUrlQuery &query, const char *fieldKey, FieldCallback callback)
{
    const QString key = QString::fromLatin1(fieldKey ? fieldKey : "");
    run(path, query, [this, key, cb = std::move(callback)](ApiResult<QByteArray> raw) {
        deliverTo<QJsonValue>(this, cb, toField(toJson(std::move(raw)), key));
    });
}

ApiResult<QJsonDocument> GetApiClient::toJson(ApiResult<QByteArray> raw)
{
    ApiResult<QJsonDocument> out;
    out.httpStatus = raw.httpStatus;
    if (!raw.ok()) {
        out.errorKind = raw.errorKind;
        out.error = raw.error;
        return out;
    }

    QByteArray body = std::move(raw.value);
    QJsonParseError parseError;
    out.value = QJsonDocument::fromJson(body, &parseError);
    body = QByteArray(); // giải phóng sớm bản sao thô
    if (parseError.error != QJsonParseError::NoError) {
        out.errorKind = ApiError::InvalidData;
        out.error = QStringLiteral("Invalid JSON: %1").arg(parseError.errorString());
    }
    return out;
}

ApiResult<QJsonArray> GetApiClient::toItems(ApiResult<QJsonDocument> json, const QString &key)
{
    ApiResult<QJsonArray> out;
    out.httpStatus = json.httpStatus;
    if (!json.ok()) {
        out.errorKind = json.errorKind;
        out.error = json.error;
        return out;
    }

    const auto fail = [&out](const QString &message) {
        out.errorKind = ApiError::InvalidData;
        out.error = message;
        return out;
    };

    const QJsonDocument &doc = json.value;
    if (key.isEmpty()) {
        if (!doc.isArray()) {
            const QStringList keys = doc.isObject() ? doc.object().keys() : QStringList();
            return fail(QStringLiteral("Root JSON is not an array. Root object keys: [%1]")
                            .arg(keys.join(QStringLiteral(", "))));
        }
        out.value = doc.array();
        return out;
    }

    if (!doc.isObject())
        return fail(QStringLiteral("Root JSON is not an object"));

    const QJsonValue v = findValue(doc.object(), key.toLatin1().constData());
    if (!v.isArray())
        return fail(QStringLiteral("Key '%1' is missing or not an array").arg(key));

    out.value = v.toArray();
    return out;
}

ApiResult<QJsonValue> GetApiClient::toField(ApiResult<QJsonDocument> json, const QString &key)
{
    ApiResult<QJsonValue> out;
    out.httpStatus = json.httpStatus;
    if (!json.ok()) {
        out.errorKind = json.errorKind;
        out.error = json.error;
        return out;
    }
    if (!json.value.isObject()) {
        out.errorKind = ApiError::InvalidData;
        out.error = QStringLiteral("Root JSON is not an object");
        return out;
    }
    const QJsonValue v = findValue(json.value.object(), key.toLatin1().constData());
    if (v.isUndefined()) {
        out.errorKind = ApiError::InvalidData;
        out.error = QStringLiteral("Field '%1' is missing").arg(key);
        return out;
    }
    out.value = v;
    return out;
}

QJsonValue GetApiClient::findValue(const QJsonObject &obj, const char *key)
{
    const QLatin1String wanted(key);
    for (auto it = obj.constBegin(); it != obj.constEnd(); ++it) {
        if (it.key().compare(wanted, Qt::CaseInsensitive) == 0)
            return it.value();
    }
    return QJsonValue(QJsonValue::Undefined);
}

bool GetApiClient::readInt(const QJsonValue &value, int *out)
{
    if (value.isDouble()) {
        const double d = value.toDouble();
        if (d < std::numeric_limits<int>::min() || d > std::numeric_limits<int>::max())
            return false;
        const int i = static_cast<int>(d);
        if (static_cast<double>(i) != d) return false;
        *out = i;
        return true;
    }
    if (value.isString()) {
        bool ok = false;
        const int i = value.toString().toInt(&ok);
        if (ok) *out = i;
        return ok;
    }
    return false;
}
