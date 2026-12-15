#include <QDateTime>
#include <QDebug>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QRegularExpression>
#include <QSharedPointer>
#include <QSize>
#include <QStringList>
#include <QUrl>
#include <QUrlQuery>
#ifdef MER_EDITION_SAILFISH
#include <nemonotifications-qt5/notification.h>
#include <connman-qt5/networkmanager.h>
#else
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusReply>
#endif
#ifdef UUITK_EDITION
#include <QCoreApplication>
#endif

#include "notificationlistener.h"
#include "requestutils.h"
#include "slackclient.h"

#include <algorithm>

#ifdef UUITK_EDITION
static const QString connectivityService = QStringLiteral("com.lomiri.connectivity1");
static const QString connectivityPath = QStringLiteral("/com/lomiri/connectivity1/NetworkingStatus");
static const QString connectivityInterface = QStringLiteral("com.lomiri.connectivity1.NetworkingStatus");
#endif

#if !defined(MER_EDITION_SAILFISH) && !defined(UUITK_EDITION)
static const QString portalService = QStringLiteral("org.freedesktop.portal.Desktop");
static const QString portalPath = QStringLiteral("/org/freedesktop/portal/desktop");
static const QString portalInterface = QStringLiteral("org.freedesktop.portal.Notification");

// In a Flatpak, notifications go through the portal. Outside of it the portal may not know the app
static bool isFlatpak()
{
    return qEnvironmentVariableIsSet("FLATPAK_ID");
}
#endif

SlackClient::SlackClient(QObject *parent)
    : QObject(parent)
    , messageFormatter(storage)
{}

QString SlackClient::apiUrl = QStringLiteral("https://slack.com/api/");

SlackClient::SlackClient(const QString &team, QObject *parent)
    : QObject(parent)
    , team(team)
    , appActive(true)
    , activeWindow("init")
    , networkAccessManager(new QNetworkAccessManager(this))
#ifdef MER_EDITION_SAILFISH
    , connManager(new NetworkManager(this))
#endif
    , config(new SlackClientConfig(team, this))
    , stream(new SlackStream(this))
    , reconnectTimer(new QTimer(this))
    , messageFormatter(storage)
    , initialized(false)
{
    qDebug() << "Creating SlackClient for" << config->getTeamName();

#if defined(UUITK_EDITION)
    // Qt asks NetworkManager, which a confined app can't reach. Without an answer, assume the network is there
    networkAccessible = true;
    QDBusConnection bus = QDBusConnection::sessionBus();
    bus.connect(connectivityService, connectivityPath, "org.freedesktop.DBus.Properties", "PropertiesChanged",
        this, SLOT(handleConnectivityChanged(QString, QVariantMap)));
    QDBusMessage message = QDBusMessage::createMethodCall(connectivityService, connectivityPath,
        "org.freedesktop.DBus.Properties", "Get");
    message << connectivityInterface << "Status";
    QDBusReply<QVariant> status = bus.call(message);
    if (status.isValid()) {
        networkAccessible = status.value().toString() == "online";
    } else {
        qWarning() << "Connectivity status failed:" << status.error().message();
    }
#elif QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    networkAccessible = networkAccessManager->networkAccessible() == QNetworkAccessManager::Accessible;
    connect(networkAccessManager, SIGNAL(networkAccessibleChanged(QNetworkAccessManager::NetworkAccessibility)), this, SLOT(handleNetworkAccessibleChanged(QNetworkAccessManager::NetworkAccessibility)));
#else
    // Without a reachability backend, assume the network is there
    networkAccessible = true;
    if (QNetworkInformation::loadBackendByFeatures(QNetworkInformation::Feature::Reachability)) {
        QNetworkInformation *info = QNetworkInformation::instance();
        handleReachabilityChanged(info->reachability());
        connect(info, &QNetworkInformation::reachabilityChanged, this, &SlackClient::handleReachabilityChanged);
    }
#endif

#ifdef MER_EDITION_SAILFISH
    networkDefaultRoute = connManager->defaultRoute()->path();
    connect(connManager, SIGNAL(defaultRouteChanged(NetworkService*)), this, SLOT(defaultRouteChanged(NetworkService*)));
#elif !defined(UUITK_EDITION)
    QDBusConnection::sessionBus().connect("org.freedesktop.Notifications", "/org/freedesktop/Notifications",
                                          "org.freedesktop.Notifications", "ActionInvoked",
                                          this, SLOT(handleNotificationAction(uint, QString)));
    QDBusConnection::sessionBus().connect(portalService, portalPath, portalInterface, "ActionInvoked",
        this, SLOT(handlePortalAction(QString, QString, QVariantList)));
#endif
    connect(reconnectTimer, SIGNAL(timeout()), this, SLOT(reconnect()));

    connect(stream, SIGNAL(connected()), this, SLOT(handleStreamStart()));
    connect(stream, SIGNAL(disconnected()), this, SLOT(handleStreamEnd()));
    connect(stream, SIGNAL(messageReceived(QJsonObject)), this, SLOT(handleStreamMessage(QJsonObject)));
}

SlackClient::~SlackClient() {
    qDebug() << "Destroying SlackClient for " << config->getTeamName();
}

QString SlackClient::getTeam() const {
    return team;
}

QString SlackClient::toString(const QJsonObject &data) {
    QJsonDocument doc(data);
    return doc.toJson(QJsonDocument::Compact);
}

void SlackClient::setAppActive(bool active) {
    appActive = active;
    clearNotifications(activeWindow);
}

void SlackClient::setActiveWindow(QString windowId) {
    activeWindow = windowId;
    clearNotifications(activeWindow);
}

#ifdef MER_EDITION_SAILFISH
void SlackClient::clearNotifications(QString channelId) {
  foreach (QObject* object, Notification::notifications()) {
      Notification* n = qobject_cast<Notification*>(object);
      if (n->hintValue("x-sailslack-channel").toString() == channelId) {
          n->close();
      }

      delete n;
  }
}
#elif defined(UUITK_EDITION)
// A confined app may only use the Postal object of its own package
static void callPostal(const QString& method, const QString& argument)
{
    const QString path = "/com/lomiri/Postal/" + QString(CLICK_NAME).replace(".", "_2e").replace("-", "_2d");

    QDBusMessage message = QDBusMessage::createMethodCall("com.lomiri.Postal", path, "com.lomiri.Postal", method);
    message << QString(CLICK_NAME "_harbour-sailslack") << argument;
    QDBusReply<void> reply = QDBusConnection::sessionBus().call(message);
    if (!reply.isValid()) {
        qWarning() << "Postal" << method << "failed:" << reply.error().message();
    }
}

void SlackClient::clearNotifications(QString channelId)
{
    if (!channelId.isEmpty()) {
        callPostal("ClearPersistent", channelId);
    }
}
#else
void SlackClient::clearNotifications(QString channelId) {
    if (isFlatpak()) {
        QDBusMessage message = QDBusMessage::createMethodCall(portalService, portalPath, portalInterface, "RemoveNotification");
        message << QString(team + "/" + channelId);
        QDBusConnection::sessionBus().send(message);
        return;
    }

    if (!notificationIds.contains(channelId)) {
        return;
    }

    QDBusMessage message = QDBusMessage::createMethodCall("org.freedesktop.Notifications", "/org/freedesktop/Notifications",
                                                          "org.freedesktop.Notifications", "CloseNotification");
    message << notificationIds.take(channelId);
    QDBusConnection::sessionBus().send(message);
}

void SlackClient::handleNotificationAction(uint id, const QString &action) {
    QString channelId = notificationIds.key(id);
    if (channelId.isEmpty() || action != "default") {
        return;
    }
    activateChannel(channelId);
}

