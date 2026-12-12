import QtQuick 2.9
import QtQuick.Controls 2.2

Column {
    property alias  indeterminate: bar.indeterminate
    property string label
    property alias  maximumValue: bar.to
    property alias  minimumValue: bar.from
    property alias  value: bar.value
    property string valueText

    spacing: styler.themePaddingSmall

    ProgressBar {
        id: bar
        width: parent.width
    }

    Label {
        anchors.horizontalCenter: parent.horizontalCenter
        text: parent.valueText ? parent.valueText : parent.label
        visible: text
    }
}
