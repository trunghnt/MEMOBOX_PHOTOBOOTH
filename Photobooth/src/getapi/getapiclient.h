#ifndef GETAPICLIENT_H
#define GETAPICLIENT_H

#include "framesyncconfig.h"
#include <QByteArray>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QObject>
#include <QString>
#include <QThread>
#include <QUrl>
#include <QUrlQuery>
#include <functional>

class BoothAuth;
class QNetworkAccessManager;

// Auth = the request could not be signed (booth secret/boothId not usable); nothing was sent.
enum class ApiError { None, Network, InvalidData, Auth };

template <typename T>
struct ApiResult
{
    ApiError errorKind = ApiError::None;
    int httpStatus = 0;
    QString error;
    T value{};

    bool ok() const { return errorKind == ApiError::None; }
};

// GET client for the backend.
//
// Threading: every get*() and setter must be called from the thread that owns
// this object (the GUI thread in this app). The network transfer, the HMAC
// signing and the JSON parsing run on a private worker thread, and the callback
// is then invoked on the owning thread through a queued call. Callers therefore
// keep the same threading rules as before and may touch their own QObjects and
// QML-bound state inside the callback.
//
// Every request is signed with the booth HMAC token (see BoothAuth); callers do
// not deal with authentication at all.
class GetApiClient : public QObject
{
public:
    using RawCallback = std::function<void(ApiResult<QByteArray>)>;
    using JsonCallback = std::function<void(ApiResult<QJsonDocument>)>;
    using ItemsCallback = std::function<void(ApiResult<QJsonArray>)>;
    using FieldCallback = std::function<void(ApiResult<QJsonValue>)>;

    explicit GetApiClient(QString baseUrl = QString::fromLatin1(FrameSyncConfig::kBaseUrl), QObject *parent = nullptr);
    ~GetApiClient() override;

    void setBaseUrl(QString baseUrl) { m_baseUrl = std::move(baseUrl); }
    void setTransferTimeoutMs(int ms) { m_timeoutMs = ms; }

    // Credentials used to sign requests. Defaults to BoothAuth::defaultInstance().
    // The object must outlive this client.
    void setAuth(const BoothAuth *auth) { m_auth = auth; }

    void getRaw(const QString &path, const QUrlQuery &query, RawCallback callback);
    void getJson(const QString &path, const QUrlQuery &query, JsonCallback callback);
    void getItems(const QString &path, const QUrlQuery &query, const char *itemsKey, ItemsCallback callback);
    void getField(const QString &path, const QUrlQuery &query, const char *fieldKey, FieldCallback callback);

    static QJsonValue findValue(const QJsonObject &obj, const char *key);
    static bool readInt(const QJsonValue &value, int *out);

private:
    // Runs on the worker thread with the raw outcome of the transfer.
    using WorkerHandler = std::function<void(ApiResult<QByteArray>)>;

    void run(const QString &path, const QUrlQuery &query, WorkerHandler handler);
    void startOnWorker(const QUrl &url, int timeoutMs, const BoothAuth *auth, const WorkerHandler &handler);

    static ApiResult<QJsonDocument> toJson(ApiResult<QByteArray> raw);
    static ApiResult<QJsonArray> toItems(ApiResult<QJsonDocument> json, const QString &key);
    static ApiResult<QJsonValue> toField(ApiResult<QJsonDocument> json, const QString &key);

    QString m_baseUrl;
    int m_timeoutMs = FrameSyncConfig::kTransferTimeoutMs;
    const BoothAuth *m_auth = nullptr;   // null = BoothAuth::defaultInstance()

    QThread m_thread;
    QObject *m_worker = nullptr;                 // lives on m_thread
    QNetworkAccessManager *m_nam = nullptr;      // created and used on m_thread only
};

#endif // GETAPICLIENT_H
