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

    Timer {
        id: savedFeedback
        interval: 1800
    }

    Connections {
        target: toolbar.workspace

        function onDocumentSaved() {
            savedFeedback.restart()
        }

        function onDocumentChanged() {
            savedFeedback.stop()
        }

        function onDraftChanged() {
            if (toolbar.workspace.dirty)
                savedFeedback.stop()
        }
    }

    contentItem: ColumnLayout {
        spacing: 5

        RowLayout {
            id: headerRow

            readonly property real sideWidth: Math.max(navigation.implicitWidth, utilities.implicitWidth)

            Layout.fillWidth: true

            Item {
                Layout.minimumWidth: headerRow.sideWidth
                Layout.preferredHeight: navigation.implicitHeight

                RowLayout {
                    id: navigation
                    anchors.left: parent.left
                    anchors.verticalCenter: parent.verticalCenter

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
                }
            }

            FadingLabel {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                elide: Text.ElideMiddle
                text: !toolbar.workspace.workspaceVisible ? ""
                      : toolbar.workspace.documentPath.split(/[/\\]/).pop() || toolbar.workspace.projectName
                color: Theme.textColor
            }

            Item {
                Layout.minimumWidth: headerRow.sideWidth
                Layout.preferredHeight: utilities.implicitHeight

                RowLayout {
                    id: utilities
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter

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
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 5
            visible: toolbar.workspace.workspaceVisible && toolbar.workspace.editable

            Pane {
                padding: 3
                background: Rectangle {
                    radius: Theme.controlRadius + 3
                    color: Theme.hoverColor
                }

                ButtonGroup {
                    id: modes
                }

                contentItem: RowLayout {
                    spacing: 2

                    ActionButton {
                        text: qsTr("Read")
                        symbol: "read"
                        checkable: true
                        checked: toolbar.page.mode === "read"
                        ButtonGroup.group: modes
                        segment: true
                        onClicked: toolbar.page.switchMode("read")
                    }

                    ActionButton {
                        text: qsTr("Visual")
                        symbol: "visual"
                        checkable: true
                        checked: toolbar.page.mode === "visual"
                        ButtonGroup.group: modes
                        segment: true
                        onClicked: toolbar.page.switchMode("visual")
                    }

                    ActionButton {
                        text: qsTr("Source")
                        symbol: "source"
                        checkable: true
                        checked: toolbar.page.mode === "source"
                        ButtonGroup.group: modes
                        segment: true
                        onClicked: toolbar.page.switchMode("source")
                    }
                }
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

            FadingLabel {
                Layout.fillWidth: true
                color: Theme.secondaryTextColor
                elide: Text.ElideRight
                text: toolbar.workspace.diskChanged ? qsTr("File changed on disk")
                    : toolbar.workspace.dirty ? qsTr("Unsaved changes") : ""
            }

            ActionButton {
                text: savedFeedback.running ? qsTr("Saved") : qsTr("Save")
                showLabel: savedFeedback.running
                caption: qsTr("Saved")
                symbol: "save"
                ToolTip.text: text
                ToolTip.visible: enabled && hovered
                prominent: true
                enabled: toolbar.workspace.dirty && !toolbar.workspace.busy
                onClicked: toolbar.workspace.saveDocument()
            }

            ActionButton {
                text: qsTr("Close file")
                showLabel: false
                symbol: "close"
                ToolTip.text: text
                ToolTip.visible: enabled && hovered
                enabled: !toolbar.workspace.busy
                onClicked: {
                    toolbar.page.saveScroll()
                    toolbar.workspace.closeDocument()
                }
            }
        }
    }

    component FadingLabel: Label {
        Behavior on text {
            enabled: Theme.transitionDuration > 0
            SequentialAnimation {
                NumberAnimation { property: "opacity"; to: 0; duration: Theme.transitionDuration / 2 }
                PropertyAction {}
                NumberAnimation { property: "opacity"; to: 1; duration: Theme.transitionDuration }
            }
        }
    }
}
