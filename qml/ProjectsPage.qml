pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

/*
 * Lists registered projects and their available actions.
 */
ColumnLayout {
    id: page

    required property WorkspaceController workspace
    required property WorkspaceDialogs dialogs

    spacing: Theme.spacing

    Label {
        text: qsTr("Projects")
        color: Theme.textColor
        font.pixelSize: 28
        font.weight: Font.DemiBold
        Accessible.role: Accessible.Heading
        Layout.fillWidth: true
    }

    Panel {
        Layout.fillWidth: true
        Layout.fillHeight: true

        Label {
            anchors.centerIn: parent
            visible: projectsList.count === 0
            text: qsTr("No projects yet.")
            color: Theme.secondaryTextColor
        }

        ListView {
            id: projectsList

            anchors.fill: parent
            clip: true
            spacing: Theme.spacing
            model: page.workspace.projects
            keyNavigationEnabled: true

            ScrollBar.vertical: ScrollBar {}

            delegate: ItemDelegate {
                id: projectRow

                required property var modelData

                width: ListView.view.width
                enabled: !page.workspace.busy
                Accessible.name: modelData.name
                Accessible.description: modelData.available ? modelData.path : qsTr("Folder unavailable")
                onClicked: {
                    if (modelData.available)
                        page.workspace.openProject(modelData.id)
                    else
                        page.dialogs.locateProject(modelData.id)
                }

                background: Rectangle {
                    radius: Theme.controlRadius
                    color: projectRow.highlighted ? Theme.selectedColor
                        : projectRow.hovered ? Theme.hoverColor : "transparent"
                    border.width: projectRow.visualFocus ? 2 : 0
                    border.color: Theme.accent
                }

                contentItem: RowLayout {
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 4

                        Label {
                            Layout.fillWidth: true
                            elide: Text.ElideRight
                            text: projectRow.modelData.name
                            font.weight: Font.DemiBold
                        }

                        Label {
                            Layout.fillWidth: true
                            elide: Text.ElideMiddle
                            color: Theme.secondaryTextColor
                            text: projectRow.modelData.path
                        }

                        Label {
                            Layout.fillWidth: true
                            elide: Text.ElideRight
                            color: Theme.secondaryTextColor
                            text: projectRow.modelData.available
                                  ? qsTr("Last opened %1").arg(projectRow.modelData.lastOpened)
                                  : qsTr("Folder unavailable")
                        }
                    }

                    ActionButton {
                        id: projectActionsButton

                        text: "⋯"
                        Accessible.name: qsTr("Actions for %1").arg(projectRow.modelData.name)
                        ToolTip.text: Accessible.name
                        ToolTip.visible: hovered
                        onClicked: projectMenu.open()

                        ActionMenu {
                            id: projectMenu

                            y: projectActionsButton.height

                            MenuItem {
                                text: qsTr("Open project")
                                enabled: projectRow.modelData.available
                                onTriggered: page.workspace.openProject(projectRow.modelData.id)
                            }

                            MenuItem {
                                text: qsTr("Show in File Explorer")
                                enabled: projectRow.modelData.available
                                onTriggered: page.workspace.revealProject(projectRow.modelData.id)
                            }

                            MenuItem {
                                text: qsTr("Locate folder…")
                                onTriggered: page.dialogs.locateProject(projectRow.modelData.id)
                            }

                            MenuItem {
                                text: qsTr("Rename project…")
                                onTriggered: page.dialogs.renameProject(projectRow.modelData.id, projectRow.modelData.name)
                            }

                            MenuSeparator {}

                            MenuItem {
                                text: qsTr("Remove from Projects…")
                                onTriggered: page.dialogs.removeProject(projectRow.modelData.id, projectRow.modelData.name)
                            }
                        }
                    }
                }
            }
        }
    }
}
