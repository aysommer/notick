import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

/*
 * Inserts a link or image in the active inline field. If the selection or
 * caret is inside an inline link, the fields are populated from that link.
 */
Dialog {
    id: dialog

    property TextArea input: null
    property int from: 0
    property int to: 0
    property bool image: false
    property string linkTitle: ""
    property string problem: ""

    function edit(field: TextArea, asImage: bool): void {
        if (!field)
            return
        input = field
        image = asImage
        from = field.selectionStart
        to = field.selectionEnd
        if (from === to)
            from = to = field.cursorPosition
        const selected = field.text.slice(from, to)
        caption.text = selected
        address.text = ""
        problem = ""
        linkTitle = ""
        const pattern = /(!?)\[((?:\\.|[^\]\\\n])*)\]\((<[^>\n]*>|[^\s)\n]*)(\s+"(?:\\.|[^"\\\n])*")?\)/g
        let match = pattern.exec(field.text)
        while (match) {
            if ((match[1] === "!") === asImage && from >= match.index && to <= pattern.lastIndex) {
                from = match.index
                to = pattern.lastIndex
                caption.text = match[2].replace(/\\([\[\]\\])/g, "$1")
                address.text = match[3].startsWith("<") ? match[3].slice(1, -1) : match[3]
                linkTitle = match[4] || ""
                break
            }
            match = pattern.exec(field.text)
        }
        open()
    }

    function applyLink(): void {
        if (!input)
            return
        const destination = address.text.trim()
        const scheme = destination.match(/^[a-z][a-z0-9+.-]*:/i)
        const isLocal = !scheme && !destination.startsWith("/") && !destination.includes("\\")
        const isExternal = /^https?:\/\/[^/\s]+|^mailto:[^\s]+/i.test(destination)
        if (!destination || (!isLocal && (image || !isExternal))) {
            problem = image ? qsTr("Enter a relative path to an image.")
                            : qsTr("Enter a relative path, a heading anchor, an HTTP(S) URL or a mailto address.")
            return
        }
        const label = caption.text.replace(/[\\[\]]/g, "\\$&")
        const target = destination.replace(/[ <>]/g, character => encodeURIComponent(character))
        const markup = (image ? "!" : "") + "[" + label + "](<" + target + ">" + linkTitle + ")"
        input.remove(from, to)
        input.insert(from, markup)
        input.cursorPosition = from + markup.length
        close()
        input.forceActiveFocus()
    }

    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(450, parent ? parent.width - 32 : 450)
    title: image ? qsTr("Insert or edit image") : qsTr("Insert or edit link")
    modal: true
    background: DialogSurface {}
    closePolicy: Popup.CloseOnEscape
    onOpened: {
        address.forceActiveFocus()
        address.selectAll()
    }

    contentItem: ColumnLayout {
        spacing: Theme.spacing

        Label {
            text: dialog.image ? qsTr("Alternative text") : qsTr("Link text")
        }

        InputField {
            id: caption

            Layout.fillWidth: true
            Accessible.name: dialog.image ? qsTr("Alternative text") : qsTr("Link text")
            onAccepted: dialog.applyLink()
        }

        Label {
            text: dialog.image ? qsTr("Image path") : qsTr("Link destination")
        }

        InputField {
            id: address

            Layout.fillWidth: true
            Accessible.name: dialog.image ? qsTr("Image path") : qsTr("Link destination")
            onAccepted: dialog.applyLink()
        }

        Label {
            Layout.fillWidth: true
            visible: dialog.problem.length > 0
            text: dialog.problem
            wrapMode: Text.WordWrap
        }
    }

    footer: DialogButtonBox {
        Button {
            text: qsTr("Apply link")
            DialogButtonBox.buttonRole: DialogButtonBox.ActionRole
            onClicked: dialog.applyLink()
        }

        Button {
            text: qsTr("Cancel")
            DialogButtonBox.buttonRole: DialogButtonBox.RejectRole
        }
    }
}
