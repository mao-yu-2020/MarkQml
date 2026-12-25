#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QTimer>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QQmlApplicationEngine engine;
    engine.loadFromModule("Consumer", "Main");
    if (engine.rootObjects().isEmpty())
        return 1;
    QTimer::singleShot(250, &app, &QCoreApplication::quit);
    return app.exec();
}
