#include <QtTest>

#include <QSettings>

#include "slackconfig.h"
#include "teamsmodel.h"

class TestTeamsModel : public QObject {
    Q_OBJECT

private slots:
    void init();
    void addTeam();
    void removeTeam();
    void teamsFromSettings();
};

void TestTeamsModel::init()
{
    QCoreApplication::setOrganizationName("harbour-sailslack");
    QCoreApplication::setApplicationName("harbour-sailslack");
    QSettings().clear();
}

// A notification looks up the team by its id, also right after the sign-in
void TestTeamsModel::addTeam()
{
    TeamsModel model;
    SlackClient* client = model.addTeam("U1", "T1", "Test Team", "fake-token");
    QCOMPARE(model.rowCount(), 1);
    QCOMPARE(client->getTeam(), QString("T1"));
    QCOMPARE(model.clientForTeam("T1"), client);
    QCOMPARE(model.data(model.index(0), TeamsModel::UuidRole).toString(), QString("T1"));
    QVERIFY(!model.clientForTeam("T2"));
}

void TestTeamsModel::removeTeam()
{
    TeamsModel model;
    model.addTeam("U1", "T1", "Test Team", "fake-token");
    model.addTeam("U2", "T2", "Other Team", "fake-token");
    model.removeTeam("T1");
    QCOMPARE(model.rowCount(), 1);
    QVERIFY(!model.clientForTeam("T1"));
    QVERIFY(model.clientForTeam("T2"));
}

void TestTeamsModel::teamsFromSettings()
{
    {
        TeamsModel model;
        model.addTeam("U1", "T1", "Test Team", "fake-token");
    }

    SlackConfig config;
    QCOMPARE(config.getTeams(), QStringList("T1"));
    TeamsModel model;
    model.setSlackConfig(&config);
    QVERIFY(model.clientForTeam("T1"));
    QCOMPARE(model.clientForTeam("T1")->getConfig()->getTeamName(), QString("Test Team"));

    config.removeTeam("T1");
    QCOMPARE(SlackConfig().getTeams(), QStringList());
}

QTEST_GUILESS_MAIN(TestTeamsModel)
#include "tst_teamsmodel.moc"
