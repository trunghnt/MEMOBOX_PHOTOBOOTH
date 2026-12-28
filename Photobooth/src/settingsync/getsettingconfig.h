#ifndef GETSETTINGCONFIG_H
#define GETSETTINGCONFIG_H

#include "serverconfig.h"
#include <QString>
#include <QObject>

namespace GetSettingConfig {
inline constexpr const char *kBaseUrl = ServerConfig::kBaseUrl;
inline constexpr int kTransferTimeoutMs = ServerConfig::kTransferTimeoutMs;
inline QString boothId = QString::fromLatin1(ServerConfig::kBoothId);
inline constexpr const char *kEndpointSetting = "/api/Setting";
inline constexpr const char *kEndpointBoothInfo = "/api/Setting/booth-info";
inline constexpr const char *kUpdateAtFormat = "dd/MM/yyyy HH:mm:ss";

namespace Key {
inline constexpr const char *kSettingId = "settingId";
inline constexpr const char *kUpdateAt = "updateAt";
inline constexpr const char *kBoothId = "boothId";

inline constexpr const char *kCamera = "camera";
inline constexpr const char *kCameraAe = "ae";
inline constexpr const char *kCameraIso = "iso";
inline constexpr const char *kCameraTv = "tv";
inline constexpr const char *kCameraAv = "av";
inline constexpr const char *kCameraExposure = "exposure";
inline constexpr const char *kCameraWb = "wb";
inline constexpr const char *kCameraMetering = "metering";
inline constexpr const char *kCameraQuality = "quality";
inline constexpr const char *kCameraFlash = "flash";
inline constexpr const char *kCameraAfMode = "afMode";
inline constexpr const char *kCameraPictureStyle = "pictureStyle";
inline constexpr const char *kCameraDriveMode = "driveMode";

inline constexpr const char *kPrinter = "printer";
inline constexpr const char *kPrinterColorCorrection = "colorCorrection";
inline constexpr const char *kPrinterAutoRotate = "autoRotate";
inline constexpr const char *kPrinterBorderless = "borderless";
inline constexpr const char *kPrinterHalfCut = "halfCut";
inline constexpr const char *kPrinterDriverName = "printerDriverName";

inline constexpr const char *kSystem = "system";

inline constexpr const char *kDefault = "default";
inline constexpr const char *kDefaultLanguage = "language";
inline constexpr const char *kDefaultCountry = "country";
inline constexpr const char *kDefaultRunMode = "runMode";
inline constexpr const char *kDefaultServer = "server";
inline constexpr const char *kDefaultServerAddress = "serverAddress";

inline constexpr const char *kTimer = "timer";
inline constexpr const char *kTimerPreviewSeconds = "previewSeconds";
inline constexpr const char *kTimerSelectScreenSeconds = "selectScreenSeconds";
inline constexpr const char *kTimerSelectPhotoSeconds = "selectPhotoSeconds";
inline constexpr const char *kTimerPaymentWaitSeconds = "paymentWaitSeconds";
inline constexpr const char *kTimerErrorScreenSeconds = "errorScreenSeconds";
inline constexpr const char *kTimerSelectFilterSeconds = "selectFilterSeconds";
inline constexpr const char *kTimerPaymentMethodSeconds = "paymentMethodSeconds";
inline constexpr const char *kTimerUnitPricePaymentSeconds = "unitPricePaymentSeconds";
inline constexpr const char *kTimerSelectVoucherSeconds = "selectVoucherSeconds";
inline constexpr const char *kTimerPrintWaitSeconds = "printWaitSeconds";

inline constexpr const char *kCapture = "capture";
inline constexpr const char *kCaptureTotalShots = "totalShots";
inline constexpr const char *kCaptureAutoCaptureCountdown = "autoCaptureCountdown";
inline constexpr const char *kCaptureShotsFor4Cut = "shotsFor4Cut";
inline constexpr const char *kCaptureShotsFor8Cut = "shotsFor8Cut";
inline constexpr const char *kCaptureMaxThumbnails = "maxThumbnails";
inline constexpr const char *kCaptureEvfGcIntervalSeconds = "evfGcIntervalSeconds";
inline constexpr const char *kCaptureEvfOffMs = "evfOffMs";

inline constexpr const char *kAudio = "audio";
inline constexpr const char *kAudioVoiceGuide = "voiceGuide";
inline constexpr const char *kAudioBackgroundMusic = "backgroundMusic";
inline constexpr const char *kAudioVolume = "volume";
inline constexpr const char *kAudioPrintBackgroundMusic = "printBackgroundMusic";
}

struct CameraSetting {
    Q_GADGET
    Q_PROPERTY(QString ae MEMBER ae)
    Q_PROPERTY(QString iso MEMBER iso)
    Q_PROPERTY(QString tv MEMBER tv)
    Q_PROPERTY(QString av MEMBER av)
    Q_PROPERTY(QString exposure MEMBER exposure)
    Q_PROPERTY(QString wb MEMBER wb)
    Q_PROPERTY(QString metering MEMBER metering)
    Q_PROPERTY(QString quality MEMBER quality)
    Q_PROPERTY(QString flash MEMBER flash)
    Q_PROPERTY(QString afMode MEMBER afMode)
    Q_PROPERTY(QString pictureStyle MEMBER pictureStyle)
    Q_PROPERTY(QString driveMode MEMBER driveMode)

public:
    QString ae;
    QString iso;
    QString tv;
    QString av;
    QString exposure;
    QString wb;
    QString metering;
    QString quality;
    QString flash;
    QString afMode;
    QString pictureStyle;
    QString driveMode;

