import QtQuick
import QtQuick.Controls

/*
 * Displays the generated Markdown page and locates headings in the laid-out
 * rich text. Links are delegated to the workspace for validation.
 */
Flickable {
    id: view

    required property WorkspaceController workspace
    readonly property var headings: preview.headings
    readonly property bool ready: preview.html.length > 0
    property string pendingHeading: ""

    function refreshPreview(): void {
        preview.update(workspace.documentText, workspace.documentUrl, workspace.projectFolder, Theme.dark)
    }

    function goToHeading(anchor: string): void {
        pendingHeading = anchor
        Qt.callLater(view.applyHeading)
    }

    function applyHeading(): void {
        if (!pendingHeading || !visible)
            return
        const position = preview.headingPosition(readText.textDocument, pendingHeading)
        if (position >= 0) {
            restoreScroll(readText.positionToRectangle(position).y)
            pendingHeading = ""
        }
    }

    function restoreScroll(position: real): void {
        contentY = Math.max(0, Math.min(position, contentHeight - height))
    }

    clip: true
    contentWidth: Math.max(width, readText.contentWidth + 12)
    contentHeight: readText.implicitHeight
    boundsBehavior: Flickable.StopAtBounds
    onVisibleChanged: {
        if (visible)
            Qt.callLater(view.applyHeading)
    }
    Component.onCompleted: refreshPreview()

    ScrollBar.vertical: ScrollBar {}
    ScrollBar.horizontal: ScrollBar {}

    Connections {
        target: view.workspace

        function onDraftChanged(): void {
            view.refreshPreview()
        }

        function onDocumentChanged(): void {
            view.pendingHeading = ""
            view.contentX = 0
            view.refreshPreview()
        }
    }

    Connections {
        target: Theme

        function onDarkChanged(): void {
            view.refreshPreview()
        }
    }

    MarkdownPreview {
        id: preview

        onPageChanged: Qt.callLater(view.applyHeading)
    }

    TextEdit {
        id: readText

        width: Math.max(0, Math.min(view.width - 12, Theme.readingWidth))
        x: Math.max(0, (view.width - width - 12) / 2)
        text: preview.html
        textFormat: TextEdit.RichText
        wrapMode: TextEdit.Wrap
        readOnly: true
        selectByMouse: true
        color: Theme.textColor
        font.pixelSize: Theme.textSize
        Accessible.name: qsTr("Formatted Markdown")

        onLinkActivated: link => view.workspace.followLink(link)
    }
}
