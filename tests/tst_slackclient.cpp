#include "fakeslack.h"
#include "slackclient.h"
#include <QJsonArray>
#include <QUrlQuery>
#include <QtTest>

class TestSlackClient : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void cleanup();
    void postMessage();
    void postImage();
    void postImageFails_data();
    void postImageFails();

private:
    FakeSlack* slack = nullptr;
    SlackClient* client = nullptr;
    QTemporaryFile picture;
};

// The form fields as a server reads them
static QString field(const QByteArray& body, const QString& name)
{
    QByteArray form = body;
    form.replace('+', ' ');
    return QUrlQuery(QString::fromUtf8(form)).queryItemValue(name, QUrl::FullyDecoded);
}

void TestSlackClient::initTestCase()
{
    QCoreApplication::setOrganizationName("harbour-sailslack");
    QCoreApplication::setApplicationName("harbour-sailslack");
    QSettings().setValue("team/T1/accessToken", "fake-token");

    picture.setFileTemplate(QDir::tempPath() + "/picture-XXXXXX.png");
    QVERIFY(picture.open());
    picture.write("picture data");
    QVERIFY(picture.flush());
}

void TestSlackClient::init()
{
    slack = new FakeSlack(this);
    QVERIFY(slack->isListening());
    SlackClient::apiUrl = slack->url();
    client = new SlackClient("T1", this);
}

void TestSlackClient::cleanup()
{
    delete client;
    delete slack;
}

void TestSlackClient::postMessage()
{
    client->postMessage("C1", "1.1", "1+1 = 100%41 & more");
    QTRY_COMPARE(slack->requests.size(), 1);
    QCOMPARE(slack->requests.at(0).path, QString("/chat.postMessage"));
    QCOMPARE(field(slack->requests.at(0).body, "text"), QString("1+1 = 100%41 &amp; more"));
    QCOMPARE(field(slack->requests.at(0).body, "thread_ts"), QString("1.1"));
}

void TestSlackClient::postImage()
{
    slack->answers.insert("/files.getUploadURLExternal",
        { { "ok", true }, { "upload_url", slack->url() + "upload/v1/ABC" }, { "file_id", "F1" } });
    slack->answers.insert("/upload/v1/ABC", {});
    slack->answers.insert("/files.completeUploadExternal", { { "ok", true } });
    QSignalSpy success(client, SIGNAL(postImageSuccess()));
    QSignalSpy fail(client, SIGNAL(postImageFail()));

    client->postImage("C1", picture.fileName(), "Cats & dogs", "1+1");
    QTRY_COMPARE(success.size(), 1);
    QCOMPARE(fail.size(), 0);
    QCOMPARE(slack->requests.size(), 3);

    const QByteArray start = slack->requests.at(0).body;
    QCOMPARE(slack->requests.at(0).path, QString("/files.getUploadURLExternal"));
    QCOMPARE(field(start, "filename"), QFileInfo(picture.fileName()).fileName());
    QCOMPARE(field(start, "length"), QString("12"));

    QCOMPARE(slack->requests.at(1).path, QString("/upload/v1/ABC"));
    QCOMPARE(slack->requests.at(1).body, QByteArray("picture data"));
    QVERIFY(!slack->requests.at(1).headers.contains("fake-token"));

    const QByteArray end = slack->requests.at(2).body;
    QCOMPARE(slack->requests.at(2).path, QString("/files.completeUploadExternal"));
    QCOMPARE(field(end, "channel_id"), QString("C1"));
    QCOMPARE(field(end, "initial_comment"), QString("1+1"));
    const QJsonObject file = QJsonDocument::fromJson(field(end, "files").toUtf8()).array().at(0).toObject();
    QCOMPARE(file, (QJsonObject { { "id", "F1" }, { "title", "Cats & dogs" } }));
}

// Each step can fail, and the page must hear about it
void TestSlackClient::postImageFails_data()
{
    QTest::addColumn<int>("step");
    QTest::newRow("no upload address") << 1;
    QTest::newRow("upload") << 2;
    QTest::newRow("sharing") << 3;
    QTest::newRow("file not readable") << 0;
}

void TestSlackClient::postImageFails()
{
    QFETCH(int, step);
    if (step > 1)
        slack->answers.insert("/files.getUploadURLExternal",
            { { "ok", true }, { "upload_url", slack->url() + "upload" }, { "file_id", "F1" } });
    if (step > 2)
        slack->answers.insert("/upload", {});
    slack->answers.insert("/files.completeUploadExternal", { { "ok", false }, { "error", "not_in_channel" } });
    QSignalSpy success(client, SIGNAL(postImageSuccess()));
    QSignalSpy fail(client, SIGNAL(postImageFail()));

    client->postImage("C1", step ? picture.fileName() : QString("/no/such/file.png"), QString(), QString());
    QTRY_COMPARE(fail.size(), 1);
    QCOMPARE(success.size(), 0);
    QCOMPARE(slack->requests.size(), step);
}

QTEST_GUILESS_MAIN(TestSlackClient)
#include "tst_slackclient.moc"
