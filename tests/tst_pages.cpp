#include <QtTest>

#include <QDir>
#include <QImage>
#include <QJsonArray>
#include <QJsonObject>
#include <QNetworkProxy>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQmlExpression>
#include <QQuickItem>
#include <QQuickWindow>
#include <QRegularExpression>
#include <QSettings>

#include "fakeslack.h"
#include "qmlsetup.h"
#include "slackclient.h"

// Opens the pages of the app with a fake team, without network, and fails on unexpected warnings
class TestPages : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void teamList();
    void about();
    void signIn();
    void channelList();
    void pages_data();
    void pages();
    void pictures();
    void tallPicture();
    void channelFromNotification();
    void replyInThread();
    void forwardedPicture();
    void noUnexpectedWarnings();
    void cleanupTestCase();

private:
    QVariant evaluate(const QString& expression);

    QQmlApplicationEngine* engine = nullptr;
    QObject* root = nullptr;
};

static QStringList warnings;
static QtMessageHandler previousHandler = nullptr;

static void collectWarnings(QtMsgType type, const QMessageLogContext& context, const QString& message)
{
    if (type == QtWarningMsg || type == QtCriticalMsg)
        warnings.append(message);
    previousHandler(type, context, message);
}

// Each page step may take long under the sanitizers and valgrind
static const int timeout = 30000;

void TestPages::initTestCase()
{
    QCoreApplication::setOrganizationName("harbour-sailslack");
    QCoreApplication::setApplicationName("harbour-sailslack");

    // One fake team; ctest gives the test its own HOME and XDG folders
    QSettings settings;
    settings.clear();
    settings.setValue("app/lastVersion", APP_VERSION);
    settings.setValue("team/T1/accessToken", "fake-token");
    settings.setValue("team/T1/userId", "U1");
    settings.setValue("team/T1/teamId", "T1");
    settings.setValue("team/T1/teamName", "Test Team");
    settings.sync();

    // Nothing leaves the machine: every request goes to a closed local port
    QNetworkProxy::setApplicationProxy(QNetworkProxy(QNetworkProxy::HttpProxy, "127.0.0.1", 9));

    previousHandler = qInstallMessageHandler(collectWarnings);

    engine = new QQmlApplicationEngine(this);
    setupQml(engine);
    engine->load(QUrl("qrc:/qml/harbour-sailslack.qml"));
    QVERIFY(!engine->rootObjects().isEmpty());
    root = engine->rootObjects().first();
}

QVariant TestPages::evaluate(const QString& expression)
{
    QQmlExpression qmlExpression(qmlContext(root), root, expression);
    QVariant result = qmlExpression.evaluate();
    if (qmlExpression.hasError())
        qWarning() << "Expression failed:" << expression << qmlExpression.error().toString();
    return result;
}

void TestPages::teamList()
{
    QTRY_COMPARE_WITH_TIMEOUT(evaluate("app.pages.currentPage().title").toString(), QString("Sailslack"), timeout);
}

void TestPages::about()
{
    evaluate("app.pages.push('qrc:/qml/pages/About.qml')");
    QTRY_COMPARE_WITH_TIMEOUT(evaluate("app.pages.currentPage().title").toString(), QString("About"), timeout);

    evaluate("app.pages.pop()");
    QTRY_COMPARE_WITH_TIMEOUT(evaluate("app.pages.currentPage().title").toString(), QString("Sailslack"), timeout);
}

// "Sign into a Workspace" on the team list
void TestPages::signIn()
{
    evaluate("teamsModel.slackConfig.addNewTeam()");
    QTRY_COMPARE_WITH_TIMEOUT(evaluate("app.pages.currentPage().title").toString(), QString("Sign in with Slack"), timeout);

    evaluate("app.pages.pop()");
    QTRY_COMPARE_WITH_TIMEOUT(evaluate("app.pages.currentPage().title").toString(), QString("Sailslack"), timeout);
}

void TestPages::channelList()
{
    evaluate("app.pages.push('qrc:/qml/pages/ChannelList.qml', { slackClient: teamsModel.clientForTeam('T1') })");
    QTRY_COMPARE_WITH_TIMEOUT(evaluate("app.pages.currentPage().title").toString(), QString("Test Team"), timeout);
}

