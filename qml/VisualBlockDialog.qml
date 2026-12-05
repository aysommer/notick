pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

/*
 * Edits one block in a structured form and previews the serialized Markdown.
 * Applying the form checks it against the current document before changing it.
 */
Dialog {
    id: dialog

    required property WorkspaceController workspace
    property var fields: ({})
    property string kind: ""
    property string operation: ""
    property int blockIndex: -1
    property string source: ""
    property url document
    property TextArea activeInput: null
    property string problem: ""
    property bool loading: false
    readonly property bool list: kind === "list"
    readonly property bool table: kind === "table"
    readonly property bool code: kind === "code"
    readonly property bool heading: kind === "heading"

    function editBlock(blockKind: string, label: string, index: int, values: var,
                       insertion: bool): void {
        loading = true
        title = insertion ? qsTr("Insert %1").arg(label.toLowerCase())
                          : qsTr("Edit %1").arg(label.toLowerCase())
        kind = blockKind
        operation = insertion ? "insert" : "replace"
        blockIndex = index
        source = workspace.documentText
        document = workspace.documentUrl
        problem = ""
        activeInput = null
        fields = JSON.parse(JSON.stringify(values))
        loading = false
        queuePreview()
        open()
    }

    function insertBlock(blockKind: string, label: string, index: int): void {
        editBlock(blockKind, label, index, renderer.blockDefaults(blockKind), true)
    }

    function queuePreview(): void {
        if (!loading)
            previewTimer.restart()
    }

    function applyBlock(): void {
        const failure = workspace.editVisual(document, source, operation, blockIndex, kind, fields)
        if (failure) {
            problem = failure
            return
        }
        close()
    }

    function wrap(before: string, after: string): void {
        const input = activeInput
        if (!input)
            return
        const from = input.selectionStart
        const to = input.selectionEnd
        const selected = input.text.slice(from, to)
        input.remove(from, to)
        input.insert(from, before + selected + after)
        input.forceActiveFocus()
        input.select(from + before.length, from + before.length + selected.length)
    }

    function replaceCollection(key: string, collection: var): void {
        loading = true
        const values = Object.assign({}, fields)
        values[key] = collection
        fields = values
        activeInput = null
        loading = false
        queuePreview()
    }

    function addColumn(): void {
        loading = true
        fields = {
            rows: fields.rows.map(row => row.concat("")),
            alignments: fields.alignments.concat(0)
        }
        activeInput = null
        loading = false
        queuePreview()
    }

    function removeColumn(column: int): void {
        if (fields.alignments.length <= 1)
            return
        loading = true
        fields = {
            rows: fields.rows.map(row => row.filter((_, position) => position !== column)),
            alignments: fields.alignments.filter((_, position) => position !== column)
        }
        activeInput = null
        loading = false
        queuePreview()
    }

    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(780, parent ? parent.width - 32 : 780)
    height: Math.min(660, parent ? parent.height - 32 : 660)
    modal: true
    background: DialogSurface {}
    closePolicy: Popup.CloseOnEscape

    onOpened: {
        if (bodyInput.visible) {
            bodyInput.forceActiveFocus()
            bodyInput.selectAll()
        }
    }

    Timer {
        id: previewTimer

        interval: 120
        onTriggered: renderer.update(renderer.blockSource(dialog.kind, dialog.fields),
                                     dialog.document, dialog.workspace.projectFolder, Theme.dark)
    }

    MarkdownPreview {
        id: renderer
    }

    VisualLinkDialog {
        id: linkEditor
    }

    VisualBlockMenu {
        id: slashMenu

        onKindSelected: (kind, label) => {
            const index = dialog.blockIndex
            dialog.insertBlock(kind, label, index)
        }
    }

    contentItem: ColumnLayout {
        spacing: Theme.spacing

        RowLayout {
            visible: !dialog.code
            enabled: dialog.activeInput !== null

            ActionButton {
                text: qsTr("Bold")
                onClicked: dialog.wrap("**", "**")
            }

            ActionButton {
                text: qsTr("Italic")
                onClicked: dialog.wrap("*", "*")
            }

            ActionButton {
                text: qsTr("Strikethrough")
                onClicked: dialog.wrap("~~", "~~")
            }

            ActionButton {
                text: qsTr("Inline code")
                onClicked: dialog.wrap("\x60", "\x60")
            }

            ActionButton {
                text: qsTr("Link")
                onClicked: linkEditor.edit(dialog.activeInput, false)
            }

            ActionButton {
                text: qsTr("Image")
                onClicked: linkEditor.edit(dialog.activeInput, true)
            }
        }

        ScrollView {
            id: fieldsScroll

            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            contentWidth: Math.max(width - 12,
                dialog.table ? (dialog.fields.alignments || []).length * 128 + 96 : 0)
            contentHeight: fieldLayout.implicitHeight

            ColumnLayout {
                id: fieldLayout

                width: fieldsScroll.contentWidth
                spacing: Theme.spacing

                RowLayout {
                    visible: dialog.heading

                    Label { text: qsTr("Heading level") }

                    SpinBox {
                        from: 1
                        to: 6
                        value: dialog.fields.level || 2
                        Accessible.name: qsTr("Heading level")
                        onValueModified: {
                            dialog.fields.level = value
                            dialog.queuePreview()
                        }
                    }
                }

                InputField {
                    Layout.fillWidth: true
                    visible: dialog.code
                    placeholderText: qsTr("Code language")
                    text: dialog.fields.language || ""
                    Accessible.name: placeholderText
                    onTextEdited: {
                        dialog.fields.language = text
                        dialog.queuePreview()
                    }
                }

                VisualTextInput {
                    id: bodyInput

                    Layout.fillWidth: true
                    visible: !dialog.list && !dialog.table
                    multiline: !dialog.heading
                    text: dialog.fields.text || ""
                    Accessible.name: qsTr("Block text")
                    onInputFocused: dialog.activeInput = this
                    onSlashAtStart: {
                        if (dialog.operation === "insert")
                            slashMenu.popup(this, 0, height)
                        else
                            insert(cursorPosition, "/")
                    }
                    onTextChanged: {
                        if (!dialog.loading && visible && dialog.fields.text !== text) {
                            dialog.fields.text = text
                            dialog.queuePreview()
                        }
                    }
                }

                RowLayout {
                    visible: dialog.list

                    CheckBox {
                        id: orderedList

                        text: qsTr("Numbered list")
                        checked: dialog.fields.ordered || false
                        onToggled: {
                            dialog.fields.ordered = checked
                            dialog.queuePreview()
                        }
                    }

                    Label {
                        visible: orderedList.checked
                        text: qsTr("Start at")
                    }

                    SpinBox {
                        visible: orderedList.checked
                        from: 0
                        to: 999999999
                        value: dialog.fields.start === undefined ? 1 : dialog.fields.start
                        Accessible.name: qsTr("First item number")
                        onValueModified: {
                            dialog.fields.start = value
                            dialog.queuePreview()
                        }
                    }
                }

                Repeater {
                    model: dialog.list ? dialog.fields.items || [] : []

                    RowLayout {
                        id: listRow

                        required property int index
                        required property var modelData

                        Layout.fillWidth: true

                        CheckBox {
                            id: taskCheck

                            text: qsTr("Task")
                            checked: listRow.modelData.task
                            onToggled: {
                                dialog.fields.items[listRow.index].task = checked
                                dialog.queuePreview()
                            }
                        }

                        CheckBox {
                            enabled: taskCheck.checked
                            checked: listRow.modelData.checked
                            Accessible.name: qsTr("Task completed")
                            onToggled: {
                                dialog.fields.items[listRow.index].checked = checked
                                dialog.queuePreview()
                            }
                        }

                        VisualTextInput {
                            Layout.fillWidth: true
                            text: listRow.modelData.text
                            Accessible.name: qsTr("List item %1").arg(listRow.index + 1)
                            onInputFocused: dialog.activeInput = this
                            onSlashAtStart: {
                                if (dialog.operation === "insert")
                                    slashMenu.popup(this, 0, height)
                                else
                                    insert(cursorPosition, "/")
                            }
                            onTextChanged: {
                                const item = (dialog.fields.items || [])[listRow.index]
                                if (!dialog.loading && item && item.text !== text) {
                                    item.text = text
                                    dialog.queuePreview()
                                }
                            }
                        }

                        ActionButton {
                            text: qsTr("Remove")
                            enabled: dialog.fields.items.length > 1
                            Accessible.name: qsTr("Remove list item %1").arg(listRow.index + 1)
                            onClicked: dialog.replaceCollection("items",
                                dialog.fields.items.filter((_, position) => position !== listRow.index))
                        }
                    }
                }

                Button {
                    text: qsTr("Add item")
                    visible: dialog.list
                    onClicked: dialog.replaceCollection("items",
                        dialog.fields.items.concat({text: "", task: false, checked: false}))
                }

                RowLayout {
                    visible: dialog.table

                    Repeater {
                        model: dialog.table ? dialog.fields.alignments || [] : []

                        RowLayout {
                            id: columnActions

                            required property int index
                            required property int modelData

                            ComboBox {
                                Layout.preferredWidth: 86
                                model: [qsTr("Default"), qsTr("Left"), qsTr("Center"), qsTr("Right")]
                                currentIndex: columnActions.modelData
                                Accessible.name: qsTr("Alignment for column %1").arg(columnActions.index + 1)
                                onActivated: {
                                    dialog.fields.alignments[columnActions.index] = currentIndex
                                    dialog.queuePreview()
                                }
                            }

                            ActionButton {
                                text: "×"
                                enabled: dialog.fields.alignments.length > 1
                                Accessible.name: qsTr("Remove column %1").arg(columnActions.index + 1)
                                onClicked: dialog.removeColumn(columnActions.index)
                            }
                        }
                    }
                }

                Repeater {
                    model: dialog.table ? dialog.fields.rows || [] : []

                    RowLayout {
                        id: tableRow

                        required property int index
                        required property var modelData

                        Repeater {
                            model: tableRow.modelData

                            VisualTextInput {
                                required property int index
                                required property string modelData

                                Layout.preferredWidth: 116
                                text: modelData
                                Accessible.name: tableRow.index === 0
                                    ? qsTr("Header %1").arg(index + 1)
                                    : qsTr("Row %1, column %2").arg(tableRow.index).arg(index + 1)
                                onInputFocused: dialog.activeInput = this
                                onSlashAtStart: {
                                    if (dialog.operation === "insert")
                                        slashMenu.popup(this, 0, height)
                                    else
                                        insert(cursorPosition, "/")
                                }
                                onTextChanged: {
                                    const row = (dialog.fields.rows || [])[tableRow.index]
                                    if (!dialog.loading && row && row[index] !== text) {
                                        row[index] = text
                                        dialog.queuePreview()
                                    }
                                }
                            }
                        }

                        ActionButton {
                            text: qsTr("Remove")
                            visible: tableRow.index > 0
                            Accessible.name: qsTr("Remove table row %1").arg(tableRow.index)
                            onClicked: dialog.replaceCollection("rows",
                                dialog.fields.rows.filter((_, position) => position !== tableRow.index))
                        }
                    }
                }

                RowLayout {
                    visible: dialog.table

                    Button {
                        text: qsTr("Add row")
                        onClicked: dialog.replaceCollection("rows",
                            dialog.fields.rows.concat([dialog.fields.alignments.map(() => "")]))
                    }

                    Button {
                        text: qsTr("Add column")
                        onClicked: dialog.addColumn()
                    }
                }
            }
        }

        Label {
            text: qsTr("Preview")
            font.weight: Font.DemiBold
        }

        ScrollView {
            id: blockPreview

            Layout.fillWidth: true
            Layout.preferredHeight: 125
            clip: true
            contentWidth: Math.max(width - 12, previewText.contentWidth)
            contentHeight: previewText.implicitHeight

            TextEdit {
                id: previewText

                width: Math.max(0, blockPreview.width - 12)
                text: renderer.html
                textFormat: TextEdit.RichText
                readOnly: true
                wrapMode: TextEdit.Wrap
                color: Theme.textColor
                Accessible.name: qsTr("Block preview")
            }
        }

        Label {
            Layout.fillWidth: true
            visible: dialog.problem.length > 0
            wrapMode: Text.WordWrap
            text: dialog.problem
            Accessible.role: Accessible.AlertMessage
        }
    }

    footer: DialogButtonBox {
        Button {
            text: qsTr("Apply block")
            enabled: !dialog.workspace.busy
            DialogButtonBox.buttonRole: DialogButtonBox.ActionRole
            onClicked: dialog.applyBlock()
        }

        Button {
            text: qsTr("Cancel")
            DialogButtonBox.buttonRole: DialogButtonBox.RejectRole
        }
    }
}
