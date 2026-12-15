import QtQuick
import QtQuick.Dialogs
import "."

// The file dialog of the desktop; in a Flatpak it is a portal, so the app needs no access to the Pictures folder.
// The same interface as the Silica image picker
DialogPL {
    id: page

    property var fileModel // not used here
    property string selectedPath: ""

    canAccept: selectedPath.length > 0
    title: qsTr("Select picture")

    FileDialog {
        id: dialog
        title: page.title
        nameFilters: [qsTr("Pictures") + " (*.png *.jpg *.jpeg *.gif)"]

        onAccepted: {
            page.selectedPath = decodeURIComponent(selectedFile.toString().replace(/^file:\/\//, ""))
            page.accepted()
        }
        onRejected: app.pages.pop()
    }

    Component.onCompleted: dialog.open()
}
