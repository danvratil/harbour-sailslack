#include <QtTest>

#include <QJsonDocument>
#include <QJsonObject>

#include "requestutils.h"

class TestRequestUtils : public QObject {
    Q_OBJECT

private slots:
    void isError_data();
    void isError();
    void nextCursor();
};

void TestRequestUtils::isError_data()
{
    QTest::addColumn<QByteArray>("json");
    QTest::addColumn<bool>("expected");

    QTest::newRow("empty") << QByteArray("{}") << true;
    QTest::newRow("ok") << QByteArray("{\"ok\": true}") << false;
    QTest::newRow("not ok") << QByteArray("{\"ok\": false, \"error\": \"invalid_auth\"}") << true;
    QTest::newRow("no ok field") << QByteArray("{\"channels\": []}") << true;
}

void TestRequestUtils::isError()
{
    QFETCH(QByteArray, json);
    QFETCH(bool, expected);

    QCOMPARE(Request::isError(QJsonDocument::fromJson(json).object()), expected);
}

void TestRequestUtils::nextCursor()
{
    QJsonObject withCursor = QJsonDocument::fromJson("{\"ok\": true, \"response_metadata\": {\"next_cursor\": \"abc\"}}").object();
    QCOMPARE(Request::nextCursor(withCursor), QString("abc"));

    QJsonObject lastPage = QJsonDocument::fromJson("{\"ok\": true, \"response_metadata\": {\"next_cursor\": \"\"}}").object();
    QVERIFY(Request::nextCursor(lastPage).isEmpty());

    QVERIFY(Request::nextCursor(QJsonObject()).isEmpty());
}

QTEST_GUILESS_MAIN(TestRequestUtils)
#include "tst_requestutils.moc"