void SlackClient::handlePortalAction(const QString& id, const QString& action, const QVariantList& parameter)
{
    Q_UNUSED(parameter);
    // Each team has its own client, and all of them get the signal
    const QString prefix = team + "/";
    if (action == "default" && id.startsWith(prefix)) {
        activateChannel(id.mid(prefix.size()));
    }
}

void SlackClient::activateChannel(const QString& channelId)
{
    // The same call as the remote action of a Sailfish OS notification
    QDBusMessage message = QDBusMessage::createMethodCall(ACTIVATE_SERVICE, "/", "harbour.sailslack", "activate");
    message << team << channelId;
    QDBusConnection::sessionBus().send(message);
}
#endif

#if defined(UUITK_EDITION)
void SlackClient::handleConnectivityChanged(const QString& interface, const QVariantMap& changed)
{
    if (interface != connectivityInterface || !changed.contains("Status")) {
        return;
    }
    const QString status = changed.value("Status").toString();
    qDebug() << "Connectivity changed" << status;
    networkAccessible = status == "online";

    Q_EMIT networkAccessibleChanged(networkAccessible);
}
#elif QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
void SlackClient::handleNetworkAccessibleChanged(QNetworkAccessManager::NetworkAccessibility accessible) {
    qDebug() << "Network accessible changed" << accessible;
    networkAccessible = accessible == QNetworkAccessManager::Accessible;

    Q_EMIT networkAccessibleChanged(networkAccessible);
}
#else
void SlackClient::handleReachabilityChanged(QNetworkInformation::Reachability reachability) {
    qDebug() << "Network reachability changed" << reachability;
    networkAccessible = reachability == QNetworkInformation::Reachability::Online
                        || reachability == QNetworkInformation::Reachability::Unknown;

    Q_EMIT networkAccessibleChanged(networkAccessible);
}
#endif

#ifdef MER_EDITION_SAILFISH
void SlackClient::defaultRouteChanged(NetworkService* defaultRoute) {
    qDebug() << "Name: " << defaultRoute->name()
             << "Valid:" << defaultRoute->isValid()
             << "Path: " << defaultRoute->path();

    if (networkDefaultRoute != defaultRoute->path() && defaultRoute->isValid()) {
        // We disconnect when the default route changes from a valid one to another valid one.
        // This triggers reconnection.
        stream->disconnectFromHost();
        // Also, the NetworkAccessManager caches the start() GET of the previous connection
        // so we need to re-create it.
        disconnect(networkAccessManager, SIGNAL(networkAccessibleChanged(QNetworkAccessManager::NetworkAccessibility)), this, SLOT(handleNetworkAccessibleChanged(QNetworkAccessManager::NetworkAccessibility)));
        networkAccessManager.clear();
        networkAccessManager = new QNetworkAccessManager(this);
        connect(networkAccessManager, SIGNAL(networkAccessibleChanged(QNetworkAccessManager::NetworkAccessibility)), this, SLOT(handleNetworkAccessibleChanged(QNetworkAccessManager::NetworkAccessibility)));
        // Sometimes NAM is stuck at "Network access is disabled" on reconnection, this makes the calls go through if they can.
        networkAccessManager->setNetworkAccessible(QNetworkAccessManager::Accessible);
        handleNetworkAccessibleChanged(QNetworkAccessManager::Accessible);
    }
    networkDefaultRoute = defaultRoute->path();
}
#endif

void SlackClient::setConnectionStatus(ConnectionStatus status) {
    if (connectionStatus != status) {
        connectionStatus = status;
        Q_EMIT connectionStatusChanged(connectionStatus);
    }
}

void SlackClient::reconnect() {
    qDebug() << config->getTeamName() << ": Reconnecting";
    setConnectionStatus(Connecting);

    start();
}

void SlackClient::handleStreamStart() {
    qDebug() << config->getTeamName() << ": Stream started";
    setConnectionStatus(Connected);

    updatePresenceSubscription();
}

void SlackClient::updatePresenceSubscription() {
    QSet<QString> userIds;
    for (const auto &channelV : storage.channels()) {
        const QVariantMap channel = channelV.toMap();
        if (channel.value("type").toString() == "im" && !channel.value("is_user_deleted").toBool()) {
            userIds.insert(channel.value("userId").toString());
        } else if (channel.value("type").toString() == "mpim" || channel.value("type").toString() == "group") {
            // skip groups
        } else {
            // skip channels
        }

        // The upper limit is not documented, but if it's overstepped we get immediately disconnected from Slack.
        if (userIds.size() > 100) {
            break;
        }
    }

    QJsonArray userIdsJson;
    for (const auto &userId : userIds) {
        userIdsJson.push_back(QJsonValue::fromVariant(userId));
    }

    QJsonObject message;
    message.insert("type", QJsonValue(QString("presence_sub")));
    message.insert("ids", userIdsJson);
    this->stream->send(message);
}

void SlackClient::scheduleReconnect() {
    qDebug() << config->getTeamName() << ": Stream reconnect scheduled";
    setConnectionStatus(Connecting);
    reconnectTimer->setSingleShot(true);
    reconnectTimer->start(1000);
}

void SlackClient::handleStreamEnd() {
    qDebug() << config->getTeamName() << ": Stream ended";

    if (!config->getAccessToken().isEmpty()) {
        scheduleReconnect();
    } else {
        setConnectionStatus(Disconnected);
    }
}

void SlackClient::handleStreamMessage(QJsonObject message) {
    QString type = message.value("type").toString();

    if (type == "message") {
        if (message.value("subtype") == QStringLiteral("message_replied")) {
            QJsonObject innerMessage = message.value("message").toObject();
            innerMessage.insert("channel", message.value("channel"));
            storage.appendChannelMessage(message.value("channel").toString(), getMessageData(innerMessage));
            parseMessageUpdate(innerMessage, true);
        } else if (message.value("subtype") == QStringLiteral("message_changed")) {
            QJsonObject innerMessage = message.value("message").toObject();
            innerMessage.insert("channel", message.value("channel"));
            storage.appendChannelMessage(message.value("channel").toString(), getMessageData(innerMessage));
            parseMessageUpdate(innerMessage, true);
        } else {
            storage.appendChannelMessage(message.value("channel").toString(), getMessageData(message));
            parseMessageUpdate(message);
        }
    }
    else if (type == "group_marked" || type == "channel_marked" || type == "im_marked" || type == "mpim_marked") {
        parseChannelUpdate(message);
    }
    else if (type == "channel_joined") {
        parseChannelJoin(message);
    }
    else if (type == "group_joined") {
        parseGroupJoin(message);
    }
    else if (type == "im_open") {
        parseChatOpen(message);
    }
    else if (type == "im_close") {
        parseChatClose(message);
    }
    else if (type == "channel_left" || type == "group_left") {
        parseChannelLeft(message);
    }
    else if (type == "presence_change") {
        parsePresenceChange(message);
    }
    else if (type == "desktop_notification") {
        parseNotification(message);
    }
}

void SlackClient::parseChatOpen(QJsonObject message) {
    QString id = message.value("channel").toString();
    QVariantMap channel = storage.channel(id);
    channel.insert("isOpen", QVariant(true));
    storage.saveChannel(channel);
    emit channelJoined(channel);

    updatePresenceSubscription();
}

void SlackClient::parseChatClose(QJsonObject message) {
    QString id = message.value("channel").toString();
    QVariantMap channel = storage.channel(id);
    channel.insert("isOpen", QVariant(false));
    storage.saveChannel(channel);
    emit channelLeft(channel);

    updatePresenceSubscription();
}

void SlackClient::parseChannelJoin(QJsonObject message) {
    QVariantMap data = parseChannel(message.value("channel").toObject());
    storage.saveChannel(data);
    emit channelJoined(data);
}

