import QtQuick 2.0
import "../components/platform"
import harbour.sailslack 1.0

// The page of a channel and of a thread: Channel.qml and Thread.qml
PageViewPL {
    property alias atBottom: page.view.atYEnd
    property string channelId
    property variant channel
    property string threadId
    property variant thread
    property bool initialized: false

    property Client slackClient

    property bool appActive: Qt.application.state === Qt.ApplicationActive
    property bool inputEnabled: false
    property bool hasMoreMessages: false
    property bool loading: false
    property bool canLoadMore: hasMoreMessages && !loading
    // TODO update this based on scroll
    property string furthestRead: ""
    property string currentLastRead: channel.lastRead

    // C++-ify this
    function timestampToIndex(timestamp) {
        // TODO: better than linear search for message to be updated
        for (var i = 0; i < messageListModel.count; i++) {
            if (messageListModel.get(i).timestamp === timestamp) {
                return i
            }
        }
        return -1
    }

    function setLastRead(timestamp) {
        console.log("Setting lastRead to", timestamp)

        slackClient.markChannel(page.channelId, timestamp)

        currentLastRead = channel.lastRead = timestamp
        if (messageListModel.count) {
            furthestRead = messageListModel.get(messageListModel.count - 1).timestamp
        }
        readTimer.restart()
    }

    signal loadCompleted()
    signal loadStarted()

    onLoadCompleted: busy.visible = false
    onLoadStarted: busy.visible = true

    id: page
    title: thread ? qsTr("Thread in #%1").arg(channel.name) : channel.name
    view.spacing: styler.themePaddingLarge
    view.currentIndex: -1

    pageMenu: PageMenuPL {
        enabled: channel.type === "im"
        PageMenuItemPL {
            text: qsTr("User Details")
            onClicked: {
                app.pages.push(Qt.resolvedUrl("UserView.qml"), {"slackClient": slackClient, "userId": channel.userId})
            }
        }
    }

    BusyIndicatorPL {
        id: busy
        anchors.centerIn: parent
        visible: true
        running: visible
    }

    BusyIndicatorSmallPL {
        visible: loading && hasMoreMessages
        running: visible
        anchors.topMargin: styler.themePaddingLarge
        anchors.top: parent.top
        anchors.horizontalCenter: parent.horizontalCenter
    }

    ConnectionPanel {
        slackClient: page.slackClient
    }

    Timer {
        id: readTimer
        interval: 5000
        triggeredOnStart: false
        running: false
        repeat: false
        onTriggered: {
            markLatest()
        }
    }

    WorkerScript {
        id: loader
        source: "MessageLoader.js"

        onMessage: {
            if (messageObject.op === 'replace') {
                var unreadIndex = timestampToIndex(channel.lastRead);
                if (unreadIndex > -1) {
                    page.view.positionViewAtIndex(unreadIndex, ListView.Center)
                }
                inputEnabled = true
                loading = false
                loadCompleted()

                if (messageListModel.count) {
                    furthestRead = messageListModel.get(messageListModel.count - 1).timestamp
                    readTimer.restart()
                }
            }
            else if (messageObject.op === 'prepend') {
                loading = false
            }
        }
    }

    view.model: ListModel {
        id: messageListModel
    }

    view.delegate: MessageListItem {
        slackClient: page.slackClient
        isUnread: timestamp > currentLastRead
        onClicked: {
            if (reply_count > 0 && !thread) {
                showThread(thread_ts)
            }
        }
        onOpenThread: {
            if (slackClient.createThread(channel.id, threadId, messageListModel.get(index))) {
                showThread(threadId)
            }
        }
        onMarkUnread: {
            if (index > 0) {
                var firstUnreadMessage = messageListModel.get(index - 1);
                setLastRead(firstUnreadMessage.timestamp);
            } else {
                setLastRead("0000000000.000000")
            }
        }
    }

    view.section.property: "timegroup"
    view.section.criteria: ViewSection.FullString
    view.section.delegate: SectionHeaderPL {
        text: section
    }

    view.footer: MessageInput {
        visible: inputEnabled
        rightInset: page.scrollBarWidth
        placeholder: (thread ? qsTr("Message thread in %1%2") : qsTr("Message %1%2")).arg("#").arg(channel.name)
        onSendMessage: {
            var threadId = thread && thread.thread_ts;
            slackClient.postMessage(channel.id, threadId || "", content)
        }
    }

    onAppActiveChanged: {
        if (appActive && atBottom && messageListModel.count) {
            furthestRead = messageListModel.get(messageListModel.count - 1).timestamp
            readTimer.restart()
        }
    }

    Connections {
        target: page.view

        onContentYChanged: {
            var view = page.view
            var y = (view.contentY - view.originY) * (view.height / view.contentHeight)

            if (canLoadMore && y < app.screenHeight / 3) {
                loadHistory()
            }
        }

        // keep the input in sight when the keyboard makes the list shorter
        onHeightChanged: {
            if (page.view.footerItem && page.view.footerItem.inputFocus)
                page.view.positionViewAtEnd()
        }

        onMovementEnded: {
            if (atBottom && messageListModel.count) {
                furthestRead = messageListModel.get(messageListModel.count - 1).timestamp
                readTimer.restart()
            }
        }
    }

    onPageStatusActive: {
        app.activeWindowPage = page
        slackClient.setActiveWindow(threadId ? threadId : channelId)

        if (!initialized) {
            initialized = true
            loadMessages()
        }
    }

    onPageStatusInactive: {
        // The next page may have set its active window already
        if (app.activeWindowPage === page) {
            app.activeWindowPage = null
            slackClient.setActiveWindow("")
        }
        if (threadId) {
            markLatest()
        }
    }

    Component.onCompleted: {
        if (slackClient) {
            slackClient.onInitSuccess.connect(handleReload)
            slackClient.onLoadMessagesSuccess.connect(handleLoadSuccess)
            slackClient.onLoadHistorySuccess.connect(handleHistorySuccess)
            slackClient.onMessageReceived.connect(handleMessageReceived)
        }
    }

    Component.onDestruction: {
        slackClient.onInitSuccess.disconnect(handleReload)
        slackClient.onLoadMessagesSuccess.disconnect(handleLoadSuccess)
        slackClient.onLoadHistorySuccess.disconnect(handleHistorySuccess)
        slackClient.onMessageReceived.disconnect(handleMessageReceived)
    }

    function showThread(threadId) {
        app.pages.push(Qt.resolvedUrl("Thread.qml"), {"slackClient": slackClient, "channelId": channel.id, "threadId": threadId});
    }

    function markLatest() {
        if (furthestRead != "") {
            setLastRead(furthestRead)
            furthestRead = ""
        }
    }

    function handleReload() {
        inputEnabled = false
        loadStarted()
        loadMessages()
    }

    function loadMessages() {
        if (thread && thread.thread_ts) {
            if (!thread.transient) {
                loading = true
                slackClient.loadThreadMessages(thread.thread_ts, channel.id);
            } else {
                loading = false;
                var messages =[thread];
                loader.sendMessage({
                    op: 'replace',
                    model: messageListModel,
                    messages: messages
                })

            }
        } else {
            loading = true
            slackClient.loadMessages(channel.id)
        }
    }

    function loadHistory() {
        if (messageListModel.count) {
            loading = true
            slackClient.loadHistory(channel.id, messageListModel.get(0).timestamp)
        }
    }

    function handleLoadSuccess(channelId, threadId, messages, hasMore) {
        var isForThisThread = threadId && thread && threadId === thread.thread_ts;
        var isForThisChannel = !threadId && !thread && channelId === channel.id;
        if (isForThisChannel || isForThisThread) {
            currentLastRead = channel.lastRead
            hasMoreMessages = hasMore
            loader.sendMessage({
                op: 'replace',
                model: messageListModel,
                messages: messages
            })
        }
    }

    function handleHistorySuccess(channelId, messages, hasMore) {
        if (channelId === channel.id) {
            hasMoreMessages = hasMore
            loader.sendMessage({
                op: 'prepend',
                model: messageListModel,
                messages: messages
            })
        }
    }

    function handleMessageReceived(message, update) {
        if (message.type === "message" && message.channel === channel.id) {
            if ((message.thread_ts) && (message.thread_ts !== message.timestamp)) {
                // A message received a reply. Is it for this thread?
                if (message.thread_ts !== thread.thread_ts) {
                    return;
                }
            }

            if (update) {
                var index = timestampToIndex(message.timestamp)
                if (index >= 0) {
                    messageListModel.set(index, message)
                }
            } else {
                messageListModel.append(message)
            }

            var isAtBottom = atBottom
            if (isAtBottom) {
                page.view.positionViewAtEnd()

                if (appActive) {
                    furthestRead = message.timestamp
                    readTimer.restart()
                }
            }
        }
    }
}