void TestPages::pages_data()
{
    QTest::addColumn<QString>("url");
    QTest::addColumn<QString>("properties");
    QTest::addColumn<QString>("title");

    const QString client = "slackClient: teamsModel.clientForTeam('T1')";
    QTest::newRow("open chat") << "pages/ChatSelect.qml" << client << "Open chat";
    QTest::newRow("join channel") << "pages/ChannelSelect.qml" << client << "Join channel";
    QTest::newRow("upload image") << "pages/FileSend.qml" << client + ", channelId: 'C1'" << "Upload image";
    QTest::newRow("leave channel") << "pages/GroupLeaveDialog.qml" << "name: 'secret'" << "Leave secret";
    QTest::newRow("select picture") << "components/platform/ImagePickerPL.qml" << "fileModel: fileModel" << "Select picture";
    QTest::newRow("sign in") << "components/app/LoginPage.qml" << "" << "Sign in with Slack";
}

// Opens the page and goes back; noUnexpectedWarnings() fails on its QML errors
void TestPages::pages()
{
    QFETCH(QString, url);
    QFETCH(QString, properties);
    QFETCH(QString, title);

    evaluate(QString("app.pages.push('qrc:/qml/%1', { %2 })").arg(url, properties));
    QTRY_COMPARE_WITH_TIMEOUT(evaluate("app.pages.currentPage().title").toString(), title, timeout);
    QTest::qWait(500);

    evaluate("app.pages.pop()");
    QTRY_COMPARE_WITH_TIMEOUT(evaluate("app.pages.currentPage().title").toString(), QString("Test Team"), timeout);
}

// A picture higher than the window must not push the Send button out of reach
void TestPages::tallPicture()
{
    const QString picture = QDir::tempPath() + "/sailslack-tall.png";
    QImage image(100, 1000, QImage::Format_RGB32);
    image.fill(Qt::red);
    QVERIFY(image.save(picture));

    evaluate("app.pages.push('qrc:/qml/pages/FileSend.qml', { slackClient: teamsModel.clientForTeam('T1'), channelId: 'C1' })");
    QTRY_COMPARE_WITH_TIMEOUT(evaluate("app.pages.currentPage().title").toString(), QString("Upload image"), timeout);
    evaluate(QString("app.pages.currentPage().selectedImage = '%1'").arg(picture));

    QQuickWindow* window = qobject_cast<QQuickWindow*>(root);
    QVERIFY(window);
    QQuickItem* send = nullptr;
    for (QQuickItem* item : root->findChildren<QQuickItem*>()) {
        if (item->isVisible() && item->property("text").toString() == "Send")
            send = item;
    }
    QVERIFY(send);
    // The picture is loaded when it pushes the button down
    QTRY_VERIFY_WITH_TIMEOUT(send->mapToScene(QPointF(0, 0)).y() > 250, timeout);
    QVERIFY(send->mapToScene(QPointF(0, send->height())).y() <= window->height());

    evaluate("app.pages.pop()");
    QTRY_COMPARE_WITH_TIMEOUT(evaluate("app.pages.currentPage().title").toString(), QString("Test Team"), timeout);
}

// The image picker shows the pictures of the user, also those in a subfolder such as that of the camera
void TestPages::pictures()
{
    const QString folder = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation) + "/camera";
    QVERIFY(QDir().mkpath(folder));
    QImage image(40, 30, QImage::Format_RGB32);
    image.fill(Qt::red);
    QVERIFY(image.save(folder + "/photo.png"));

    evaluate("app.pages.push('qrc:/qml/components/platform/ImagePickerPL.qml', { fileModel: fileModel })");
    QTRY_COMPARE_WITH_TIMEOUT(evaluate("app.pages.currentPage().title").toString(), QString("Select picture"), timeout);
    if (evaluate("app.pages.currentPage().view === undefined").toBool()) {
        evaluate("app.pages.pop()");
        QSKIP("This platform picks the image in another app");
    }
    QCOMPARE(evaluate("app.pages.currentPage().view.count").toInt(), 1);
    QTRY_VERIFY_WITH_TIMEOUT(evaluate("app.pages.currentPage().view.width > 100").toBool(), timeout);
    QTRY_VERIFY_WITH_TIMEOUT(evaluate("app.pages.currentPage().view.height > 100").toBool(), timeout);

    evaluate("app.pages.pop()");
    QTRY_COMPARE_WITH_TIMEOUT(evaluate("app.pages.currentPage().title").toString(), QString("Test Team"), timeout);
}

// The path of a tap on a notification
void TestPages::channelFromNotification()
{
    evaluate("app.activateChannel('T1', 'C1')");
    // The team is not loaded yet, so the loader page comes first; without network, report the end of the loading
    QTRY_COMPARE_WITH_TIMEOUT(evaluate("app.pages.currentPage().channelId").toString(), QString("C1"), timeout);
    evaluate("app.pages.currentPage().handleInitSuccess()");
    QTRY_VERIFY_WITH_TIMEOUT(evaluate("app.pages.currentPage().threadId !== undefined").toBool(), timeout);
    QTRY_COMPARE_WITH_TIMEOUT(evaluate("app.pages.currentPage().channelId").toString(), QString("C1"), timeout);
    // Let the page finish its transition and the requests fail
    QTest::qWait(2000);
}

