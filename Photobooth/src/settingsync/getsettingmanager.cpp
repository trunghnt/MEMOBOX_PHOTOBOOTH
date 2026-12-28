#include "getsettingmanager.h"
#include "httppostengine.h"
#include <QDebug>
#include <QJsonDocument>
#include <QPointer>
#include <QUrl>
#include <QUrlQuery>

namespace {

namespace K = GetSettingConfig::Key;

QString joinPath(const QString &prefix, const char *key)
{
    return prefix.isEmpty() ? QLatin1String(key) : prefix + QLatin1Char('.') + QLatin1String(key);
}

bool readObject(const QJsonObject &parent, const char *key, const QString &prefix, QJsonObject *out, QString *error)
{
    const QJsonValue v = GetApiClient::findValue(parent, key);
    if (!v.isObject()) {
        *error = QStringLiteral("Field '%1' is missing or not an object").arg(joinPath(prefix, key));
        return false;
    }
    *out = v.toObject();
    return true;
}

bool readString(const QJsonObject &obj, const char *key, const QString &prefix, QString *out, QString *error)
{
    const QJsonValue v = GetApiClient::findValue(obj, key);
    if (!v.isString()) {
        *error = QStringLiteral("Field '%1' is missing or not a string").arg(joinPath(prefix, key));
        return false;
    }
    *out = v.toString();
    return true;
}

bool readBool(const QJsonObject &obj, const char *key, const QString &prefix, bool *out, QString *error)
{
    const QJsonValue v = GetApiClient::findValue(obj, key);
    if (!v.isBool()) {
        *error = QStringLiteral("Field '%1' is missing or not a boolean").arg(joinPath(prefix, key));
        return false;
    }
    *out = v.toBool();
    return true;
}

bool readInt(const QJsonObject &obj, const char *key, const QString &prefix, int *out, QString *error)
{
    if (!GetApiClient::readInt(GetApiClient::findValue(obj, key), out)) {
        *error = QStringLiteral("Field '%1' is missing or not an integer").arg(joinPath(prefix, key));
        return false;
    }
    return true;
}

bool parseCamera(const QJsonObject &o, const QString &p, GetSettingConfig::CameraSetting *c, QString *e)
{
    return readString(o, K::kCameraAe, p, &c->ae, e)
    && readString(o, K::kCameraIso, p, &c->iso, e)
        && readString(o, K::kCameraTv, p, &c->tv, e)
        && readString(o, K::kCameraAv, p, &c->av, e)
        && readString(o, K::kCameraExposure, p, &c->exposure, e)
        && readString(o, K::kCameraWb, p, &c->wb, e)
        && readString(o, K::kCameraMetering, p, &c->metering, e)
        && readString(o, K::kCameraQuality, p, &c->quality, e)
        && readString(o, K::kCameraFlash, p, &c->flash, e)
        && readString(o, K::kCameraAfMode, p, &c->afMode, e)
        && readString(o, K::kCameraPictureStyle, p, &c->pictureStyle, e)
        && readString(o, K::kCameraDriveMode, p, &c->driveMode, e);
}

bool parsePrinter(const QJsonObject &o, const QString &p, GetSettingConfig::PrinterSetting *s, QString *e)
{
    return readBool(o, K::kPrinterColorCorrection, p, &s->colorCorrection, e)
    && readBool(o, K::kPrinterAutoRotate, p, &s->autoRotate, e)
        && readBool(o, K::kPrinterBorderless, p, &s->borderless, e)
        && readBool(o, K::kPrinterHalfCut, p, &s->halfCut, e)
        && readString(o, K::kPrinterDriverName, p, &s->printerDriverName, e);
}

bool parseSystemDefault(const QJsonObject &o, const QString &p, GetSettingConfig::SystemDefaultSetting *s, QString *e)
{
    return readString(o, K::kDefaultLanguage, p, &s->language, e)
    && readString(o, K::kDefaultCountry, p, &s->country, e)
        && readString(o, K::kDefaultRunMode, p, &s->runMode, e)
        && readString(o, K::kDefaultServer, p, &s->server, e)
        && readString(o, K::kDefaultServerAddress, p, &s->serverAddress, e);
}

bool parseTimer(const QJsonObject &o, const QString &p, GetSettingConfig::TimerSetting *s, QString *e)
{
    return readInt(o, K::kTimerPreviewSeconds, p, &s->previewSeconds, e)
    && readInt(o, K::kTimerSelectScreenSeconds, p, &s->selectScreenSeconds, e)
        && readInt(o, K::kTimerSelectPhotoSeconds, p, &s->selectPhotoSeconds, e)
        && readInt(o, K::kTimerPaymentWaitSeconds, p, &s->paymentWaitSeconds, e)
        && readInt(o, K::kTimerErrorScreenSeconds, p, &s->errorScreenSeconds, e)
        && readInt(o, K::kTimerSelectFilterSeconds, p, &s->selectFilterSeconds, e)
        && readInt(o, K::kTimerPaymentMethodSeconds, p, &s->paymentMethodSeconds, e)
        && readInt(o, K::kTimerUnitPricePaymentSeconds, p, &s->unitPricePaymentSeconds, e)
        && readInt(o, K::kTimerSelectVoucherSeconds, p, &s->selectVoucherSeconds, e)
        && readInt(o, K::kTimerPrintWaitSeconds, p, &s->printWaitSeconds, e);
}

bool parseCapture(const QJsonObject &o, const QString &p, GetSettingConfig::CaptureSetting *s, QString *e)
{
    return readInt(o, K::kCaptureTotalShots, p, &s->totalShots, e)
    && readInt(o, K::kCaptureAutoCaptureCountdown, p, &s->autoCaptureCountdown, e)
        && readInt(o, K::kCaptureShotsFor4Cut, p, &s->shotsFor4Cut, e)
        && readInt(o, K::kCaptureShotsFor8Cut, p, &s->shotsFor8Cut, e)
        && readInt(o, K::kCaptureMaxThumbnails, p, &s->maxThumbnails, e)
        && readInt(o, K::kCaptureEvfGcIntervalSeconds, p, &s->evfGcIntervalSeconds, e)
        && readInt(o, K::kCaptureEvfOffMs, p, &s->evfOffMs, e);
}

bool parseAudio(const QJsonObject &o, const QString &p, GetSettingConfig::AudioSetting *s, QString *e)
{
    return readBool(o, K::kAudioVoiceGuide, p, &s->voiceGuide, e)
    && readBool(o, K::kAudioBackgroundMusic, p, &s->backgroundMusic, e)
        && readInt(o, K::kAudioVolume, p, &s->volume, e)
        && readBool(o, K::kAudioPrintBackgroundMusic, p, &s->printBackgroundMusic, e);
}

// updateAt is the booth's local time, format dd/MM/yyyy HH:mm:ss.
bool parseUpdateTime(const QString &text, QDateTime *out)
{
    const QDateTime t = QDateTime::fromString(text, QString::fromLatin1(GetSettingConfig::kUpdateAtFormat));
    if (!t.isValid())
        return false;
    *out = t;
    return true;
}

}

