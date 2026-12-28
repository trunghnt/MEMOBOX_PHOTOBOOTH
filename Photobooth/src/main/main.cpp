#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <timeout.h>
#include <QQmlContext>
#include <QQuickImageProvider>
#include "cameracontrol.h"
#include <QTimer>
#include <QStandardPaths>
#include <QDir>
#include "photoslotmodel.h"
#include "SystemSettings.h"
#include "vouchermanage.h"
#include "imageprocessor.h"
#include "PrinterSettings.h"
#include "cameralocal.h"
#include "imagefilter.h"
#include "framesyncmanager.h"
#include "videoprocessing.h"
#include "thumbnailprovider.h"
#include "uiscaler.h"
#include "keypadcontroller.h"
#include "thumbnailconfig.h"
#include "cameramonitor.h"
#include "httppostengine.h"
#include "invoiceapiclient.h"
#include "getsettingmanager.h"
#include "networkchecking.h"
#include "postresult.h"
#include "getapiclient.h"
#include "serverconfig.h"

class CameraImageProvider : public QQuickImageProvider {
public:
    CameraImageProvider(CameraControl *c) : QQuickImageProvider(QQuickImageProvider::Pixmap), controller(c) {}
    QPixmap requestPixmap(const QString &, QSize *, const QSize &) override {
        QMutexLocker lock(&controller->imageMutex);
        if (controller->currentImage.isNull()) {
            QPixmap empty(1, 1);
            empty.fill(Qt::black);
            return empty;
        }
        return QPixmap::fromImage(controller->currentImage);
    }
private:
    CameraControl *controller;
};

