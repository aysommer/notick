import QtQuick

/*
 * Layers a translucent tint and an inner reflection over the workspace.
 */
Rectangle {
    id: surface

    property color upperTint: Theme.glassTop
    property color lowerTint: Theme.panelColor

    radius: Theme.panelRadius
    border.color: Theme.panelBorderColor

    gradient: Gradient {
        GradientStop { position: 0; color: surface.upperTint }
        GradientStop { position: 1; color: surface.lowerTint }
    }

    Rectangle {
        anchors.fill: parent
        anchors.margins: 1
        radius: Math.max(0, surface.radius - 1)
        color: "transparent"
        border.color: Theme.glassEdge
    }
}
