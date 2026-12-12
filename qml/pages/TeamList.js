.import harbour.sailslack 1.0 as Slack

function init() {
    Slack.Config.onTeamAdded.connect(handleTeamAdded)
    Slack.Config.onTeamRemoved.connect(handleTeamRemoved)
}

function handleTeamAdded(team) {
    var page = app.pages.push(Qt.resolvedUrl("../components/platform/LoginPagePL.qml"));
    page.onLoginSuccess.connect(function(userId, teamId, teamName, accessToken) {
        var client = teamsModel.addTeam(userId, teamId, teamName, accessToken)
        app.pages.replace(Qt.resolvedUrl("Loader.qml"), {"slackClient": client})
    })
}

function handleTeamRemoved(team) {
    teamsModel.removeTeam(team)
}
