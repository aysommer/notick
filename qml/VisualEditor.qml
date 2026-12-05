pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

/*
 * Shows editable top-level Markdown blocks and shares the workspace draft.
 */
ColumnLayout {
    id: view

    required property WorkspaceController workspace
    signal sourceRequested(int position)
    property string problem: ""

    function refresh(): void {
        if (visible)
            preview.update(workspace.documentText, workspace.documentUrl, workspace.projectFolder, Theme.dark, true)
    }

    function scrollPosition(): real {
        return blocks.contentY - blocks.originY
    }

    function restoreScroll(position: real): void {
        blocks.forceLayout()
        blocks.contentY = blocks.originY + Math.max(0, Math.min(position, blocks.contentHeight - blocks.height))
    }

    function labelFor(kind: string): string {
        switch (kind) {
        case "paragraph": return qsTr("Paragraph")
        case "heading": return qsTr("Heading")
        case "list": return qsTr("List")
        case "quote": return qsTr("Quote")
        case "code": return qsTr("Code block")
        case "table": return qsTr("Table")
        default: return qsTr("Source")
        }
    }

    function openBlock(block: var): void {
        if (!preview.current || workspace.busy)
            return
        if (!block.editable)
            sourceRequested(block.position)
        else
            editor.editBlock(block.kind, labelFor(block.kind), block.index, block.fields, false)
    }

    function removeBlock(block: var): void {
        const document = workspace.documentUrl
        const source = workspace.documentText
        confirmation.ask(qsTr("Remove block"), qsTr("Remove the selected Markdown block?"), () => {
            view.problem = view.workspace.editVisual(document, source, "remove", block.index, block.kind, {})
        })
    }

    spacing: Theme.spacing
    onVisibleChanged: refresh()
    Component.onCompleted: refresh()

    Connections {
        target: view.workspace

        function onDraftChanged(): void {
            view.refresh()
        }

        function onDocumentChanged(): void {
            blocks.currentIndex = -1
            view.problem = ""
            view.refresh()
        }
    }

    Connections {
        target: Theme

        function onDarkChanged(): void {
            view.refresh()
        }
    }

    MarkdownPreview {
        id: preview
    }

    VisualBlockDialog {
        id: editor

        workspace: view.workspace
    }

    ConfirmationDialog {
        id: confirmation

        parent: Overlay.overlay
    }

    Shortcut {
        sequences: [StandardKey.Undo]
        enabled: view.visible && !editor.visible && !confirmation.visible && view.workspace.canUndoVisual
        onActivated: view.workspace.undoVisual()
    }

    Shortcut {
        sequences: [StandardKey.Redo]
        enabled: view.visible && !editor.visible && !confirmation.visible && view.workspace.canRedoVisual
        onActivated: view.workspace.redoVisual()
    }

    RowLayout {
        Layout.fillWidth: true

        Button {
            id: insertButton

            text: qsTr("Insert block")
            enabled: preview.current && !view.workspace.busy
            onClicked: insertMenu.popup(insertButton, 0, insertButton.height)
        }

        ActionButton {
            text: qsTr("Undo")
            enabled: view.workspace.canUndoVisual && !view.workspace.busy
            onClicked: view.workspace.undoVisual()
        }

        ActionButton {
            text: qsTr("Redo")
            enabled: view.workspace.canRedoVisual && !view.workspace.busy
            onClicked: view.workspace.redoVisual()
        }

        Item { Layout.fillWidth: true }

        VisualBlockMenu {
            id: insertMenu

            onKindSelected: (kind, label) => {
                if (!preview.current)
                    return
                const block = blocks.currentIndex >= 0 ? preview.blocks[blocks.currentIndex] : null
                editor.insertBlock(kind, label, block && block.editable ? block.index : -1)
            }
        }
    }

    Label {
        Layout.fillWidth: true
        visible: view.problem.length > 0
        text: view.problem
        wrapMode: Text.WordWrap
        Accessible.role: Accessible.AlertMessage
    }

    Label {
        Layout.fillWidth: true
        visible: preview.current && blocks.count === 0
        text: qsTr("Insert a block to start writing.")
        color: Theme.secondaryTextColor
    }

    ListView {
        id: blocks

        Layout.fillWidth: true
        Layout.fillHeight: true
        clip: true
        focus: true
        currentIndex: -1
        keyNavigationEnabled: true
        reuseItems: true
        spacing: 4
        model: preview.blocks
        Accessible.name: qsTr("Markdown blocks")

        ScrollBar.vertical: ScrollBar {}

        Keys.onReturnPressed: {
            if (currentIndex >= 0)
                view.openBlock(preview.blocks[currentIndex])
        }

        Keys.onPressed: event => {
            if (event.key === Qt.Key_Slash && insertButton.enabled) {
                insertMenu.popup(insertButton, 0, insertButton.height)
                event.accepted = true
            }
        }

        delegate: ItemDelegate {
            id: row

            required property int index
            required property var modelData

            width: ListView.view.width - 12
            padding: 8
            highlighted: ListView.isCurrentItem
            Accessible.name: view.labelFor(modelData.kind)
            onClicked: {
                blocks.currentIndex = index
                blocks.forceActiveFocus()
            }
            onDoubleClicked: view.openBlock(modelData)

            contentItem: RowLayout {
                spacing: Theme.spacing

                Text {
                    Layout.fillWidth: true
                    Layout.minimumHeight: 28
                    clip: true
                    text: row.modelData.html
                    textFormat: Text.RichText
                    wrapMode: Text.Wrap
                    color: Theme.textColor
                }

                ActionButton {
                    text: row.modelData.editable ? qsTr("Edit") : qsTr("Edit in Source")
                    enabled: preview.current && !view.workspace.busy
                    Accessible.name: row.modelData.editable
                        ? qsTr("Edit %1").arg(view.labelFor(row.modelData.kind))
                        : qsTr("Edit block in Source")
                    onClicked: {
                        blocks.currentIndex = row.index
                        view.openBlock(row.modelData)
                    }
                }

                ActionButton {
                    text: "×"
                    visible: row.modelData.editable
                    enabled: preview.current && !view.workspace.busy
                    Accessible.name: qsTr("Remove block")
                    ToolTip.text: Accessible.name
                    ToolTip.visible: hovered
                    onClicked: view.removeBlock(row.modelData)
                }
            }
        }
    }
}
