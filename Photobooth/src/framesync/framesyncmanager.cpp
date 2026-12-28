#include "framesyncmanager.h"
#include <QByteArray>
#include <QDateTime>
#include <QDebug>
#include <QDir>
#include <QFutureWatcher>
#include <QtConcurrent/QtConcurrentRun>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QSaveFile>
#include <QSet>
#include <QStandardPaths>
#include <QUrl>
#include <QUrlQuery>
#include <QVariantMap>

QString FrameSyncManager::defaultRootDir()
{
    const QString pictures = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    return QDir(pictures).filePath(QLatin1String(FrameSyncConfig::kRootDirName));
}

FrameSyncManager::FrameSyncManager(QObject *parent)
    : FrameSyncManager(nullptr, defaultRootDir(), parent)
{
}

FrameSyncManager::FrameSyncManager(GetApiClient *api, const QString &rootDir, QObject *parent)
    : QObject(parent),
    m_api(api ? api : new GetApiClient(QString::fromLatin1(FrameSyncConfig::kBaseUrl), this)),
    m_rootDir(rootDir)
{
    m_pool.setMaxThreadCount(1);
    QString error;
    if (!loadIndex(&m_index, &error))
        qDebug() << "No local index yet:" << error;
}

void FrameSyncManager::syncAllFrames()
{
    if (m_session.running) {
        qWarning() << "Sync is already running, request ignored";
        return;
    }
    qDebug() << "Start to synchronize topics and frames from server";

    m_session.reset();

    QString error;
    if (!beginSession(&error)) {
        qWarning() << "Cannot start sync session:" << error;
        emitForAllCuts(QStringLiteral("Error preparing storage."));
        return;
    }

    m_session.running = true;
    m_session.failed = false;
    m_session.pending = static_cast<int>(FrameSyncConfig::kLayoutTypes.size());
    for (int layoutType : FrameSyncConfig::kLayoutTypes) {
        emit syncStatusChanged(QString::number(layoutType), QStringLiteral("Starting sync..."));
        fetchTopics(layoutType, 0);
    }
}

void FrameSyncManager::fetchTopics(int layoutType, int page)
{
    QUrlQuery query;
    query.addQueryItem(QLatin1String(FrameSyncConfig::kLayoutTypeQuery), QString::number(layoutType));
    query.addQueryItem(QLatin1String(FrameSyncConfig::kPageIndexQuery), QString::number(page));
    query.addQueryItem(QLatin1String(FrameSyncConfig::kPageSizeQuery), QString::number(FrameSyncConfig::kPageSize));
    m_api->getJson(QLatin1String(FrameSyncConfig::kTopicsPath), query,
                   [this, layoutType, page](ApiResult<QJsonDocument> result) {
                       onTopicsResponse(layoutType, page, std::move(result));
                   });
}

void FrameSyncManager::onTopicsResponse(int layoutType, int page, ApiResult<QJsonDocument> result)
{
    if (!result.ok()) {
        failCut(layoutType, (result.errorKind == ApiError::Network
                                 ? QStringLiteral("Error getting topics: %1")
                                 : QStringLiteral("Invalid topics data: %1")).arg(result.error));
        return;
    }

    QJsonArray items;
    int totalPages = 0;
    QString pageError;
    if (!readPage(result.value, &items, &totalPages, &pageError)) {
        failCut(layoutType, QStringLiteral("Invalid topics data: %1").arg(pageError));
        return;
    }

    // Base64 decoding and file writes run on the worker pool; the session state
    // is only touched by that single worker until finalizeSession().
    runOnWorker([this, items = std::move(items)](QString *error) { return processTopics(items, error); },
                [this, layoutType, page, totalPages](bool ok, const QString &error) {
                    if (!ok) {
                        failCut(layoutType, QStringLiteral("Invalid topics data: %1").arg(error));
                        return;
                    }
                    if (page + 1 < totalPages) {
                        fetchTopics(layoutType, page + 1);
                        return;
                    }
                    qDebug() << "[" << layoutType << "] Topics processed, pages:" << totalPages;
                    fetchFrames(layoutType, 0);
                });
}

