import QtQuick
import QtQuick.Dialogs

/*
 * Owns workspace prompts and the system folder and file pickers.
 */
Item {
    id: dialogs

    required property WorkspaceController workspace

    function pickProjectFolder(): void {
        folderPicker.operation = "open"
        folderPicker.title = qsTr("Open project folder")
        folderPicker.open()
    }

    function pickNewProjectFolder(): void {
        folderPicker.operation = "create"
        folderPicker.title = qsTr("Choose or create a project folder")
        folderPicker.open()
    }

    function pickFile(): void {
        filePicker.open()
    }

    function locateProject(id: string): void {
        folderPicker.operation = "locate"
        folderPicker.target = id
        folderPicker.title = qsTr("Locate project folder")
        folderPicker.open()
    }

    function renameProject(id: string, name: string): void {
        nameDialog.ask(qsTr("Rename project"), qsTr("Display name"), name, false,
                       value => dialogs.workspace.renameProject(id, value))
    }

    function removeProject(id: string, name: string): void {
        confirmation.ask(qsTr("Remove project"),
                         qsTr("Remove “%1” from Projects? Its files will stay on disk.").arg(name),
                         () => dialogs.workspace.removeProject(id))
    }

    function addEntry(parentPath: string, directory: bool): void {
        nameDialog.ask(directory ? qsTr("New folder") : qsTr("New Markdown file"),
                       directory ? qsTr("Folder name") : qsTr("File name with .md or .markdown"),
                       directory ? "" : "Untitled.md", false,
                       value => dialogs.workspace.createEntry(parentPath, value, directory))
    }

    function renameEntry(path: string, name: string): void {
        nameDialog.ask(qsTr("Rename item"),
                       qsTr("New name. Renaming can break relative links."), name, false,
                       value => dialogs.workspace.renameEntry(path, value))
    }

    function moveEntry(path: string): void {
        folderPicker.operation = "move"
        folderPicker.target = path
        folderPicker.title = qsTr("Choose a destination inside the project")
        folderPicker.currentFolder = workspace.projectFolder
        folderPicker.open()
    }

    function deleteEntry(path: string, name: string, permanently: bool): void {
        const heading = permanently ? qsTr("Delete permanently") : qsTr("Move to Recycle Bin")
        const detail = permanently
            ? qsTr("Permanently delete “%1” and its contents? This cannot be undone.").arg(name)
            : qsTr("Move “%1” to the Recycle Bin?").arg(name)
        confirmation.ask(heading, detail, () => dialogs.workspace.deleteEntry(path, permanently))
    }

    FolderDialog {
        id: folderPicker

        property string operation
        property string target

        parentWindow: dialogs.Window.window

        onAccepted: {
            const folder = selectedFolder
            switch (operation) {
            case "open":
                dialogs.workspace.openFolder(folder)
                break
            case "create":
                nameDialog.ask(qsTr("Create project"),
                               qsTr("New subfolder name. Leave blank to use the selected empty folder."),
                               "", true, value => dialogs.workspace.createProject(folder, value))
                break
            case "locate":
                dialogs.workspace.relinkProject(target, folder)
                break
            case "move":
                const path = target
                confirmation.ask(qsTr("Move item"),
                                 qsTr("Move this item? Existing relative links may break."),
                                 () => dialogs.workspace.moveEntry(path, folder))
                break
            }
        }
    }

    FileDialog {
        id: filePicker

        parentWindow: dialogs.Window.window
        title: qsTr("Open Markdown file")
        nameFilters: [qsTr("Markdown files (*.md *.markdown)")]

        onAccepted: dialogs.workspace.openFile(selectedFile)
    }

    NameDialog {
        id: nameDialog
    }

    ConfirmationDialog {
        id: confirmation
    }
}
