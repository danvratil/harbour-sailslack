import QtQuick 2.0
import "../components/platform"
import harbour.sailslack 1.0

PageEmptyPL {
    id: page

    property Client slackClient

    property string channelId
    property variant channel
    property string threadId
    property variant thread
    property bool initialized: false

    Item {
        anchors.fill: parent

        BusyIndicatorPL {
            id: loader
            visible: true
            running: visible
        }

        MessageListView {
            id: listView
            thread: page.thread
            channel: page.channel
            anchors.fill: parent
            slackClient: page.slackClient

            onLoadCompleted: {
                loader.visible = false
            }

            onLoadStarted: {
                loader.visible = true
            }
        }
    }

    ConnectionPanel {
        slackClient: page.slackClient
    }

    Component.onCompleted: {
        page.channel = slackClient.getChannel(page.channelId)
        page.thread = slackClient.getThread(page.threadId)
    }

    onPageStatusActive: {
        app.activeWindowPage = page
        slackClient.setActiveWindow(page.threadId)

        if (!initialized) {
            initialized = true
            listView.loadMessages()
        }
    }

    onPageStatusInactive: {
        // The next page may have set its active window already
        if (app.activeWindowPage === page) {
            app.activeWindowPage = null
            slackClient.setActiveWindow("")
        }
        listView.markLatest()
    }
}
