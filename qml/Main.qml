import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

/*
 * Hosts the project registry, active workspace and shared operation feedback.
 */
ApplicationWindow {
    id: window

    title: qsTr("notick")
    visible: true
    width: 1024
    height: 720
    minimumWidth: 640
    minimumHeight: 420
    color: Theme.windowColor

    header: WorkspaceToolbar {
        workspace: workspaceController
        dialogs: workspaceDialogs
        page: workspacePage
        onSearchRequested: searchDialog.open()
    }

    onClosing: event => {
        if (workspaceController.busy) {
            event.accepted = false
            return
        }
        workspacePage.saveScroll()
        if (workspaceController.dirty) {
            event.accepted = false
            workspaceController.requestClose()
        } else {
            workspaceController.saveSession()
        }
    }

    DocumentDialogs {
        anchors.fill: parent
        workspace: workspaceController
    }

    SearchController {
        id: searchController
    }

    SearchDialog {
        id: searchDialog

        workspace: workspaceController
        search: searchController
    }

    Shortcut {
        sequence: "Ctrl+K"
        enabled: workspaceController.workspaceVisible && workspaceController.projectId.length > 0
        onActivated: searchDialog.open()
    }

    WorkspaceController {
        id: workspaceController

        Component.onCompleted: start()
        onCloseApproved: window.close()
        onSearchFilesChanged: searchController.refresh()
        onWorkspaceChanged: {
            if (searchDialog.visible)
                searchDialog.close()
            searchController.setProject(workspaceVisible ? projectId : "",
                                        workspaceVisible ? projectFolder : "")
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.inset
        spacing: Theme.spacing

        Pane {
            Layout.fillWidth: true
            visible: workspaceController.error.length > 0

            contentItem: RowLayout {
                Label {
                    Layout.fillWidth: true
                    text: workspaceController.error
                    wrapMode: Text.WordWrap
                    Accessible.role: Accessible.AlertMessage
                }

                ToolButton {
                    text: qsTr("Dismiss")
                    onClicked: workspaceController.clearError()
                }
            }
        }

        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: workspaceController.workspaceVisible ? 1 : 0

            ProjectsPage {
                workspace: workspaceController
                dialogs: workspaceDialogs
            }

            WorkspacePage {
                id: workspacePage

                workspace: workspaceController
                dialogs: workspaceDialogs
            }
        }
    }

    WorkspaceDialogs {
        id: workspaceDialogs

        anchors.fill: parent
        workspace: workspaceController
    }
}
