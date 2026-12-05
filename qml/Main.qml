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

    font.pixelSize: 14
    palette.window: Theme.windowColor
    palette.windowText: Theme.textColor
    palette.base: Theme.raisedColor
    palette.text: Theme.textColor
    palette.button: Theme.raisedColor
    palette.buttonText: Theme.textColor
    palette.highlight: Theme.accent
    palette.highlightedText: Theme.accentText
    palette.link: Theme.accent
    palette.mid: Theme.panelBorderColor

    background: Rectangle {
        gradient: Gradient {
            GradientStop { position: 0.0; color: Theme.backdrop }
            GradientStop { position: 0.38; color: Theme.backdropMiddle }
            GradientStop { position: 1.0; color: Theme.windowColor }
        }
    }

    header: WorkspaceToolbar {
        workspace: workspaceController
        dialogs: workspaceDialogs
        page: workspacePage
        onSearchRequested: searchDialog.showSearch()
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
        // The modal overlay still blocks window shortcuts during its exit transition.
        context: searchDialog.closing ? Qt.ApplicationShortcut : Qt.WindowShortcut
        enabled: workspaceController.workspaceVisible && workspaceController.projectId.length > 0
        onActivated: searchDialog.showSearch()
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
