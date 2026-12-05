pragma Singleton

import QtQuick

/*
 * Provides the colors and spacing shared by the shell and its controls.
 * The palette follows the operating system color scheme.
 */
QtObject {
    readonly property bool dark: Application.styleHints.colorScheme === Qt.ColorScheme.Dark

    readonly property color windowColor: dark ? "#171a1f" : "#f1f3f5"
    readonly property color panelColor: dark ? "#21252c" : "#ffffff"
    readonly property color panelBorderColor: dark ? "#373d47" : "#dadee4"
    readonly property color textColor: dark ? "#edf0f5" : "#1d232c"
    readonly property color secondaryTextColor: dark ? "#aeb7c5" : "#525d6d"

    readonly property int spacing: 12
    readonly property int inset: 24
    readonly property int panelRadius: 16
}
