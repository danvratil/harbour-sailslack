import QtQuick 2.0
import harbour.sailslack 1.0 as Slack
import "../components/platform"

import "TeamList.js" as TeamList

PageListPL {
    id: page

    title: qsTr("Sailslack")

    pageMenu: PageMenuPL {
        PageMenuItemPL {
            text: qsTr("About")
            onClicked: {
                app.pages.push(Qt.resolvedUrl("About.qml"))
            }
        }

        PageMenuItemPL {
            text: qsTr("Sign into a Workspace")

            onClicked: {
                Slack.Config.addNewTeam()
            }
        }
    }

    RemorsePopupPL {
        id: remorse
    }

    delegate: ListItemPL {
        id: delegate
        contentHeight: styler.themeItemSizeSmall

        property color infoColor: delegate.highlighted ? styler.themeSecondaryHighlightColor : styler.themeSecondaryColor
        property color textColor: delegate.highlighted ? styler.themeHighlightColor : styler.themePrimaryColor
        property color currentColor: model.client.unreadCount > 0 ? textColor : infoColor

        menu: ContextMenuPL {
            ContextMenuItemPL {
                iconName: styler.iconDelete
                text: qsTr("Logout from this Workspace")
                onClicked: {
                    var uuid = model.uuid
                    remorse.execute(qsTr("Logging out"), function() {
                        Slack.Config.removeTeam(uuid)
                    })
                }
            }
        }

        Row {
            id: row
            width: parent.width - styler.themePaddingLarge * (app.screenLarge ? 4 : 2)
            anchors.verticalCenter: parent.verticalCenter
            x: styler.themePaddingLarge * (app.screenLarge ? 2 : 1)
            spacing: styler.themePaddingMedium

            Image {
                id: icon
                //source: "image://theme/" + Team.getIcon(model) + "?" + (delegate.highlighted ? currentColor : Channel.getIconColor(model, currentColor))
                anchors.verticalCenter: parent.verticalCenter
            }

            LabelPL {
                width: parent.width - icon.width - styler.themePaddingMedium - statusIcon.width
                wrapMode: Text.Wrap
                anchors.verticalCenter: parent.verticalCenter
                font.pixelSize: styler.themeFontSizeMedium
                font.bold: model.client.unreadCount > 0
                text: model.client.config.teamName
                color: currentColor
            }

            Rectangle {
                id: statusIcon
                width: 20
                height: width
                anchors.verticalCenter: parent.verticalCenter
                radius: width / 2
                color: switch (model.client.connectionStatus) {
                       case Slack.Client.Connected: return "green"
                       case Slack.Client.Connecting: return "yellow"
                       case Slack.Client.Disconnected: return "red"
                       }
                Behavior on color {
                    ColorAnimation {
                        duration: 200
                    }
                }
            }
        }
        onClicked: {
            console.log("Opening team " + model.client.config.teamName)
            if (model.client.initialized) {
                app.pages.push(Qt.resolvedUrl("ChannelList.qml"), {"slackClient": model.client})
            } else {
                app.pages.push(Qt.resolvedUrl("Loader.qml"), {"slackClient": model.client})
            }
        }
    }
}
