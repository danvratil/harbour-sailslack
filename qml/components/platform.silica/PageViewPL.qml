import QtQuick 2.0
import Sailfish.Silica 1.0

// A page around one list view, which the page sets up through "view"
Page {
    id: page
    allowedOrientations: app.defaultAllowedOrientations

    property string title
    property alias  view: listView
    property alias  pageMenu: menuLoader.sourceComponent
    property alias  pageMenuBottom: menuBottomLoader.sourceComponent
    readonly property real scrollBarWidth: 0

    signal pageStatusActivating
    signal pageStatusActive
    signal pageStatusInactive

    SilicaListView {
        id: listView
        anchors.fill: parent

        header: PageHeader {
            title: page.title
        }

        Loader {
            id: menuLoader
            active: sourceComponent ? true : false
            width: parent.width
        }

        Loader {
            id: menuBottomLoader
            active: sourceComponent ? true : false
            width: parent.width
        }

        VerticalScrollDecorator { flickable: listView }
    }

    onStatusChanged: {
        if (page.status === PageStatus.Activating) pageStatusActivating();
        else if (page.status === PageStatus.Active) pageStatusActive();
        else if (page.status === PageStatus.Inactive) pageStatusInactive()
    }
}
