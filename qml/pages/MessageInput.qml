import QtQuick 2.0
import "../components/platform"

Column {
    id: messageInputColumn
    property alias placeholder: messageInput.placeholderText

    signal sendMessage(string content)

    width: parent.width - styler.themePaddingLarge * (app.screenLarge ? 1 : 0)

    Spacer {
        height: styler.themePaddingLarge
    }

    Item {
        width: parent.width
        height: Math.max(messageInput.height, sendButton.height + 30)

        TextAreaPL {
            id: messageInput
            anchors.right: sendButton.left
            anchors.rightMargin: styler.themePaddingSmall
            enabled: enabled
            label: placeholderText
        }

        IconButtonPL {
            id: sendButton
            anchors {
                right: parent.right
                bottom: parent.bottom
                bottomMargin: 30
            }
            iconName: "image://theme/icon-m-enter-accept"
            enabled: messageInput.text.length > 0
            opacity: enabled ? 1.0 : 0.4
            onClicked: handleSendMessage()
        }
    }

    Spacer {
        height: styler.themePaddingMedium
    }

    function handleSendMessage() {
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
