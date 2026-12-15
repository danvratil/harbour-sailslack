import QtQuick 2.0
import "../components/platform"
import harbour.sailslack 1.0

PageViewPL {
    id: page

    title: "Sailslack"

    property Client slackClient

    property bool firstView: true
    property bool loading: false
    property string errorMessage: ""
    property string loadMessage: ""
    // Open this channel when the team is loaded, for a notification that started the app
    property string channelId: ""

    Item {
        anchors.fill: parent

        LabelPL {
            visible: loader.visible
            anchors.bottom: loader.top
            anchors.horizontalCenter: loader.horizontalCenter
            anchors.bottomMargin: styler.themePaddingLarge
            color: styler.themeHighlightColor
            text: page.loadMessage
            font.pixelSize: styler.themeFontSizeLarge
        }

        BusyIndicatorPL {
            id: loader
            anchors.centerIn: parent
            visible: loading && !errorMessageLabel.visible
            running: visible
        }

        LabelPL {
            id: errorMessageLabel
            anchors.centerIn: parent
            color: styler.themeHighlightColor
            visible: text.length > 0
            text: page.errorMessage
        }

        ButtonPL {
            id: initButton
            visible: false
            anchors.top: errorMessageLabel.bottom
            anchors.horizontalCenter: errorMessageLabel.horizontalCenter
            anchors.topMargin: styler.themePaddingLarge
            text: qsTr("Retry")
            onClicked: {
                initButton.visible = false
                errorMessage = ""
                initLoading()
            }
        }
    }

    Component.onCompleted: {
        slackClient.onTestLoginSuccess.connect(handleLoginTestSuccess)
        slackClient.onTestLoginFail.connect(handleLoginTestFail)
        slackClient.onInitSuccess.connect(handleInitSuccess)
        slackClient.onInitFail.connect(handleInitFail)
        slackClient.onTestConnectionFail.connect(handleConnectionFail)

        initLoading()
    }

    Component.onDestruction: {
        slackClient.onTestLoginSuccess.disconnect(handleLoginTestSuccess)
        slackClient.onTestLoginFail.disconnect(handleLoginTestFail)
        slackClient.onInitSuccess.disconnect(handleInitSuccess)
        slackClient.onInitFail.disconnect(handleInitFail)
        slackClient.onTestConnectionFail.disconnect(handleConnectionFail)
    }

    function initLoading() {
        loading = true
        slackClient.testLogin()
    }

    function handleLoginTestSuccess() {
        slackClient.init()
    }

    function handleLoginTestFail() {
        loading = false;
        if (slackClient.config.userId !== "") {
            startLogin()
        }
    }

    function startLogin() {
        var loginPage = app.pages.push(Qt.resolvedUrl("../components/app/LoginPage.qml"))
        loginPage.onLoginSuccess.connect(handleLoginSuccess)
    }

    function handleLoginSuccess(userId, teamId, teamName, accessToken) {
        app.pages.pop() // pop the loginpage
        errorMessage = ""
        loadMessage = qsTr("Loading")
        slackClient.config.userId = userId
        slackClient.config.teamId = teamId
        slackClient.config.teamName = teamName
        slackClient.config.accessToken = accessToken
        slackClient.init()
    }

    function handleInitSuccess() {
        if (channelId) {
            app.openChannel(slackClient, channelId)
        } else {
            app.pages.replace(Qt.resolvedUrl("ChannelList.qml"), { "slackClient": slackClient })
        }
    }

    function handleInitFail() {
        loading = false
        errorMessage = qsTr("Error loading team information")
        initButton.visible = true
    }

    function handleConnectionFail() {
        loading = false
        errorMessage = qsTr("No network connection")
        initButton.visible = true
    }
}
