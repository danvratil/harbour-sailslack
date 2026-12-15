import QtQuick 2.9
import org.kde.kirigami 2.7 as Kirigami

// kind: "channel", "private" or "chat"; presence: "active", "away" or empty (a dot as on Slack)
Item {
    property string kind
    property color  color
    property string presence

    implicitHeight: Kirigami.Units.iconSizes.smallMedium
    implicitWidth: Kirigami.Units.iconSizes.smallMedium

    Kirigami.Icon {
        anchors.fill: parent
        isMask: true
        color: parent.color
        // "im-user" of some icon themes is a color picture, which the mask turns into a rectangle
        source: kind === "chat" ? Qt.resolvedUrl("user.svg") : kind === "private" ? "object-locked" : "group"
        fallback: "unknown"
    }

    Rectangle {
        visible: presence === "active" || presence === "away"
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        width: Math.round(parent.width / 2)
        height: width
        radius: width / 2
        color: presence === "active" ? "#2bac76" : Kirigami.Theme.backgroundColor
        border.width: Math.max(1, Math.round(width / 6))
        border.color: presence === "active" ? Kirigami.Theme.backgroundColor : Kirigami.Theme.disabledTextColor
    }
}
