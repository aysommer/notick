import QtQuick.Controls

/*
 * Keeps context menus and command menus on the same raised surface.
 */
Menu {
    padding: 5

    background: DialogSurface {
        implicitWidth: 175
        radius: Theme.controlRadius
    }
}
