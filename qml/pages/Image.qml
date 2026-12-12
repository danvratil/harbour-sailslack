import QtQuick 2.0
import "../components/platform"

PageEmptyPL {
    id: page

    property variant model

    ProgressBarPL {
        width: parent.width
        anchors.centerIn: parent
        minimumValue: 0
        maximumValue: 1
        valueText: parseInt(value * 100) + "%"
        value: image.progress
        visible: image.status === Image.Loading
    }

    Item {
        anchors.fill: parent

        AnimatedImage {
            anchors.fill: parent
            id: image
            visible: status === Image.Ready
            source: model.url
            fillMode: Image.PreserveAspectFit
        }
    }
}
