import QtQuick 2.0
import "../components/platform"
import harbour.sailslack 1.0

MessageListView {
    id: page

    pageMenuBottom: PageMenuBottomPL {
        id: bottomMenu

        PageMenuItemPL {
            text: qsTr("Upload image")
            onClicked: {
                app.pages.push(Qt.resolvedUrl("FileSend.qml"), { "slackClient": page.slackClient, "channelId": page.channelId})
            }
        }
    }

    Component.onCompleted: {
        page.channel = slackClient.getChannel(page.channelId)
    }
}
