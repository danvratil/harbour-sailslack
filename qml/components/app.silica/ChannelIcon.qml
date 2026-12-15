import QtQuick 2.0

// kind: "channel", "private" or "chat"; presence: "active", "away" or empty (tints the icon)
Image {
    property string kind
    property color  color
    property string presence

    source: "image://theme/" + (kind === "chat" ? "icon-s-chat" : kind === "private" ? "icon-s-secure" : "icon-s-group-chat")
            + "?" + (presence === "active" ? "#2bac76" : presence === "away" ? "grey" : color)
}
