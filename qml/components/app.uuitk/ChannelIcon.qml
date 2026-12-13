import QtQuick 2.9
import Lomiri.Components 1.3 as UC

// kind: "channel", "private" or "chat"; presence: "active", "away" or empty (a dot as on Slack)
Item {
    property string kind
    property color  color
    property string presence

    height: units.gu(2)
    width: units.gu(2)

    UC.Icon {
        anchors.fill: parent
        color: parent.color
        name: kind === "chat" ? "contact" : kind === "private" ? "lock" : "contact-group"
    }

    Rectangle {
        visible: presence === "active" || presence === "away"
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.rightMargin: -units.dp(2)
        anchors.bottomMargin: -units.dp(2)
        width: units.gu(1.25)
        height: width
        radius: width / 2
        color: presence === "active" ? "#2bac76" : theme.palette.normal.background
        border.width: units.dp(2)
        border.color: presence === "active" ? theme.palette.normal.background : theme.palette.normal.backgroundTertiaryText
    }
}
