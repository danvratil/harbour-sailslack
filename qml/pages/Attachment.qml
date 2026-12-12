import QtQuick 2.0

Column {
    property variant attachment

    signal linkClicked(string link)

    spacing: styler.themePaddingSmall

    RichTextLabel {
        id: pretextLabel
        width: parent.width
        font.pixelSize: styler.themeFontSizeSmall
        visible: text.length > 0
        value: attachment.pretext
        onLinkActivated: linkClicked(link)
    }

    Spacer {
        height: styler.themePaddingSmall
        visible: !pretextLabel.visible
    }

    Row {
        width: parent.width
        spacing: styler.themePaddingMedium

        Rectangle {
            id: color
            width: styler.themePaddingSmall
            height: parent.height
            color: attachment.indicatorColor === "theme" ? styler.themeHighlightColor : attachment.indicatorColor
        }

        Column {
            width: parent.width - color.width - styler.themePaddingMedium
            spacing: styler.themePaddingSmall

            RichTextLabel {
                width: parent.width
                font.pixelSize: styler.themeFontSizeSmall
                font.weight: Font.Bold
                value: attachment.title
                visible: text.length > 0
                onLinkActivated: linkClicked(link)
            }

            RichTextLabel {
                width: parent.width
                font.pixelSize: styler.themeFontSizeSmall
                value: attachment.content
                visible: text.length > 0
                onLinkActivated: linkClicked(link)
            }

            AttachmentFieldGrid {
                fieldList: attachment.fields
            }

            Repeater {
                model: attachment.images

                Image {
                    width: parent.width
                    fillMode: Image.PreserveAspectFit
                    source: model.url
                    sourceSize.width: model.size.width
                    sourceSize.height: model.size.height
                }
            }
        }
    }
}

