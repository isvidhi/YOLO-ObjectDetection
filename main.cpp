#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include "BackendController.h"
#include "VideoCaptureManager.h"


int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);

    QQmlApplicationEngine engine;
    // Create backend controller
    BackendController backendController;

    // Expose backend controller to QML
    engine.rootContext()->setContextProperty("backend", &backendController);
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);
    engine.loadFromModule("RealTimeObjectDetection", "Main");

    return app.exec();
}
