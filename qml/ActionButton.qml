import QtQuick
import QtQuick.Controls

/*
 * Gives toolbar and menu-trigger buttons a consistent focus and hover state.
 */
ToolButton {
    id: control

    property bool prominent: false
    property bool segment: false
    property string symbol: ""
    property bool showLabel: true
    property string caption: text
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
                visible: opacity > 0
                opacity: control.showLabel ? 1 : 0
                text: control.caption
                Behavior on opacity {
                    NumberAnimation { duration: Theme.transitionDuration; easing.type: Easing.OutCubic }
                }
                font: control.font
                color: control.foreground
                anchors.verticalCenter: parent.verticalCenter
            }
        }
    }

    background: Rectangle {
        radius: Theme.controlRadius
        color: control.prominent && control.enabled ? Theme.accent
            : control.segment && control.checked ? Theme.raisedColor
            : control.checked ? Theme.selectedColor
            : control.hovered || control.down ? Theme.hoverColor : "transparent"
        Behavior on color {
            ColorAnimation { duration: Theme.transitionDuration }
        }
        border.width: control.visualFocus ? 2 : control.segment && control.checked ? 1 : 0
        border.color: control.visualFocus
            ? (control.prominent ? Theme.accentText : Theme.accent)
            : Theme.panelBorderColor
    }
}
