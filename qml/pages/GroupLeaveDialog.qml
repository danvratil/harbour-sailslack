import QtQuick 2.2
import "../components/platform"

DialogPL {
    id: dialog

    property string name

    property double sideMargin: styler.themePaddingLarge * (app.screenLarge ? 2 : 1)

    title: qsTr("Leave %1").arg(dialog.name)

    Column {
        width: parent.width

        LabelPL {
            x: dialog.sideMargin
            width: parent.width - styler.themePaddingLarge * (app.screenLarge ? 4 : 2)
            wrapMode: Text.Wrap
            font.pixelSize: styler.themeFontSizeSmall
            text: qsTr("If you leave the private channel, you will no longer be able to see any of its messages. To rejoin the private channel, you will have to be re-invited.

Are you sure you wish to leave?")
            color: styler.themePrimaryColor
        }
    }
}
