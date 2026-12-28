#ifndef NETWORKCHECKING_H
#define NETWORKCHECKING_H

#include <QCoreApplication>
#include <QNetworkInformation>
#include <QDebug>
#include <QObject>

class NetworkChecking : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int status READ status NOTIFY onStatusChanged)
    // 0: Unknown; 1: Connected; 2: Disconnected

public:
    explicit NetworkChecking(QObject *parent = nullptr);
    int status() const {
        return m_status;
    }
    Q_INVOKABLE void checkInternetStatus();

signals:
    void onStatusChanged();

private:
    int m_status = 0;
    bool m_connected = false;
    void setStatus(QNetworkInformation::Reachability status);

};

#endif // NETWORKCHECKING_H