void SlackClient::parseChannelLeft(QJsonObject message) {
    QString id = message.value("channel").toString();
    QVariantMap channel = storage.channel(id);
    channel.insert("isOpen", QVariant(false));
    storage.saveChannel(channel);
    emit channelLeft(channel);
}

void SlackClient::parseGroupJoin(QJsonObject message) {
    QVariantMap data = parseGroup(message.value("channel").toObject());
    storage.saveChannel(data);
    emit channelJoined(data);

    updatePresenceSubscription();
}

void SlackClient::parseChannelUpdate(QJsonObject message) {
    QString type = message.value("type").toString();
    QString id = message.value("channel").toString();
    QString lastRead = message.value("ts").toString();
    QVariantMap channel = storage.channel(id);
    channel.insert("lastRead", message.value("ts").toVariant());
    storage.saveChannel(channel);
    emit channelUpdated(channel);

    clearNotifications(id);

    if (type == "group_marked" || type == "channel_marked") {
        updateChannelUnreadCount(id, lastRead);
    } else if (type == "im_marked" || type == "mpim_marked") {
        updateImUnreadCount(id, lastRead);
    }
}

void SlackClient::parseMessageUpdate(QJsonObject message, bool update) {
    QVariantMap data = getMessageData(message);

    QString channelId = message.value("channel").toString();
    if (storage.channelMessagesExist(channelId) && !update) {
        storage.appendChannelMessage(channelId, data);
    }

    QVariantMap channel = storage.channel(channelId);

    QString messageTime = data.value("timestamp").toString();
    QString latestRead = channel.value("lastRead").toString();

    if (messageTime > latestRead) {
        int channelUnreadCount = channel.value("unreadCount").toInt() + 1;
        channel.insert("unreadCount", channelUnreadCount);
        storage.saveChannel(channel);
        emit channelUpdated(channel);

        updateUnreadCount();
    }

    if (channel.value("isOpen").toBool() == false) {
        if (channel.value("type").toString() == "im") {
            openChat(channelId);
        }
    }

    emit messageReceived(data, update);
}

void SlackClient::parsePresenceChange(QJsonObject message) {
    QVariant presence = message.value("presence").toVariant();
    QVariantList userIds;
    if (message.contains("user")) {
        userIds << message.value("user").toVariant();
    }
    else {
        userIds = message.value("users").toArray().toVariantList();
    }

    foreach (QVariant userId, userIds) {
        QVariantMap user = storage.user(userId.toString());
        if (!user.isEmpty()) {
            user.insert("presence", presence);
            storage.saveUser(user);
            emit userUpdated(user);
        }

        foreach (QVariant item, storage.channels()) {
            QVariantMap channel = item.toMap();

            if (channel.value("type") == QVariant("im") && channel.value("userId") == userId) {
                channel.insert("presence", presence);
                storage.saveChannel(channel);
                emit channelUpdated(channel);
            }
        }
    }
}

void SlackClient::parseNotification(QJsonObject message) {
  QString teamName = config->getTeamName();
  QString channel = message.value("subtitle").toString();
  QString content = message.value("content").toString();

  QString channelId = message.value("channel").toString();
  QString title;

  if (channelId.startsWith("C") || channelId.startsWith("G")) {
      title = QString(tr("in %1 @ %2")).arg(channel).arg(teamName);
  }
  else if (channelId.startsWith("D")) {
      title = QString(tr("from %1 @ %2")).arg(channel).arg(teamName);
  }
  else {
      title = QString(tr("New message"));
  }

  qDebug() << config->getTeamName() << ": App state" << appActive << activeWindow;

  if (!appActive || activeWindow != channelId) {
      sendNotification(channelId, title, content);
  }
}

QNetworkReply* SlackClient::executeGet(QString method, QMap<QString, QString> params) {
    QUrlQuery query;

    foreach (const QString key, params.keys()) {
        query.addQueryItem(key, params.value(key));
    }

    QUrl url(apiUrl + method);
    url.setQuery(query);
    QNetworkRequest request(url);

    QString token = config->getAccessToken();
    if (!token.isEmpty()) {
        request.setRawHeader("Authorization", "Bearer " + token.toUtf8());
    }

    qDebug() << config->getTeamName() << ": GET" << url.toString();
    return networkAccessManager->get(request);
}

QNetworkReply* SlackClient::executePost(QString method, const QMap<QString, QString>& data) {
    QByteArray body;
    for (auto it = data.constBegin(); it != data.constEnd(); ++it) {
        if (!body.isEmpty())
            body += '&';
        body += it.key().toUtf8() + '=' + QUrl::toPercentEncoding(it.value());
    }

    QUrl url(apiUrl + method);
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/x-www-form-urlencoded");
    request.setHeader(QNetworkRequest::ContentLengthHeader, body.length());

    QString token = config->getAccessToken();
    if (!token.isEmpty()) {
        request.setRawHeader("Authorization", "Bearer " + token.toUtf8());
    }

    qDebug() << config->getTeamName() << ": POST" << url.toString() << body;
    return networkAccessManager->post(request, body);
}

void SlackClient::logout() {
    config->clear();
    stream->disconnectFromHost();
    storage.clear();
}

void SlackClient::testLogin() {
    if (!networkAccessible) {
        qDebug() << config->getTeamName() << ": Login failed no network" << networkAccessible;
        emit testConnectionFail();
        return;
    }

    QString token = config->getAccessToken();
    if (token.isEmpty()) {
        emit testLoginFail();
        return;
    }

    QNetworkReply *reply = executeGet("auth.test");
    connect(reply, SIGNAL(finished()), this, SLOT(handleTestLoginReply()));
}

void SlackClient::handleTestLoginReply() {
    QNetworkReply *reply = qobject_cast<QNetworkReply*>(sender());
    QJsonObject data = Request::getResult(reply);

    // No answer from Slack says nothing about the token, so keep it
    if (data.isEmpty()) {
        qDebug() << config->getTeamName() << ": Login test failed" << reply->errorString();
        reply->deleteLater();
        emit testConnectionFail();
        return;
    }

    if (Request::isError(data)) {
        qDebug() << config->getTeamName() << ": Login failed" << data.value("error").toString();
        config->clear();
        reply->deleteLater();
        emit testLoginFail();
        return;
    }

    config->setTeamId(data.value("team_id").toString());
    config->setUserId(data.value("user_id").toString());
    config->setTeamName(data.value("team").toString());
    qDebug() << config->getTeamName() << ": Login success" << config->getUserId() << config->getTeamId() << config->getTeamName();

    emit testLoginSuccess();
    reply->deleteLater();
}

void SlackClient::init() {
    setConnectionStatus(Connecting);
    qDebug() << config->getTeamName() << ": Start init";
    loadUsers();
}

void SlackClient::loadUsers(const QString &cursor) {
  qDebug() << config->getTeamName() << ": Start load users";
  QMap<QString, QString> params;
  params.insert("team_id", config->getTeamId());
  if (!cursor.isEmpty()) {
      params.insert("cursor", cursor);
  }
  QNetworkReply* reply = executeGet("users.list", params);
  connect(reply, &QNetworkReply::finished, [reply,this]() {
    QJsonObject data = Request::getResult(reply);
    if (Request::isError(data)) {
      qDebug() << config->getTeamName() << ": User load failed";
      emit loadUsersFail();
    } else {
      parseUsers(data);
      reply->deleteLater();
      const QString nextCursor = Request::nextCursor(data);
      if (!nextCursor.isEmpty()) {
          loadUsers(nextCursor);
      } else {
        qDebug() << config->getTeamName() << ": Load users completed";
        emit loadUsersSuccess();
        loadConversations();
      }
    }
  });
}

