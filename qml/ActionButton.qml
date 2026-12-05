import QtQuick
import QtQuick.Controls

/*
 * Gives toolbar and menu-trigger buttons a consistent focus and hover state.
 */
ToolButton {
    id: control

    property bool prominent: false

    implicitHeight: 34
    leftPadding: 11
    rightPadding: 11
    hoverEnabled: true

    contentItem: Label {
        text: control.text
        font: control.font
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        color: control.prominent && control.enabled ? Theme.accentText
            : control.enabled ? Theme.textColor : Theme.secondaryTextColor
    }

    background: Rectangle {
        radius: Theme.controlRadius
        color: control.prominent && control.enabled ? Theme.accent
            : control.checked ? Theme.selectedColor
            : control.hovered || control.down ? Theme.hoverColor : "transparent"
        Behavior on color {
            ColorAnimation { duration: Theme.transitionDuration }
        }
        border.width: control.visualFocus ? 2 : 0
        border.color: control.prominent ? Theme.accentText : Theme.accent
    }
}
