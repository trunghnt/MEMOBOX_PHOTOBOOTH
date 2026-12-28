#ifndef CAMERAMONITOR_H
#define CAMERAMONITOR_H

#include <QObject>
#include <QFile>
#include <QTextStream>
#include <QString>

class CameraMonitor : public QObject
{
    Q_OBJECT

public:
    explicit CameraMonitor(QObject *parent = nullptr);
    ~CameraMonitor();

    void setFpsWarningThreshold(double threshold);

public slots:
    void onMonitorStats(int totalFrames, qreal downloadProgress, int CameraStatus);
    void startMonitoring();

private:
    void openLogFile();
    void writeLog(const QString &message);
    QString getCameraStatusString(int status) const;

    QFile *m_logFile = nullptr;
    QTextStream *m_outStream = nullptr;

    int m_lastTotalFrames;
    double m_totalFpsSum;
    int m_calculationCount;
    double m_fpsWarningThreshold;
    bool m_isInitialized;
};

#endif // CAMERAMONITOR_H
