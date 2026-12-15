import QtQuick 2.9
import QtQuick.Controls 2.2
import QtQuick.Layouts 1.2

RowLayout {
    property alias label: labelText.text
    property alias value: valueText.text

    spacing: styler.themePaddingMedium

    Label {
        id: labelText
        color: styler.themeSecondaryColor
        horizontalAlignment: Text.AlignRight
        Layout.preferredWidth: parent.width / 2
    }

    Label {
        id: valueText
        wrapMode: Text.Wrap
        Layout.fillWidth: true
    }
}
