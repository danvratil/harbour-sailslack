import QtQuick 2.0
import "../components/platform"
import harbour.sailslack 1.0

PagePL {
    id: page

    property Client slackClient

    property variant channelId
    property double sideMargin: styler.themePaddingLarge * (app.screenLarge ? 2 : 1)
    property string selectedImage: ""
    property bool uploading: false
    property bool failed: false

    title: qsTr("Upload image")

    Item {
        width: page.width
        height: column.height

        Column {
            id: column
            width: page.width
            spacing: styler.themePaddingMedium

            Image {
                id: image
                x: page.sideMargin
                width: parent.width - styler.themePaddingLarge * (app.screenLarge ? 4 : 2)
                // A high picture leaves room for the fields and the Send button
                height: Math.min(width * sourceSize.height / Math.max(1, sourceSize.width), page.height / 2)
                fillMode: Image.PreserveAspectFit
                source: page.selectedImage ? "file://" + page.selectedImage : ""
                visible: page.selectedImage.length > 0
            }

            ButtonPL {
                text: qsTr("Select image")
                visible: !image.visible
                anchors.horizontalCenter: parent.horizontalCenter
                onClicked: {
                    var dialog = app.pages.push(Qt.resolvedUrl("../components/platform/ImagePickerPL.qml"), {"fileModel": fileModel})
                    dialog.accepted.connect(function() {
                        page.selectedImage = dialog.selectedPath
                    })
                }
            }

            TextFieldPL {
                id: titleInput
                x: page.sideMargin
                width: parent.width - styler.themePaddingLarge * (app.screenLarge ? 4 : 2)
                label: "Title (optional)"
                placeholderText: label
            }

            TextFieldPL {
                id: commentInput
                x: page.sideMargin
                width: parent.width - styler.themePaddingLarge * (app.screenLarge ? 4 : 2)
                label: "Comment (optional)"
                placeholderText: label
                onEnter: Qt.inputMethod.hide()
            }

            ButtonPL {
                text: qsTr("Send")
                anchors.horizontalCenter: parent.horizontalCenter
                enabled: image.visible
                visible: !page.uploading
                onClicked: {
                    page.uploading = true
                    page.failed = false
                    slackClient.postImage(channelId, page.selectedImage, titleInput.text, commentInput.text)
                }
            }

            LabelPL {
                x: page.sideMargin
                width: parent.width - 2 * page.sideMargin
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.Wrap
                text: qsTr("The image was not uploaded")
                visible: page.failed
            }

            ProgressBarPL {
                width: parent.width
                label: qsTr("Uploading")
                indeterminate: true
                visible: page.uploading
            }

            Spacer {
                height: styler.themePaddingLarge
            }
        }
    }

    onSlackClientChanged: {
        if (slackClient) {
            slackClient.onPostImageFail.connect(handleImagePostFail)
            slackClient.onPostImageSuccess.connect(handleImagePostSuccess)
        }
    }

    Component.onDestruction: {
        slackClient.onPostImageFail.disconnect(handleImagePostFail)
        slackClient.onPostImageSuccess.disconnect(handleImagePostSuccess)
    }

    function handleImagePostFail() {
        page.uploading = false
        page.failed = true
    }

    function handleImagePostSuccess() {
        console.log("post image success")
        app.pages.pop()
    }
}
