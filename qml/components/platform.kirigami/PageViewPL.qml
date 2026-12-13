import QtQuick 2.9
import QtQuick.Controls 2.2
import org.kde.kirigami 2.7 as Kirigami

// A page around one list view, which the page sets up through "view"
Kirigami.Page {
    id: page
    bottomPadding: 0
    leftPadding: 0
    rightPadding: 0
    topPadding: 0

    property alias view: listView
    property var   pageMenu
    property var   pageMenuBottom
    property bool  currentPage: app.pages.currentItem === page
    readonly property real scrollBarWidth: scrollBar.width

    signal pageStatusActivating
    signal pageStatusActive
    signal pageStatusInactive

    actions: {
        var list = [];
        var menus = [page.pageMenu, page.pageMenuBottom];
        for (var m = 0; m < menus.length; m++) {
            if (!menus[m] || !menus[m].enabled) continue;
            for (var i = 0; i < menus[m].items.length; i++)
                list.push(menus[m].items[i]);
        }
        return list;
    }

    ListView {
        id: listView
        anchors.fill: parent
        clip: true
        ScrollBar.vertical: ScrollBar { id: scrollBar }
    }

    onCurrentPageChanged: {
        if (page.currentPage) {
            pageStatusActivating();
            pageStatusActive();
        } else pageStatusInactive();
    }
}
