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
            height: contentColumn.height
            color: attachment.indicatorColor === "theme" ? styler.themeHighlightColor : attachment.indicatorColor
        }

        Column {
            id: contentColumn
            width: parent.width - color.width - styler.themePaddingMedium
            spacing: styler.themePaddingSmall

            RichTextLabel {
                width: parent.width
                font.pixelSize: styler.themeFontSizeSmall
                font.weight: Font.Bold
                value: attachment.author
                visible: text.length > 0
            }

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
                    // The size from Slack, scaled down to the width, and to a thumbnail for a link preview
                    property real naturalWidth: model.size.width > 0 ? model.size.width : contentColumn.width
                    property real naturalHeight: model.size.height > 0 ? model.size.height : naturalWidth * 3 / 4
                    property real maxHeight: attachment.isLinkPreview ? styler.themeItemSizeLarge * 2 : contentColumn.width
                    property real fit: Math.min(1, contentColumn.width / naturalWidth, maxHeight / naturalHeight)

                    width: Math.round(naturalWidth * fit)
                    height: Math.round(naturalHeight * fit)
                    fillMode: Image.PreserveAspectFit
                    asynchronous: true
                    source: model.url
                    sourceSize.width: width
                    sourceSize.height: height

                    MouseArea {
                        anchors.fill: parent
                        onClicked: app.pages.push(Qt.resolvedUrl("Image.qml"), {"model": {"url": model.fullUrl}})
                    }
                }
            }

            RichTextLabel {
                width: parent.width
                font.pixelSize: styler.themeFontSizeExtraSmall
                value: attachment.footer
                visible: text.length > 0
                onLinkActivated: linkClicked(link)
            }
        }
    }
}