GetSettingManager::GetSettingManager(GetApiClient *api, HttpPost::HttpPostEngine *post, QObject *parent)
    : QObject(parent), m_api(api), m_post(post)
{
    if (!m_post) {
        m_ownedPost = std::make_unique<HttpPost::HttpPostEngine>();
        m_post = m_ownedPost.get();
    }
    if (!m_api) {
        m_api = new GetApiClient(QString::fromLatin1(GetSettingConfig::kBaseUrl), this);
        m_api->setTransferTimeoutMs(GetSettingConfig::kTransferTimeoutMs);
    }
}

GetSettingManager::~GetSettingManager() = default;

void GetSettingManager::fetchSettings()
{
    if (m_fetching) {
        qWarning() << "Setting fetch is already running, request ignored";
        return;
    }

    m_settingApiStatus = 0;
    emit settingApiStatusChanged();
    const QString path = QString::fromLatin1(GetSettingConfig::kEndpointSetting);
    const QDateTime requestTime = QDateTime::currentDateTime();
    qDebug() << "Start to fetch settings:" << path << "at" << requestTime.toString(Qt::ISODate);

    m_fetching = true;
    QPointer<GetSettingManager> self(this);
    m_api->getItems(path, QUrlQuery(), nullptr, [self, requestTime](ApiResult<QJsonArray> result) {
        if (self) self->onResponse(std::move(result), requestTime);
    });
}

void GetSettingManager::onResponse(ApiResult<QJsonArray> result, const QDateTime &requestTime)
{
    m_fetching = false;

    const auto fail = [this](const QString &message) {
        qWarning() << message;
        emit settingsFailed(message);
    };

    if (!result.ok()) {
        fail((result.errorKind == ApiError::Network
                  ? QStringLiteral("Error getting setting: %1")
                  : QStringLiteral("Invalid setting data: %1")).arg(result.error));
        m_settingApiStatus = 2;
        emit settingApiStatusChanged();
        return;
    }

    m_settingApiStatus = 1;
    emit settingApiStatusChanged();

    GetSettingConfig::SettingData data;
    QString error;
    if (!selectSetting(result.value, requestTime, &data, &error)) {
        fail(QStringLiteral("Invalid setting data: %1").arg(error));
        return;
    }

    m_currentSetting = std::move(data);
    GetSettingConfig::currentSetting = m_currentSetting;
    const int settingId = m_currentSetting.settingId;
    qDebug() << "Settings loaded, settingId =" << settingId;
    emit settingsLoaded();

    postBoothInfo(settingId);
}

