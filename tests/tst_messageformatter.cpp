#include <QtTest>

#include "messageformatter.h"
#include "storage.h"

class TestMessageFormatter : public QObject {
    Q_OBJECT

private slots:
    void userInfo();
    void channelInfo();
    void links_data();
    void links();
    void markdown_data();
    void markdown();
    void targetInfo_data();
    void targetInfo();
    void specialCharacters();
    void emoji();
};

void TestMessageFormatter::userInfo()
{
    Storage storage;
    storage.saveUser({ { "id", "U1" }, { "name", "alice" } });
    MessageFormatter formatter(storage);

    QString message = "Hi <@U1> and <@U1|bob>, not <@U2>";
    formatter.replaceUserInfo(message);
    QCOMPARE(message, QString("Hi <a href=\"sailslack://user/U1\">@alice</a> and "
                              "<a href=\"sailslack://user/U1\">@alice</a>, not <@U2>"));
}

void TestMessageFormatter::channelInfo()
{
    Storage storage;
    storage.saveChannel({ { "id", "C1" }, { "name", "general" } });
    MessageFormatter formatter(storage);

    QString message = "See <#C1|old-name>";
    formatter.replaceChannelInfo(message);
    QCOMPARE(message, QString("See <a href=\"sailslack://channel/C1\">#general</a>"));
}

void TestMessageFormatter::links_data()
{
    QTest::addColumn<QString>("message");
    QTest::addColumn<QString>("expected");

    QTest::newRow("label") << "<http://example.org|site>" << "<a href=\"http://example.org\">site</a>";
    QTest::newRow("plain") << "<https://example.org>" << "<a href=\"https://example.org\">https://example.org</a>";
    QTest::newRow("mailto") << "<mailto:a@example.org|a>" << "<a href=\"mailto:a@example.org\">a</a>";
}

void TestMessageFormatter::links()
{
    QFETCH(QString, message);
    QFETCH(QString, expected);

    Storage storage;
    MessageFormatter formatter(storage);
    formatter.replaceLinks(message);
    QCOMPARE(message, expected);
}

void TestMessageFormatter::markdown_data()
{
    QTest::addColumn<QString>("message");
    QTest::addColumn<QString>("expected");

    QTest::newRow("italic") << "an _italic_ word" << "an <i>italic</i> word";
    QTest::newRow("bold") << "*bold*." << "<b>bold</b>.";
    QTest::newRow("strike") << "~gone~" << "<s>gone</s>";
    QTest::newRow("code") << "run `make`!" << "run <code>make</code>!";
    QTest::newRow("code block") << "```int a;```" << "<br/><code>int a;</code><br/>";
    QTest::newRow("new line") << "a\nb" << "a<br/>b";
    QTest::newRow("snake_case untouched") << "snake_case_name" << "snake_case_name";
}

void TestMessageFormatter::markdown()
{
    QFETCH(QString, message);
    QFETCH(QString, expected);

    Storage storage;
    MessageFormatter formatter(storage);
    formatter.replaceMarkdown(message);
    QCOMPARE(message, expected);
}

void TestMessageFormatter::targetInfo_data()
{
    QTest::addColumn<QString>("message");
    QTest::addColumn<QString>("expected");

    QTest::newRow("here") << "<!here>" << "<a href=\"sailslack://target/here\">@here</a>";
    QTest::newRow("label") << "<!channel|@channel>" << "<a href=\"sailslack://target/channel\">@channel</a>";
}

void TestMessageFormatter::targetInfo()
{
    QFETCH(QString, message);
    QFETCH(QString, expected);

    Storage storage;
    MessageFormatter formatter(storage);
    formatter.replaceTargetInfo(message);
    QCOMPARE(message, expected);
}

void TestMessageFormatter::specialCharacters()
{
    Storage storage;
    MessageFormatter formatter(storage);

    QString message = "&lt;b&gt; &amp; c";
    formatter.replaceSpecialCharacters(message);
    QCOMPARE(message, QString("<b> & c"));
}

void TestMessageFormatter::emoji()
{
    Storage storage;
    MessageFormatter formatter(storage);

    QString message = "Hello :smile: and :no-such-emoji:";
    formatter.replaceEmoji(message);
    QCOMPARE(message, QString("Hello <img src=\"https://a.slack-edge.com/production-standard-emoji-assets/10.2/"
                              "google-large/1f604.png\" alt=\"smile\" align=\"bottom\" width=\"64\" height=\"64\" />"
                              " and :no-such-emoji:"));
}

QTEST_GUILESS_MAIN(TestMessageFormatter)
#include "tst_messageformatter.moc"
