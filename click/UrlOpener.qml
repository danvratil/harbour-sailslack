import QtQuick 2.9
import Lomiri.Components 1.3

// Lomiri passes the URL of a tapped notification to the running app
Connections {
    target: UriHandler
    onOpened: notificationListener.openUrl(uris[0])
}
