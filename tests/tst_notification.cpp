#include <QtTest>

#include <QDBusConnection>
#include <QDBusMessage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include "notificationlistener.h"
#include "slackclient.h"

// Stands for the main window
class Window : public QObject {
    Q_OBJECT

public:
    QStringList opened;

public slots:
    void activateChannel(const QVariant& teamId, const QVariant& channelId)
    {
        opened.append(teamId.toString() + " " + channelId.toString());
    }
};

// Stands for the push service of Ubuntu Touch
class Postal : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "com.lomiri.Postal")

public:
    QStringList calls;

public slots:
    void Post(const QString& appId, const QString& message) { calls << "Post" << appId << message; }
    void ClearPersistent(const QString& appId, const QString& tag) { calls << "ClearPersistent" << appId << tag; }
};

// Stands for the connectivity service of Ubuntu Touch
class NetworkingStatus : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "com.lomiri.connectivity1.NetworkingStatus")
    Q_PROPERTY(QString Status MEMBER status)

public:
    QString status;
};

// Stands for the notification portal of a Flatpak
class Portal : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.portal.Notification")

public:
    QStringList calls;
    QVariantMap notification;

public slots:
    void AddNotification(const QString& id, const QVariantMap& content)
    {
        calls << "Add" << id;
        notification = content;
    }
    void RemoveNotification(const QString& id) { calls << "Remove" << id; }

signals:
    void ActionInvoked(const QString& id, const QString& action, const QVariantList& parameter);
};

class TestNotification : public QObject {
    Q_OBJECT

private slots:
    void openUrl();
    void openUnknownUrl_data();
    void openUnknownUrl();
    void postal();
    void connectivity();
    void portal();
};

void TestNotification::openUrl()
{
    Window window;
    NotificationListener listener(&window);
    listener.openUrl(NotificationListener::channelUrl("T1", "C1"));
    QCOMPARE(window.opened, QStringList("T1 C1"));
}

void TestNotification::openUnknownUrl_data()
{
    QTest::addColumn<QString>("url");
    QTest::newRow("empty") << "";
    QTest::newRow("other scheme") << "https://channel/T1/C1";
    QTest::newRow("no channel") << "sailslack://channel/T1";
    QTest::newRow("more text") << "sailslack://channel/T1/C1?x=1";
    QTest::newRow("path") << "sailslack://channel/../C1";
}

void TestNotification::openUnknownUrl()
{
    QFETCH(QString, url);
    Window window;
    NotificationListener listener(&window);
    listener.openUrl(url);
    QCOMPARE(window.opened, QStringList());
}

void TestNotification::postal()
{
#ifndef UUITK_EDITION
    QSKIP("Only Ubuntu Touch has the Postal service");
#else
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected())
        QSKIP("No session bus");

    const QString appId = "io.github.danvratil.harbour-sailslack_harbour-sailslack";
    Postal postal;
    QVERIFY(bus.registerObject("/com/lomiri/Postal/io_2egithub_2edanvratil_2eharbour_2dsailslack", &postal,
        QDBusConnection::ExportAllSlots));
    QVERIFY(bus.registerService("com.lomiri.Postal"));

    SlackClient client("T1");
    client.handleStreamMessage(QJsonObject {
        { "type", "desktop_notification" }, { "channel", "C1" }, { "subtitle", "general" }, { "content", "Hello" } });

    // The new notification replaces the old one of the channel
    QCOMPARE(postal.calls.size(), 6);
    QCOMPARE(postal.calls.mid(0, 3), QStringList({ "ClearPersistent", appId, "C1" }));
    QCOMPARE(postal.calls.mid(3, 2), QStringList({ "Post", appId }));

    const QJsonObject message = QJsonDocument::fromJson(postal.calls.at(5).toUtf8()).object();
    const QJsonObject notification = message.value("notification").toObject();
    const QJsonObject card = notification.value("card").toObject();
    QCOMPARE(notification.value("tag").toString(), QString("C1"));
    QCOMPARE(card.value("body").toString(), QString("Hello"));
    QVERIFY(card.value("popup").toBool());
    QVERIFY(card.value("persist").toBool());
    QCOMPARE(card.value("actions").toArray(), QJsonArray { "sailslack://channel/T1/C1" });

    // Opening the channel clears it
    postal.calls.clear();
    client.setActiveWindow("C1");
    QCOMPARE(postal.calls, QStringList({ "ClearPersistent", appId, "C1" }));
#endif
}

void TestNotification::connectivity()
{
#ifndef UUITK_EDITION
    QSKIP("Only Ubuntu Touch has the connectivity service");
#else
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected())
        QSKIP("No session bus");

    // No answer, as when AppArmor blocks the call: the network counts as available
    QVERIFY(SlackClient("T1").getNetworkAccessible());

    const QString path = "/com/lomiri/connectivity1/NetworkingStatus";
    const QString interface = "com.lomiri.connectivity1.NetworkingStatus";
    NetworkingStatus service;
    service.status = "offline";
    QVERIFY(bus.registerObject(path, &service, QDBusConnection::ExportAllProperties));
    QVERIFY(bus.registerService("com.lomiri.connectivity1"));

    SlackClient client("T1");
    QVERIFY(!client.getNetworkAccessible());

    QDBusMessage signal = QDBusMessage::createSignal(path, "org.freedesktop.DBus.Properties", "PropertiesChanged");
    signal << interface << QVariantMap { { "Status", "online" } } << QStringList();
    QVERIFY(bus.send(signal));
    QTRY_VERIFY(client.getNetworkAccessible());
#endif
}

void TestNotification::portal()
{
#ifdef UUITK_EDITION
    QSKIP("Ubuntu Touch has the Postal service");
#else
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected())
        QSKIP("No session bus");

    qputenv("FLATPAK_ID", APP_ID);
    Portal portal;
    QVERIFY(bus.registerObject("/org/freedesktop/portal/desktop", &portal,
        QDBusConnection::ExportAllSlots | QDBusConnection::ExportAllSignals));
    QVERIFY(bus.registerService("org.freedesktop.portal.Desktop"));

    Window window;
    NotificationListener listener(&window);
    SlackClient client("T1");
    SlackClient otherTeam("T2");
    client.handleStreamMessage(QJsonObject {
        { "type", "desktop_notification" }, { "channel", "C1" }, { "subtitle", "general" }, { "content", "Hello" } });

    // The new notification replaces the old one of the channel
    QTRY_COMPARE(portal.calls, QStringList({ "Remove", "T1/C1", "Add", "T1/C1" }));
    QCOMPARE(portal.notification.value("body").toString(), QString("Hello"));
    QCOMPARE(portal.notification.value("default-action").toString(), QString("default"));

    // A click opens the channel, in the right team only
    emit portal.ActionInvoked("T1/C1", "default", QVariantList());
    QTRY_COMPARE(window.opened, QStringList("T1 C1"));
    QTest::qWait(200);
    QCOMPARE(window.opened, QStringList("T1 C1"));

    portal.calls.clear();
    client.setActiveWindow("C1");
    QTRY_COMPARE(portal.calls, QStringList({ "Remove", "T1/C1" }));
    qunsetenv("FLATPAK_ID");
#endif
}

QTEST_GUILESS_MAIN(TestNotification)
#include "tst_notification.moc"