void SlackClient::start() {
    qDebug() << config->getTeamName() << ": Connect start";

    QMap<QString,QString> params;
    params.insert("batch_presence_aware", "1");
    QNetworkReply *reply = executeGet("rtm.connect", params);

    connect(reply, &QNetworkReply::finished, [reply,this]() {
        QJsonObject data = Request::getResult(reply);

        if (Request::isError(data)) {
            qDebug() << config->getTeamName() << ": Connect result error";
            setConnectionStatus(Disconnected);
            if (initialized) {
                scheduleReconnect();
            } else {
                emit initFail();
            }
        }
        else {
            QUrl url(data.value("url").toString());
            stream->listen(url);
            qDebug() << config->getTeamName() << ": Connect completed";

            storage.clearChannelMessages();
            initialized = true;
            Q_EMIT initializedChanged();
            emit initSuccess(this);
        }

        reply->deleteLater();
    });
}

// Update unreadCount for im/mpim channels
void SlackClient::updateImUnreadCount(QString channelId, QString lastRead) {
    QVariantMap channel = storage.channel(channelId);
    bool fetchCount = true;

    if (storage.channelMessagesExist(channelId)) {
        QVariantList messages = storage.channelMessages(channelId);
        // Check timestamps from end
        for (int i = messages.size()-1; i >= 0; i--) {
            if (messages[i].toMap().value("timestamp").toString() <= lastRead) {
                fetchCount = false;
                QVariantMap channel = storage.channel(channelId);
                channel.insert("unreadCount", messages.size() - 1 - i);
                storage.saveChannel(channel);
                emit channelUpdated(channel);
                updateUnreadCount();
                break;
            }
        }
    }

    // Didn't find any newer timestamps in storage -> fetch "unread_count_display" via API
    if (fetchCount) {
        QMap<QString,QString> params;
        params.insert("channel", channelId);
        QNetworkReply* reply = executeGet("conversations.info", params);
        connect(reply, &QNetworkReply::finished, [reply, channelId, this]() {
            QJsonObject data = Request::getResult(reply);

            if (Request::isError(data)) {
                qDebug() << config->getTeamName() << ": Channel conversations.info failed" << channelId;
            } else {
                QJsonObject chData = data.value("channel").toObject();
                if (chData.contains("unread_count_display")) {
                    QVariantMap channel = storage.channel(channelId);
                    channel.insert("unreadCount", chData.value("unread_count_display").toVariant());
                    storage.saveChannel(channel);
                    emit channelUpdated(channel);
                    updateUnreadCount();
                }
            }
            reply->deleteLater();
        });
    }
}

// Update unreadCount for public/private channels (i.e. channel and group).
// Slack api doesn't provide an easy way to read number of unread messages in
// a channel (only available for im) so we only check if we have any unread
// messages and then set unreadCount to 1 in that case.
void SlackClient::updateChannelUnreadCount(QString channelId, QString lastRead) {
  QMap<QString,QString> params;
  params.insert("channel", channelId);
  params.insert("limit", "1");

  QNetworkReply* reply = executeGet("conversations.history", params);
  connect(reply, &QNetworkReply::finished, [reply,channelId, lastRead, this]() {
      QJsonObject data = Request::getResult(reply);

      if (Request::isError(data)) {
          reply->deleteLater();
          emit updateChannelUnreadCountFailed(channelId);
          return;
      }

      QVariantList messages = parseMessages(data);
      if (!messages.isEmpty()) {
          QVariantMap msg = messages.at(0).toMap();
          if (msg.contains("timestamp")) {
              const bool hasUnread = msg["timestamp"].toString() > lastRead;
              auto channel = storage.channel(channelId);
              channel.insert("unreadCount", (hasUnread ? 1 : 0));
              storage.saveChannel(channel);
              emit channelUpdated(channel);
              updateUnreadCount();
          }
      }
      reply->deleteLater();
  });
}

QVariantMap SlackClient::parseChannel(QJsonObject channel) {
    QVariantMap data;
    QString id = channel.value("id").toString();
    QString lastRead = channel.value("last_read").toString();
    data.insert("id", id);
    data.insert("type", QVariant("channel"));
    data.insert("category", QVariant("channel"));
    data.insert("name", channel.value("name").toVariant());
    data.insert("presence", QVariant("none"));
    data.insert("isOpen", channel.value("is_member").toVariant());
    data.insert("lastRead", lastRead);
    data.insert("userId", QString());
    data.insert("is_starred", channel.value("is_starred").toBool());
    data.insert("is_private", channel.value("is_private").toBool());

    updateChannelUnreadCount(id, lastRead);
    return data;
}

QVariantMap SlackClient::parseGroup(QJsonObject group) {
    QVariantMap data;
    QString id = group.value("id").toString();
    QString lastRead = group.value("last_read").toString();
    data.insert("lastRead", lastRead);
    data.insert("is_starred", group.value("is_starred").toBool());
    data.insert("is_private", group.value("is_private").toBool());

    if (group.value("is_mpim").toBool()) {
        data.insert("type", QVariant("mpim"));
        data.insert("category", QVariant("chat"));

        QStringList members;
        QVariantList memberIds;
        QJsonArray memberList = group.value("members").toArray();
        foreach (const QJsonValue &member, memberList) {
            QString memberId = member.toString();
            if (memberId != config->getUserId()) {
                members << storage.user(memberId).value("name").toString();
                memberIds << memberId;
            }
        }
        QString name = members.length() ? members.join(", ")
                                        : group.value("name_normalized").toString().replace("mpdm-", "").replace("--", ", ");
        if (name.endsWith("-1")) name.chop(2);
        int unreadCount = group.value("unread_count_display").toInt();
        data.insert("name", QVariant(name));
        data.insert("memberIds", memberIds);
        data.insert("unreadCount", unreadCount);
    }
    else {
        data.insert("type", QVariant("group"));
        data.insert("category", QVariant("channel"));
        data.insert("name", group.value("name").toVariant());
        updateChannelUnreadCount(id, lastRead);
    }

    data.insert("id", id);
    data.insert("presence", QVariant("none"));
    data.insert("isOpen", group.value("is_open").toVariant());
    return data;
}

void SlackClient::loadUserForChat(QString userId, QJsonObject chat) {
    QMap<QString, QString> params;
    params["user"] = userId;

    auto user = storage.user(userId);
    if (user.value("name").toString().isEmpty()) {
        user.insert("id", userId);
        QJsonDocument chatJson(chat);
        user.insert("asyncChat", chatJson.toVariant());
        storage.saveUser(user);
        qDebug() << "Requesting user info for: " << userId;
    }

    QNetworkReply *reply = executeGet("users.info", params);

    connect(reply, &QNetworkReply::finished, [reply, this]() {
        QJsonObject data = Request::getResult(reply);
        if (Request::isError(data)) {
            qDebug() << config->getTeamName() << ": User fetch failed:" << data.toVariantMap();
            reply->deleteLater();
            return;
        }

        const auto dataUser = data["user"].toObject();
        auto userId = dataUser.value("id").toString();

        auto asyncChat = storage.user(userId).value("asyncChat");
        storage.user(userId).remove("asyncChat");

        qDebug() << "storing async resolved user: " << dataUser.value("id").toString();
        auto user = parseUser(dataUser);
        if (!user.value("name").toString().isEmpty()) {
            qDebug() << "Resolved to " << user.value("name").toString();
        }
        storage.saveUser(user);

        auto chatJson = QJsonDocument::fromVariant(asyncChat.toMap());
        auto chat = parseChat(chatJson.object());

        storage.saveChannel(chat);
        if (chat.value("isOpen").toBool()) {
            emit channelJoined(chat);
        }

        reply->deleteLater();
    });
}



