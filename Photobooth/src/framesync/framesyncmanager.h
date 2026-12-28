#ifndef FRAMESYNCMANAGER_H
#define FRAMESYNCMANAGER_H

#include "getapiclient.h"
#include <QJsonArray>
#include <QJsonObject>
#include <QMap>
#include <QObject>
#include <QString>
#include <QThreadPool>
#include <functional>
#include <QVariantList>
#include <QVector>

class FrameSyncManager : public QObject
{
    Q_OBJECT
public:
    explicit FrameSyncManager(QObject *parent = nullptr);
    FrameSyncManager(GetApiClient *api, const QString &rootDir, QObject *parent = nullptr);

    static QString defaultRootDir();

    Q_INVOKABLE void syncAllFrames();
    Q_INVOKABLE QVariantList getAvailableFrames(int framecut);

signals:
    void syncStatusChanged(QString cutType, QString message);
    void syncCompleted(QString cutType);

private:
    enum class StorageKind { Frame, Topic };

    struct TopicInfo {
        int id = 0;
        QString name;
        int layoutType = 0;
        QString avatarBase64;
    };
    struct FrameInfo {
        int id = 0;
        QString name;
        QVector<int> topicIds;
        QString subject, background, overlay;
    };
    struct IndexTopic {
        int id = 0;
        QString name;
        int layoutType = 0;
        QString avatar;
        QVector<int> frameIds;
    };
    struct IndexFrame {
        int id = 0;
        QString name;
        QString subject, background, overlay;
    };
    struct IndexData {
        QMap<int, IndexTopic> topics;
        QMap<int, IndexFrame> frames;
    };
    struct SyncSession {
        IndexData index;
        QMap<int, QVector<int>> frameTopicRefs;
        bool running = false;
        bool failed = false;
        int pending = 0;
        void reset() { *this = SyncSession(); }
    };

    void fetchTopics(int layoutType, int page);
    void onTopicsResponse(int layoutType, int page, ApiResult<QJsonDocument> result);
    void fetchFrames(int layoutType, int page);
    void onFramesResponse(int layoutType, int page, ApiResult<QJsonDocument> result);
    static bool readPage(const QJsonDocument &doc, QJsonArray *items, int *totalPages, QString *error);
    void failCut(int layoutType, const QString &message);
    void finishCut();
    void finalizeSession();
    void runOnWorker(std::function<bool(QString *)> work, std::function<void(bool, const QString &)> done);
    void emitForAllCuts(const QString &message);

    bool processTopics(const QJsonArray &items, QString *error);
    bool processFrames(const QJsonArray &items, QString *error);
    static bool parseTopicItem(const QJsonObject &obj, qsizetype index, TopicInfo *out, QString *error);
    static bool parseFrameItem(const QJsonObject &obj, qsizetype index, FrameInfo *out, QString *error);
    static bool requireInt(const QJsonObject &obj, const char *key, int *out, qsizetype index, QString *error);
    static bool requireString(const QJsonObject &obj, const char *key, QString *out, qsizetype index, QString *error);
    bool handleTopic(TopicInfo &info, QString *error);
    bool handleFrame(FrameInfo &info, QString *error);

    static IndexTopic &upsertTopic(IndexData &data, int id, const QString &name, int layoutType);
    static void appendUnique(QVector<int> &list, int value);
    void linkFramesToTopics();

    static QString kindDirName(StorageKind kind);
    static void setError(QString *error, const QString &message);
    static bool replaceDir(const QString &src, const QString &dst, QString *error);
    QString stagingDir() const;
    QString stagingKindDir(StorageKind kind) const;
    QString finalKindDir(StorageKind kind) const;
    QString indexPath() const;
    QString absolutePath(const QString &relativePath) const;
    QString relativePath(StorageKind kind, int id, const QString &fileName) const;
    bool beginSession(QString *error);
    void discardSession();
    bool stageImageFromBase64(StorageKind kind, int id, const QString &fileName, QString &base64, QString *error);
    bool commit(const IndexData &index, QString *error);
    bool writeIndex(const IndexData &index, QString *error) const;
    void cleanupOrphans(const IndexData &index) const;
    bool loadIndex(IndexData *out, QString *error) const;

    GetApiClient *m_api = nullptr;
    QString m_rootDir;
    IndexData m_index;
    SyncSession m_session;
    // Declared last: destroyed first, so it waits for running jobs before the members above go away.
    QThreadPool m_pool;
};

#endif // FRAMESYNCMANAGER_H
