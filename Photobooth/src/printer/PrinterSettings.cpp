#include "PrinterSettings.h"
#include <QSettings>
#include <QDateTime>
#include <QDebug>
#include <QFileInfo>
#include <QImage>
#include <QUrl>
#include <QPrinter>
#include <QPainter>
#include <QPageSize>

#ifdef Q_OS_WIN
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
#  include <windows.h>
#endif
#include "QW410Stat.h"


// ════════════════════════════════════════════════════════
//  CONSTRUCTOR / DESTRUCTOR
// ════════════════════════════════════════════════════════

PrinterSettings::PrinterSettings(QObject *parent)
    : QObject(parent)
{
    loadSettings();

    m_pollTimer = new QTimer(this);
    m_pollTimer->setInterval(3000);
    connect(m_pollTimer, &QTimer::timeout,
            this, &PrinterSettings::pollPrinterStatus);

    // Timer ẩn toast sau 3 giây
    m_toastTimer = new QTimer(this);
    m_toastTimer->setSingleShot(true);
    m_toastTimer->setInterval(3000);
    connect(m_toastTimer, &QTimer::timeout, this, [this]() {
        m_printSuccessVisible = false;
        emit printSuccessVisibleChanged();
    });

    if (connectToDnp())
        m_pollTimer->start();
}

PrinterSettings::~PrinterSettings()
{
    m_pollTimer->stop();
    disconnectDnp();
}

bool PrinterSettings::connectToDnp()
{
    if (m_connected)
        return true;

    long portNum = -1;

    for (int i = 1; i <= 10; ++i)
    {
        QString portName = QString("USB%1").arg(i, 3, 10, QChar('0'));
        std::wstring wPort = portName.toStdWString();

        portNum = PortInitialize(const_cast<wchar_t*>(wPort.c_str()));

        if (portNum >= 0)
        {
            appendLog(QString("[%1] Kết nối thành công qua %2 (port=%3)")
                          .arg(QDateTime::currentDateTime().toString("hh:mm:ss"))
                          .arg(portName)
                          .arg(portNum));
            break;
        }
    }

    if (portNum < 0)
    {
        appendLog(QString("[%1] Không tìm thấy máy in DNP QW-410 (đã thử USB001~USB0010)")
                      .arg(QDateTime::currentDateTime().toString("hh:mm:ss")));
        m_printerStatus = "Không tìm thấy máy in";
        emit printerStatusChanged();
        return false;
    }

    m_portNum       = portNum;
    m_connected     = true;
    m_staticInfoRead = false;
    m_printerName   = "DNP QW-410";

    // ── FIX #1: printerStatus chỉ phản ánh KẾT NỐI, không map sang trạng thái in ──
    m_printerStatus = "Đã kết nối";
    emit printerStatusChanged();

    readStatusFromSdk();
    return true;
}

void PrinterSettings::disconnectDnp()
{
    if (!m_connected)
        return;

    m_portNum       = -1;
    m_connected     = false;
    m_staticInfoRead = false;
    m_printerStatus = "Đã ngắt kết nối";
    emit printerStatusChanged();

    appendLog(QString("[%1] Đã ngắt kết nối máy in")
                  .arg(QDateTime::currentDateTime().toString("hh:mm:ss")));
}

// ════════════════════════════════════════════════════════
//  ĐỌC TRẠNG THÁI TỪ SDK
// ════════════════════════════════════════════════════════

QString PrinterSettings::statusCodeToString(long code)
{
    if (code & GROUP_USUALLY)
    {
        if (code & STATUS_USUALLY_IDLE)          return "Sẵn sàng";
        if (code & STATUS_USUALLY_PRINTING)      return "Đang in...";
        if (code & STATUS_USUALLY_STANDSTILL)    return "Dừng";
        if (code & STATUS_USUALLY_PAPER_END)     return "Hết giấy";
        if (code & STATUS_USUALLY_RIBBON_END)    return "Hết ribbon";
        if (code & STATUS_USUALLY_COOLING)       return "Làm mát đầu in";
        if (code & STATUS_USUALLY_MOTCOOLING)    return "Làm mát motor";
        if (code & STATUS_USUALLY_STANDBY_MODE)  return "Chế độ chờ";
    }
    if (code & GROUP_SETTING)
    {
        if (code & STATUS_SETTING_COVER_OPEN)       return "Lỗi: Nắp máy mở";
        if (code & STATUS_SETTING_PAPER_JAM)        return "Lỗi: Kẹt giấy";
        if (code & STATUS_SETTING_RIBBON_ERR)       return "Lỗi: Ribbon";
        if (code & STATUS_SETTING_PAPER_ERR)        return "Lỗi: Định nghĩa giấy";
        if (code & STATUS_SETTING_DATA_ERR)         return "Lỗi: Dữ liệu";
        if (code & STATUS_SETTING_SCRAPBOX_ERR)     return "Lỗi: Hộp giấy vụn";
        if (code & STATUS_SETTING_FRONTDOOR_OPEN)   return "Lỗi: Cửa trước mở";
    }
    if (code & GROUP_HARDWARE)
        return QString("Lỗi phần cứng: 0x%1").arg(code, 8, 16, QChar('0'));
    if (code & GROUP_SYSTEM)
        return QString("Lỗi hệ thống: 0x%1").arg(code, 8, 16, QChar('0'));
    if (code == (long)STATUS_ERROR)
        return "Lỗi không xác định";

    return QString("Trạng thái: 0x%1").arg(code, 8, 16, QChar('0'));
}