void FrameSyncManager::fetchFrames(int layoutType, int page)
{
    QUrlQuery query;
    query.addQueryItem(QLatin1String(FrameSyncConfig::kLayoutTypeQuery), QString::number(layoutType));
    query.addQueryItem(QLatin1String(FrameSyncConfig::kPageIndexQuery), QString::number(page));
    query.addQueryItem(QLatin1String(FrameSyncConfig::kPageSizeQuery), QString::number(FrameSyncConfig::kPageSize));
    query.addQueryItem(QLatin1String(FrameSyncConfig::kSortByQuery), QLatin1String(FrameSyncConfig::kFrameSortField));
    m_api->getJson(QLatin1String(FrameSyncConfig::kFramesPath), query,
                   [this, layoutType, page](ApiResult<QJsonDocument> result) {
                       onFramesResponse(layoutType, page, std::move(result));
                   });
}

void FrameSyncManager::onFramesResponse(int layoutType, int page, ApiResult<QJsonDocument> result)
{
    if (!result.ok()) {
        failCut(layoutType, (result.errorKind == ApiError::Network
                                 ? QStringLiteral("Error getting frames: %1")
                                 : QStringLiteral("Invalid frames data: %1")).arg(result.error));
        return;
    }

    QJsonArray items;
    int totalPages = 0;
    QString pageError;
    if (!readPage(result.value, &items, &totalPages, &pageError)) {
        failCut(layoutType, QStringLiteral("Invalid frames data: %1").arg(pageError));
        return;
    }

    runOnWorker([this, items = std::move(items)](QString *error) { return processFrames(items, error); },
                [this, layoutType, page, totalPages](bool ok, const QString &error) {
                    if (!ok) {
                        failCut(layoutType, QStringLiteral("Invalid frames data: %1").arg(error));
                        return;
                    }
                    if (page + 1 < totalPages) {
                        fetchFrames(layoutType, page + 1);
                        return;
                    }
                    qDebug() << "[" << layoutType << "] Frames processed, pages:" << totalPages;
                    finishCut();
                });
}

bool FrameSyncManager::readPage(const QJsonDocument &doc, QJsonArray *items, int *totalPages, QString *error)
{
    const QJsonObject root = doc.object();
    const QJsonValue list = GetApiClient::findValue(root, FrameSyncConfig::kItemsKey);
    if (!list.isArray()
        || !GetApiClient::readInt(GetApiClient::findValue(root, FrameSyncConfig::kTotalPagesKey), totalPages)) {
        setError(error, QStringLiteral("Response has no '%1' array or '%2' number")
                            .arg(QLatin1String(FrameSyncConfig::kItemsKey),
                                 QLatin1String(FrameSyncConfig::kTotalPagesKey)));
        return false;
    }
    *items = list.toArray();
    return true;
}

void FrameSyncManager::runOnWorker(std::function<bool(QString *)> work,
                                   std::function<void(bool, const QString &)> done)
{
    using Result = std::pair<bool, QString>;
    auto *watcher = new QFutureWatcher<Result>(this);
    connect(watcher, &QFutureWatcher<Result>::finished, this,
            [watcher, done = std::move(done)]() {
                const Result r = watcher->result();
                watcher->deleteLater();
                done(r.first, r.second);
            });
    watcher->setFuture(QtConcurrent::run(&m_pool, [work = std::move(work)]() {
        QString error;
        const bool ok = work(&error);
        return Result(ok, error);
    }));
}

void FrameSyncManager::failCut(int layoutType, const QString &message)
{
    qWarning() << "[" << layoutType << "]" << message;
    m_session.failed = true;
    emit syncStatusChanged(QString::number(layoutType), message);
    finishCut();
}

void FrameSyncManager::finishCut()
{
    if (--m_session.pending == 0) finalizeSession();
}

