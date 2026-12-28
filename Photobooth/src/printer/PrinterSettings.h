#ifndef PRINTERSETTINGS_H
#define PRINTERSETTINGS_H

#include <QObject>
#include <QString>
#include <QTimer>

class PrinterSettings : public QObject
{
    Q_OBJECT

    // ── Cài đặt in ──
    Q_PROPERTY(bool   colorCorrection  READ colorCorrection  WRITE setColorCorrection  NOTIFY colorCorrectionChanged)
    Q_PROPERTY(bool   autoRotate       READ autoRotate       WRITE setAutoRotate       NOTIFY autoRotateChanged)
    Q_PROPERTY(bool   borderless       READ borderless       WRITE setBorderless       NOTIFY borderlessChanged)
    Q_PROPERTY(bool   halfCut          READ halfCut          WRITE setHalfCut          NOTIFY halfCutChanged)

    // ── Trạng thái máy in ──
    Q_PROPERTY(QString printerName     READ printerName     NOTIFY printerStatusChanged)
    Q_PROPERTY(QString printerStatus   READ printerStatus   NOTIFY printerStatusChanged)
    Q_PROPERTY(QString serialNumber    READ serialNumber    NOTIFY printerStatusChanged)
    Q_PROPERTY(QString firmwareVersion READ firmwareVersion NOTIFY printerStatusChanged)
    Q_PROPERTY(int     totalPrints     READ totalPrints     NOTIFY printerStatusChanged)
    Q_PROPERTY(int     remainingPrints READ remainingPrints NOTIFY printerStatusChanged)
    Q_PROPERTY(int     headCount       READ headCount       NOTIFY printerStatusChanged)
    Q_PROPERTY(QString printStatus     READ printStatus     NOTIFY printerStatusChanged)
    Q_PROPERTY(QString printMessage    READ printMessage    NOTIFY printerStatusChanged)
    Q_PROPERTY(int     paperCount      READ paperCount      NOTIFY printerStatusChanged)
    Q_PROPERTY(QString errorCode       READ errorCode       NOTIFY printerStatusChanged)
    Q_PROPERTY(QString ribbonType      READ ribbonType      NOTIFY printerStatusChanged)
    Q_PROPERTY(int     ribbonRemain    READ ribbonRemain    NOTIFY printerStatusChanged)
    Q_PROPERTY(bool isConnected READ isConnected NOTIFY printerStatusChanged)

    // ── Log ──
    Q_PROPERTY(QString printLog READ printLog NOTIFY printLogChanged)

    // ── Toast thông báo in thành công ──
    Q_PROPERTY(bool    printSuccessVisible READ printSuccessVisible NOTIFY printSuccessVisibleChanged)

public:
    explicit PrinterSettings(QObject *parent = nullptr);
    ~PrinterSettings();

    bool    colorCorrection() const { return m_colorCorrection; }
    bool    autoRotate()      const { return m_autoRotate; }
    bool    borderless()      const { return m_borderless; }
    bool    halfCut()         const { return m_halfCut; }

    QString printerName()     const { return m_printerName; }
    QString printerStatus()   const { return m_printerStatus; }
    QString serialNumber()    const { return m_serialNumber; }
    QString firmwareVersion() const { return m_firmwareVersion; }
    int     totalPrints()     const { return m_totalPrints; }
    int     remainingPrints() const { return m_remainingPrints; }
    int     headCount()       const { return m_headCount; }
    QString printStatus()     const { return m_printStatus; }
    QString printMessage()    const { return m_printMessage; }
    int     paperCount()      const { return m_paperCount; }
    QString errorCode()       const { return m_errorCode; }
    QString ribbonType()      const { return m_ribbonType; }
    int     ribbonRemain()    const { return m_ribbonRemain; }
    QString printLog()        const { return m_printLog; }
    bool    printSuccessVisible() const { return m_printSuccessVisible; }
    bool isConnected() const { return m_connected; }

    void setColorCorrection(bool value);
    void setAutoRotate(bool value);
    void setBorderless(bool value);
    void setHalfCut(bool value);

    Q_INVOKABLE void saveSettings();
    Q_INVOKABLE void loadSettings();
    Q_INVOKABLE void refreshPrinter();
    Q_INVOKABLE void testPrint(const QString &imagePath);

signals:
    void colorCorrectionChanged();
    void autoRotateChanged();
    void borderlessChanged();
    void halfCutChanged();
    void printerStatusChanged();
    void printLogChanged();
    void printSuccessVisibleChanged();
    void printSuccess();

private slots:
    void pollPrinterStatus();

private:
    void appendLog(const QString &msg);
    bool connectToDnp();
    void disconnectDnp();
    void readStatusFromSdk();
    QString statusCodeToString(long code);
    void showPrintSuccess();

    // ── Cài đặt ──
    bool m_colorCorrection = false;
    bool m_autoRotate      = false;
    bool m_borderless      = true;
    bool m_halfCut         = false;

    // ── Trạng thái ──
    QString m_printerName     = "-";
    QString m_printerStatus   = "Chưa kết nối";
    QString m_serialNumber    = "-";
    QString m_firmwareVersion = "-";
    bool    m_staticInfoRead  = false;   // firmware + serial đã đọc xong trong phiên kết nối hiện tại
    int     m_totalPrints     = 0;
    int     m_remainingPrints = 0;
    int     m_headCount       = 0;
    QString m_printStatus     = "-";
    QString m_printMessage    = "-";
    int     m_paperCount      = 0;
    QString m_errorCode       = "None";
    QString m_ribbonType      = "-";
    int     m_ribbonRemain    = 0;

    QString m_printLog;
    QTimer *m_pollTimer  = nullptr;

    // Toast
    bool    m_printSuccessVisible = false;
    QTimer *m_toastTimer = nullptr;

    // Port number trả về từ PortInitialize()
    long m_portNum   = -1;
    bool m_connected = false;

    // Tên printer driver (Windows) — dùng để in GDI
    QString m_printerDriverName = "DP-QW410";
};

#endif // PRINTERSETTINGS_H