void PrinterSettings::readStatusFromSdk()
{
    if (!m_connected || m_portNum < 0)
        return;

    // 1. Trạng thái tổng quan
    long status = GetStatus(m_portNum);

    if (status == (long)STATUS_ERROR)
    {
        m_printStatus   = "Lỗi đọc trạng thái";
        // ── FIX #1: KHÔNG ghi đè printerStatus khi chỉ poll ──
        emit printerStatusChanged();
        return;
    }

    m_printStatus = statusCodeToString(status);

    bool hasError = (status & GROUP_SETTING) ||
                    (status & GROUP_HARDWARE) ||
                    (status & GROUP_SYSTEM);

    // printerStatus chỉ cập nhật khi có lỗi thực sự
    if (hasError)
    {
        m_printerStatus = m_printStatus;
        m_errorCode     = QString("0x%1").arg(status, 8, 16, QChar('0')).toUpper();
    }
    else
    {
        m_errorCode = "None";
        // Giữ nguyên printerStatus = "Đã kết nối" / "Sẵn sàng"
        // chỉ cập nhật khi Idle để hiện "Sẵn sàng"
        if (status & STATUS_USUALLY_IDLE)
            m_printerStatus = "Sẵn sàng";
    }

    // 2 + 3. Firmware version và serial number không đổi trong một phiên kết nối:
    // chỉ đọc lại cho tới khi cả hai đọc thành công (cờ được reset khi connect/disconnect).
    if (!m_staticInfoRead)
    {
        // GetFirmwVersion(lPortNum, LPSTR p)
        // Buffer trả về có thể chứa cả firmware + boot, dạng "QW410 01.10\0BOOT 01.00"
        bool fwOk = false;
        bool snOk = false;
        {
            char buf[256] = {};
            if (GetFirmwVersion(m_portNum, buf) > 0)
            {
                m_firmwareVersion = QString::fromLatin1(buf).trimmed();
                fwOk = true;
            }
        }
        {
            char buf[64] = {};
            if (GetSerialNo(m_portNum, buf) > 0)
            {
                m_serialNumber = QString::fromLatin1(buf).trimmed();
                snOk = true;
            }
        }
        m_staticInfoRead = fwOk && snOk;
    }

    // 4. Media code
    {
        char buf[64] = {};
        if (GetMedia(m_portNum, buf) > 0)
        {
            QString code = QString::fromLatin1(buf).trimmed();
            if      (code == "00150") m_ribbonType = "4x6 (107x156mm)";
            else if (code == "00161") m_ribbonType = "4.5x8 (119x206mm)";
            else                      m_ribbonType = code;
        }
    }

    // 5. Số giấy/ribbon còn lại
    {
        long remain = GetMediaCounter(m_portNum);
        if (remain >= 0)
        {
            m_ribbonRemain    = static_cast<int>(remain);
            m_remainingPrints = static_cast<int>(remain);
            m_paperCount      = static_cast<int>(remain);
        }
    }

    // 6. Life counter
    {
        long total = GetCounterL(m_portNum);
        if (total >= 0)
            m_totalPrints = static_cast<int>(total);
    }

    // 7. Counter A
    {
        long cnt = GetCounterA(m_portNum);
        if (cnt >= 0)
            m_headCount = static_cast<int>(cnt);
    }

    // 8. Sensor info — FIX #3: cắt ngắn nếu quá dài
    {
        char buf[256] = {};
        if (GetSensorInfo(m_portNum, buf) > 0)
        {
            QString info = QString::fromLatin1(buf).trimmed();
            if (info.isEmpty())
            {
                m_printMessage = "-";
            }
            else
            {
                // Giới hạn 40 ký tự để tránh tràn UI
                if (info.length() > 40)
                    info = info.left(37) + "...";
                m_printMessage = info;
            }
        }
        else
        {
            m_printMessage = "-";
        }
    }

    emit printerStatusChanged();
}