int main(int argc, char *argv[])
{
    qputenv("QT_IM_MODULE", QByteArray("qtvirtualkeyboard"));

    QGuiApplication app(argc, argv);
    QQmlApplicationEngine engine;

    qDebug() << "========= Current Qt Version:" << qVersion() << "=========";

    QString picturesLocation = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    QString boothPath = picturesLocation + "/Photobooth";

    QDir dir(boothPath);
    if (!dir.exists()) {
        dir.mkpath(".");
    }

    QString qmlPath = "file:///" + boothPath;
    engine.rootContext()->setContextProperty("backendFolderPath", qmlPath);

    // Shared network infrastructure: one GET client and one POST engine (worker thread)
    // for every component that talks to the backend server.
    GetApiClient apiClient(QString::fromLatin1(ServerConfig::kBaseUrl));
    apiClient.setTransferTimeoutMs(ServerConfig::kTransferTimeoutMs);
    HttpPost::HttpPostEngine httpPostEngine;

    timeout countdown;
    ImageProcessor imageprocessor;
    CameraControl controller;
    SystemSettings systemSettings;
    photoslotmodel photoSlotModel;
    VoucherManage vouchermanage(&apiClient);
    PrinterSettings printerSettings;
    FrameSyncManager syncManager(&apiClient, FrameSyncManager::defaultRootDir());
    VideoProcessing videoProcessor;
    UiScaler uiScaler;
    KeyPadController keyPadController;
    ThumbnailConfig thumbnailConfig;
    InvoiceApiClient invoiceClient(&httpPostEngine);
    PostResultHandler postHandler(&httpPostEngine);
    GetSettingManager settingManager(&apiClient, &httpPostEngine);
    NetworkChecking network;

    CameraLocal *camLocal = new CameraLocal(&app);
    QThread *monitorThread = new QThread();
    CameraMonitor *cameraMonitor = new CameraMonitor();
    cameraMonitor->moveToThread(monitorThread);
    cameraMonitor->setFpsWarningThreshold(15.0);

    QObject::connect(monitorThread, &QThread::started,
                     cameraMonitor, &CameraMonitor::startMonitoring);
    QObject::connect(&controller, &CameraControl::monitorStats,
                     cameraMonitor, &CameraMonitor::onMonitorStats);
    QObject::connect(monitorThread, &QThread::finished, cameraMonitor, &QObject::deleteLater);
    QObject::connect(monitorThread, &QThread::finished, monitorThread, &QObject::deleteLater);
    QObject::connect(&imageprocessor, &ImageProcessor::uploadImageReady,
                     &postHandler, &PostResultHandler::onFinalImageReady);
    QObject::connect(&videoProcessor, &VideoProcessing::mergeDone,
                     &postHandler, &PostResultHandler::onVideoReady);
    QObject::connect(&videoProcessor, &VideoProcessing::mergeFailed,
                     &postHandler, &PostResultHandler::onVideoFailed);
    QObject::connect(&invoiceClient, &InvoiceApiClient::invoiceSucceeded,
                     &postHandler, [&invoiceClient, &postHandler]() {
                         postHandler.onInvoiceSucceeded(invoiceClient.invoiceCode());
                     });
    QObject::connect(&invoiceClient, &InvoiceApiClient::invoiceFailed,
                     &postHandler, &PostResultHandler::onInvoiceFailed);

    monitorThread->start();

    qmlRegisterType<ImageFilter>("ImageFilter", 1, 0, "ImageFilter");
    qmlRegisterSingletonInstance("ImageProcessor", 1, 0, "ImageProcessor", &imageprocessor);
    qmlRegisterSingletonInstance("Countdown", 1, 0, "Countdown", &countdown);
    qmlRegisterSingletonInstance("PhotoSlotModel", 1, 0, "PhotoSlotModel", &photoSlotModel);
    qmlRegisterSingletonInstance("FrameSyncManager", 1, 0, "FrameSyncManager", &syncManager);
    qmlRegisterSingletonInstance("GetSettingManager", 1, 0, "GetSettingManager", &settingManager);

    engine.addImageProvider("live", new CameraImageProvider(&controller));
    engine.rootContext()->setContextProperty("camController", &controller);
    engine.rootContext()->setContextProperty("systemSettings", &systemSettings);
    engine.rootContext()->setContextProperty("voucherManage",&vouchermanage);
    engine.rootContext()->setContextProperty("printer",  &printerSettings);
    engine.rootContext()->setContextProperty("camLocal", camLocal);
    engine.addImageProvider(QLatin1String("liveLocal"), new LiveViewImageProvider(camLocal));
    engine.rootContext()->setContextProperty("videoProcessor", &videoProcessor);
    engine.addImageProvider(QLatin1String("thumbnail"), new ThumbnailProvider);
    engine.rootContext()->setContextProperty("UiScaler", &uiScaler);
    engine.rootContext()->setContextProperty("KeyPadController", &keyPadController);
    engine.rootContext()->setContextProperty("ThumbnailConfig", &thumbnailConfig);
    engine.rootContext()->setContextProperty("invoiceClient", &invoiceClient);
    engine.rootContext()->setContextProperty("Network", &network);
    engine.rootContext()->setContextProperty("postHandler", &postHandler);

    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);

    engine.loadFromModule("Photobooth", "Main");

    QTimer::singleShot(100, &controller, &CameraControl::startCamera);

    // Đồng bộ frame + setting từ server khi khởi động và lặp lại mỗi 12 giờ.
    // Chạy trên main thread (các manager này sống ở main thread; network là async).
    QTimer syncTimer;
    syncTimer.setInterval(12 * 60 * 60 * 1000);
    const auto runSync = [&syncManager, &settingManager]() {
        syncManager.syncAllFrames();
        settingManager.fetchSettings();
    };
    QObject::connect(&syncTimer, &QTimer::timeout, &app, runSync);
    syncTimer.start();
    QTimer::singleShot(0, &app, runSync);

    QObject::connect(&app, &QCoreApplication::aboutToQuit, [&]() {
        if (monitorThread->isRunning()) {
            monitorThread->quit();
            monitorThread->wait();
        }
    });

    return app.exec();
}
