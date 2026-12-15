import QtQuick 2.0
import "../components/platform"


LabelPL {
    property string value: ""

    wrapMode: Text.Wrap
    textFormat: Text.RichText
    text: value.length > 0 ? "<style>a:link { color: " + styler.themeHighlightColor + "; }</style>" + value : ""
}