QVariantMap SlackClient::parseChat(QJsonObject chat) {
  QVariantMap data;

  QString userId = chat.value("user").toString();
  QVariantMap user = storage.user(userId);

  QString name;
  if (userId == config->getUserId()) {
    name = user.value("name").toString() + " (you)";
  }
  else {
    name = user.value("name").toString();
  }

  data.insert("type", QVariant("im"));
  data.insert("category", QVariant("chat"));
  data.insert("id", chat.value("id").toVariant());
  data.insert("userId", userId);
  data.insert("name", QVariant(name));
  data.insert("presence", user.value("presence"));
  data.insert("isOpen", chat.value("is_open").toVariant());
  data.insert("lastRead", chat.value("last_read").toVariant());
  data.insert("unreadCount", chat.value("unread_count_display").toVariant());

  data.insert("is_archived", chat.value("is_archived"));
  data.insert("is_starred", chat.value("is_starred").toBool());
  data.insert("is_private", chat.value("is_private").toBool());

  return data;
}

QVariantMap SlackClient::parseUser(const QJsonObject& user)
{
    QJsonObject profile = user.value("profile").toObject();
    QVariant presence;
    if (profile.value("always_active").toBool()) {
        presence = QVariant("active");
    }
    else {
        presence = QVariant("away");
    }

    QVariantMap data;
    data.insert("id", user.value("id").toVariant());
    const auto name = user.value("name").toString();
    const auto realName = profile.value("real_name").toString();
    const auto displayName = profile.value("display_name").toString();

    if (displayName == name && !realName.isEmpty()) {
        data.insert("name", realName);
    } else if (!displayName.isEmpty()) {
        data.insert("name", displayName);
    } else if (!realName.isEmpty()) {
        data.insert("name", realName);
    } else {
        data.insert("name", name);
    }
    data.insert("presence", presence);
    return data;
}

void SlackClient::parseUsers(QJsonObject data) {
    foreach (const QJsonValue &value, data.value("members").toArray()) {
        storage.saveUser(parseUser(value.toObject()));
    }
}

QVariantList SlackClient::getUsers() {
    return storage.users();
}

QVariantList SlackClient::getChannels() {
    return storage.channels();
}

QVariant SlackClient::getChannel(const QString& channelId) {
    return storage.channel(channelId);
}

QVariant SlackClient::getThread(const QString& threadId) {
    return storage.thread(threadId);
}

void SlackClient::loadConversations(QString cursor) {
  qDebug() << config->getTeamName() << ": Conversation load start" << cursor;

  QMap<QString,QString> params;
  params.insert("types", "public_channel,private_channel,mpim,im");
  params.insert("limit", "1000"); // the API limit
  params.insert("team_id", config->getTeamId());

  if (!cursor.isEmpty()) {
      params.insert("cursor", cursor);
  }

  QNetworkReply* reply = executeGet("users.conversations", params);
  connect(reply, &QNetworkReply::finished, [reply,this]() {
    QJsonObject data = Request::getResult(reply);

    if (Request::isError(data)) {
      qDebug() << config->getTeamName() << ": Conversation load failed";
    }
    else {
      QString nextCursor = Request::nextCursor(data);

      // When all channel infos are loaded, load the next page or start
      auto loadNext = [nextCursor,this]() {
          if (nextCursor.isEmpty()) {
              updateUnreadCount();
              start();
          }
          else {
              loadConversations(nextCursor);
          }
      };
      QSharedPointer<int> pendingReplies(new int(0));

      foreach (const QJsonValue &value, data.value("channels").toArray()) {
        QJsonObject channel = value.toObject();

        // Skip private group chats that are closed, we don't want those listed or
        // counted towards our unread count. If we receive a message in those
        if (channel.value("is_mpim").toBool() && !channel.value("is_open").toBool()) {
            continue;
        }

        if (channel.value("is_archived").toBool()) {
            continue;
        }

        const QString infoMethod = "conversations.info";

        QMap<QString,QString> params;
        QString channelId = channel.value("id").toString();
        params.insert("channel", channelId);
        QNetworkReply* infoReply = executeGet(infoMethod, params);
        infoReply->setProperty("channelId", channelId);

        (*pendingReplies)++;
        connect(infoReply, &QNetworkReply::finished, [infoReply,infoMethod,pendingReplies,loadNext,this]() {
            QJsonObject infoData = Request::getResult(infoReply).value("channel").toObject();

            QString channelId = infoReply->property("channelId").toString();
            QVariantMap channel;

            bool async = false;
            if (infoData.value("is_im").toBool()) {
              channel = parseChat(infoData);
              if (channel.value("name").toString().isEmpty()) {
                  qDebug() << "Lazy loading user: " << infoData.value("user").toString() << "\n";
                  loadUserForChat(infoData.value("user").toString(), infoData);
                  async = true;
              }
            } else if (infoData.value("is_channel").toBool()) {
              channel = parseChannel(infoData);
            } else if (infoData.value("is_group").toBool()) {
              channel = parseGroup(infoData);
            } else {
              infoData.insert("id", channelId);
              channel = parseGroup(infoData);
            }

            if (!async) {
                storage.saveChannel(channel);
            }
            infoReply->deleteLater();

            (*pendingReplies)--;
            if (*pendingReplies == 0) {
                loadNext();
            }
        });
      }

      if (*pendingReplies == 0) {
          loadNext();
      }
    }

    reply->deleteLater();
  });
}

void SlackClient::joinChannel(const QString& channelId) {
    QVariantMap channel = storage.channel(channelId);

    QMap<QString,QString> params;
    params.insert("name", channel.value("name").toString());

    QNetworkReply* reply = executeGet("conversations.join", params);
    connect(reply, &QNetworkReply::finished, [reply,this]() {
        QJsonObject data = Request::getResult(reply);

        if (Request::isError(data)) {
            qDebug() << config->getTeamName() << ": Channel join failed";
        }

        reply->deleteLater();
    });
}

void SlackClient::leaveChannel(QString channelId) {
    QMap<QString,QString> params;
    params.insert("channel", channelId);

    QNetworkReply* reply = executeGet("conversations.leave", params);
    connect(reply, &QNetworkReply::finished, [reply,this]() {
        QJsonObject data = Request::getResult(reply);

        if (Request::isError(data)) {
            qDebug() << config->getTeamName() << ": Channel leave failed";
        }

        reply->deleteLater();
    });
}

void SlackClient::leaveGroup(QString groupId) {
    QMap<QString,QString> params;
    params.insert("channel", groupId);

    QNetworkReply* reply = executeGet("conversations.leave", params);
    connect(reply, &QNetworkReply::finished, [reply,this]() {
        QJsonObject data = Request::getResult(reply);

        if (Request::isError(data)) {
            qDebug() << config->getTeamName() << ": Group leave failed";
        }

        reply->deleteLater();
    });
}

void SlackClient::openChat(QString chatId) {
    QVariantMap channel = storage.channel(chatId);

    QMap<QString,QString> params;
    params.insert("users", channel.value("userId").toString());

    QNetworkReply* reply = executeGet("conversations.open", params);
    connect(reply, &QNetworkReply::finished, [reply,this]() {
        QJsonObject data = Request::getResult(reply);

        if (Request::isError(data)) {
            qDebug() << config->getTeamName() << ": Chat open failed";
        }

        reply->deleteLater();
    });
}

void SlackClient::openUserChat(QStringList users) {

    QMap<QString,QString> params;
    params.insert("users", users.join(","));
    params.insert("return_im", "true");

    QNetworkReply* reply = executeGet("conversations.open", params);
    connect(reply, &QNetworkReply::finished, [reply,this]() {
        QJsonObject data = Request::getResult(reply);

        if (Request::isError(data)) {
            qDebug() << config->getTeamName() << ": Chat open failed";
        } else {
            auto channel = parseChat(data.value("channel").toObject());
            storage.saveChannel(channel);
            emit channelJoined(channel);
        }

        reply->deleteLater();
    });
}