void FrameSyncManager::finalizeSession()
{
    if (m_session.failed) {
        discardSession();
        m_session.reset();
        qWarning() << "Sync aborted, local data unchanged";
        return;
    }

    linkFramesToTopics();

    QString error;
    if (!commit(m_session.index, &error)) {
        qWarning() << "Commit failed:" << error;
        discardSession();
        m_session.reset();
        emitForAllCuts(QStringLiteral("Error saving data."));
        return;
    }

    m_index = std::move(m_session.index);
    m_session.reset();

    for (int layoutType : FrameSyncConfig::kLayoutTypes) {
        emit syncStatusChanged(QString::number(layoutType), QStringLiteral("Sync completed."));
        emit syncCompleted(QString::number(layoutType));
    }
}

void FrameSyncManager::emitForAllCuts(const QString &message)
{
    for (int layoutType : FrameSyncConfig::kLayoutTypes)
        emit syncStatusChanged(QString::number(layoutType), message);
}

void FrameSyncManager::setError(QString *error, const QString &message)
{
    if (error) *error = message;
}

bool FrameSyncManager::requireInt(const QJsonObject &obj, const char *key, int *out, qsizetype index, QString *error)
{
    if (!GetApiClient::readInt(GetApiClient::findValue(obj, key), out)) {
        setError(error, QStringLiteral("Item #%1: missing or invalid integer field '%2'")
                     .arg(index).arg(QLatin1String(key)));
        return false;
    }
    return true;
}

bool FrameSyncManager::requireString(const QJsonObject &obj, const char *key, QString *out, qsizetype index, QString *error)
{
    const QJsonValue v = GetApiClient::findValue(obj, key);
    if (!v.isString() || v.toString().isEmpty()) {
        setError(error, QStringLiteral("Item #%1: missing or empty string field '%2'")
                     .arg(index).arg(QLatin1String(key)));
        return false;
    }
    *out = v.toString();
    return true;
}

bool FrameSyncManager::parseTopicItem(const QJsonObject &obj, qsizetype index, TopicInfo *out, QString *error)
{
    TopicInfo info;
    if (!requireInt(obj, FrameSyncConfig::kTopicId, &info.id, index, error)) return false;
    if (!requireString(obj, FrameSyncConfig::kTopicName, &info.name, index, error)) return false;
    if (!requireInt(obj, FrameSyncConfig::kTopicLayoutType, &info.layoutType, index, error)) return false;

    const QJsonValue avatar = GetApiClient::findValue(obj, FrameSyncConfig::kTopicAvatar); // tùy chọn
    if (avatar.isString()) info.avatarBase64 = avatar.toString();

    *out = std::move(info);
    return true;
}

bool FrameSyncManager::parseFrameItem(const QJsonObject &obj, qsizetype index, FrameInfo *out, QString *error)
{
    FrameInfo info;
    if (!requireInt(obj, FrameSyncConfig::kFrameId, &info.id, index, error)) return false;
    if (!requireString(obj, FrameSyncConfig::kFrameName, &info.name, index, error)) return false;

    const QJsonValue topicsVal = GetApiClient::findValue(obj, FrameSyncConfig::kFrameTopics);
    if (!topicsVal.isUndefined() && !topicsVal.isNull()) {
        if (!topicsVal.isArray()) {
            setError(error, QStringLiteral("Item #%1: '%2' is not an array")
                         .arg(index).arg(QLatin1String(FrameSyncConfig::kFrameTopics)));
            return false;
        }
        const QJsonArray refs = topicsVal.toArray();
        for (const QJsonValue &refValue : refs) {
            if (!refValue.isObject()) {
                setError(error, QStringLiteral("Item #%1: topic reference is not an object").arg(index));
                return false;
            }
            int refTopicId = 0;
            if (!requireInt(refValue.toObject(), FrameSyncConfig::kRefTopicId, &refTopicId, index, error)) return false;
            info.topicIds.append(refTopicId);
        }
    }

    if (!requireString(obj, FrameSyncConfig::kFrameSubject, &info.subject, index, error)) return false;
    if (!requireString(obj, FrameSyncConfig::kFrameBackground, &info.background, index, error)) return false;
    if (!requireString(obj, FrameSyncConfig::kFrameOverlay, &info.overlay, index, error)) return false;

    *out = std::move(info);
    return true;
}

