import QtQuick 2.0
import harbour.sailslack 1.0 as Slack
import "pages"
import "components"
import "components/platform"
import "pages/TeamList.js" as TeamList

ApplicationWindowPL {
    id: app

    property var rootPage: null
    // The Channel or Thread page that set the active window of its client
    property var activeWindowPage: null

    Slack.TeamsModel {
        id: teamsModel
        slackConfig: Slack.Config
    }

    StylerPL {
        id: styler
    }

    TruncationModes {
        id: truncModes
    }

    initialPage: Component {
        TeamList {
            id: teamListPage
            model: teamsModel
            Component.onCompleted: app.rootPage = teamListPage
        }
    }

    Component.onCompleted: {
        TeamList.init()
    }

    // The Kirigami page components translate their button texts with it
    function tr(message) {
        return qsTr(message)
    }

    function activateChannel(teamId, channelId) {
        console.log("Navigate to", teamId, channelId)

        var client = teamsModel.clientForTeam(teamId)
        if (!client) {
            console.warn("Failed to find client for team", teamId)
            return
        }

        if (client.initialized) {
            openChannel(client, channelId)
        } else {
            app.pages.push(Qt.resolvedUrl("pages/Loader.qml"), {"slackClient": client, "channelId": channelId})
        }
    }

    function openChannel(client, channelId) {
        if (app.pages.currentPage() !== rootPage) {
            app.pages.pop(rootPage)
            app.pages.completeAnimation()
        }
        app.pages.push(Qt.resolvedUrl("pages/ChannelList.qml"), {"slackClient": client}, true)
        activate()
        app.pages.push(Qt.resolvedUrl("pages/Channel.qml"), {"slackClient": client, "channelId": channelId})
    }
}