void SlackClient::closeChat(QString chatId) {
    QMap<QString,QString> params;
    params.insert("channel", chatId);

    QNetworkReply* reply = executeGet("conversations.close", params);
    connect(reply, &QNetworkReply::finished, [reply,this]() {
        QJsonObject data = Request::getResult(reply);

        if (Request::isError(data)) {
            qDebug() << config->getTeamName() << ": Chat close failed";
        }

        reply->deleteLater();
    });
}

void SlackClient::loadHistory(QString channelId, QString latest) {
  QMap<QString,QString> params;
  params.insert("channel", channelId);
  params.insert("limit", "20");
  params.insert("latest", latest);
  params.insert("inclusive", "0");

  QNetworkReply* reply = executeGet("conversations.history", params);
  connect(reply, &QNetworkReply::finished, [reply,channelId,this]() {
      QJsonObject data = Request::getResult(reply);

      if (Request::isError(data)) {
          reply->deleteLater();
          emit loadHistoryFail();
          return;
      }

      QVariantList messages = parseMessages(data);
      bool hasMore = data.value("has_more").toBool();
      storage.prependChannelMessages(channelId, messages);

      emit loadHistorySuccess(channelId, messages, hasMore);
      reply->deleteLater();
  });
}

void SlackClient::loadMessages(QString channelId) {
    if (storage.channelMessagesExist(channelId)) {
        QVariantList messages = storage.channelMessages(channelId);
        emit loadMessagesSuccess(channelId, QString(), messages, true);
        return;
    }

    QMap<QString,QString> params;
    params.insert("channel", channelId);
    params.insert("limit", "20");

    QNetworkReply* reply = executeGet("conversations.history", params);
    reply->setProperty("channelId", channelId);
    connect(reply, SIGNAL(finished()), this, SLOT(handleLoadMessagesReply()));
}

void SlackClient::loadThreadMessages(QString threadId, QString channelId) {
    if (storage.threadMessagesExist(threadId)) {
        QVariantList messages = storage.threadMessages(threadId);
        emit loadMessagesSuccess(threadId, QString(), messages, true);
        return;
    }

    QMap<QString,QString> params;
    params.insert("channel", channelId);
    params.insert("ts", threadId);
    params.insert("limit", "1000");

    QNetworkReply* reply = executeGet("conversations.replies", params);
    reply->setProperty("channelId", channelId);
    reply->setProperty("thread_ts", threadId);
    connect(reply, SIGNAL(finished()), this, SLOT(handleLoadMessagesReply()));
}

void SlackClient::handleLoadMessagesReply() {
    QNetworkReply* reply = qobject_cast<QNetworkReply*>(sender());

    QJsonObject data = Request::getResult(reply);

    if (Request::isError(data)) {
        reply->deleteLater();
        emit loadMessagesFail();
        return;
    }

    QVariantList messages = parseMessages(data);
    bool hasMore = data.value("has_more").toBool();
    QString channelId = reply->property("channelId").toString();

    QString threadId = reply->property("thread_ts").toString();

    if (!channelId.isEmpty() && threadId.isEmpty()) {
        storage.setChannelMessages(channelId, messages);
    } else if (!threadId.isEmpty()) {
        storage.setThreadMessages(threadId, messages);
    }

    emit loadMessagesSuccess(channelId, threadId, messages, hasMore);
    reply->deleteLater();
}

bool SlackClient::createThread(QString channelId, QString threadId) {

    if (!storage.channelMessagesExist(channelId)) {
        return false;
    }

    auto channelMessages = storage.channelMessages(channelId);
    auto found = storage.findSortedMessages(channelMessages, threadId);
    if (found != channelMessages.constEnd()) {
        auto message = found->toMap();
        if (message.value("timestamp") == threadId) {
            if (message.value("thread_ts") != threadId) {
                message.insert("thread_ts", threadId);
            }
            storage.createOrUpdateThread(threadId, message);
            return true;
        }
    }
    return false;
}

QVariantList SlackClient::parseMessages(const QJsonObject data) {
    QJsonArray messageList = data.value("messages").toArray();
    QVariantList messages;

    foreach (const QJsonValue &value, messageList) {
        QJsonObject message = value.toObject();
        messages << getMessageData(message);
    }
    std::sort(messages.begin(), messages.end(), [](const QVariant &a, const QVariant &b) -> bool {
        return a.toMap().value("time").toDateTime() < b.toMap().value("time").toDateTime();
    });

    return messages;
}

void SlackClient::markChannel(QString channelId, QString time) {
    QMap<QString,QString> params;
    params.insert("channel", channelId);
    params.insert("ts", time);

    QNetworkReply* reply = executeGet("conversations.mark", params);
    connect(reply, &QNetworkReply::finished, [reply,this]() {
        QJsonObject data = Request::getResult(reply);

        if (Request::isError(data)) {
            qDebug() << config->getTeamName() << ": Mark conversation failed";
        }

        reply->deleteLater();
    });
}

void SlackClient::postMessage(QString channelId, QString threadId, QString content) {
    content.replace(QRegularExpression("&"), "&amp;");
    content.replace(QRegularExpression(">"), "&gt;");
    content.replace(QRegularExpression("<"), "&lt;");

    QMap<QString,QString> data;
    data.insert("channel", channelId);
    data.insert("text", content);
    data.insert("as_user", "true");
    data.insert("parse", "full");
    if (!threadId.isEmpty()) {
        data.insert("thread_ts", threadId);
    }

    QNetworkReply* reply = executePost("chat.postMessage", data);
    connect(reply, &QNetworkReply::finished, [reply,this]() {
        QJsonObject data = Request::getResult(reply);

        if (Request::isError(data)) {
            qDebug() << config->getTeamName() << ": Post message failed" << data.value("error").toString();
        }

        reply->deleteLater();
    });
}

// Slack takes a file in three steps: ask for an upload address, send the file there, share it in the channel
void SlackClient::postImage(QString channelId, QString imagePath, QString title, QString comment)
{
    QFile* imageFile = new QFile(imagePath, this);
    if (!imageFile->open(QFile::ReadOnly)) {
        qWarning() << "image file not readable" << imagePath;
        delete imageFile;
        emit postImageFail();
        return;
    }

    QMap<QString, QString> params;
    params.insert("filename", QFileInfo(imagePath).fileName());
    params.insert("length", QString::number(imageFile->size()));

    QNetworkReply* reply = executePost("files.getUploadURLExternal", params);
    connect(reply, &QNetworkReply::finished, this, [=]() {
        const QJsonObject data = Request::getResult(reply);
        reply->deleteLater();
        if (Request::isError(data)) {
            qWarning() << "No upload address:" << reply->errorString() << data.value("error").toString();
            imageFile->deleteLater();
            emit postImageFail();
            return;
        }
        uploadImage(QUrl(data.value("upload_url").toString()), imageFile, data.value("file_id").toString(), channelId, title, comment);
    });
}

void SlackClient::uploadImage(const QUrl& url, QFile* imageFile, const QString& fileId, const QString& channelId, const QString& title, const QString& comment)
{
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/octet-stream");
    QNetworkReply* reply = networkAccessManager->post(request, imageFile);
    connect(reply, &QNetworkReply::finished, this, [=]() {
        reply->deleteLater();
        imageFile->deleteLater();
        if (!Request::isOk(reply)) {
            qWarning() << "Image upload failed:" << reply->errorString();
            emit postImageFail();
            return;
        }
        shareImage(fileId, channelId, title, comment);
    });
}