void PrinterSettings::pollPrinterStatus()
{
    if (!m_connected) return;
    readStatusFromSdk();
}

// ════════════════════════════════════════════════════════
//  LÀM MỚI MÁY IN
// ════════════════════════════════════════════════════════

void PrinterSettings::refreshPrinter()
{
    appendLog(QString("[%1] Đang làm mới máy in...")
                  .arg(QDateTime::currentDateTime().toString("hh:mm:ss")));

    m_pollTimer->stop();
    disconnectDnp();

    if (connectToDnp())
    {
        m_pollTimer->start();
        appendLog(QString("[%1] Làm mới thành công: %2")
                      .arg(QDateTime::currentDateTime().toString("hh:mm:ss"))
                      .arg(m_printerName));
    }
    else
    {
        appendLog(QString("[%1] Làm mới thất bại – không tìm thấy máy in")
                      .arg(QDateTime::currentDateTime().toString("hh:mm:ss")));
    }
}

// ════════════════════════════════════════════════════════
//  IN THỬ
// ════════════════════════════════════════════════════════

void PrinterSettings::showPrintSuccess()
{
    m_printSuccessVisible = true;
    emit printSuccessVisibleChanged();
    m_toastTimer->start();
}

void PrinterSettings::testPrint(const QString &imagePath)
{
    if (!m_connected || m_portNum < 0)
    {
        appendLog(QString("[%1] In thử thất bại – chưa kết nối máy in")
                      .arg(QDateTime::currentDateTime().toString("hh:mm:ss")));
        return;
    }

    long status = GetStatus(m_portNum);
    if (status == (long)STATUS_ERROR)
    {
        appendLog(QString("[%1] Lỗi đọc trạng thái máy in")
                      .arg(QDateTime::currentDateTime().toString("hh:mm:ss")));
        return;
    }

    bool hasError = (status & GROUP_SETTING) ||
                    (status & GROUP_HARDWARE) ||
                    (status & GROUP_SYSTEM);
    if (hasError)
    {
        appendLog(QString("[%1] Máy in đang có lỗi: %2")
                      .arg(QDateTime::currentDateTime().toString("hh:mm:ss"))
                      .arg(statusCodeToString(status)));
        return;
    }

    long freeBuffer = GetFreeBuffer(m_portNum);
    if (freeBuffer <= 0)
    {
        appendLog(QString("[%1] Máy in không có buffer trống (đang bận)")
                      .arg(QDateTime::currentDateTime().toString("hh:mm:ss")));
        return;
    }

    // Xử lý đường dẫn file
    QString path = imagePath;
    if (path.startsWith("file:///"))
        path = QUrl(path).toLocalFile();

    if (path.isEmpty() || !QFileInfo::exists(path))
    {
        appendLog(QString("[%1] Không tìm thấy file ảnh: %2")
                      .arg(QDateTime::currentDateTime().toString("hh:mm:ss"))
                      .arg(path));
        return;
    }

    appendLog(QString("[%1] Bắt đầu in: %2")
                  .arg(QDateTime::currentDateTime().toString("hh:mm:ss"))
                  .arg(QFileInfo(path).fileName()));

    QImage img(path);
    if (img.isNull())
    {
        appendLog(QString("[%1] Không đọc được file ảnh")
                      .arg(QDateTime::currentDateTime().toString("hh:mm:ss")));
        return;
    }

    // ================== BẮT ĐẦU ĐOẠN CODE CẦN SỬA ==================

    QPrinter printer(QPrinter::HighResolution);
    printer.setPrinterName(m_printerDriverName);
    printer.setColorMode(QPrinter::Color);
    printer.setCopyCount(1);
    printer.setFullPage(true);

    // Set page size 4x6
    printer.setPageSize(QPageSize(QSizeF(107.0, 155.5), QPageSize::Millimeter,
                                  "", QPageSize::FuzzyMatch));

    // CHỈNH SỬA 1: Set orientation thành Portrait (khổ dọc) vì ảnh input là dọc
    printer.setPageOrientation(QPageLayout::Portrait);

    QPainter painter;
    if (!painter.begin(&printer))
    {
        appendLog(QString("[%1] Không mở được printer: '%2'\n"
                          "  → Kiểm tra tên driver trong Windows")
                      .arg(QDateTime::currentDateTime().toString("hh:mm:ss"))
                      .arg(m_printerDriverName));
        return;
    }

    QRect pageRect = painter.viewport();
    QImage printImg = img;

    // Tự động xoay ảnh nếu hướng của ảnh và giấy không khớp nhau
    if (m_autoRotate) {
        bool isImgLandscape = printImg.width() > printImg.height();
        bool isPageLandscape = pageRect.width() > pageRect.height();
        if (isImgLandscape != isPageLandscape) {
            printImg = printImg.transformed(QTransform().rotate(90), Qt::SmoothTransformation);
        }
    }

    if (!m_halfCut)
    {
        // CHỈNH SỬA 2: Scale ảnh giữ nguyên tỉ lệ (Keep Aspect Ratio) và căn giữa trang giấy
        QSize scaledSize = printImg.size().scaled(pageRect.size(), Qt::KeepAspectRatio);
        int x = (pageRect.width() - scaledSize.width()) / 2;
        int y = (pageRect.height() - scaledSize.height()) / 2;

        painter.drawImage(QRect(x, y, scaledSize.width(), scaledSize.height()), printImg);
    }
    else
    {
        // CHỈNH SỬA 3: Half-cut bằng cách chia theo CHIỀU DỌC giấy (trái/phải)
        int halfWidth = pageRect.width() / 2;

        // Thu nhỏ ảnh cho vừa với nửa trang (cột)
        QSize scaledSize = printImg.size().scaled(QSize(halfWidth, pageRect.height()), Qt::KeepAspectRatio);
        int y = (pageRect.height() - scaledSize.height()) / 2;

        // Vẽ dải ảnh bên trái
        int xLeft = (halfWidth - scaledSize.width()) / 2;
        painter.drawImage(QRect(xLeft, y, scaledSize.width(), scaledSize.height()), printImg);

        // Vẽ dải ảnh bên phải (giống hệt)
        int xRight = halfWidth + (halfWidth - scaledSize.width()) / 2;
        painter.drawImage(QRect(xRight, y, scaledSize.width(), scaledSize.height()), printImg);
    }

    painter.end();

    // ================== KẾT THÚC ĐOẠN CODE CẦN SỬA ==================

    appendLog(QString("[%1] Lệnh in đã gửi thành công → driver: %2")
                  .arg(QDateTime::currentDateTime().toString("hh:mm:ss"))
                  .arg(m_printerDriverName));

    // Hiện toast "In thành công"
    emit printSuccess();

    // Đọc lại trạng thái sau 2 giây
    QTimer::singleShot(2000, this, &PrinterSettings::readStatusFromSdk);
}

