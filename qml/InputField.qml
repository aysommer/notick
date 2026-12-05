import QtQuick
import QtQuick.Controls

/*
 * Shares the appearance and keyboard focus treatment of single-line fields.
 */
TextField {
    id: control

    implicitHeight: 38
    leftPadding: 11
    rightPadding: 11
    color: Theme.textColor
    placeholderTextColor: Theme.secondaryTextColor
    selectByMouse: true

    background: Rectangle {
        color: Theme.raisedColor
        radius: Theme.controlRadius
        border.width: control.activeFocus ? 2 : 1
        border.color: control.activeFocus ? Theme.accent : Theme.panelBorderColor
    }
}