void SlackClient::shareImage(const QString& fileId, const QString& channelId, const QString& title, const QString& comment)
{
    QJsonObject file { { "id", fileId } };
    if (!title.isEmpty()) {
        file.insert("title", title);
    }

    QMap<QString, QString> params;
    params.insert("files", QString::fromUtf8(QJsonDocument(QJsonArray { file }).toJson(QJsonDocument::Compact)));
    params.insert("channel_id", channelId);
    if (!comment.isEmpty()) {
        params.insert("initial_comment", comment);
    }

    QNetworkReply* reply = executePost("files.completeUploadExternal", params);
    connect(reply, &QNetworkReply::finished, this, [=]() {
        const QJsonObject data = Request::getResult(reply);
        reply->deleteLater();
        if (Request::isError(data)) {
            qWarning() << "Image not shared:" << reply->errorString() << data.value("error").toString();
            emit postImageFail();
            return;
        }
        emit postImageSuccess();
    });
}

void SlackClient::loadUserInfo(QString userId) {
    QMap<QString, QString> params;
    params["user"] = userId;

    QNetworkReply *reply = executeGet("users.info", params);
    connect(reply, &QNetworkReply::finished, [userId, reply, this]() {
        QJsonObject data = Request::getResult(reply);
        if (Request::isError(data)) {
            qDebug() << config->getTeamName() << ": User fetch failed:" << data.toVariantMap();
            Q_EMIT loadUserInfoFail(userId);
            return;
        }

        const auto user = data["user"].toObject();
        storage.saveUser(parseUser(user));
        Q_EMIT loadUserInfoSuccess(userId, user.toVariantMap());
    });
}

QVariantMap SlackClient::getMessageData(const QJsonObject message) {
    qlonglong multiplier = 1000;
    QStringList timeParts = message.value("ts").toString().split(".");
    QString timePart = timeParts.value(0);
    QString indexPart = timeParts.value(1);

    // The ts parts are like 1672172273.123456 (seconds) - we transform them to 1672172273123 (milliseconds)
    qlonglong timestamp = timePart.toLongLong() * multiplier + indexPart.toLongLong() / multiplier;
    QDateTime time = QDateTime::fromMSecsSinceEpoch(timestamp);

    QVariantMap data;
    data.insert("type", message.value("type").toVariant());
    data.insert("subtype", message.value("subtype").toString());
    data.insert("time", QVariant::fromValue(time));
    data.insert("timegroup", QVariant::fromValue(time.toString("MMMM d, yyyy")));
    data.insert("timestamp", message.value("ts").toVariant());
    data.insert("thread_ts", message.value("thread_ts").toString());
    data.insert("reply_count", message.value("reply_count").toInt());
    data.insert("channel", message.value("channel").toString());
    data.insert("user", user(message));
    data.insert("attachments", getAttachments(message));
    data.insert("images", getImages(message));
    data.insert("content", QVariant(getContent(message)));

    return data;
}

QVariantMap SlackClient::user(const QJsonObject &data) {
    QString type = data.value("subtype").toString("default");
    QString userId;

    if (type == "bot_message") {
        userId = data.value("bot_id").toString();
    }
    else if (type == "file_comment") {
        userId = data.value("comment").toObject().value("user").toString();
    }
    else {
        userId = data.value("user").toString();
    }

    if (userId.isEmpty()) {
        qDebug() << config->getTeamName() << ": User not found for message";
    }

    QVariantMap userData = storage.user(userId);

    if (userData.isEmpty() && data.value("user_profile").isObject()) {
        auto userProfile = data.value("user_profile").toObject();
        userProfile.insert("id", userId);
        userData = parseUser(userProfile);
        storage.saveUser(userData);
    }

    if (userData.isEmpty()) {
        userData.insert("id", data.value("user").toVariant());
        userData.insert("name", QVariant("Unknown"));
        userData.insert("presence", QVariant("away"));
    }

    QString username = data.value("username").toString();
    if (!username.isEmpty() && userData.value("name").isNull()) {
        QRegularExpression newUserPattern("<@([A-Z0-9]+)\\|([^>]+)>");
        username.replace(newUserPattern, "\\2");
        userData.insert("name", username);
    }

    return userData;
}

QString SlackClient::getContent(QJsonObject message) {
    QString content = message.value("text").toString();

    findNewUsers(content);
    messageFormatter.replaceUserInfo(content);
    messageFormatter.replaceTargetInfo(content);
    messageFormatter.replaceChannelInfo(content);
    messageFormatter.replaceLinks(content);
    messageFormatter.replaceSpecialCharacters(content);
    messageFormatter.replaceMarkdown(content);
    messageFormatter.replaceEmoji(content);

    return content;
}

QVariantList SlackClient::getImages(QJsonObject message) {
    QVariantList images;
    QStringList imageTypes;
    imageTypes << "jpg";
    imageTypes << "png";
    imageTypes << "gif";

    if (message.value("subtype").toString() == "file_share") {
        QJsonObject file = message.value("file").toObject();
        QString fileType = file.value("filetype").toString();

        if (imageTypes.contains(fileType)) {
            getImageData(file, images);
        }
    } else if (message.contains("files")) {
        QJsonArray files = message.value("files").toArray();
        foreach (const QJsonValue &value, files) {
            QJsonObject file = value.toObject();
            QString fileType = file.value("filetype").toString();

            if (imageTypes.contains(fileType)) {
                getImageData(file, images);
            }
        }
    }

    return images;
}

void SlackClient::getImageData(const QJsonObject &file, QVariantList &list) {
    QString thumbItem = file.contains("thumb_480") ? "480" : "360";

    QVariantMap thumbSize;
    thumbSize.insert("width", file.value("thumb_" + thumbItem + "_w").toVariant());
    thumbSize.insert("height", file.value("thumb_" + thumbItem + "_h").toVariant());

    QVariantMap imageSize;
    imageSize.insert("width", file.value("original_w").toVariant());
    imageSize.insert("height", file.value("original_h").toVariant());

    QVariantMap fileData;
    fileData.insert("name", file.value("name").toVariant());
    fileData.insert("url", file.value("url_private").toVariant());
    fileData.insert("size", imageSize);
    fileData.insert("thumbSize", thumbSize);
    fileData.insert("thumbUrl", file.value("thumb_" + thumbItem).toVariant());

    if (file.contains("title")) {
        fileData.insert("title", file.value("title").toVariant());
    }

    list.append(fileData);
}

QVariantList SlackClient::getAttachments(QJsonObject message) {
    QJsonArray attachementList = message.value("attachments").toArray();
    QVariantList attachments;

    foreach (const QJsonValue &value, attachementList) {
        QJsonObject attachment = value.toObject();
        QVariantMap data;

        QString titleLink = attachment.value("title_link").toString();
        QString title = attachment.value("title").toString();
        QString pretext = attachment.value("pretext").toString();
        QString text = attachment.value("text").toString();
        QString fallback = attachment.value("fallback").toString();
        QString author = attachment.value("author_name").toString();
        QString footer = attachment.value("footer").toString();
        QString color = getAttachmentColor(attachment);
        QVariantList fields = getAttachmentFields(attachment);
        QVariantList images = getAttachmentImages(attachment);

        messageFormatter.replaceLinks(pretext);
        messageFormatter.replaceLinks(text);
        messageFormatter.replaceLinks(fallback);
        messageFormatter.replaceEmoji(text);
        messageFormatter.replaceLinks(footer);

        int index = text.indexOf(' ', 250);
        if (index > 0) {
            text = text.left(index) + "...";
        }

        if (!title.isEmpty() && !titleLink.isEmpty()) {
            title = "<a href=\""+ titleLink + "\">" + title +"</a>";
        }

        data.insert("title", QVariant(title));
        data.insert("pretext", QVariant(pretext));
        data.insert("content", QVariant(text));
        data.insert("fallback", QVariant(fallback));
        data.insert("indicatorColor", QVariant(color));
        data.insert("fields", QVariant(fields));
        data.insert("images", QVariant(images));
        data.insert("author", QVariant(author));
        data.insert("footer", QVariant(footer));
        // A link preview shows its picture as a thumbnail; a forwarded message shows its files in full
        bool isShare = attachment.value("is_share").toBool();
        data.insert("isLinkPreview", QVariant(attachment.contains("from_url") && !isShare));

        attachments.append(data);
    }

    return attachments;
}