    bool operator==(const CameraSetting &other) const {
        return ae == other.ae && iso == other.iso && tv == other.tv && av == other.av &&
               exposure == other.exposure && wb == other.wb && metering == other.metering &&
               quality == other.quality && flash == other.flash && afMode == other.afMode &&
               pictureStyle == other.pictureStyle && driveMode == other.driveMode;
    }
};

struct PrinterSetting {
    Q_GADGET
    Q_PROPERTY(bool colorCorrection MEMBER colorCorrection)
    Q_PROPERTY(bool autoRotate MEMBER autoRotate)
    Q_PROPERTY(bool borderless MEMBER borderless)
    Q_PROPERTY(bool halfCut MEMBER halfCut)
    Q_PROPERTY(QString printerDriverName MEMBER printerDriverName)

public:
    bool colorCorrection = false;
    bool autoRotate = false;
    bool borderless = false;
    bool halfCut = false;
    QString printerDriverName;

    bool operator==(const PrinterSetting &other) const {
        return colorCorrection == other.colorCorrection && autoRotate == other.autoRotate &&
               borderless == other.borderless && halfCut == other.halfCut &&
               printerDriverName == other.printerDriverName;
    }
};

struct SystemDefaultSetting {
    Q_GADGET
    Q_PROPERTY(QString language MEMBER language)
    Q_PROPERTY(QString country MEMBER country)
    Q_PROPERTY(QString runMode MEMBER runMode)
    Q_PROPERTY(QString server MEMBER server)
    Q_PROPERTY(QString serverAddress MEMBER serverAddress)

public:
    QString language;
    QString country;
    QString runMode;
    QString server;
    QString serverAddress;

    bool operator==(const SystemDefaultSetting &other) const {
        return language == other.language && country == other.country &&
               runMode == other.runMode && server == other.server &&
               serverAddress == other.serverAddress;
    }
};

struct TimerSetting {
    Q_GADGET
    Q_PROPERTY(int previewSeconds MEMBER previewSeconds)
    Q_PROPERTY(int selectScreenSeconds MEMBER selectScreenSeconds)
    Q_PROPERTY(int selectPhotoSeconds MEMBER selectPhotoSeconds)
    Q_PROPERTY(int paymentWaitSeconds MEMBER paymentWaitSeconds)
    Q_PROPERTY(int errorScreenSeconds MEMBER errorScreenSeconds)
    Q_PROPERTY(int selectFilterSeconds MEMBER selectFilterSeconds)
    Q_PROPERTY(int paymentMethodSeconds MEMBER paymentMethodSeconds)
    Q_PROPERTY(int unitPricePaymentSeconds MEMBER unitPricePaymentSeconds)
    Q_PROPERTY(int selectVoucherSeconds MEMBER selectVoucherSeconds)
    Q_PROPERTY(int printWaitSeconds MEMBER printWaitSeconds)

public:
    int previewSeconds = 60;
    int selectScreenSeconds = 60;
    int selectPhotoSeconds = 120;
    int paymentWaitSeconds = 300;
    int errorScreenSeconds = 60;
    int selectFilterSeconds = 120;
    int paymentMethodSeconds = 300;
    int unitPricePaymentSeconds = 300;
    int selectVoucherSeconds = 300;
    int printWaitSeconds = 60;

