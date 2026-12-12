import QtQuick 2.9
import Lomiri.Components 1.3 as UC

// kind: "channel", "private" or "chat"
UC.Icon {
    property string kind

    height: units.gu(2)
    width: units.gu(2)
    name: kind === "chat" ? "contact" : kind === "private" ? "lock" : "contact-group"
}
