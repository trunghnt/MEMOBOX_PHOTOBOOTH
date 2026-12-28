#include "cameramonitor.h"
#include <QDateTime>
#include <QStandardPaths>
#include <QDir>
#include <QThread>
#include <QDebug>
#include <qmath.h>

CameraMonitor::CameraMonitor(QObject *parent) : QObject(parent),
    m_lastTotalFrames(0),
    m_totalFpsSum(0.0),
    m_calculationCount(0),
    m_fpsWarningThreshold(5.0),
    m_isInitialized(false)
{
}

CameraMonitor::~CameraMonitor() {
    if (m_logFile && m_logFile->isOpen()) {
        writeLog("=== STRESS TEST END ===");
        m_logFile->close();
    }
    delete m_outStream;
    delete m_logFile;
}

void CameraMonitor::setFpsWarningThreshold(double threshold) {
    m_fpsWarningThreshold = threshold;
}

void CameraMonitor::openLogFile() {
    QString path = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(path);

    QString fileName = QString("CameraStressTest_%1.txt").arg(QDateTime::currentDateTime().toString("yyyyMMdd_HHmmss"));

    m_logFile = new QFile(path + "/" + fileName, this);

    if (m_logFile->open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
        m_outStream = new QTextStream(m_logFile);
        writeLog(QString("=== STRESS TEST START (Thread ID: %1) ===")
                     .arg(reinterpret_cast<quintptr>(QThread::currentThreadId())));
        writeLog("Format: [Timestamp] <FPS> <Avg_FPS> <Download_Progress> <Camera_Status>");
    } else {
        qDebug() << ">>> [MONITOR] Cannot open log file at:" << m_logFile->fileName();
    }
}

void CameraMonitor::writeLog(const QString &message) {
    if (!m_logFile || !m_logFile->isOpen()) return;

    QString timestamp = QDateTime::currentDateTime().toString("HH:mm:ss yyyy/MM/dd");
    QString logLine = QString("[%1] %2\n").arg(timestamp, message);

    *m_outStream << logLine;
    m_outStream->flush();
    qDebug().noquote() << logLine.trimmed();
}

void CameraMonitor::startMonitoring() {
    if (!m_isInitialized) {
        openLogFile();
        m_isInitialized = true;
    }
}



QString CameraMonitor::getCameraStatusString(int status) const {
    switch (status) {
    case 0: return "Connecting";
    case 1: return "Connected";
    case 2: return "Error";
    case 3: return "Disconnected";
    case 4: return "Reconnecting";
    default: return "Unknown";
    }
}

void CameraMonitor::onMonitorStats(int totalFrames, qreal downloadProgress, int cameraStatus) {
    if (!m_isInitialized) {
        openLogFile();
        m_isInitialized = true;
    }

    if (cameraStatus != 1) {
        writeLog(QString("Camera Status: %1").arg(getCameraStatusString(cameraStatus)));
        m_lastTotalFrames = totalFrames;
        return;
    }

    // Tính FPS
    int currentFps = totalFrames - m_lastTotalFrames;
    m_lastTotalFrames = totalFrames;

    // Tính FPS trung bình
    double avgFps = 0.0;
    QString warningTag = "";

    if (m_calculationCount > 0) {
        m_totalFpsSum += currentFps;
        m_calculationCount++;
        avgFps = m_totalFpsSum / m_calculationCount;

        if (qAbs(currentFps - avgFps) > m_fpsWarningThreshold && m_calculationCount > 2) {
            warningTag = " [WARNING] FPS drop/spike detected!";
        }
    } else {
        m_totalFpsSum += currentFps;
        m_calculationCount++;
        avgFps = currentFps;
    }

    // Ghi log
    QString logMsg = QString("FPS: %1 | AvgFPS: %2 | DL Progress: %3% | Status: %4%5")
                         .arg(currentFps, 3)
                         .arg(QString::number(avgFps, 'f', 1), 5)
                         .arg(downloadProgress * 100.0, 5, 'f', 1)
                         .arg(getCameraStatusString(cameraStatus))
                         .arg(warningTag);

    writeLog(logMsg);
}
