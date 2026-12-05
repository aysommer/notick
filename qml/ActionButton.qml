import QtQuick
import QtQuick.Controls

/*
 * Gives toolbar and menu-trigger buttons a consistent focus and hover state.
 */
ToolButton {
    id: control

    property bool prominent: false
    property string symbol: ""
    property bool showLabel: true
    readonly property color foreground: prominent && enabled ? Theme.accentText
        : enabled ? Theme.textColor : Theme.secondaryTextColor

    implicitHeight: Math.max(36, implicitContentHeight + topPadding + bottomPadding)
    leftPadding: 12
    rightPadding: 12
    topPadding: 7
    bottomPadding: 7
    hoverEnabled: true

    contentItem: Item {
        implicitWidth: captionRow.implicitWidth
        implicitHeight: captionRow.implicitHeight

        Row {
            id: captionRow
            anchors.centerIn: parent
            spacing: 7

            ToolbarIcon {
                visible: control.symbol.length > 0
                symbol: control.symbol
                ink: control.foreground
                anchors.verticalCenter: parent.verticalCenter
            }

            Label {
                visible: control.showLabel
                text: control.text
                font: control.font
                color: control.foreground
                anchors.verticalCenter: parent.verticalCenter
            }
        }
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
