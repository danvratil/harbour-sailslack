import QtQuick 2.2
import harbour.sailslack 1.0
import "../components/platform"

PageEmptyPL {
    id: page

    property var slackClient

    property bool appActive: Qt.application.state === Qt.ApplicationActive

    onAppActiveChanged: {
        slackClient.setAppActive(appActive)
    }

    ChannelListView {
        id: listView
        anchors.fill: parent
        slackClient: page.slackClient

        PageMenuPL {
            id: topMenu

            PageMenuItemPL {
                text: qsTr("Open chat")
                onClicked: {
                    app.pages.push(Qt.resolvedUrl("ChatSelect.qml"), { "slackClient": page.slackClient })
                }
            }
            PageMenuItemPL {
                text: qsTr("Join channel")
                onClicked: {
                    app.pages.push(Qt.resolvedUrl("ChannelSelect.qml"), { "slackClient": page.slackClient })
                }
            }
        }
    }

    ConnectionPanel {
        slackClient: page.slackClient
    }
}
