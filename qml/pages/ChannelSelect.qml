import QtQuick 2.2
import "../components/app"
import "../components/platform"
import harbour.sailslack 1.0
import "Channel.js" as Channel

PageListPL {
    id: page

    property Client slackClient
    property string searchText: ""

    title: qsTr("Join channel")

    placeholderEnabled: channelListModel.count === 0
    placeholderText: qsTr("No available channels")

    // Prevent losing focus from search field
    currentIndex: -1

    headerExtra: Component {
        SearchFieldPL {
            id: searchField
            width: parent.width
            focus: true
            placeholderText: qsTr("Search")

            onTextChanged: {
                page.searchText = text
                channelListModel.update()
            }
        }
    }

    model: ListModel {
        id: channelListModel

        property var available: slackClient.getChannels().filter(Channel.isJoinableChannel)

        Component.onCompleted: update()

        function matchesSearch(channel) {
            return page.searchText === "" || channel.name.toLowerCase().indexOf(page.searchText.toLowerCase()) >= 0
        }

        function update() {
            var channels = available.filter(matchesSearch)
            channels.sort(Channel.compareByName)

            clear()
            channels.forEach(function(c) {
                append(c)
            })
        }
    }

    delegate: ListItemPL {
        id: delegate
        contentHeight: row.height + styler.themePaddingLarge
        property color textColor: delegate.highlighted ? styler.themeSecondaryHighlightColor : styler.themeSecondaryColor

        Row {
            id: row
            width: parent.width - styler.themePaddingLarge * (app.screenLarge ? 4 : 2)
            anchors.verticalCenter: parent.verticalCenter
            x: styler.themePaddingLarge * (app.screenLarge ? 2 : 1)
            spacing: styler.themePaddingMedium

            ChannelIcon {
                id: icon
                kind: Channel.getIcon(model)
                color: textColor
                anchors.verticalCenter: parent.verticalCenter
            }

            LabelPL {
                width: parent.width - icon.width - styler.themePaddingMedium
                wrapMode: Text.Wrap
                anchors.verticalCenter: parent.verticalCenter
                font.pixelSize: styler.themeFontSizeMedium
                text: model.name
                color: textColor
            }
        }

        onClicked: {
            slackClient.joinChannel(model.id)
            app.pages.replace(Qt.resolvedUrl("Channel.qml"), {"slackClient": slackClient, "channelId": model.id})
        }
    }

    ConnectionPanel {
        slackClient: page.slackClient
    }
}