bool FrameSyncManager::processTopics(const QJsonArray &items, QString *error)
{
    for (qsizetype i = 0; i < items.size(); ++i) {
        if (!items.at(i).isObject()) {
            setError(error, QStringLiteral("Item #%1 is not an object").arg(i));
            return false;
        }
        TopicInfo info;
        if (!parseTopicItem(items.at(i).toObject(), i, &info, error)) return false;

        QString handlerError;
        if (!handleTopic(info, &handlerError)) {
            setError(error, handlerError);
            return false;
        }
    }
    return true;
}

bool FrameSyncManager::processFrames(const QJsonArray &items, QString *error)
{
    for (qsizetype i = 0; i < items.size(); ++i) {
        if (!items.at(i).isObject()) {
            setError(error, QStringLiteral("Item #%1 is not an object").arg(i));
            return false;
        }
        FrameInfo info;
        if (!parseFrameItem(items.at(i).toObject(), i, &info, error)) return false;

        QString handlerError;
        if (!handleFrame(info, &handlerError)) {
            setError(error, handlerError);
            return false;
        }
    }
    return true;
}

bool FrameSyncManager::handleTopic(TopicInfo &info, QString *error)
{
    IndexTopic &topic = upsertTopic(m_session.index, info.id, info.name, info.layoutType);
    if (!info.avatarBase64.isEmpty() && topic.avatar.isEmpty()) {
        const QString file = QLatin1String(FrameSyncConfig::kAvatarFile);
        QString base64 = std::move(info.avatarBase64);
        if (!stageImageFromBase64(StorageKind::Topic, info.id, file, base64, error))
            return false;
        topic.avatar = relativePath(StorageKind::Topic, info.id, file);
    }
    return true;
}

bool FrameSyncManager::handleFrame(FrameInfo &info, QString *error)
{
    const int id = info.id;
    if (!m_session.index.frames.contains(id)) {
        const QString subjectFile = QLatin1String(FrameSyncConfig::kSubjectFile);
        const QString backgroundFile = QLatin1String(FrameSyncConfig::kBackgroundFile);
        const QString overlayFile = QLatin1String(FrameSyncConfig::kOverlayFile);

        QString subject = std::move(info.subject);
        if (!stageImageFromBase64(StorageKind::Frame, id, subjectFile, subject, error)) return false;
        QString background = std::move(info.background);
        if (!stageImageFromBase64(StorageKind::Frame, id, backgroundFile, background, error)) return false;
        QString overlay = std::move(info.overlay);
        if (!stageImageFromBase64(StorageKind::Frame, id, overlayFile, overlay, error)) return false;

        IndexFrame frame;
        frame.id = id;
        frame.name = info.name;
        frame.subject = relativePath(StorageKind::Frame, id, subjectFile);
        frame.background = relativePath(StorageKind::Frame, id, backgroundFile);
        frame.overlay = relativePath(StorageKind::Frame, id, overlayFile);
        m_session.index.frames.insert(id, frame);
    }

    for (int topicId : info.topicIds)
        appendUnique(m_session.frameTopicRefs[id], topicId);
    return true;
}

void FrameSyncManager::appendUnique(QVector<int> &list, int value)
{
    if (!list.contains(value)) list.append(value);
}

FrameSyncManager::IndexTopic &FrameSyncManager::upsertTopic(IndexData &data, int id, const QString &name, int layoutType)
{
    auto it = data.topics.find(id);
    if (it == data.topics.end()) {
        IndexTopic topic;
        topic.id = id;
        topic.name = name;
        topic.layoutType = layoutType;
        it = data.topics.insert(id, topic);
    } else {
        it.value().name = name;
        it.value().layoutType = layoutType;
    }
    return it.value();
}

