import QtQuick 2.1
import "../components/platform"
import harbour.sailslack 1.0

ListItemPL {
    id: item
    contentHeight: column.height + styler.themePaddingMedium
    signal openThread(string threadId)
    signal markUnread(string timestamp)

    property Client slackClient
    property bool isUnread

    menu: ContextMenuPL {
        ContextMenuItemPL {
            visible: !page.threadId
            iconName: styler.iconReply
            text: qsTr("Reply in thread")
            onClicked: {
                openThread(timestamp)
            }
        }
        ContextMenuItemPL {
            iconName: styler.iconMarkUnread
            text: qsTr("Mark unread")
            onClicked: {
                markUnread(timestamp)
            }
        }

        ContextMenuItemPL {
            iconName: styler.iconUser
            text: qsTr("User Details")
            onClicked: showUserDetails(user.id)
        }
    }

    property color infoColor: item.highlighted ? styler.themeSecondaryHighlightColor : styler.themeSecondaryColor
    property color textColor: item.highlighted ? styler.themeHighlightColor : styler.themePrimaryColor

    Column {
        id: column
        width: parent.width - styler.themePaddingLarge * (app.screenLarge ? 4 : 2)
        anchors.verticalCenter: parent.verticalCenter
        x: styler.themePaddingLarge * (app.screenLarge ? 2 : 1)

        Item {
            width: parent.width
            height: childrenRect.height

            LabelPL {
                text: user.name
                anchors.left: parent.left
                font.pixelSize: styler.themeFontSizeExtraSmall
                color: infoColor
            }

            LabelPL {
                anchors.right: parent.right
                text: time.toLocaleString(Qt.locale(), "H:mm")
                font.pixelSize: styler.themeFontSizeExtraSmall
                color: infoColor
            }
        }

        RichTextLabel {
            id: contentLabel
            width: parent.width
            font.pixelSize: styler.themeFontSizeSmall
            font.weight: isUnread ? Font.Bold : Font.Normal
            color: textColor
            visible: text.length > 0
            value: model.content
            onLinkActivated: handleLink(link)
        }

        Item {
            width: parent.width
            height: childrenRect.height
            visible: reply_count > 0

            LabelPL {
                text: qsTr("Replies: %1").arg(reply_count)
                anchors.left: parent.left
                font.italic: true
                font.pixelSize: styler.themeFontSizeExtraSmall
                color: infoColor
            }
        }

        Spacer {
            height: styler.themePaddingMedium
            visible: contentLabel.visible && (imageRepeater.count > 0 || attachmentRepeater.count > 0)
        }

        Repeater {
            id: imageRepeater
            model: images
            Column {
                width: column.width
                spacing: styler.themePaddingSmall
                Text {
                    font.pixelSize: styler.themeFontSizeSmall
                    color: textColor
                    visible: text.length > 0
                    text: model.title
                }
                AnimatedImage {
                    // The size of the thumbnail from Slack, scaled down to the width
                    property real naturalWidth: model.thumbSize.width > 0 ? model.thumbSize.width : column.width
                    property real naturalHeight: model.thumbSize.height > 0 ? model.thumbSize.height : naturalWidth * 3 / 4

                    width: Math.min(naturalWidth, column.width)
                    height: Math.round(naturalHeight * width / naturalWidth)
                    fillMode: Image.PreserveAspectFit
                    source: model.thumbUrl

                    MouseArea {
                        anchors.fill: parent
                        onClicked: {
                            app.pages.push(Qt.resolvedUrl("Image.qml"), {"model": model})
                        }
                    }
                }
            }
        }

        Repeater {
            id: attachmentRepeater
            model: attachments

            Attachment {
                width: column.width
                attachment: model
                onLinkClicked: handleLink(link)
            }
        }
    }

    function handleLink(link) {
        if (link.indexOf("sailslack://") === 0) {
            var parts = link.split('/')
            if (parts[2] === "user") {
                showUserDetails(parts[3])
            }
        } else {
            console.log("external link", link)
            Qt.openUrlExternally(link)
        }
    }

    function showUserDetails(userId) {
        app.pages.push(Qt.resolvedUrl("UserView.qml"), {"slackClient": slackClient, "userId": userId})
    }

}
