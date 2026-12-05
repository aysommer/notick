pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

/*
 * Shows the active project's tree, the Read and Source modes and the optional
 * heading index. Both modes use the same in-memory draft.
 */
ColumnLayout {
    id: page

    required property WorkspaceController workspace
    required property WorkspaceDialogs dialogs
    property bool sourceMode: false
    property bool treeVisible: true
    property bool contentsVisible: false
    property real pendingScroll: -1

    function saveScroll(): void {
        if (visible)
            workspace.storeScroll(projectTree.scrollPosition(),
                                  sourceMode ? sourceView.contentY : readView.contentY)
    }

    function restoreScroll(): void {
        if (pendingScroll < 0)
            return
        sourceView.restoreScroll(pendingScroll)
        if (!sourceMode && workspace.documentText.length > 0 && !readView.ready)
            return
        readView.restoreScroll(pendingScroll)
        pendingScroll = -1
    }

    spacing: Theme.spacing

    Connections {
        target: page.workspace

        function onTreeRestored(): void {
            Qt.callLater(() => projectTree.restoreScroll(page.workspace.treeScroll))
        }

        function onDocumentScrollRestored(): void {
            page.pendingScroll = page.workspace.documentScroll
            Qt.callLater(page.restoreScroll)
        }

        function onHeadingRequested(anchor: string): void {
            page.pendingScroll = -1
            page.sourceMode = false
            readView.goToHeading(anchor)
        }
    }

    Shortcut {
        sequence: StandardKey.Save
        enabled: page.visible && page.workspace.editable && !page.workspace.busy
        onActivated: page.workspace.saveDocument()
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

        ToolButton {
            text: qsTr("Files")
            visible: page.workspace.projectFolder.toString().length > 0
            checkable: true
            checked: page.treeVisible
            onClicked: page.treeVisible = checked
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
        visible: page.workspace.editable

        ButtonGroup {
            id: modes
        }

        ToolButton {
            text: qsTr("Read")
            checkable: true
            checked: !page.sourceMode
            ButtonGroup.group: modes
            onClicked: page.sourceMode = false
        }

        ToolButton {
            text: qsTr("Source")
            checkable: true
            checked: page.sourceMode
            ButtonGroup.group: modes
            onClicked: page.sourceMode = true
        }

        Label {
            Layout.fillWidth: true
            color: Theme.secondaryTextColor
            elide: Text.ElideRight
            text: page.workspace.diskChanged ? qsTr("File changed on disk")
                : page.workspace.dirty ? qsTr("Unsaved changes") : qsTr("Saved")
        }

        ToolButton {
            text: qsTr("Outline")
            visible: !page.sourceMode
            enabled: readView.headings.length > 0
            checkable: true
            checked: page.contentsVisible
            onClicked: page.contentsVisible = checked
        }

        Button {
            text: qsTr("Save")
            enabled: page.workspace.dirty && !page.workspace.busy
            onClicked: page.workspace.saveDocument()
        }

        ToolButton {
            text: qsTr("Close file")
            enabled: !page.workspace.busy
            onClicked: {
                page.saveScroll()
                page.workspace.closeDocument()
            }
        }
    }

    RowLayout {
        Layout.fillWidth: true
        Layout.fillHeight: true
        spacing: Theme.spacing

        ProjectTreePane {
            id: projectTree

            Layout.preferredWidth: 270
            Layout.minimumWidth: 180
            Layout.fillHeight: true
            visible: page.treeVisible && page.workspace.projectFolder.toString().length > 0

            workspace: page.workspace
            dialogs: page.dialogs

            onOpenDocument: path => {
                page.saveScroll()
                page.workspace.openEntryFile(path)
            }
        }

        Panel {
            Layout.fillWidth: true
            Layout.minimumWidth: 160
            Layout.fillHeight: true

            Label {
                anchors.fill: parent
                visible: !page.workspace.editable
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                wrapMode: Text.WordWrap
                text: qsTr("Open a Markdown file from the project tree.")
                color: Theme.secondaryTextColor
            }

            ReadEditor {
                id: readView

                anchors.fill: parent
                visible: page.workspace.editable && !page.sourceMode
                workspace: page.workspace

                onContentHeightChanged: {
                    if (page.pendingScroll >= 0)
                        Qt.callLater(page.restoreScroll)
                }
                onReadyChanged: {
                    if (ready && page.pendingScroll >= 0)
                        Qt.callLater(page.restoreScroll)
                }
            }

            SourceEditor {
                id: sourceView

                anchors.fill: parent
                visible: page.workspace.editable && page.sourceMode
                workspace: page.workspace
            }
        }

        Panel {
            Layout.preferredWidth: 180
            Layout.fillHeight: true
            visible: page.workspace.editable && page.contentsVisible
                     && !page.sourceMode && readView.headings.length > 0
            padding: Theme.spacing

            ColumnLayout {
                anchors.fill: parent
                spacing: Theme.spacing

                Label {
                    text: qsTr("Outline")
                    font.weight: Font.DemiBold
                    Accessible.role: Accessible.Heading
                }

                ListView {
                    id: outline

                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    model: readView.headings
                    clip: true
                    Accessible.name: qsTr("Document outline")

                    ScrollBar.vertical: ScrollBar {}

                    delegate: ItemDelegate {
                        id: headingRow

                        required property var modelData

                        width: ListView.view.width
                        leftPadding: 8 + Math.max(0, modelData.level - 1) * 8
                        text: modelData.title
                        Accessible.name: modelData.title
                        contentItem: Label {
                            text: headingRow.text
                            elide: Text.ElideRight
                            verticalAlignment: Text.AlignVCenter
                        }

                        onClicked: readView.goToHeading(modelData.id)
                    }
                }
            }
        }
    }
}
