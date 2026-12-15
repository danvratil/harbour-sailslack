import QtQuick 2.0
import "../components/platform"
import harbour.sailslack 1.0

DockedPanelPL {
    id: connectionPanel

    property Client slackClient

    height: content.height + styler.themePaddingLarge

    visible: slackClient.connectionStatus !== Client.Connected || !slackClient.networkAccessible

    Column {
        id: content
        width: parent.width - styler.themePaddingLarge * (app.screenLarge ? 4 : 2)
        anchors.centerIn: parent
        spacing: styler.themePaddingMedium

        Row {
            id: reconnectingMessage
            anchors.horizontalCenter: parent.horizontalCenter
            spacing: styler.themePaddingMedium

            BusyIndicatorSmallPL {
                running: reconnectingMessage.visible
                anchors.verticalCenter: parent.verticalCenter
            }

            LabelPL {
                visible: slackClient.connectionStatus === Client.Connecting
                text: qsTr("Reconnecting")
            }
        }

        LabelPL {
            id: disconnectedMessage
            visible: slackClient.connectionStatus === Client.Disconnected || !slackClient.networkAccessible
            anchors.horizontalCenter: parent.horizontalCenter
            text: slackClient.networkAccessible ? qsTr("Disconnected") : qsTr("No network connection")
        }

        ButtonPL {
            id: reconnectButton
            visible: slackClient.connectionStatus === Client.Disconnected && slackClient.networkAccessible
            anchors.horizontalCenter: parent.horizontalCenter
            text: qsTr("Reconnect")
            onClicked: {
                slackClient.reconnect()
            }
        }
    }
}
