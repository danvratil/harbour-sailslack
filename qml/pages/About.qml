import QtQuick 2.0
import "../components/platform"

PagePL {
    id: page

    property double sideMargin: styler.themePaddingLarge * (app.screenLarge ? 2 : 1)

    title: qsTr("About")

    Column {
        id: column

        width: page.width
        spacing: styler.themePaddingLarge

        LabelPL {
            x: page.sideMargin
            text: "Sailslack " + applicationVersion
            color: styler.themeHighlightColor
            font.pixelSize: styler.themeFontSizeExtraLarge
        }

        LabelPL {
            x: page.sideMargin
            width: parent.width - styler.themePaddingLarge * (app.screenLarge ? 4 : 2)
            wrapMode: Text.Wrap
            text: qsTr("Unoffical Slack client for Sailfish OS")
            color: styler.themeHighlightColor
            font.pixelSize: styler.themeFontSizeSmall
        }

        LabelPL {
            x: page.sideMargin
            width: parent.width - styler.themePaddingLarge * (app.screenLarge ? 4 : 2)
            wrapMode: Text.Wrap
            font.pixelSize: styler.themeFontSizeSmall
            text: qsTr("Browse channel and post new messages. Channels are updated real-time when new messages are posted.")
            color: styler.themePrimaryColor
        }

        RichTextLabel {
            x: page.sideMargin
            width: parent.width - styler.themePaddingLarge * (app.screenLarge ? 4 : 2)
            font.pixelSize: styler.themeFontSizeSmall
            value: qsTr("Source code and issues in <a href='%1'>Github</a>.").arg("https://github.com/danvratil/harbour-sailslack")
            onLinkActivated: Qt.openUrlExternally(link)
        }

        RichTextLabel {
            x: page.sideMargin
            width: parent.width - styler.themePaddingLarge * (app.screenLarge ? 4 : 2)
            font.pixelSize: styler.themeFontSizeSmall
            value: qsTr("Based on <a href='%1'>Slackfish</a> by Markus Sammallahti.").arg("https://github.com/markussammallahti/harbour-sailfish")
            onLinkActivated: Qt.openUrlExternally(link)
        }
    }
}