    bool operator==(const TimerSetting &other) const {
        return previewSeconds == other.previewSeconds &&
               selectScreenSeconds == other.selectScreenSeconds &&
               selectPhotoSeconds == other.selectPhotoSeconds &&
               paymentWaitSeconds == other.paymentWaitSeconds &&
               errorScreenSeconds == other.errorScreenSeconds &&
               selectFilterSeconds == other.selectFilterSeconds &&
               paymentMethodSeconds == other.paymentMethodSeconds &&
               unitPricePaymentSeconds == other.unitPricePaymentSeconds &&
               selectVoucherSeconds == other.selectVoucherSeconds &&
               printWaitSeconds == other.printWaitSeconds;
    }
};

struct CaptureSetting {
    Q_GADGET
    Q_PROPERTY(int totalShots MEMBER totalShots)
    Q_PROPERTY(int autoCaptureCountdown MEMBER autoCaptureCountdown)
    Q_PROPERTY(int shotsFor4Cut MEMBER shotsFor4Cut)
    Q_PROPERTY(int shotsFor8Cut MEMBER shotsFor8Cut)
    Q_PROPERTY(int maxThumbnails MEMBER maxThumbnails)
    Q_PROPERTY(int evfGcIntervalSeconds MEMBER evfGcIntervalSeconds)
    Q_PROPERTY(int evfOffMs MEMBER evfOffMs)

public:
    int totalShots = 10;
    int autoCaptureCountdown = 3;
    int shotsFor4Cut = 6;
    int shotsFor8Cut = 10;
    int maxThumbnails = 0;
    int evfGcIntervalSeconds = 0;
    int evfOffMs = 0;

    bool operator==(const CaptureSetting &other) const {
        return totalShots == other.totalShots &&
               autoCaptureCountdown == other.autoCaptureCountdown &&
               shotsFor4Cut == other.shotsFor4Cut &&
               shotsFor8Cut == other.shotsFor8Cut &&
               maxThumbnails == other.maxThumbnails &&
               evfGcIntervalSeconds == other.evfGcIntervalSeconds &&
               evfOffMs == other.evfOffMs;
    }
};

struct AudioSetting {
    Q_GADGET
    Q_PROPERTY(bool voiceGuide MEMBER voiceGuide)
    Q_PROPERTY(bool backgroundMusic MEMBER backgroundMusic)
    Q_PROPERTY(int volume MEMBER volume)
    Q_PROPERTY(bool printBackgroundMusic MEMBER printBackgroundMusic)

public:
    bool voiceGuide = false;
    bool backgroundMusic = false;
    int volume = 0;
    bool printBackgroundMusic = false;

    bool operator==(const AudioSetting &other) const {
        return voiceGuide == other.voiceGuide &&
               backgroundMusic == other.backgroundMusic &&
               volume == other.volume &&
               printBackgroundMusic == other.printBackgroundMusic;
    }
};

struct SystemSetting {
    Q_GADGET
    Q_PROPERTY(SystemDefaultSetting defaults MEMBER defaults)
    Q_PROPERTY(TimerSetting timer MEMBER timer)
    Q_PROPERTY(CaptureSetting capture MEMBER capture)
    Q_PROPERTY(AudioSetting audio MEMBER audio)

public:
    SystemDefaultSetting defaults;
    TimerSetting timer;
    CaptureSetting capture;
    AudioSetting audio;

    bool operator==(const SystemSetting &other) const {
        return defaults == other.defaults &&
               timer == other.timer &&
               capture == other.capture &&
               audio == other.audio;
    }
};

struct SettingData {
    Q_GADGET
    Q_PROPERTY(int settingId MEMBER settingId)
    Q_PROPERTY(CameraSetting camera MEMBER camera)
    Q_PROPERTY(PrinterSetting printer MEMBER printer)
    Q_PROPERTY(SystemSetting system MEMBER system)
    Q_PROPERTY(QString updatedAt MEMBER updatedAt)

public:
    int settingId = 0;
    CameraSetting camera;
    PrinterSetting printer;
    SystemSetting system;
    QString updatedAt;

    bool operator==(const SettingData &other) const {
        return settingId == other.settingId &&
               camera == other.camera &&
               printer == other.printer &&
               system == other.system &&
               updatedAt == other.updatedAt;
    }
};

inline SettingData currentSetting;

}

#endif // GETSETTINGCONFIG_H
