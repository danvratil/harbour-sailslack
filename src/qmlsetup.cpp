#include "qmlsetup.h"

#include <QQmlContext>
#include <QQmlEngine>
#include <qqml.h>

#include "authserver.h"
#include "filemodel.h"
#include "networkaccessmanagerfactory.h"
#include "slackauthenticator.h"
#include "slackclient.h"
#include "slackclientconfig.h"
#include "slackconfig.h"
#include "teamsmodel.h"

void setupQml(QQmlEngine* engine)
{
    qmlRegisterSingletonType<SlackConfig>("harbour.sailslack", 1, 0, "Config", [](QQmlEngine*, QJSEngine*) -> QObject* {
        return new SlackConfig();
    });

    qmlRegisterType<AuthServer>("harbour.sailslack", 1, 0, "AuthServer");
    qmlRegisterType<SlackAuthenticator>("harbour.sailslack", 1, 0, "Authenticator");
    qmlRegisterType<SlackClient>("harbour.sailslack", 1, 0, "Client");
    qmlRegisterType<TeamsModel>("harbour.sailslack", 1, 0, "TeamsModel");
    qmlRegisterUncreatableType<SlackClientConfig>("harbour.sailslack", 1, 0, "ClientConfig", "Use Client.config to access current config");

    engine->rootContext()->setContextProperty("applicationVersion", APP_VERSION);
    engine->rootContext()->setContextProperty("slackClientId", SLACK_CLIENT_ID);
    engine->rootContext()->setContextProperty("fileModel", new FileModel(engine));

    // The engine does not take ownership of the factory
    static NetworkAccessManagerFactory networkAccessManagerFactory;
    engine->setNetworkAccessManagerFactory(&networkAccessManagerFactory);
}
