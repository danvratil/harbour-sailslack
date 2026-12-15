import QtQuick 2.0
import harbour.sailslack 1.0

MessageListView {
    id: page

    Component.onCompleted: {
        page.channel = slackClient.getChannel(page.channelId)
        page.thread = slackClient.getThread(page.threadId)
    }
}
