pragma Singleton

import QtQuick
import QtCore

/*
 * Stores appearance preferences and shares the workspace palette.
 */
QtObject {
    property alias colorMode: saved.colorMode
    property alias textSize: saved.textSize
    property alias readingWidth: saved.readingWidth

    property Settings appearance: Settings {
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

    readonly property color windowColor: dark ? "#1b1921" : "#f1eef5"
    readonly property color backdrop: dark ? "#29232f" : "#e4dcec"
    readonly property color panelColor: dark ? "#e9272530" : "#eaffffff"
    readonly property color raisedColor: dark ? "#fb302c38" : "#fbfaf8fd"
    readonly property color panelBorderColor: dark ? "#50485a" : "#ded6e6"
    readonly property color textColor: dark ? "#f5f0f8" : "#292132"
    readonly property color secondaryTextColor: dark ? "#c2b6ce" : "#62556d"
    readonly property color accent: dark ? "#ddc0ff" : "#62408a"
    readonly property color accentText: dark ? "#291641" : "#ffffff"
    readonly property color hoverColor: dark ? "#3d3449" : "#f0e9f6"
    readonly property color selectedColor: dark ? "#48365d" : "#ebe0f6"

    readonly property int spacing: 12
    readonly property int inset: 20
    readonly property int panelRadius: 16
    readonly property int controlRadius: 8
}