void GetSettingManager::postBoothInfo(int settingId)
{
    if (GetSettingConfig::boothId.isEmpty()) {
        qWarning() << "boothId is not configured, booth-info POST skipped";
        return;
    }

    QJsonObject body;
    body.insert(QString::fromLatin1(K::kBoothId), GetSettingConfig::boothId);
    body.insert(QString::fromLatin1(K::kSettingId), settingId);

    // The callback runs on the engine's worker thread. It only logs and captures
    // plain values, so it touches no state of this object.
    HttpPost::PostOptions options;
    options.timeoutMs = GetSettingConfig::kTransferTimeoutMs;
    options.onFinished = [settingId](const HttpPost::PostResult &r) {
        if (r.isSuccess()) {
            qDebug() << "Booth-info POST ok, settingId =" << settingId << "HTTP" << r.httpStatusCode;
        } else {
            qWarning() << "Booth-info POST failed, settingId =" << settingId
                       << "error =" << HttpPost::toString(r.error)
                       << "HTTP" << r.httpStatusCode << r.errorString;
        }
    };

    const QUrl url(QString::fromLatin1(GetSettingConfig::kBaseUrl)
                   + QString::fromLatin1(GetSettingConfig::kEndpointBoothInfo));
    m_post->postJson(url, QJsonDocument(body), options);
}

bool GetSettingManager::selectSetting(const QJsonArray &items, const QDateTime &now,
                                      GetSettingConfig::SettingData *out, QString *error)
{
    if (items.isEmpty()) {
        *error = QStringLiteral("Setting list is empty");
        return false;
    }

    GetSettingConfig::SettingData best;
    qint64 bestDiffMs = 0;
    int bestIndex = -1;

    // Every item must be valid: one invalid item fails the whole process.
    for (int i = 0; i < items.size(); ++i) {
        if (!items.at(i).isObject()) {
            *error = QStringLiteral("Item [%1]: not an object").arg(i);
            return false;
        }

        GetSettingConfig::SettingData data;
        QString itemError;
        if (!parseSettings(items.at(i).toObject(), &data, &itemError)) {
            *error = QStringLiteral("Item [%1]: %2").arg(i).arg(itemError);
            return false;
        }

        QDateTime updateAt;
        if (!parseUpdateTime(data.updatedAt, &updateAt)) {
            *error = QStringLiteral("Item [%1]: Field '%2' has invalid value '%3', expected %4")
            .arg(i)
                .arg(QLatin1String(K::kUpdateAt))
                .arg(data.updatedAt)
                .arg(QLatin1String(GetSettingConfig::kUpdateAtFormat));
            return false;
        }

        // Closest to the request time, in either direction. Ties keep the first item.
        const qint64 diffMs = qAbs(now.msecsTo(updateAt));
        if (bestIndex < 0 || diffMs < bestDiffMs) {
            bestIndex = i;
            bestDiffMs = diffMs;
            best = std::move(data);
        }
    }

    qDebug() << "Selected setting item" << bestIndex << "of" << items.size()
             << "settingId =" << best.settingId << "updateAt =" << best.updatedAt
             << "diff(s) =" << bestDiffMs / 1000;

    *out = std::move(best);
    return true;
}

bool GetSettingManager::parseSettings(const QJsonObject &root, GetSettingConfig::SettingData *out, QString *error)
{
    GetSettingConfig::SettingData d;
    const QString none;

    if (!readInt(root, K::kSettingId, none, &d.settingId, error)) return false;
    if (!readString(root, K::kUpdateAt, none, &d.updatedAt, error)) return false;

    QJsonObject camera;
    if (!readObject(root, K::kCamera, none, &camera, error)) return false;
    if (!parseCamera(camera, QLatin1String(K::kCamera), &d.camera, error)) return false;

    QJsonObject printer;
    if (!readObject(root, K::kPrinter, none, &printer, error)) return false;
    if (!parsePrinter(printer, QLatin1String(K::kPrinter), &d.printer, error)) return false;

    QJsonObject system;
    if (!readObject(root, K::kSystem, none, &system, error)) return false;
    const QString sysPath = QLatin1String(K::kSystem);

    QJsonObject sub;
    if (!readObject(system, K::kDefault, sysPath, &sub, error)) return false;
    if (!parseSystemDefault(sub, joinPath(sysPath, K::kDefault), &d.system.defaults, error)) return false;

    if (!readObject(system, K::kTimer, sysPath, &sub, error)) return false;
    if (!parseTimer(sub, joinPath(sysPath, K::kTimer), &d.system.timer, error)) return false;

    if (!readObject(system, K::kCapture, sysPath, &sub, error)) return false;
    if (!parseCapture(sub, joinPath(sysPath, K::kCapture), &d.system.capture, error)) return false;

    if (!readObject(system, K::kAudio, sysPath, &sub, error)) return false;
    if (!parseAudio(sub, joinPath(sysPath, K::kAudio), &d.system.audio, error)) return false;

    *out = std::move(d);
    return true;
}
