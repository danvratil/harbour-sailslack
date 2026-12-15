import QtQuick 2.9
import QtQuick.Controls 2.2
import harbour.sailslack 1.0 as Slack
import "../platform"

// Sign in with the system browser; AuthServer gets the redirect on port 3000
PagePL {
    id: page

    property string processId: Math.random().toString(36).substring(7)
    property string startUrl: "https://slack.com/oauth/authorize?scope=client&client_id=" + slackClientId + "&redirect_uri=http%3A%2F%2Flocalhost%3A3000%2Foauth%2Fcallback"

    signal loginSuccess(string userId, string teamId, string teamName, string accessToken)

    title: qsTr("Sign in with Slack")

    onPageStatusActive: server.listen(3000)
    onPageStatusInactive: server.close()

    Column {
        width: parent.width
        spacing: styler.themePaddingLarge

        Slack.Authenticator {
            id: authenticator

            onAccessTokenSuccess: function(userId, teamId, teamName, accessToken) {
                page.loginSuccess(userId, teamId, teamName, accessToken)
            }

            onAccessTokenFail: {
                console.log('access token failed')
            }
        }

        Slack.AuthServer {
            id: server

            onResultUrlAvailable: function(url) {
                authenticator.fetchAccessToken(url)
            }

            onListening: {
                listening.text = (server.isListening() ? qsTr("Listening on port %1") : qsTr("Not listening on port %1")).arg(3000)
            }
        }

        LabelPL {
            id: listening
            x: styler.themeHorizontalPageMargin
            width: parent.width - 2 * styler.themeHorizontalPageMargin
            font.italic: true
            wrapMode: Text.Wrap
        }

        LabelPL {
            x: styler.themeHorizontalPageMargin
            text: qsTr("You can login with your browser:")
        }

        ButtonPL {
            x: styler.themeHorizontalPageMargin
            text: qsTr("Use browser")
            onClicked: Qt.openUrlExternally(page.startUrl + "&state=" + page.processId)
        }

        TextFieldPL {
            id: returnUrlField
            placeholderText: qsTr("Paste redirect url here")
            onEnter: useReturnUrlButton.clicked()
        }

        ButtonPL {
            id: useReturnUrlButton
            x: styler.themeHorizontalPageMargin
            text: qsTr("Go")
            enabled: returnUrlField.text.length > 0
            onClicked: authenticator.fetchAccessToken(returnUrlField.text)
        }
    }
}