// "Reply in thread" on a message that arrived while the channel was open
void TestPages::replyInThread()
{
    SlackClient* client = evaluate("teamsModel.clientForTeam('T1')").value<SlackClient*>();
    QVERIFY(client);
    client->handleStreamMessage(QJsonObject {
        { "type", "channel_joined" }, { "channel", QJsonObject { { "id", "C2" }, { "name", "general" } } } });

    // Messages are slow to draw in the emulator; a small window makes the test some minutes shorter
    QQuickWindow* window = qobject_cast<QQuickWindow*>(root);
    QVERIFY(window);
    const QSize size = window->size();
    window->resize(160, 160);

    FakeSlack slack;
    const QJsonObject first { { "type", "message" }, { "ts", "100.1" }, { "user", "U1" }, { "text", "first" } };
    const QJsonObject second { { "type", "message" }, { "channel", "C2" }, { "ts", "200.1" }, { "user", "U1" }, { "text", "second" } };
    slack.answers.insert("/conversations.history", { { "ok", true }, { "messages", QJsonArray { first } } });
    slack.answers.insert("/conversations.replies", { { "ok", true }, { "messages", QJsonArray { second } } });
    slack.answers.insert("/conversations.mark", { { "ok", true } });
    const QNetworkProxy proxy = QNetworkProxy::applicationProxy();
    const QString apiUrl = SlackClient::apiUrl;
    QNetworkProxy::setApplicationProxy(QNetworkProxy::NoProxy);
    SlackClient::apiUrl = slack.url();

    evaluate("app.pages.push('qrc:/qml/pages/Channel.qml', { slackClient: teamsModel.clientForTeam('T1'), channelId: 'C2' })");
    QTRY_COMPARE_WITH_TIMEOUT(evaluate("app.pages.currentPage().title").toString(), QString("general"), timeout);
    QTRY_COMPARE_WITH_TIMEOUT(evaluate("app.pages.currentPage().view.count").toInt(), 1, timeout);
    client->handleStreamMessage(second);
    QTRY_COMPARE_WITH_TIMEOUT(evaluate("app.pages.currentPage().view.count").toInt(), 2, timeout);
    QTRY_VERIFY_WITH_TIMEOUT(evaluate("!!app.pages.currentPage().view.itemAtIndex(1)").toBool(), timeout);

    evaluate("app.pages.currentPage().view.itemAtIndex(1).openThread('200.1')");
    QTRY_COMPARE_WITH_TIMEOUT(evaluate("app.pages.currentPage().title").toString(), QString("Thread in #general"), timeout);
    QCOMPARE(evaluate("app.pages.currentPage().thread.thread_ts").toString(), QString("200.1"));
    QTRY_COMPARE_WITH_TIMEOUT(evaluate("app.pages.currentPage().view.count").toInt(), 1, timeout);

    // The thread shows its replies, but not the other messages of the channel
    client->handleStreamMessage(
        QJsonObject { { "type", "message" }, { "channel", "C2" }, { "ts", "300.1" }, { "user", "U1" }, { "text", "channel" } });
    client->handleStreamMessage(QJsonObject { { "type", "message" }, { "channel", "C2" }, { "ts", "400.1" },
        { "thread_ts", "200.1" }, { "user", "U1" }, { "text", "reply" } });
    QCOMPARE(evaluate("app.pages.currentPage().view.count").toInt(), 2);

    evaluate("app.pages.pop()");
    QTRY_COMPARE_WITH_TIMEOUT(evaluate("app.pages.currentPage().title").toString(), QString("general"), timeout);
    QCOMPARE(evaluate("app.pages.currentPage().view.count").toInt(), 3);

    QNetworkProxy::setApplicationProxy(proxy);
    SlackClient::apiUrl = apiUrl;
    window->resize(size);
}

