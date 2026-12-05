pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

/*
 * Shows the active project's virtualized tree and dispatches row-specific actions.
 */
Panel {
    id: pane

    required property WorkspaceController workspace
    required property WorkspaceDialogs dialogs
    signal openDocument(string path)

    function scrollPosition(): real {
        return tree.contentY - tree.originY
    }

    function restoreScroll(position: real): void {
        tree.forceLayout()
        tree.contentY = tree.originY + Math.min(position, Math.max(0, tree.contentHeight - tree.height))
    }

    padding: Theme.spacing

    ColumnLayout {
        anchors.fill: parent
        spacing: Theme.spacing

        RowLayout {
            Layout.fillWidth: true

            Label {
                Layout.fillWidth: true
                elide: Text.ElideRight
                text: pane.workspace.projectName
                color: Theme.textColor
                font.weight: Font.DemiBold
            }

            ActionButton {
                text: "+"
                enabled: pane.workspace.projectAvailable && !pane.workspace.busy
                Accessible.name: qsTr("Create in project folder")
                ToolTip.text: Accessible.name
                ToolTip.visible: hovered
                onClicked: entryMenu.showFor("", "", true, this)
            }

            ActionButton {
                text: qsTr("Refresh")
                enabled: !pane.workspace.busy
                Accessible.name: qsTr("Refresh project tree")
                onClicked: {
                    pane.workspace.clearError()
                    pane.workspace.refresh()
                }
            }
        }

        Label {
            Layout.fillWidth: true
            Layout.alignment: Qt.AlignTop
            visible: !pane.workspace.projectAvailable
            wrapMode: Text.WordWrap
            text: qsTr("Project folder unavailable.")
            color: Theme.secondaryTextColor
        }

        ListView {
            id: tree

            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: pane.workspace.projectAvailable
            clip: true
            focus: true
            keyNavigationEnabled: true
            reuseItems: true
            model: pane.workspace.tree

            Accessible.name: qsTr("Project files")
            ScrollBar.vertical: ScrollBar {}

            Keys.onLeftPressed: currentIndex = pane.workspace.tree.navigate(currentIndex, false)
            Keys.onRightPressed: currentIndex = pane.workspace.tree.navigate(currentIndex, true)
            Keys.onReturnPressed: {
                const row = currentItem as TreeRow
                if (row)
                    row.activate()
            }
            Keys.onEnterPressed: {
                const row = currentItem as TreeRow
                if (row)
                    row.activate()
            }
            Keys.onPressed: event => {
                if (event.key === Qt.Key_Menu || (event.key === Qt.Key_F10 && (event.modifiers & Qt.ShiftModifier))) {
                    const row = currentItem as TreeRow
                    if (row) {
                        row.showMenu()
                        event.accepted = true
                    }
                }
            }

            delegate: TreeRow {
                width: ListView.view.width
                selected: ListView.isCurrentItem
                opened: entryPath === pane.workspace.openEntry
                actionsEnabled: !pane.workspace.busy

                onSelectedByUser: {
                    tree.currentIndex = index
                    tree.forceActiveFocus()
                }
                onActivated: {
                    if (entryDirectory)
                        pane.workspace.tree.setExpanded(entryPath, !entryExpanded)
                    else
                        pane.openDocument(entryPath)
                }
                onMenuRequested: button => entryMenu.showFor(entryPath, entryName, entryDirectory, button)
            }
        }
    }

    ActionMenu {
        id: entryMenu

        property string entryPath: ""
        property string entryName: ""
        property bool directory: false

        function showFor(path: string, name: string, folder: bool, item: Item): void {
            entryPath = path
            entryName = name
            directory = folder
            popup(item, 0, item.height)
        }

        MenuItem {
            text: qsTr("New Markdown file…")
            visible: entryMenu.directory
            height: visible ? implicitHeight : 0
            onTriggered: pane.dialogs.addEntry(entryMenu.entryPath, false)
        }

        MenuItem {
            text: qsTr("New folder…")
            visible: entryMenu.directory
            height: visible ? implicitHeight : 0
            onTriggered: pane.dialogs.addEntry(entryMenu.entryPath, true)
        }

        MenuItem {
            text: qsTr("Rename…")
            visible: entryMenu.entryPath.length > 0
            height: visible ? implicitHeight : 0
            onTriggered: pane.dialogs.renameEntry(entryMenu.entryPath, entryMenu.entryName)
        }

        MenuItem {
            text: qsTr("Move…")
            visible: entryMenu.entryPath.length > 0
            height: visible ? implicitHeight : 0
            onTriggered: pane.dialogs.moveEntry(entryMenu.entryPath)
        }

        MenuItem {
            text: qsTr("Move to Recycle Bin…")
            visible: entryMenu.entryPath.length > 0
            height: visible ? implicitHeight : 0
            onTriggered: pane.dialogs.deleteEntry(entryMenu.entryPath, entryMenu.entryName, false)
        }

        MenuItem {
            text: qsTr("Delete permanently…")
            visible: entryMenu.entryPath.length > 0
            height: visible ? implicitHeight : 0
            onTriggered: pane.dialogs.deleteEntry(entryMenu.entryPath, entryMenu.entryName, true)
        }
    }
}
