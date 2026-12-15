#ifndef SLACKCLIENT_H
#define SLACKCLIENT_H

#include <QObject>
#include <QPointer>
#include <QImage>
#include <QFile>
#include <QJsonObject>
#include <QUrl>
#include <QTimer>
#include <QtNetwork/QNetworkAccessManager>
#include <QtNetwork/QNetworkReply>
#include <QHash>
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
#include <QNetworkInformation>
#endif

#include "slackclientconfig.h"
#include "slackstream.h"
#include "storage.h"
#include "messageformatter.h"

class NetworkManager;
class NetworkService;

class SlackClient : public QObject
{
    Q_OBJECT

    Q_PROPERTY(SlackClientConfig* config READ getConfig CONSTANT)
    Q_PROPERTY(QString team READ getTeam CONSTANT)
    Q_PROPERTY(bool initialized READ getInitialized NOTIFY initializedChanged)
    Q_PROPERTY(ConnectionStatus connectionStatus READ getConnectionStatus NOTIFY connectionStatusChanged)
    Q_PROPERTY(bool networkAccessible READ getNetworkAccessible NOTIFY networkAccessibleChanged)
    Q_PROPERTY(int unreadCount READ getUnreadCount NOTIFY unreadCountChanged)

public:
    // The tests put a local server here
    static QString apiUrl;

    enum ConnectionStatus {
        Disconnected,
        Connecting,
        Connected
    };
    Q_ENUM(ConnectionStatus)

    explicit SlackClient(QObject *parent = 0); // only to make qmlRegisterType happy, don't use
    explicit SlackClient(const QString &team, QObject *parent = 0);
    ~SlackClient() override;

    Q_INVOKABLE void setAppActive(bool active);
    Q_INVOKABLE void setActiveWindow(QString windowId);

    Q_INVOKABLE QVariantList getUsers();
    Q_INVOKABLE QVariantList getChannels();
    Q_INVOKABLE QVariant getChannel(const QString& channelId);

    Q_INVOKABLE QVariant getThread(const QString& threadId);

    SlackClientConfig *getConfig() const { return this->config; }
    bool getInitialized() const { return initialized; }

    void setTeam(const QString &team);
    QString getTeam() const;

    int getUnreadCount() const { return unreadCount; }

    ConnectionStatus getConnectionStatus() const { return connectionStatus; }
    bool getNetworkAccessible() const { return networkAccessible; }

signals:
    void teamChanged();

    void testConnectionFail();
    void testLoginSuccess();
    void testLoginFail();

    void loadUsersSuccess();
    void loadUsersFail();

    void loadMessagesSuccess(QString channelId, QString threadId, QVariantList messages, bool hasMore);
    void loadMessagesFail();
    void loadHistorySuccess(QString channelId, QVariantList messages, bool hasMore);
    void loadHistoryFail();

    void loadUserInfoSuccess(QString userId, QVariantMap user);
    void loadUserInfoFail(QString userId);

    void initFail();
    void initSuccess(SlackClient*);
    void initializedChanged();

    void reconnectFail();
    void reconnectAccessTokenFail();

    void updateChannelUnreadCountFailed(QString);
    void updateImUnreadCountFailed(QString);

    void messageReceived(QVariantMap message, bool update);
    void channelUpdated(QVariantMap channel);
    void channelJoined(QVariantMap channel);
    void channelLeft(QVariantMap channel);
    void userUpdated(QVariantMap user);

    void postImageSuccess();
    void postImageFail();

    void connectionStatusChanged(SlackClient::ConnectionStatus status);
    void networkAccessibleChanged(bool hasNetwork);

    void unreadCountChanged(int count);

public slots:
    void init();
    void start();
    void reconnect();

    void testLogin();
    void handleTestLoginReply();

    void loadHistory(QString channelId, QString latest);
    void loadMessages(QString channelId);
    void handleLoadMessagesReply();
    bool createThread(QString channelId, QString threadId);

    void loadThreadMessages(QString threadId, QString channelId);

