#include <QtTest>

#include "storage.h"

class TestStorage : public QObject {
    Q_OBJECT

private slots:
    void channelMessages();
    void threadMessages();
    void clear();
};

static QVariantMap message(const QString& timestamp, const QString& thread = QString())
{
    QVariantMap data { { "timestamp", timestamp } };
    if (!thread.isEmpty())
        data.insert("thread_ts", thread);
    return data;
}

static QStringList timestamps(const QVariantList& messages)
{
    QStringList result;
    for (const QVariant& item : messages)
        result.append(item.toMap().value("timestamp").toString());
    return result;
}

void TestStorage::channelMessages()
{
    Storage storage;
    QVERIFY(!storage.channelMessagesExist("C1"));
    storage.setChannelMessages("C1", { message("3"), message("4") });
    storage.prependChannelMessages("C1", { message("1"), message("2") });
    QVERIFY(storage.channelMessagesExist("C1"));
    QCOMPARE(timestamps(storage.channelMessages("C1")), QStringList({ "1", "2", "3", "4" }));
}

// A reply goes to its thread, in the order of the timestamps, and not to the channel
void TestStorage::threadMessages()
{
    Storage storage;
    storage.setChannelMessages("C1", { message("1", "1") });
    storage.appendChannelMessage("C1", message("2", "1"));
    storage.appendChannelMessage("C1", message("3", "1"));
    QCOMPARE(timestamps(storage.channelMessages("C1")), QStringList("1"));
    QCOMPARE(timestamps(storage.threadMessages("1")), QStringList({ "1", "2", "3" }));
    QCOMPARE(storage.thread("1").value("timestamp").toString(), QString("1"));
}

void TestStorage::clear()
{
    Storage storage;
    storage.saveUser({ { "id", "U1" } });
    storage.saveChannel({ { "id", "C1" } });
    storage.setChannelMessages("C1", { message("1") });
    storage.clear();
    QVERIFY(storage.users().isEmpty());
    QVERIFY(storage.channels().isEmpty());
    QVERIFY(!storage.channelMessagesExist("C1"));
}

QTEST_GUILESS_MAIN(TestStorage)
#include "tst_storage.moc"
