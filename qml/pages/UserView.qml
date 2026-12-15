import QtQuick 2.0
import "../components/platform"
import harbour.sailslack 1.0

PagePL {
    id: page
    property Client slackClient
    property string userId

    title: qsTr("User Details")

    pageMenu: PageMenuPL {
        PageMenuItemPL {
            text: qsTr("Direct Messages")
            onClicked: {
                function navigateTo(chat) {
                    slackClient.onChannelJoined.disconnect(navigateTo);
                    app.pages.replace(Qt.resolvedUrl("Channel.qml"), {"slackClient": slackClient, "channelId": chat.id})
                }

                slackClient.onChannelJoined.connect(navigateTo);
                slackClient.openUserChat([userId]);
            }
        }
    }

    Column {
        width: parent.width

        Image {
            id: photo
            width: parent.width
            height: status == Image.Ready ? (sourceSize.height / sourceSize.width) * width : width
            asynchronous: true
            fillMode: Image.PreserveAspectFit

            BusyIndicatorSmallPL {
                anchors.centerIn: parent
                running: photo.status != Image.Ready
            }
        }

        Column {
            anchors {
                left: parent.left
                right: parent.right
                leftMargin: styler.themeHorizontalPageMargin
                rightMargin: styler.themeHorizontalPageMargin
            }

            spacing: styler.themePaddingSmall

            LabelPL {
                id: name
                font.pixelSize: styler.themeFontSizeLarge
                width: parent.width
            }

            LabelPL {
                id: title
                width: parent.width
                visible: text !== ""
                font.pixelSize: styler.themeFontSizeSmall
            }

            DetailItemPL {
                id: displayName
                label: qsTr("Display Name")
                visible: value !== ""
                width: parent.width
            }

            DetailItemPL {
                id: email
                label: qsTr("Email")
                visible: value !== ""
                width: parent.width
            }

            DetailItemPL {
                id: timezone
                label: qsTr("Timezone")
                visible: value !== ""
                width: parent.width
            }

            DetailItemPL {
                id: phone
                label: qsTr("Phone")
                visible: value !== ""
                width: parent.width
            }

            DetailItemPL {
                id: skype
                label: qsTr("Skype")
                visible: value !== ""
                width: parent.width
            }
        }
    }

    Component.onCompleted: function() {
        slackClient.loadUserInfoSuccess.connect(handleLoadUserInfoSuccess);
        slackClient.loadUserInfoFail.connect(handleLoadUserInfoFail);

        slackClient.loadUserInfo(userId);
    }

    function handleLoadUserInfoSuccess(userId, user) {
        if (userId !== page.userId) {
            return
        }

        photo.source = user.profile.image_512
        name.text = user.profile.real_name
        title.text = user.profile.title
        displayName.value = user.profile.display_name
        email.value= user.profile.email
        timezone.value = user.tz_label
        phone.value = user.profile.phone
        skype.value = user.profile.skype
    }

    function handleLoadUserInfoFail(userId) {
        // TODO
    }
}
