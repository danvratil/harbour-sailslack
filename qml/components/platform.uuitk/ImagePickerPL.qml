import QtQuick 2.9
import QtQuick.Controls 2.2
import Lomiri.Content 1.3
import "."

// A confined app can't read the Pictures folder: the user picks the image in another app, such as Gallery.
// The same interface as the Silica image picker
Page {
    id: page

    property var fileModel // not used here
    property string selectedPath: ""
    property var activeTransfer: null

    signal accepted

    header: HeaderBarImpl {
        page: page
    }
    title: qsTr("Select picture")

    ContentPeerPicker {
        anchors.fill: parent
        contentType: ContentType.Pictures
        handler: ContentHandler.Source
        showTitle: false

        onPeerSelected: {
            peer.selectionType = ContentTransfer.Single
            page.activeTransfer = peer.request()
        }
    }

    ContentTransferHint {
        anchors.fill: parent
        activeTransfer: page.activeTransfer
    }

    Connections {
        target: page.activeTransfer
        onStateChanged: {
            if (page.activeTransfer.state === ContentTransfer.Charged) {
                var url = page.activeTransfer.items[0].url.toString()
                page.selectedPath = decodeURIComponent(url.replace(/^file:\/\//, ""))
                page.accepted()
                app.pages.pop()
            }
        }
    }
}