QString SlackClient::getAttachmentColor(QJsonObject attachment) {
    QString color = attachment.value("color").toString();

    if (color.isEmpty()) {
        color = "theme";
    }
    else if (color == "good") {
        color = "#6CC644";
    }
    else if (color == "warning") {
        color = "#E67E22";
    }
    else if (color == "danger") {
        color = "#D00000";
    }
    else if (!color.startsWith('#')) {
        color = "#" + color;
    }

    return color;
}

QVariantList SlackClient::getAttachmentFields(QJsonObject attachment) {
    QVariantList fields;
    if (attachment.contains("fields")) {
        QJsonArray fieldList = attachment.value("fields").toArray();

        foreach (const QJsonValue &fieldValue, fieldList) {
            QJsonObject field = fieldValue.toObject();
            QString title = field.value("title").toString();
            QString value = field.value("value").toString();
            bool isShort = field.value("short").toBool();

            if (!title.isEmpty()) {
                messageFormatter.replaceLinks(title);
                messageFormatter.replaceMarkdown(title);

                QVariantMap titleData;
                titleData.insert("isTitle", QVariant(true));
                titleData.insert("isShort", QVariant(isShort));
                titleData.insert("content", QVariant(title));
                fields.append(titleData);
            }

            if (!value.isEmpty()) {
                messageFormatter.replaceLinks(value);
                messageFormatter.replaceMarkdown(value);

                QVariantMap valueData;
                valueData.insert("isTitle", QVariant(false));
                valueData.insert("isShort", QVariant(isShort));
                valueData.insert("content", QVariant(value));
                fields.append(valueData);
            }
        }
    }

    return fields;
}

QVariantList SlackClient::getAttachmentImages(QJsonObject attachment) {
    QVariantList images;

    if (attachment.contains("image_url")) {
        QVariantMap size;
        size.insert("width", attachment.value("image_width"));
        size.insert("height", attachment.value("image_height"));

        QVariantMap image;
        image.insert("url", attachment.value("image_url"));
        image.insert("fullUrl", attachment.value("image_url"));
        image.insert("size", size);

        images.append(image);
    } else if (attachment.contains("thumb_url")) {
        QVariantMap size;
        size.insert("width", attachment.value("thumb_width"));
        size.insert("height", attachment.value("thumb_height"));

        QVariantMap image;
        image.insert("url", attachment.value("thumb_url"));
        image.insert("fullUrl", attachment.value("thumb_url"));
        image.insert("size", size);

        images.append(image);
    }

    // The files of a forwarded message
    QStringList imageTypes = { "jpg", "png", "gif" };
    QVariantList files;
    const QJsonArray fileList = attachment.value("files").toArray();
    for (const QJsonValue& value : fileList) {
        QJsonObject file = value.toObject();
        if (imageTypes.contains(file.value("filetype").toString())) {
            getImageData(file, files);
        }
    }
    for (const QVariant& value : std::as_const(files)) {
        QVariantMap file = value.toMap();

        QVariantMap image;
        image.insert("url", file.value("thumbUrl"));
        image.insert("fullUrl", file.value("url"));
        image.insert("size", file.value("thumbSize"));
        image.insert("title", file.value("title"));
        images.append(image);
    }

    return images;
}

void SlackClient::findNewUsers(const QString &message) {
    QRegularExpression newUserPattern("<@([A-Z0-9]+)\\|([^>]+)>");

    QRegularExpressionMatchIterator i = newUserPattern.globalMatch(message);
    while (i.hasNext()) {
        QRegularExpressionMatch match = i.next();
        QString id = match.captured(1);

        if (storage.user(id).isEmpty()) {
            QString name = match.captured(2);
            QVariantMap data;
            data.insert("id", QVariant(id));
            data.insert("name", QVariant(name));
            data.insert("presence", QVariant("active"));
            storage.saveUser(data);
        }
    }
}

void SlackClient::sendNotification(QString channelId, QString title, QString text) {
    QString body = text.length() > 100 ? text.left(97) + "..." : text;
    QString preview = text.length() > 40 ? text.left(37) + "..." : text;

    QVariantList arguments;
    arguments.append(team);
    arguments.append(channelId);

    QVariantMap channel = storage.channel(channelId);
    int channelUnreadCount = channel.value("unreadCount").toInt();
    title = QString::number(channelUnreadCount) + ' ' + title;

    clearNotifications(channelId);

#ifdef MER_EDITION_SAILFISH
    Notification notification;

    notification.setAppName("Sailslack");
    notification.setAppIcon("harbour-sailslack");
    notification.setBody(body);
    notification.setPreviewSummary(title);
    notification.setPreviewBody(preview);
    notification.setCategory("chat");
    notification.setHintValue("x-sailslack-team", team);
    notification.setHintValue("x-sailslack-channel", channelId);
    notification.setHintValue("x-nemo-priority", 100);
    notification.setHintValue("x-nemo-display-on", true);
    notification.setHintValue("x-nemo-item-count", channelUnreadCount);
    notification.setHintValue("x-nemo-feedback", "chat,chat_exists");
    if (channelUnreadCount > 1) {
        notification.setHintValue("suppress-sound", true);
    }
    notification.setRemoteAction(Notification::remoteAction("default", "", "harbour.sailslack", "/", "harbour.sailslack", "activate", arguments));
    notification.publish();
#elif defined(UUITK_EDITION)
    // push-helper passes it on unchanged; the push service drops it while the app has the focus
    const QJsonObject card {
        { "summary", title },
        { "body", body },
        { "popup", true },
        { "persist", true },
        { "icon", "file://" + QCoreApplication::applicationDirPath() + "/../share/icons/hicolor/256x256/apps/harbour-sailslack.png" },
        { "actions", QJsonArray { NotificationListener::channelUrl(team, channelId) } },
    };
    const QJsonObject notification {
        { "card", card },
        { "tag", channelId },
        { "sound", true },
        { "vibrate", true },
    };
    callPostal("Post", toString(QJsonObject { { "notification", notification } }));
#else
    if (isFlatpak()) {
        const QVariantMap notification {
            { "title", title },
            { "body", body },
            { "default-action", "default" },
        };
        QDBusMessage message = QDBusMessage::createMethodCall(portalService, portalPath, portalInterface, "AddNotification");
        message << QString(team + "/" + channelId) << notification;
        QDBusConnection::sessionBus().send(message);
        return;
    }

    QVariantMap hints;
    hints.insert("category", "im.received");
    hints.insert("desktop-entry", APP_ID);

    QDBusMessage message = QDBusMessage::createMethodCall("org.freedesktop.Notifications", "/org/freedesktop/Notifications",
                                                          "org.freedesktop.Notifications", "Notify");
    message << QString("Sailslack") << uint(0) << QString(APP_ID) << title << body
            << (QStringList() << "default" << tr("Open")) << hints << int(-1);
    QDBusReply<uint> reply = QDBusConnection::sessionBus().call(message);
    if (reply.isValid()) {
        notificationIds.insert(channelId, reply.value());
    } else {
        qWarning() << "Notification failed:" << reply.error().message();
    }
#endif
}

void SlackClient::updateUnreadCount() {
    const auto channels = storage.channels();
    unreadCount = std::accumulate(channels.cbegin(), channels.cend(), 0,
                                  [](int count, const QVariant &channel) {
        const auto map = channel.toMap();
        return count + map.value(QStringLiteral("unreadCount"), 0).toInt();
    });
    Q_EMIT unreadCountChanged(unreadCount);
}
