import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

/*
 * Binds one file or directory row to the list's selection and context menu.
 */
ItemDelegate {
    id: row

    required property int index
    required property string entryPath
    required property string entryName
    required property int entryDepth
    required property bool entryDirectory
    required property bool entryExpanded
    required property bool selected
    required property bool opened
    required property bool actionsEnabled

    signal selectedByUser()
    signal activated()
    signal menuRequested(Item button)

    function activate(): void {
        if (actionsEnabled)
            activated()
    }

    function showMenu(): void {
        if (actionsEnabled)
            menuRequested(actions)
    }

    leftPadding: Math.min(entryDepth, 12) * 12 + 6
    rightPadding: 4
    topPadding: 0
    bottomPadding: 0
    implicitHeight: 38
    highlighted: selected

    background: Rectangle {
        radius: Theme.controlRadius
        color: row.opened ? Theme.selectedColor : row.selected || row.hovered ? Theme.hoverColor : "transparent"
        border.width: row.visualFocus || row.selected ? 1 : 0
        border.color: row.visualFocus ? Theme.accent : Theme.panelBorderColor
    }
    Accessible.name: entryName
    Accessible.description: opened ? qsTr("Open document") : ""

    onClicked: {
        selectedByUser()
        if (!entryDirectory)
            activate()
    }
    onDoubleClicked: {
        if (entryDirectory)
            activate()
    }

    TapHandler {
        acceptedButtons: Qt.RightButton
        onTapped: {
            row.selectedByUser()
            row.showMenu()
        }
    }

    contentItem: RowLayout {
        spacing: 4

        ActionButton {
            visible: row.entryDirectory
            enabled: row.actionsEnabled
            text: row.entryExpanded ? "▾" : "▸"
            Accessible.name: row.entryExpanded ? qsTr("Collapse %1").arg(row.entryName)
                                                : qsTr("Expand %1").arg(row.entryName)
            onClicked: {
                row.selectedByUser()
                row.activate()
            }
        }

        Label {
            Layout.fillWidth: true
            leftPadding: row.entryDirectory ? 0 : 20
            elide: Text.ElideRight
            text: row.entryName
            font.weight: row.opened ? Font.Bold : Font.Normal
            color: row.opened ? Theme.accent : Theme.textColor
        }

        ActionButton {
            id: actions

            enabled: row.actionsEnabled
            text: "⋯"
            Accessible.name: qsTr("Actions for %1").arg(row.entryName)
            ToolTip.text: Accessible.name
            ToolTip.visible: hovered

            onClicked: {
                row.selectedByUser()
                row.showMenu()
            }
        }
    }
}