void FrameSyncManager::linkFramesToTopics()
{
    for (auto it = m_session.frameTopicRefs.cbegin(); it != m_session.frameTopicRefs.cend(); ++it) {
        for (int topicId : it.value()) {
            auto topicIt = m_session.index.topics.find(topicId);
            if (topicIt == m_session.index.topics.end()) {
                qWarning() << "Frame" << it.key() << "references unknown topic" << topicId;
                continue;
            }
            appendUnique(topicIt.value().frameIds, it.key());
        }
    }
}

QString FrameSyncManager::kindDirName(StorageKind kind)
{
    return QLatin1String(kind == StorageKind::Frame ? FrameSyncConfig::kFramesDirName : FrameSyncConfig::kTopicsDirName);
}

QString FrameSyncManager::stagingDir() const
{
    return m_rootDir + QStringLiteral("/") + QLatin1String(FrameSyncConfig::kStagingDirName);
}

QString FrameSyncManager::stagingKindDir(StorageKind kind) const
{
    return stagingDir() + QStringLiteral("/") + kindDirName(kind);
}

QString FrameSyncManager::finalKindDir(StorageKind kind) const
{
    return m_rootDir + QStringLiteral("/") + kindDirName(kind);
}

QString FrameSyncManager::indexPath() const
{
    return m_rootDir + QStringLiteral("/") + QLatin1String(FrameSyncConfig::kIndexFileName);
}

QString FrameSyncManager::absolutePath(const QString &relativePath) const
{
    return m_rootDir + QStringLiteral("/") + relativePath;
}

QString FrameSyncManager::relativePath(StorageKind kind, int id, const QString &fileName) const
{
    return kindDirName(kind) + QStringLiteral("/") + QString::number(id) + QStringLiteral("/") + fileName;
}

bool FrameSyncManager::beginSession(QString *error)
{
    discardSession();
    if (!QDir().mkpath(stagingKindDir(StorageKind::Frame)) || !QDir().mkpath(stagingKindDir(StorageKind::Topic))) {
        setError(error, QStringLiteral("Cannot create staging directory: %1").arg(stagingDir()));
        return false;
    }
    return true;
}

void FrameSyncManager::discardSession()
{
    QDir dir(stagingDir());
    if (dir.exists()) dir.removeRecursively();
}

bool FrameSyncManager::stageImageFromBase64(StorageKind kind, int id, const QString &fileName, QString &base64, QString *error)
{
    QByteArray encoded = base64.toLatin1();
    QString().swap(base64);
    if (encoded.startsWith("data:")) {
        const int comma = encoded.indexOf(',');
        if (comma < 0) {
            setError(error, QStringLiteral("Malformed data URI for %1").arg(fileName));
            return false;
        }
        encoded.remove(0, comma + 1);
    }

    const QByteArray::FromBase64Result decoded = QByteArray::fromBase64Encoding(
        std::move(encoded),
        QByteArray::Base64Encoding | QByteArray::AbortOnBase64DecodingErrors);
    if (!decoded || decoded.decoded.isEmpty()) {
        setError(error, QStringLiteral("Invalid base64 for %1 (id %2)").arg(fileName).arg(id));
        return false;
    }

    const QString dirPath = stagingKindDir(kind) + QStringLiteral("/") + QString::number(id);
    if (!QDir().mkpath(dirPath)) {
        setError(error, QStringLiteral("Cannot create directory: %1").arg(dirPath));
        return false;
    }

    QFile file(dirPath + QStringLiteral("/") + fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        setError(error, QStringLiteral("Cannot open file for writing: %1").arg(file.fileName()));
        return false;
    }
    const qint64 written = file.write(decoded.decoded);
    file.close();
    if (written != decoded.decoded.size()) {
        setError(error, QStringLiteral("Incomplete write: %1").arg(file.fileName()));
        return false;
    }
    return true;
}

