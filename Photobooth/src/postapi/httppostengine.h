#ifndef HTTPPOSTENGINE_H
#define HTTPPOSTENGINE_H

#pragma once

#include "iHttppostengine.h"
#include <QHash>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QNetworkReply>
#include <QObject>
#include <QPointer>
#include <QUrl>
#include <atomic>

class QNetworkAccessManager;
class QThread;
class BoothAuth;

namespace HttpPost {

class HttpPostEngine : public QObject {
    Q_OBJECT

public:
    explicit HttpPostEngine(QThread* workerThread = nullptr);
    ~HttpPostEngine() override;
    quint64 post(const QUrl& url,
                 const QByteArray& body,
                 const QByteArray& contentType,
                 const PostOptions& options = PostOptions());
    quint64 postJson(const QUrl& url,
                     const QJsonDocument& document,
                     const PostOptions& options = PostOptions());
    quint64 postText(const QUrl& url,
                     const QString& text,
                     const PostOptions& options = PostOptions());
    quint64 postValue(const QUrl& url,
                      const QString& key,
                      const QJsonValue& value,
                      const PostOptions& options = PostOptions());
    quint64 postBase64Json(const QUrl& url,
                           const QJsonObject& fields,
                           const QString& base64Key,
                           const QByteArray& rawData,
                           const PostOptions& options = PostOptions());
    quint64 postBase64JsonFromFile(const QUrl& url,
                                   const QJsonObject& fields,
                                   const QString& base64Key,
                                   const QString& filePath,
                                   const PostOptions& options = PostOptions());
    quint64 postMultipart(const QUrl& url,
                          const QList<MultipartPart>& parts,
                          const PostOptions& options = PostOptions());
    void cancel(quint64 requestId);
    void cancelAll();

    // Credentials used to sign requests (PostOptions::authenticate). Defaults to
    // BoothAuth::defaultInstance(). The object must outlive the engine.
    void setAuth(const BoothAuth* auth);

signals:
    void finished(const HttpPost::PostResult& result);
    void uploadProgress(quint64 requestId, qint64 bytesSent, qint64 bytesTotal);

private:
    struct ActiveRequest
    {
        QPointer<QNetworkReply> reply;
        PostOptions             options;
        bool                    cancelRequested = false;
    };
    void startRaw(quint64 id, const QUrl& url, const QByteArray& body,
                  const QByteArray& contentType, const PostOptions& options);
    void startMultipart(quint64 id, const QUrl& url,
                        const QList<MultipartPart>& parts, const PostOptions& options);
    void startBase64Json(quint64 id, const QUrl& url, QJsonObject fields,
                         const QString& base64Key, QByteArray rawData,
                         const QString& filePath, const PostOptions& options);
    void track(quint64 id, QNetworkReply* reply, const PostOptions& options);
    void onReplyFinished(quint64 id);
    void onUploadProgress(quint64 id, qint64 sent, qint64 total);
    void cancelOnWorker(quint64 id);
    void failImmediately(quint64 id, ErrorCode code, const QString& message,
                         const PostOptions& options);
    void deliver(const PostResult& result, const FinishedCallback& callback);
    void shutdownOnWorker();
    QNetworkAccessManager* manager();
    quint64 nextRequestId();
    const BoothAuth* auth() const;
    std::atomic<const BoothAuth*> m_auth{nullptr};   // null = BoothAuth::defaultInstance()
    QThread*                      m_ownedThread = nullptr;
    QNetworkAccessManager*        m_manager     = nullptr;
    QHash<quint64, ActiveRequest> m_active;
    std::atomic<quint64>          m_nextRequestId{1};
};

}

#endif // HTTPPOSTENGINE_H
