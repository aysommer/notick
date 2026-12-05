import QtQuick
import QtQuick.Controls

/*
 * Supplies a plain inline Markdown field for a Visual block form.
 */
TextArea {
    id: input

    property bool multiline: false
    signal inputFocused
    signal slashAtStart

    textFormat: TextEdit.PlainText
    wrapMode: multiline ? TextEdit.Wrap : TextEdit.NoWrap
    selectByMouse: true
    persistentSelection: true
    implicitHeight: multiline ? Math.max(110, contentHeight + topPadding + bottomPadding) : 36
    font.pixelSize: 14
    font.family: "monospace"

    onActiveFocusChanged: {
        if (activeFocus)
            inputFocused()
    }

    Keys.onPressed: event => {
        if (event.key === Qt.Key_Slash && cursorPosition === 0 && length === 0) {
            slashAtStart()
            event.accepted = true
        } else if (!multiline && (event.key === Qt.Key_Return || event.key === Qt.Key_Enter)) {
            event.accepted = true
        }
    }
}
