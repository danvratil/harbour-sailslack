import QtQuick 2.9
import org.kde.kirigami 2.7 as Kirigami

// A panel at the bottom of the page
Rectangle {
    anchors.bottom: parent.bottom
    color: Kirigami.Theme.backgroundColor
    width: parent.width

    Kirigami.Separator {
        anchors.top: parent.top
        width: parent.width
    }
}