bool FrameSyncManager::replaceDir(const QString &src, const QString &dst, QString *error)
{
    QDir().mkpath(QFileInfo(dst).absolutePath());

    const QString bak = dst + QStringLiteral(".bak");
    if (QDir(bak).exists()) QDir(bak).removeRecursively();

    const bool hadOld = QDir(dst).exists();
    if (hadOld && !QDir().rename(dst, bak)) {
        setError(error, QStringLiteral("Cannot back up existing directory: %1").arg(dst));
        return false;
    }
    if (!QDir().rename(src, dst)) {
        if (hadOld) QDir().rename(bak, dst);
        setError(error, QStringLiteral("Cannot move %1 to %2").arg(src, dst));
        return false;
    }
    if (hadOld) QDir(bak).removeRecursively();
    return true;
}

bool FrameSyncManager::commit(const IndexData &index, QString *error)
{
    for (StorageKind kind : {StorageKind::Frame, StorageKind::Topic}) {
        const QDir stagedRoot(stagingKindDir(kind));
        const QStringList ids = stagedRoot.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
        for (const QString &id : ids) {
            if (!replaceDir(stagedRoot.absoluteFilePath(id),
                            finalKindDir(kind) + QStringLiteral("/") + id, error))
                return false;
        }
    }
    if (!writeIndex(index, error)) return false;
    cleanupOrphans(index);
    discardSession();
    return true;
}

bool FrameSyncManager::writeIndex(const IndexData &index, QString *error) const
{
    QJsonArray topics;
    for (const IndexTopic &t : index.topics) {
        QJsonArray frameIds;
        for (int fid : t.frameIds) frameIds.append(fid);
        QJsonObject o;
        o.insert(QStringLiteral("topicId"), t.id);
        o.insert(QStringLiteral("topicName"), t.name);
        o.insert(QStringLiteral("layoutType"), t.layoutType);
        o.insert(QStringLiteral("avatar"), t.avatar);
        o.insert(QStringLiteral("frameIds"), frameIds);
        topics.append(o);
    }
    QJsonArray frames;
    for (const IndexFrame &f : index.frames) {
        QJsonObject o;
        o.insert(QStringLiteral("frameId"), f.id);
        o.insert(QStringLiteral("frameName"), f.name);
        o.insert(QStringLiteral("subject"), f.subject);
        o.insert(QStringLiteral("background"), f.background);
        o.insert(QStringLiteral("overlay"), f.overlay);
        frames.append(o);
    }
    QJsonObject root;
    root.insert(QStringLiteral("schemaVersion"), FrameSyncConfig::kIndexSchemaVersion);
    root.insert(QStringLiteral("generatedAt"), QDateTime::currentDateTimeUtc().toString(Qt::ISODate));
    root.insert(QStringLiteral("topics"), topics);
    root.insert(QStringLiteral("frames"), frames);

    const QByteArray json = QJsonDocument(root).toJson(QJsonDocument::Indented);

    QSaveFile file(indexPath());
    if (!file.open(QIODevice::WriteOnly)) {
        setError(error, QStringLiteral("Cannot open index.json: %1").arg(file.errorString()));
        return false;
    }
    if (file.write(json) != json.size()) {
        file.cancelWriting();
        setError(error, QStringLiteral("Cannot write index.json: %1").arg(file.errorString()));
        return false;
    }
    if (!file.commit()) {
        setError(error, QStringLiteral("Cannot commit index.json: %1").arg(file.errorString()));
        return false;
    }
    return true;
}

