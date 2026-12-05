import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

/*
 * Prompts for a name and passes the entered value to the supplied action.
 */
Dialog {
    id: dialog

    property string prompt: ""
    property bool allowEmpty: false
    property var submit: null

    function ask(heading: string, instruction: string, initialValue: string,
                 optional: bool, action: var): void {
        title = heading
        prompt = instruction
        input.text = initialValue
        allowEmpty = optional
        submit = action
        open()
    }

    anchors.centerIn: parent
    width: Math.min(420, parent ? parent.width - 32 : 420)
    modal: true
    background: DialogSurface {}
    standardButtons: Dialog.Ok | Dialog.Cancel

    onOpened: {
        const button = standardButton(Dialog.Ok)
        if (button)
            button.enabled = Qt.binding(() => dialog.allowEmpty || input.text.trim().length > 0)
        input.forceActiveFocus()
        input.selectAll()
    }
    onAccepted: {
        const action = submit
        if (typeof action === "function")
            action(input.text)
    }
    onClosed: submit = null

    contentItem: ColumnLayout {
        spacing: Theme.spacing

        Label {
            text: dialog.prompt
            wrapMode: Text.Wrap
            Layout.fillWidth: true
        }

        InputField {
            id: input

            Layout.fillWidth: true
            Accessible.name: dialog.prompt

            onAccepted: {
                if (dialog.allowEmpty || text.trim().length > 0)
                    dialog.accept()
            }
        }
    }
}
