#include "networkchecking.h"

NetworkChecking::NetworkChecking(QObject *parent) : QObject(parent) {
    checkInternetStatus();
    emit onStatusChanged();
}

void NetworkChecking::checkInternetStatus() {
    // Chỉ nạp backend khi chưa có instance
    if(!QNetworkInformation::instance() && !QNetworkInformation::loadDefaultBackend()) {
        qWarning() << "Cannot load the network status";
        return;
    }

    auto *netInfo = QNetworkInformation::instance();
    if(!netInfo) return;
    QNetworkInformation::Reachability status = netInfo->reachability();
    setStatus(status);

    // Hàm này là Q_INVOKABLE và có thể được gọi nhiều lần: chỉ kết nối signal một lần
    if(m_connected) return;
    m_connected = true;

    QObject::connect(netInfo, &QNetworkInformation::reachabilityChanged, this, [this](QNetworkInformation::Reachability newStatus) {
        NetworkChecking::setStatus(newStatus);
        emit onStatusChanged();
    });
}

void NetworkChecking::setStatus(QNetworkInformation::Reachability status) {
    switch(status) {
    case QNetworkInformation::Reachability::Online: {
        qDebug() << "Network Status: Connected";
        m_status = 1;
        break;
    }
    case QNetworkInformation::Reachability::Disconnected: {
        qDebug() << "Network Status: Disconnected";
        m_status = 2;
        break;
    }
    case QNetworkInformation::Reachability::Local: {
        qDebug() << "Network Status: Connected";
        m_status = 1;
        break;
    }
    case QNetworkInformation::Reachability::Site: {
        qDebug() << "Network Status: Connected";
        m_status = 1;
        break;
    }
    default: {
        qDebug() << "Network Status: Unknown";
        m_status = 0;
        break;
    }
    }
}
