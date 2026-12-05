import QtQuick
import QtQuick.Controls

/*
 * Hosts content inside a themed panel with standard padding.
 * The children are laid out by the caller inside the pane.
 */
Pane {
    padding: Theme.inset

    background: Rectangle {
        color: Theme.panelColor
        radius: Theme.panelRadius
        border.color: Theme.panelBorderColor
    }
}
