import QtQuick 2.9
import org.kde.kirigami 2.7 as Kirigami

// kind: "channel", "private" or "chat"
Kirigami.Icon {
    property string kind

    implicitHeight: Kirigami.Units.iconSizes.smallMedium
    implicitWidth: Kirigami.Units.iconSizes.smallMedium
    isMask: true
    source: kind === "chat" ? "im-user" : kind === "private" ? "object-locked" : "group"
}
