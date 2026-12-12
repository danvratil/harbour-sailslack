import QtQuick 2.0

// kind: "channel", "private" or "chat"
Image {
    property string kind
    property color  color

    source: "image://theme/" + (kind === "chat" ? "icon-s-chat" : kind === "private" ? "icon-s-secure" : "icon-s-group-chat")
            + "?" + color
}
