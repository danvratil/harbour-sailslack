import Lomiri.Components 1.3
import QtQuick 2.4

ListItem {
    property var menu: null
    property int contentHeight

    // At least the Lomiri height, taller when the content needs it
    height: visible ? Math.max(implicitHeight, contentHeight + divider.height) : 0
    leadingActions: menu && menu.enabled ? menu : null

    property bool emphasized: false
    color: emphasized ? theme.palette.highlighted.background : "transparent"

}