// A tap on the picture of a forwarded message opens it in full size, not the thumbnail
void TestPages::forwardedPicture()
{
    const QString folder = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
    const QString thumbnail = QUrl::fromLocalFile(folder + "/sailslack-thumbnail.png").toString();
    const QString picture = QUrl::fromLocalFile(folder + "/sailslack-picture.png").toString();
    QImage image(200, 200, QImage::Format_RGB32);
    image.fill(Qt::red);
    QVERIFY(image.save(QUrl(thumbnail).toLocalFile()));
    QVERIFY(image.save(QUrl(picture).toLocalFile()));

    const QJsonObject file { { "filetype", "png" }, { "title", "Picture" }, { "url_private", picture }, { "thumb_360", thumbnail },
        { "thumb_360_w", 200 }, { "thumb_360_h", 200 } };
    const QJsonObject attachment { { "is_share", true }, { "files", QJsonArray { file } } };
    SlackClient* client = new SlackClient("T1", engine);
    QSignalSpy messages(client, SIGNAL(messageReceived(QVariantMap, bool)));
    client->handleStreamMessage(QJsonObject { { "type", "message" }, { "channel", "C1" }, { "ts", "1.2" },
        { "user", "U1" }, { "attachments", QJsonArray { attachment } } });
    QCOMPARE(messages.size(), 1);

    // As in the message list: the attachment comes from a list model
    engine->rootContext()->setContextProperty("testMessage", messages.at(0).at(0).toMap());
    evaluate("(function() {"
             "var list = Qt.createQmlObject('import QtQuick 2.0; ListModel {}', app);"
             "list.append({ attachments: testMessage.attachments });"
             "var component = Qt.createComponent('qrc:/qml/pages/Attachment.qml');"
             "component.createObject(app.contentItem,"
             "    { z: 1000, width: 300, objectName: 'testAttachment', attachment: list.get(0).attachments.get(0) });"
             "})()");
    QQuickWindow* window = qobject_cast<QQuickWindow*>(root);
    QVERIFY(window);
    QQuickItem* item = root->findChild<QQuickItem*>("testAttachment");
    QVERIFY(item);
    QTRY_VERIFY_WITH_TIMEOUT(item->height() >= 200, timeout);

    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, item->mapToScene(QPointF(100, 120)).toPoint());
    QTRY_VERIFY_WITH_TIMEOUT(evaluate("app.pages.currentPage().model !== undefined").toBool(), timeout);
    QCOMPARE(evaluate("app.pages.currentPage().model.url").toString(), picture);
    delete item;
    QTest::qWait(1000);
}

void TestPages::noUnexpectedWarnings()
{
    // Known warnings; each new one fails the test
    const QList<QRegularExpression> known = {
        // The Amazfish platform components: Kirigami initialPage and pages, and the Kirigami StackPL
        QRegularExpression("Created graphical object was not placed in the graphics scene"),
        QRegularExpression("onInfoActiveChanged"),
        // Qt WorkerScript (MessageLoader.js) on Qt 6
        QRegularExpression("QObject::connect\\(QJSEngine, QtObject\\): invalid nullptr parameter"),
        // The fake channel C1 has no data, so channel.lastRead and channel.name are undefined
        QRegularExpression("MessageListView\\.qml:\\d+:\\d+: Unable to assign \\[undefined\\] to QString"),
        // uuitk, after activateChannel(): open, see the Sailslack notes
        QRegularExpression("Attempted to evaluate an expression in an invalid context"),
        // The test environment has no XDG_RUNTIME_DIR
        QRegularExpression("XDG_RUNTIME_DIR"),
        // Qt 5.15 and 6 deprecate onFoo in Connections; Sailfish OS has Qt 5.6, which lacks the new syntax
        QRegularExpression("Implicitly defined onFoo properties in Connections are deprecated"),
        // Nor does it call a function as a handler, the syntax that Qt 6 wants
        QRegularExpression("Injection of parameters into signal handlers is deprecated"),
        // The offscreen platform can't raise the window in app.activate()
        QRegularExpression("This plugin does not support raise\\(\\)"),
        // The test session has no push service and no content hub
        QRegularExpression("Postal .* failed"),
        QRegularExpression("Connectivity status failed"),
        QRegularExpression("The name com\\.lomiri\\.content\\.dbus\\.Service was not provided"),
        // Lomiri reports slow frames, which are normal under qemu or valgrind
        QRegularExpression("Last frame took \\d+ ms to render"),
    };

    QStringList unexpected;
    for (const QString& warning : warnings) {
        bool isKnown = false;
        for (const QRegularExpression& pattern : known) {
            if (pattern.match(warning).hasMatch())
                isKnown = true;
        }
        if (!isKnown)
            unexpected.append(warning);
    }
    QVERIFY2(unexpected.isEmpty(), qPrintable("Unexpected warnings:\n" + unexpected.join("\n")));
}

void TestPages::cleanupTestCase()
{
    delete engine;
    engine = nullptr;
    qInstallMessageHandler(previousHandler);
}

QTEST_MAIN(TestPages)
#include "tst_pages.moc"
