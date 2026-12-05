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

    topPadding: 8
    bottomPadding: 8
    leftPadding: Theme.inset
    rightPadding: Theme.inset

    background: GlassSurface {
        radius: 0
        border.width: 0

        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            height: 1
            color: Theme.panelBorderColor
        }
    }

    ReadingSettings {
        id: readingSettings
    }

    contentItem: ColumnLayout {
        spacing: 5

        RowLayout {
            Layout.fillWidth: true

            ActionButton {
                text: qsTr("Projects")
                visible: toolbar.workspace.workspaceVisible
                enabled: !toolbar.workspace.busy
                onClicked: {
                    toolbar.page.saveScroll()
                    toolbar.workspace.showProjects()
                }
            }

            ActionButton {
                text: qsTr("Files")
                visible: toolbar.workspace.workspaceVisible && toolbar.workspace.projectFolder.toString().length > 0
                checkable: true
                checked: toolbar.page.treeVisible
                onClicked: toolbar.page.treeVisible = checked
            }

            ActionButton {
                text: qsTr("Open folder")
                visible: !toolbar.workspace.workspaceVisible
                enabled: !toolbar.workspace.busy
                onClicked: toolbar.dialogs.pickProjectFolder()
            }

            ActionButton {
                text: qsTr("Create project")
                visible: !toolbar.workspace.workspaceVisible
                enabled: !toolbar.workspace.busy
                onClicked: toolbar.dialogs.pickNewProjectFolder()
            }

            ActionButton {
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

            ActionButton {
                text: qsTr("Search project")
                prominent: true
                visible: toolbar.workspace.workspaceVisible && toolbar.workspace.projectId.length > 0
                ToolTip.text: qsTr("Search project (Ctrl+K)")
                ToolTip.visible: hovered
                onClicked: toolbar.searchRequested()
            }

            ActionButton {
                id: settingsButton

                text: qsTr("Settings")
                onClicked: settingsMenu.popup(settingsButton, 0, settingsButton.height)

                ActionMenu {
                    id: settingsMenu

                    ActionMenu {
                        title: qsTr("Appearance")

                        MenuItem {
                            text: qsTr("System")
                            checkable: true
                            checked: Theme.colorMode === "system"
                            onTriggered: Theme.colorMode = "system"
                        }

                        MenuItem {
                            text: qsTr("Light")
                            checkable: true
                            checked: Theme.colorMode === "light"
                            onTriggered: Theme.colorMode = "light"
                        }

                        MenuItem {
                            text: qsTr("Dark")
                            checkable: true
                            checked: Theme.colorMode === "dark"
                            onTriggered: Theme.colorMode = "dark"
                        }
                    }

                    MenuItem {
                        text: qsTr("Reading settings…")
                        onTriggered: readingSettings.open()
                    }

                    MenuSeparator {}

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
            spacing: 5
            visible: toolbar.workspace.workspaceVisible && toolbar.workspace.editable

            ButtonGroup {
                id: modes
            }

            ActionButton {
                text: qsTr("Read")
                symbol: "read"
                checkable: true
                checked: toolbar.page.mode === "read"
                ButtonGroup.group: modes
                onClicked: toolbar.page.switchMode("read")
            }

            ActionButton {
                text: qsTr("Visual")
                symbol: "visual"
                checkable: true
                checked: toolbar.page.mode === "visual"
                ButtonGroup.group: modes
                onClicked: toolbar.page.switchMode("visual")
            }

            ActionButton {
                text: qsTr("Source")
                symbol: "source"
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

            ActionButton {
                text: qsTr("Outline")
                symbol: "outline"
                visible: toolbar.page.mode === "read"
                enabled: toolbar.page.hasOutline
                checkable: true
                checked: toolbar.page.contentsVisible
                onClicked: toolbar.page.contentsVisible = checked
            }

            ActionButton {
                text: qsTr("Save")
                symbol: "save"
                prominent: true
                enabled: toolbar.workspace.dirty && !toolbar.workspace.busy
                onClicked: toolbar.workspace.saveDocument()
            }

            ActionButton {
                text: qsTr("Close file")
                symbol: "close"
                enabled: !toolbar.workspace.busy
                onClicked: {
                    toolbar.page.saveScroll()
                    toolbar.workspace.closeDocument()
                }
            }
        }
    }
}
