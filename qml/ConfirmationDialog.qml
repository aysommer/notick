import QtQuick
import QtQuick.Controls

/*
 * Confirms one requested operation and invokes its action on acceptance.
 */
Dialog {
    id: dialog

    property string message: ""
    property var submit: null

    function ask(heading: string, detail: string, action: var): void {
        title = heading
        message = detail
        submit = action
        open()
    }

    anchors.centerIn: parent
    width: Math.min(440, parent ? parent.width - 32 : 440)
    modal: true
    background: DialogSurface {}
    standardButtons: Dialog.Ok | Dialog.Cancel

    onOpened: {
        const cancel = standardButton(Dialog.Cancel)
        if (cancel)
            cancel.forceActiveFocus()
    }
    onAccepted: {
        const action = submit
        if (typeof action === "function")
            action()
    }
    onClosed: submit = null

    contentItem: Label {
        text: dialog.message
        wrapMode: Text.Wrap
    }
}
