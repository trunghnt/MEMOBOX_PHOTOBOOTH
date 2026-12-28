#ifndef GETSETTINGMANAGER_H
#define GETSETTINGMANAGER_H

#include "getapiclient.h"
#include "getsettingconfig.h"
#include <QDateTime>
#include <QJsonArray>
#include <QJsonObject>
#include <QObject>
#include <QString>
#include <memory>

namespace HttpPost {
class HttpPostEngine;
}

class GetSettingManager : public QObject
{
    Q_OBJECT
    Q_PROPERTY(GetSettingConfig::SettingData currentSetting READ currentSetting NOTIFY settingsLoaded)
    Q_PROPERTY(int settingApiStatus READ settingApiStatus NOTIFY settingApiStatusChanged)

public:
    // api / post may be shared with other components; when null the manager creates its own.
    explicit GetSettingManager(GetApiClient *api = nullptr, HttpPost::HttpPostEngine *post = nullptr,
                               QObject *parent = nullptr);
    ~GetSettingManager() override;

    Q_INVOKABLE void fetchSettings();
    bool isFetching() const { return m_fetching; }
    GetSettingConfig::SettingData currentSetting() const { return m_currentSetting; }
    int settingApiStatus() const {
        return m_settingApiStatus;
    }

signals:
    void settingsLoaded();
    void settingsFailed(const QString &message);
    void settingApiStatusChanged();

private:
    void onResponse(ApiResult<QJsonArray> result, const QDateTime &requestTime);
    void postBoothInfo(int settingId);
    static bool selectSetting(const QJsonArray &items, const QDateTime &now,
                              GetSettingConfig::SettingData *out, QString *error);
    static bool parseSettings(const QJsonObject &root, GetSettingConfig::SettingData *out, QString *error);

    GetApiClient *m_api = nullptr;
    HttpPost::HttpPostEngine *m_post = nullptr;
    std::unique_ptr<HttpPost::HttpPostEngine> m_ownedPost;
    bool m_fetching = false;
    GetSettingConfig::SettingData m_currentSetting;
    int m_settingApiStatus = 0;
};

#endif // GETSETTINGMANAGER_H
