import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs

/*
 * Presents explicit choices before losing a draft or writing over a changed file.
 */
Item {
    id: dialogs

    required property WorkspaceController workspace

    Connections {
        target: dialogs.workspace

        function onDraftDecisionRequested(): void {
            draftDecision.open()
        }

        function onConflictRequested(): void {
            conflict.open()
        }
    }

    Dialog {
        id: draftDecision

        title: qsTr("Unsaved changes")
        anchors.centerIn: parent
        width: Math.min(450, dialogs.width - Theme.inset)
        modal: true
        background: DialogSurface {}
        closePolicy: Popup.CloseOnEscape
        onOpened: cancelDraft.forceActiveFocus()
        onRejected: dialogs.workspace.chooseDraft("cancel")

        contentItem: Label {
            text: qsTr("Save your changes before continuing?")
            wrapMode: Text.Wrap
        }

        footer: DialogButtonBox {
            Button {
                text: qsTr("Save")
                DialogButtonBox.buttonRole: DialogButtonBox.ActionRole
                onClicked: {
                    draftDecision.close()
                    dialogs.workspace.chooseDraft("save")
                }
            }

            Button {
                text: qsTr("Discard changes")
                DialogButtonBox.buttonRole: DialogButtonBox.ActionRole
                onClicked: {
                    draftDecision.close()
                    dialogs.workspace.chooseDraft("discard")
                }
            }

            Button {
                id: cancelDraft

                text: qsTr("Cancel")
                DialogButtonBox.buttonRole: DialogButtonBox.RejectRole
            }
        }
    }

    Dialog {
        id: conflict

        title: dialogs.workspace.canOverwriteConflict ? qsTr("File changed on disk") : qsTr("File unavailable")
        anchors.centerIn: parent
        width: Math.min(580, dialogs.width - Theme.inset)
        modal: true
        background: DialogSurface {}
        closePolicy: Popup.CloseOnEscape
        onOpened: cancelConflict.forceActiveFocus()
        onRejected: dialogs.workspace.resolveConflict("cancel")

        contentItem: Label {
            text: dialogs.workspace.conflictMessage
            wrapMode: Text.Wrap
        }

        footer: DialogButtonBox {
            Button {
                text: qsTr("Load from disk")
                enabled: dialogs.workspace.canReloadConflict
                DialogButtonBox.buttonRole: DialogButtonBox.ActionRole
                onClicked: {
                    conflict.close()
                    dialogs.workspace.resolveConflict("reload")
                }
            }

            Button {
                text: qsTr("Save a copy")
                DialogButtonBox.buttonRole: DialogButtonBox.ActionRole
                onClicked: {
                    conflict.close()
                    const path = dialogs.workspace.documentUrl.toString()
                    copyPicker.currentFolder = path.slice(0, path.lastIndexOf("/") + 1)
                    copyPicker.open()
                }
            }

            Button {
                text: dialogs.workspace.conflictMissing ? qsTr("Restore file") : qsTr("Replace on disk")
                enabled: dialogs.workspace.canOverwriteConflict
                DialogButtonBox.buttonRole: DialogButtonBox.ActionRole
                onClicked: {
                    conflict.close()
                    dialogs.workspace.resolveConflict("overwrite")
                }
            }

            Button {
                id: cancelConflict

                text: qsTr("Cancel")
                DialogButtonBox.buttonRole: DialogButtonBox.RejectRole
            }
        }
    }

    FileDialog {
        id: copyPicker

        parentWindow: dialogs.Window.window
        title: qsTr("Save a copy")
        fileMode: FileDialog.SaveFile
        defaultSuffix: "md"
        nameFilters: [qsTr("Markdown files (*.md *.markdown)")]

        onAccepted: dialogs.workspace.saveCopy(selectedFile)
        onRejected: dialogs.workspace.resolveConflict("cancel")
    }
}