    void logout();
    void loadUsers(const QString &cursor = {});
    void markChannel(QString channelId, QString time);
    void joinChannel(const QString& channelId);
    void leaveChannel(QString channelId);
    void leaveGroup(QString groupId);
    void openChat(QString chatId);
    void openUserChat(QStringList users);
    void closeChat(QString chatId);
    void postMessage(QString channelId, QString threadId, QString content);
    void postImage(QString channelId, QString imagePath, QString title, QString comment);
    void loadUserForChat(QString userId, QJsonObject chat);
    void loadUserInfo(QString userId);

#if defined(UUITK_EDITION)
    void handleConnectivityChanged(const QString& interface, const QVariantMap& changed);
#elif QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    void handleNetworkAccessibleChanged(QNetworkAccessManager::NetworkAccessibility accessible);
#else
    void handleReachabilityChanged(QNetworkInformation::Reachability reachability);
#endif
#ifdef MER_EDITION_SAILFISH
    void defaultRouteChanged(NetworkService* defaultRoute);
#elif !defined(UUITK_EDITION)
    void handleNotificationAction(uint id, const QString &action);
    void handlePortalAction(const QString& id, const QString& action, const QVariantList& parameter);
#endif

    void handleStreamStart();
    void handleStreamEnd();
    void handleStreamMessage(QJsonObject message);

    void updatePresenceSubscription();

private:
    QString team;

    bool appActive;
    QString activeWindow;

    void setConnectionStatus(ConnectionStatus status);
    void scheduleReconnect();

    QNetworkReply* executePost(QString method, const QMap<QString, QString> &data);
    void uploadImage(const QUrl& url, QFile* imageFile, const QString& fileId, const QString& channelId, const QString& title, const QString& comment);
    void shareImage(const QString& fileId, const QString& channelId, const QString& title, const QString& comment);

    QNetworkReply* executeGet(QString method, QMap<QString,QString> params = QMap<QString,QString>());

    static QString toString(const QJsonObject &data);

    void loadConversations(QString cursor = QString());

    void parseMessageUpdate(QJsonObject message, bool update = false);
    void parseChannelUpdate(QJsonObject message);
    void parseChannelJoin(QJsonObject message);
    void parseChannelLeft(QJsonObject message);
    void parseGroupJoin(QJsonObject message);
    void parseChatOpen(QJsonObject message);
    void parseChatClose(QJsonObject message);
    void parsePresenceChange(QJsonObject message);
    void parseNotification(QJsonObject message);

    QVariantList parseMessages(const QJsonObject data);
    QVariantMap getMessageData(const QJsonObject message);

    QString getContent(QJsonObject message);
    QVariantList getAttachments(QJsonObject message);
    QVariantList getImages(QJsonObject message);
    void getImageData(const QJsonObject &file, QVariantList &list);
    QString getAttachmentColor(QJsonObject attachment);
    QVariantList getAttachmentFields(QJsonObject attachment);
    QVariantList getAttachmentImages(QJsonObject attachment);

    QVariantMap parseChannel(QJsonObject data);
    QVariantMap parseGroup(QJsonObject group);
    QVariantMap parseChat(QJsonObject chat);

    void updateChannelUnreadCount(QString channelId, QString lastRead);
    void updateImUnreadCount(QString channelId, QString lastRead);

    QVariantMap parseUser(const QJsonObject& user);
    void parseUsers(QJsonObject data);
    void findNewUsers(const QString &message);

    void sendNotification(QString channelId, QString title, QString content);
    void clearNotifications(QString channelId);
#if !defined(MER_EDITION_SAILFISH) && !defined(UUITK_EDITION)
    void activateChannel(const QString& channelId);
#endif

    void updateUnreadCount();

    QVariantMap user(const QJsonObject &data);

    QPointer<QNetworkAccessManager> networkAccessManager;
#ifdef MER_EDITION_SAILFISH
    QPointer<NetworkManager> connManager;
#elif !defined(UUITK_EDITION)
    // Desktop notification id of each channel
    QHash<QString, uint> notificationIds;
#endif
    QPointer<SlackClientConfig> config;
    QPointer<SlackStream> stream;
    QPointer<QTimer> reconnectTimer;
    Storage storage;
    MessageFormatter messageFormatter;

    bool networkAccessible = false;
    QString networkDefaultRoute;

    bool initialized = false;
    ConnectionStatus connectionStatus = Disconnected;
    int unreadCount = 0;
};

#endif // SLACKCLIENT_H
