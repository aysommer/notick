import QtQuick
import QtQuick.Controls

/*
 * Keeps context menus and command menus on the same raised surface.
 */
Menu {
    padding: 5

    enter: Transition {
        NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.transitionDuration; easing.type: Easing.OutCubic }
    }

    exit: Transition {
        NumberAnimation { property: "opacity"; to: 0; duration: Theme.transitionDuration; easing.type: Easing.InCubic }
    }

    background: DialogSurface {
        implicitWidth: 175
        radius: Theme.controlRadius
    }
}
