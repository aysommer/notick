import QtQuick
import QtQuick.Controls

/*
 * Stores appearance preferences and shares the workspace palette.
 */
QtObject {
    id: theme

    property alias colorMode: saved.colorMode
    property alias textSize: saved.textSize
    property alias readingWidth: saved.readingWidth

    readonly property AppSettings appSettings: AppSettings {}
    property alias languageMode: appSettings.languageMode

    property Settings saved: Settings {
        id: saved

        category: "Appearance"
        property string colorMode: "system"
        property int textSize: 16
        property int readingWidth: 760
    }

    readonly property MotionSettings motion: MotionSettings {}
    readonly property int transitionDuration: motion.reduced ? 0 : 110

    readonly property bool dark: colorMode === "dark"
        || (colorMode === "system" && Application.styleHints.colorScheme === Qt.ColorScheme.Dark)

    readonly property color windowColor: dark ? "#0a1525" : "#f4faff"
    readonly property color backdrop: dark ? "#1c3c63" : "#c2dcf7"
    readonly property color backdropMiddle: dark ? "#142944" : "#deefff"
    readonly property color panelColor: dark ? "#a3112540" : "#96ffffff"
    readonly property color glassTop: dark ? "#b8325076" : "#dbffffff"
    readonly property color raisedColor: dark ? "#e9192f4d" : "#edf8fcff"
    readonly property color panelBorderColor: dark ? "#8583add7" : "#9190b8d9"
    readonly property color glassEdge: dark ? "#335fb4ff" : "#b8ffffff"
    readonly property color textColor: dark ? "#f0f7ff" : "#142a43"
    readonly property color secondaryTextColor: dark ? "#c0d5ed" : "#385575"
    readonly property color accent: dark ? "#a2ceff" : "#175593"
    readonly property color accentText: dark ? "#092441" : "#ffffff"
    readonly property color hoverColor: dark ? "#435d92c5" : "#507eb9ea"
    readonly property color selectedColor: dark ? "#755071a4" : "#797eb9ea"

    readonly property int spacing: 12
    readonly property int inset: 20
    readonly property int panelRadius: 16
    readonly property int controlRadius: 8
}