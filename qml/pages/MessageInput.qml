import QtQuick 2.0
import "../components/platform"

Column {
    id: messageInputColumn
    property alias placeholder: messageInput.placeholderText
    property alias inputFocus: messageInput.activeFocus
    property real rightInset: 0

    signal sendMessage(string content)

    width: parent.width - rightInset - styler.themePaddingLarge * (app.screenLarge ? 1 : 0)

    Spacer {
        height: styler.themePaddingLarge
    }

    Item {
        width: parent.width
        height: Math.max(messageInput.height, sendButton.height)

        TextAreaPL {
            id: messageInput
            anchors.bottom: parent.bottom
            anchors.right: sendButton.left
            anchors.rightMargin: styler.themePaddingSmall
            label: placeholderText

            Keys.onPressed: {
                if ((event.key === Qt.Key_Return || event.key === Qt.Key_Enter) && (event.modifiers & Qt.ControlModifier)) {
                    event.accepted = true
                    handleSendMessage()
                    // Sending hides the keyboard of a phone; with a real one, keep typing
                    messageInput.forceActiveFocus()
                }
            }
        }

        IconButtonPL {
            id: sendButton
            anchors {
                right: parent.right
                rightMargin: styler.themeHorizontalPageMargin
                bottom: parent.bottom
            }
            // At most as high as a one-line input: the input is one line on a desktop, more on a phone
            iconHeight: Math.min(styler.themeIconSizeMedium, messageInput.implicitHeight / (1 + padding))
            iconWidth: iconHeight
            iconName: styler.iconSend
            // A word that the keyboard has not confirmed yet is not in the text
            enabled: messageInput.text.length > 0 || messageInput.inputMethodComposing === true
            opacity: enabled ? 1.0 : 0.4
            onClicked: handleSendMessage()
        }
    }

    Spacer {
        height: styler.themePaddingMedium
    }

    function handleSendMessage() {
        Qt.inputMethod.commit()
        var input = messageInput.text
        messageInput.text = messageInput.text + " " // Silica bug
        messageInput.text = ""

        if (input.length < 1) {
            return
        }

        messageInput.focus = false
        Qt.inputMethod.hide()
        sendMessage(input)
    }
}
