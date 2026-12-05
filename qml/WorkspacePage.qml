import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

/*
 * Shows the project tree and a read-only source preview of the opened document.
 */
ColumnLayout {
    id: page

    required property WorkspaceController workspace
    required property WorkspaceDialogs dialogs

    function saveScroll(): void {
        if (visible)
            workspace.storeScroll(projectTree.scrollPosition(), documentView.contentY)
    }

    spacing: Theme.spacing

    Connections {
        target: page.workspace

        function onTreeRestored(): void {
            Qt.callLater(() => projectTree.restoreScroll(page.workspace.treeScroll))
        }

        function onDocumentScrollRestored(): void {
            Qt.callLater(() => {
                documentView.contentY = Math.min(page.workspace.documentScroll,
                                                 Math.max(0, documentView.contentHeight - documentView.height))
            })
        }
    }

    RowLayout {
        Layout.fillWidth: true

        Button {
            text: qsTr("Projects")
            enabled: !page.workspace.busy
            onClicked: {
                page.saveScroll()
                page.workspace.showProjects()
            }
        }

        Label {
            Layout.fillWidth: true
            elide: Text.ElideMiddle
            color: Theme.textColor
            text: page.workspace.documentPath || page.workspace.projectName
        }

        BusyIndicator {
            visible: running
            running: page.workspace.busy
            Layout.preferredWidth: 24
            Layout.preferredHeight: 24
        }

        Button {
            text: qsTr("Open file")
            enabled: !page.workspace.busy
            onClicked: {
                page.saveScroll()
                page.dialogs.pickFile()
            }
        }
    }

    RowLayout {
        Layout.fillWidth: true
        Layout.fillHeight: true
        spacing: Theme.spacing

        ProjectTreePane {
            id: projectTree

            Layout.preferredWidth: 300
            Layout.maximumWidth: 340
            Layout.minimumWidth: 220
            Layout.fillHeight: true
            visible: page.workspace.projectFolder.toString().length > 0

            workspace: page.workspace
            dialogs: page.dialogs

            onOpenDocument: path => {
                page.saveScroll()
                page.workspace.openEntryFile(path)
            }
        }

        Panel {
            Layout.fillWidth: true
            Layout.fillHeight: true

            Label {
                anchors.centerIn: parent
                visible: !documentView.visible
                text: qsTr("Open a Markdown file from the project tree.")
                color: Theme.secondaryTextColor
            }

            Flickable {
                id: documentView

                anchors.fill: parent
                visible: page.workspace.documentPath.length > 0
                clip: true
                contentWidth: width
                contentHeight: document.implicitHeight
                boundsBehavior: Flickable.StopAtBounds

                ScrollBar.vertical: ScrollBar {}

                TextEdit {
                    id: document

                    width: Math.max(0, documentView.width - 12)
                    text: page.workspace.documentText
                    color: Theme.textColor
                    textFormat: TextEdit.PlainText
                    wrapMode: TextEdit.Wrap
                    readOnly: true
                    selectByMouse: true
                    font.pixelSize: 15
                    font.family: "monospace"
                    Accessible.name: qsTr("Markdown source preview")
                }
            }
        }
    }
}