void FrameSyncManager::cleanupOrphans(const IndexData &index) const
{
    const QList<int> frameKeys = index.frames.keys();
    const QList<int> topicKeys = index.topics.keys();
    const QSet<int> frameIds(frameKeys.cbegin(), frameKeys.cend());
    const QSet<int> topicIds(topicKeys.cbegin(), topicKeys.cend());

    const auto sweep = [](const QString &dirPath, const QSet<int> &keep) {
        const QDir dir(dirPath);
        const QStringList names = dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
        for (const QString &name : names) {
            bool numeric = false;
            const int id = name.toInt(&numeric);
            const bool orphan = name.endsWith(QStringLiteral(".bak")) || (numeric && !keep.contains(id));
            if (orphan) QDir(dir.absoluteFilePath(name)).removeRecursively();
        }
    };
    sweep(finalKindDir(StorageKind::Frame), frameIds);
    sweep(finalKindDir(StorageKind::Topic), topicIds);
}

bool FrameSyncManager::loadIndex(IndexData *out, QString *error) const
{
    QFile file(indexPath());
    if (!file.open(QIODevice::ReadOnly)) {
        setError(error, QStringLiteral("index.json not found"));
        return false;
    }
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        setError(error, QStringLiteral("index.json is invalid"));
        return false;
    }
    const QJsonObject root = doc.object();
    if (root.value(QStringLiteral("schemaVersion")).toInt() != FrameSyncConfig::kIndexSchemaVersion) {
        setError(error, QStringLiteral("Unsupported index schemaVersion"));
        return false;
    }

    IndexData data;
    const QJsonArray topics = root.value(QStringLiteral("topics")).toArray();
    for (const QJsonValue &v : topics) {
        const QJsonObject o = v.toObject();
        IndexTopic &topic = upsertTopic(data,
                                        o.value(QStringLiteral("topicId")).toInt(),
                                        o.value(QStringLiteral("topicName")).toString(),
                                        o.value(QStringLiteral("layoutType")).toInt());
        topic.avatar = o.value(QStringLiteral("avatar")).toString();
        const QJsonArray ids = o.value(QStringLiteral("frameIds")).toArray();
        for (const QJsonValue &id : ids) appendUnique(topic.frameIds, id.toInt());
    }
    const QJsonArray frames = root.value(QStringLiteral("frames")).toArray();
    for (const QJsonValue &v : frames) {
        const QJsonObject o = v.toObject();
        IndexFrame frame;
        frame.id = o.value(QStringLiteral("frameId")).toInt();
        frame.name = o.value(QStringLiteral("frameName")).toString();
        frame.subject = o.value(QStringLiteral("subject")).toString();
        frame.background = o.value(QStringLiteral("background")).toString();
        frame.overlay = o.value(QStringLiteral("overlay")).toString();
        data.frames.insert(frame.id, frame);
    }
    *out = std::move(data);
    return true;
}

QVariantList FrameSyncManager::getAvailableFrames(int framecut)
{
    QVariantList list;
    const int layoutType = FrameSyncConfig::layoutTypeForFrameCut(framecut);
    if (layoutType == 0) return list;

    const auto toUrl = [this](const QString &relative) {
        return relative.isEmpty()
        ? QString()
        : QUrl::fromLocalFile(absolutePath(relative)).toString();
    };

    for (const IndexTopic &topic : m_index.topics) {
        if (topic.layoutType != layoutType) continue;
        for (int frameId : topic.frameIds) {
            const auto frameIt = m_index.frames.constFind(frameId);
            if (frameIt == m_index.frames.constEnd()) continue;
            const IndexFrame &frame = frameIt.value();

            QVariantMap map;
            map[QStringLiteral("topic")] = topic.name;
            map[QStringLiteral("frame")] = frame.name;
            map[QStringLiteral("avatar")] = toUrl(topic.avatar);
            map[QStringLiteral("subject")] = toUrl(frame.subject);
            map[QStringLiteral("background")] = toUrl(frame.background);
            map[QStringLiteral("overlay")] = toUrl(frame.overlay);
            map[QStringLiteral("topicId")] = topic.id;
            map[QStringLiteral("frameId")] = frameId;
            list.append(map);
        }
    }
    return list;
}
