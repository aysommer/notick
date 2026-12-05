import QtQuick
import QtQuick.Controls

/*
 * Edits the shared Markdown draft and retains the native undo history across
 * Read and Source mode switches.
 */
Flickable {
    id: view

    required property WorkspaceController workspace
    property bool syncing: false

    function syncSource(): void {
        syncing = true
        source.text = workspace.documentText
        syncing = false
    }

    function restoreScroll(position: real): void {
        contentY = Math.max(0, Math.min(position, contentHeight - height))
    }

    function focusInput(): void {
        source.forceActiveFocus()
    }

    function goToPosition(position: int): void {
        source.cursorPosition = Math.max(0, Math.min(position, source.length))
        focusInput()
    }

    clip: true
    contentWidth: width
    contentHeight: Math.max(height, source.implicitHeight)
    boundsBehavior: Flickable.StopAtBounds

    ScrollBar.vertical: ScrollBar {}

    Connections {
        target: view.workspace

        function onSourceReset(): void {
            view.syncSource()
        }
    }

    Connections {
        target: Theme

        function onDarkChanged(): void {
            syntax.setDark(Theme.dark)
        }
    }

    TextEdit {
        id: source

        width: Math.max(0, view.width - 12)
        height: view.contentHeight
        textFormat: TextEdit.PlainText
        wrapMode: TextEdit.Wrap
        readOnly: !view.workspace.editable || view.workspace.busy
        selectByMouse: true
        color: Theme.textColor
        font.pixelSize: Math.max(12, Theme.textSize - 1)
        font.family: "monospace"
        Accessible.name: qsTr("Markdown source")

        onTextChanged: {
            if (!view.syncing)
                view.workspace.editDocument(syntax.sourceText())
        }
        onCursorRectangleChanged: {
            if (!activeFocus || !view.visible)
                return
            if (cursorRectangle.y < view.contentY)
                view.contentY = cursorRectangle.y
            else if (cursorRectangle.y + cursorRectangle.height > view.contentY + view.height)
                view.restoreScroll(cursorRectangle.y + cursorRectangle.height - view.height)
        }

        Component.onCompleted: {
            syntax.attach(textDocument)
            syntax.setDark(Theme.dark)
            view.syncSource()
        }
    }

    SourceHighlighter {
        id: syntax
    }
}
