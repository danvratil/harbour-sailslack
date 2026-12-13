#include <QtQuick>
#ifdef MER_EDITION_SAILFISH
#include <sailfishapp.h>
#else
#include <QApplication>
#include <QQmlApplicationEngine>
#include <QTranslator>
#include <QLoggingCategory>
#endif

#include "notificationlistener.h"
#include "qmlsetup.h"
#include "sailslack_adaptor.h"
#include "slackclientconfig.h"

int main(int argc, char *argv[])
{
#ifdef MER_EDITION_SAILFISH
    QScopedPointer<QGuiApplication> app(SailfishApp::application(argc, argv));
    QScopedPointer<QQuickView> view(SailfishApp::createView());
    QQmlEngine *engine = view->engine();
#else
    QScopedPointer<QApplication> app(new QApplication(argc, argv));
    QCoreApplication::setOrganizationName("harbour-sailslack");
    QCoreApplication::setApplicationName("harbour-sailslack");
    QGuiApplication::setApplicationDisplayName("Sailslack");
    QGuiApplication::setDesktopFileName("harbour-sailslack");

    QTranslator *translator = new QTranslator(app.data());
    if (translator->load(QLocale(), "harbour-sailslack", "-", TRANSLATION_FOLDER)) {
        app->installTranslator(translator);
    }

    // The QML keeps the old Connections syntax for Qt 5.6 on Sailfish OS
    QLoggingCategory::setFilterRules(QStringLiteral("qt.qml.connections=false"));

    // No parent: the engine must go before QApplication, which deletes the widget style first
    QScopedPointer<QQmlApplicationEngine> appEngine(new QQmlApplicationEngine());
    QQmlEngine* engine = appEngine.data();
#endif

    QSettings settings;
    QString lastVersion = settings.value("app/lastVersion").toString();
    if (lastVersion.isEmpty()) {
        qDebug() << "No last version set, removing previous access token";
        settings.remove("user/accessToken");
    }

    qDebug() << "Setting last version" << APP_VERSION;
    settings.setValue("app/lastVersion", QVariant(APP_VERSION));

    SlackClientConfig::clearWebViewCache();

    setupQml(engine);

#ifdef MER_EDITION_SAILFISH
    view->setSource(QUrl("qrc:/qml/harbour-sailslack.qml"));
    view->showFullScreen();
    QObject *root = view->rootObject();
#else
    appEngine->load(QUrl("qrc:/qml/harbour-sailslack.qml"));
    if (appEngine->rootObjects().isEmpty()) {
        return -1;
    }
    QObject *root = appEngine->rootObjects().first();
#endif

    QScopedPointer<NotificationListener> listener;
    QTimer::singleShot(0, [&listener, root]() mutable {
        listener.reset(new NotificationListener(root));
    });
    int result = app->exec();

    qDebug() << "Application terminating";

    return result;
}
