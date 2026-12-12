import QtQuick 2.9

// A panel at the bottom of the page
Rectangle {
    anchors.bottom: parent.bottom
    color: styler.blockBg
    width: parent.width

    Rectangle {
        anchors.top: parent.top
        color: styler.themeSecondaryColor
        height: 1
        opacity: 0.3
        width: parent.width
    }
}
