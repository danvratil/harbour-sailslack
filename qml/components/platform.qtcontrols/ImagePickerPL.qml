import QtQuick 2.9
import QtQuick.Controls 2.2
import "."

// Pictures folder as a grid; the same interface as the Silica image picker
DialogPL {
    id: page

    // A list with the roles "name" and "path"; setting its searchPath reloads it
    property var fileModel
    property string selectedPath: ""
    property alias view: view

    canAccept: selectedPath.length > 0
    title: qsTr("Select picture")

    GridView {
        id: view
        // The page gives its content no height; show one screen of pictures, which the grid scrolls
        width: page.width
        height: page.contentItem.height
        clip: true
        cellWidth: Math.floor(page.width / Math.max(1, Math.round(page.width / 200)))
        cellHeight: cellWidth
        model: page.fileModel

        delegate: Item {
            width: view.cellWidth - 1
            height: view.cellHeight - 1

            Image {
                id: image
                anchors.fill: parent
                asynchronous: true
                clip: true
                fillMode: Image.PreserveAspectCrop
                source: "file://" + model.path
                sourceSize.height: parent.height
            }

            Rectangle {
                anchors.fill: parent
                color: styler.themeHighlightColor
                opacity: 0.5
                visible: model.path === page.selectedPath
            }

            Label {
                anchors.bottom: parent.bottom
                elide: Text.ElideRight
                horizontalAlignment: Text.AlignHCenter
                text: model.name
                width: parent.width

                background: Rectangle {
                    color: styler.themeSecondaryHighlightColor
                    opacity: 0.6
                }
            }

            MouseArea {
                anchors.fill: parent
                onClicked: page.selectedPath = page.selectedPath === model.path ? "" : model.path
            }
        }
    }

    Component.onCompleted: {
        // any value reloads the pictures folder
        page.fileModel.searchPath = "reload"
    }
}
