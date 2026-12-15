import QtQuick 2.9
import QtQuick.Controls 2.2
import "."

// A page around one list view, which the page sets up through "view"
Page {
    id: page
    header: HeaderBarImpl {
        id: headerBar
        page: page
        onAccepted: app.pages.navigateForward();

        // HeaderBarImpl refills its actions from pageMenu alone; use both menus, and only enabled ones, as on Silica
        function fillTrailingActions() {
            page.updateActions();
        }
    }
    width: parent ? parent.width : undefined

    property string acceptIconName // for compatibility
    property string acceptText // for compatibility
    property bool   canNavigateForward: true
    readonly property bool empty: false
    property alias  view: listView
    property var    pageMenu
    property var    pageMenuBottom
    property int    status: StackView.status
    readonly property real scrollBarWidth: scrollBar.width

    signal pageStatusActivating
    signal pageStatusActive
    signal pageStatusInactive

    ListView {
        id: listView
        anchors.fill: parent
        clip: true
        ScrollBar.vertical: ScrollBar { id: scrollBar; policy: ScrollBar.AsNeeded }
    }

    Connections {
        target: page.pageMenu ? page.pageMenu : null
        ignoreUnknownSignals: true
        onEnabledChanged: page.updateActions()
    }

    Connections {
        target: page.pageMenuBottom ? page.pageMenuBottom : null
        ignoreUnknownSignals: true
        onEnabledChanged: page.updateActions()
    }

    onStatusChanged: {
        if (page.status === StackView.Activating) pageStatusActivating();
        else if (page.status === StackView.Active) pageStatusActive();
        else if (page.status === StackView.Inactive) pageStatusInactive()
    }

    function updateActions() {
        var list = [];
        var withoutIcon = false;
        var menus = [page.pageMenu, page.pageMenuBottom];
        for (var m = 0; m < menus.length; m++) {
            if (!menus[m] || !menus[m].enabled) continue;
            for (var i = 0; i < menus[m].items.length; i++) {
                list.push(menus[m].items[i]);
                if (!menus[m].items[i].iconName) withoutIcon = true;
            }
        }
        headerBar.trailingActionBar.actions = list;
        // as in HeaderBarImpl: an action without an icon goes to the overflow menu
        headerBar.trailingActionBar.numberOfSlots = withoutIcon ? 0 : 1;
    }
}