// ════════════════════════════════════════════════════════
//  SETTERS
// ════════════════════════════════════════════════════════

void PrinterSettings::setColorCorrection(bool value)
{
    if (m_colorCorrection == value) return;
    m_colorCorrection = value;
    emit colorCorrectionChanged();
}
void PrinterSettings::setAutoRotate(bool value)
{
    if (m_autoRotate == value) return;
    m_autoRotate = value;
    emit autoRotateChanged();
}
void PrinterSettings::setBorderless(bool value)
{
    if (m_borderless == value) return;
    m_borderless = value;
    emit borderlessChanged();
}
void PrinterSettings::setHalfCut(bool value)
{
    if (m_halfCut == value) return;
    m_halfCut = value;
    emit halfCutChanged();
}

// ════════════════════════════════════════════════════════
//  LƯU / TẢI CÀI ĐẶT
// ════════════════════════════════════════════════════════

void PrinterSettings::saveSettings()
{
    QSettings settings("VAS", "PhotoBooth");
    settings.beginGroup("Printer");
    settings.setValue("ColorCorrection",   m_colorCorrection);
    settings.setValue("AutoRotate",        m_autoRotate);
    settings.setValue("Borderless",        m_borderless);
    settings.setValue("HalfCut",           m_halfCut);
    settings.setValue("PrinterDriverName", m_printerDriverName);
    settings.endGroup();

    appendLog(QString("[%1] Đã lưu cài đặt")
                  .arg(QDateTime::currentDateTime().toString("hh:mm:ss")));
}

void PrinterSettings::loadSettings()
{
    QSettings settings("VAS", "PhotoBooth");
    settings.beginGroup("Printer");
    setColorCorrection(settings.value("ColorCorrection", false).toBool());
    setAutoRotate     (settings.value("AutoRotate",      false).toBool());
    setBorderless     (settings.value("Borderless",      true ).toBool());
    setHalfCut        (settings.value("HalfCut",         false).toBool());
    m_printerDriverName = settings.value("PrinterDriverName", "DP-QW410").toString();
    settings.endGroup();
}

// ════════════════════════════════════════════════════════
//  LOG
// ════════════════════════════════════════════════════════

void PrinterSettings::appendLog(const QString &msg)
{
    if (!m_printLog.isEmpty())
        m_printLog += "\n";
    m_printLog += msg;

    QStringList lines = m_printLog.split('\n');
    if (lines.size() > 200)
    {
        lines = lines.mid(lines.size() - 200);
        m_printLog = lines.join('\n');
    }

    emit printLogChanged();
    qDebug() << ">>> [PRINTER]" << msg;
}
