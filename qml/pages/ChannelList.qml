import QtQuick 2.2
import harbour.sailslack 1.0
import "../components/app"
import "../components/platform"

import "ChannelList.js" as ChannelList
import "Channel.js" as Channel

PageViewPL {
    id: page

    property Client slackClient

    property bool appActive: Qt.application.state === Qt.ApplicationActive

    onAppActiveChanged: {
        slackClient.setAppActive(appActive)
    }

    title: slackClient === null ? "" : slackClient.config.teamName

    pageMenu: PageMenuPL {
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

    view.spacing: styler.themePaddingMedium

    view.model: ListModel {
        id: channelListModel
    }

    view.section.property: "section"
    view.section.criteria: ViewSection.FullString
    view.section.delegate: SectionHeaderPL {
        text: getSectionName(section)
    }

    view.delegate: ListItemPL {
        id: delegate
        contentHeight: row.height + styler.themePaddingLarge
        property color infoColor: delegate.highlighted ? styler.themeSecondaryHighlightColor : styler.themeSecondaryColor
        property color textColor: delegate.highlighted ? styler.themeHighlightColor : styler.themePrimaryColor
        property color currentColor: model.unreadCount > 0 ? textColor : infoColor

        Row {
            id: row
            width: parent.width - styler.themePaddingLarge * (app.screenLarge ? 4 : 2)
            anchors.verticalCenter: parent.verticalCenter
            x: styler.themePaddingLarge * (app.screenLarge ? 2 : 1)
            spacing: styler.themePaddingMedium

            ChannelIcon {
                id: icon
                kind: Channel.getIcon(model)
                color: currentColor
                presence: delegate.highlighted ? "" : (model.presence || "")
                anchors.verticalCenter: parent.verticalCenter
            }

            LabelPL {
                width: parent.width - icon.width - styler.themePaddingMedium
                wrapMode: Text.Wrap
                anchors.verticalCenter: parent.verticalCenter
                font.pixelSize: styler.themeFontSizeMedium
                font.bold: model.unreadCount > 0
                text: model.name
                color: currentColor
            }
        }

        onClicked: {
            app.pages.push(Qt.resolvedUrl("Channel.qml"), {"slackClient": slackClient, "channelId": model.id})
        }

        menu: ContextMenuPL {
            enabled: model.category === "channel" || model.type === "im"

            ContextMenuItemPL {
                iconName: styler.iconDelete
                text: model.category === "channel" ? qsTr("Leave") : qsTr("Close")
                onClicked: {
                    switch (model.type) {
                        case "channel":
                            slackClient.leaveChannel(model.id)
                            break

                        case "group":
                            var dialog = app.pages.push(Qt.resolvedUrl("GroupLeaveDialog.qml"), {"name": model.name})
                            dialog.accepted.connect(function() {
                                slackClient.leaveGroup(model.id)
                            })
                            break

                        case "im":
                            slackClient.closeChat(model.id)
                    }
                }
            }
        }
    }

    ConnectionPanel {
        slackClient: page.slackClient
    }

    Component.onCompleted: {
        ChannelList.init(slackClient)
    }

    Component.onDestruction: {
        ChannelList.disconnect(slackClient)
    }

    function getSectionName(section) {
        switch (section) {
            case "unread":
                return qsTr("Unread");
            case "starred":
                return qsTr("Starred")

            case "channel":
                return qsTr("Channels")

            case "chat":
                return qsTr("Direct messages")
        }
    }
}
