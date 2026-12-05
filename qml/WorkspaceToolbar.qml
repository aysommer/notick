import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

/*
 * Keeps project navigation, document modes and file actions in the window header.
 */
ToolBar {
    id: toolbar

    required property WorkspaceController workspace
    required property WorkspaceDialogs dialogs
    required property WorkspacePage page
    signal searchRequested()

    padding: 6
    leftPadding: Theme.inset
    rightPadding: Theme.inset

    background: Rectangle {
        color: Theme.panelColor

        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            height: 1
            color: Theme.panelBorderColor
        }
    }

    contentItem: ColumnLayout {
        spacing: 4

        RowLayout {
            Layout.fillWidth: true

            ToolButton {
                text: qsTr("Projects")
                visible: toolbar.workspace.workspaceVisible
                enabled: !toolbar.workspace.busy
                onClicked: {
                    toolbar.page.saveScroll()
                    toolbar.workspace.showProjects()
                }
            }

            ToolButton {
                text: qsTr("Files")
                visible: toolbar.workspace.workspaceVisible && toolbar.workspace.projectFolder.toString().length > 0
                checkable: true
                checked: toolbar.page.treeVisible
                onClicked: toolbar.page.treeVisible = checked
            }

            ToolButton {
                text: qsTr("Open folder")
                visible: !toolbar.workspace.workspaceVisible
                enabled: !toolbar.workspace.busy
                onClicked: toolbar.dialogs.pickProjectFolder()
            }

            ToolButton {
                text: qsTr("Create project")
                visible: !toolbar.workspace.workspaceVisible
                enabled: !toolbar.workspace.busy
                onClicked: toolbar.dialogs.pickNewProjectFolder()
            }

            ToolButton {
                text: qsTr("Open file")
                enabled: !toolbar.workspace.busy
                onClicked: {
                    toolbar.page.saveScroll()
                    toolbar.dialogs.pickFile()
                }
            }

            Label {
                Layout.fillWidth: true
                elide: Text.ElideMiddle
                text: toolbar.workspace.workspaceVisible
                      ? toolbar.workspace.documentPath || toolbar.workspace.projectName : ""
                color: Theme.textColor
            }

            BusyIndicator {
                visible: running
                running: toolbar.workspace.busy
                Layout.preferredWidth: 24
                Layout.preferredHeight: 24
            }

            ToolButton {
                text: qsTr("Search project")
                visible: toolbar.workspace.workspaceVisible && toolbar.workspace.projectId.length > 0
                ToolTip.text: qsTr("Search project (Ctrl+K)")
                ToolTip.visible: hovered
                onClicked: toolbar.searchRequested()
            }

            ToolButton {
                id: settingsButton

                text: qsTr("Settings")
                onClicked: settingsMenu.popup(settingsButton, 0, settingsButton.height)

                Menu {
                    id: settingsMenu

                    MenuItem {
                        text: qsTr("Reopen last project on startup")
                        checkable: true
                        checked: toolbar.workspace.restoreLastProject
                        onTriggered: toolbar.workspace.restoreLastProject = checked
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            visible: toolbar.workspace.workspaceVisible && toolbar.workspace.editable

            ButtonGroup {
                id: modes
            }

            ToolButton {
                text: qsTr("Read")
                checkable: true
                checked: toolbar.page.mode === "read"
                ButtonGroup.group: modes
                onClicked: toolbar.page.switchMode("read")
            }

            ToolButton {
                text: qsTr("Visual")
                checkable: true
                checked: toolbar.page.mode === "visual"
                ButtonGroup.group: modes
                onClicked: toolbar.page.switchMode("visual")
            }

            ToolButton {
                text: qsTr("Source")
                checkable: true
                checked: toolbar.page.mode === "source"
                ButtonGroup.group: modes
                onClicked: toolbar.page.switchMode("source")
            }

            Label {
                Layout.fillWidth: true
                color: Theme.secondaryTextColor
                elide: Text.ElideRight
                text: toolbar.workspace.diskChanged ? qsTr("File changed on disk")
                    : toolbar.workspace.dirty ? qsTr("Unsaved changes") : qsTr("Saved")
            }

            ToolButton {
                text: qsTr("Outline")
                visible: toolbar.page.mode === "read"
                enabled: toolbar.page.hasOutline
                checkable: true
                checked: toolbar.page.contentsVisible
                onClicked: toolbar.page.contentsVisible = checked
            }

            ToolButton {
                text: qsTr("Save")
                enabled: toolbar.workspace.dirty && !toolbar.workspace.busy
                onClicked: toolbar.workspace.saveDocument()
            }

            ToolButton {
                text: qsTr("Close file")
                enabled: !toolbar.workspace.busy
                onClicked: {
                    toolbar.page.saveScroll()
                    toolbar.workspace.closeDocument()
                }
            }
        }
    }
}
