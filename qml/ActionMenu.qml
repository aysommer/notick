import QtQuick
import QtQuick.Controls

/*
 * Keeps context menus and command menus on the same raised surface.
 */
Menu {
    padding: 5

    background: Rectangle {
        implicitWidth: 175
        color: Theme.raisedColor
        radius: Theme.controlRadius
        border.color: Theme.panelBorderColor
    }
}
