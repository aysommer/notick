pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts

/*
 * Searches saved notes in the current project and opens the selected section.
 */
Dialog {
    id: dialog

    required property WorkspaceController workspace
    required property SearchController search

    property bool closing: false
    property bool reopenAfterClose: false

    function showSearch(): void {
        if (closing)
            reopenAfterClose = true
        else
            open()
    }

    function openResult(index: int): void {
        const result = search.results[index]
        if (result && !workspace.busy) {
            close()
            workspace.openEntryFile(result.path, result.anchor)
        }
    }

    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(720, parent ? parent.width - 32 : 720)
    height: Math.min(500, parent ? parent.height - 32 : 500)
    padding: 16
    title: qsTr("Search project")
    modal: true
    focus: true
    background: DialogSurface {}
    closePolicy: Popup.CloseOnEscape
    enter: Transition {
        NumberAnimation {
            property: "opacity"
            from: 0
            to: 1
            duration: Theme.transitionDuration
            easing.type: Easing.OutCubic
        }
    }

    exit: Transition {
        NumberAnimation {
            property: "opacity"
            to: 0
            duration: Theme.transitionDuration
            easing.type: Easing.InCubic
        }
    }

    onAboutToShow: {
        query.clear()
        query.focus = true
    }
    onAboutToHide: closing = true
    onClosed: {
        closing = false
        query.clear()
        if (reopenAfterClose) {
            reopenAfterClose = false
            if (workspace.workspaceVisible && workspace.projectId.length > 0)
                Qt.callLater(dialog.open)
        }
    }

    header: Label {
        text: dialog.title
        leftPadding: 16
        topPadding: 14
        bottomPadding: 4
        font.pixelSize: 17
        font.weight: Font.DemiBold
    }

    contentItem: ColumnLayout {
        spacing: Theme.spacing

        RowLayout {
            Layout.fillWidth: true

            InputField {
                id: query

                Layout.fillWidth: true
                focus: true
                maximumLength: 2048
                placeholderText: qsTr("Search notes")
                Accessible.name: placeholderText
                onTextChanged: {
                    dialog.search.setQuery(text)
                    results.currentIndex = 0
                }
                onAccepted: dialog.openResult(results.currentIndex)
                Keys.onDownPressed: results.incrementCurrentIndex()
                Keys.onUpPressed: results.decrementCurrentIndex()
            }

            ActionButton {
                id: optionsButton

                text: qsTr("Index options")
                onClicked: options.popup(optionsButton, 0, optionsButton.height)

                ActionMenu {
                    id: options

                    MenuItem {
                        text: qsTr("Rebuild index")
                        onTriggered: dialog.search.rebuild()
                    }

                    MenuItem {
                        text: qsTr("Clear index…")
                        onTriggered: confirmClear.ask(qsTr("Clear search index"),
                            qsTr("Remove the saved index for this project? You can rebuild it from your notes."),
                            () => dialog.search.clear())
                    }

                    MenuItem {
                        text: qsTr("Import dictionary…")
                        onTriggered: dictionary.open()
                    }
                }
            }
        }

        Label {
            Layout.fillWidth: true
            visible: dialog.search.error.length > 0
            text: dialog.search.error
            wrapMode: Text.WordWrap
            Accessible.role: Accessible.AlertMessage
        }

        RowLayout {
            Layout.fillWidth: true

            Label {
                Layout.fillWidth: true
                color: Theme.secondaryTextColor
                wrapMode: Text.WordWrap
                text: dialog.search.indexing ? dialog.search.status
                    : dialog.search.searching ? qsTr("Searching…")
                    : dialog.search.error ? "" : dialog.search.status
            }

            Button {
                visible: dialog.search.error.length > 0
                text: qsTr("Retry")
                onClicked: dialog.search.retry()
            }
        }

        Label {
            Layout.fillWidth: true
            visible: query.text.trim().length > 0 && results.count === 0
                     && !dialog.search.indexing && !dialog.search.searching && !dialog.search.error
            text: qsTr("No results.")
            color: Theme.secondaryTextColor
        }

        ListView {
            id: results

            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            model: dialog.search.results
            spacing: 4
            reuseItems: true
            Accessible.name: qsTr("Search results")
            ScrollBar.vertical: ScrollBar {}

            onCountChanged: {
                if (count > 0 && dialog.visible && Theme.transitionDuration > 0)
                    revealResults.restart()
            }

            NumberAnimation on opacity {
                id: revealResults

                running: false
                from: 0.25
                to: 1
                duration: Theme.transitionDuration
                easing.type: Easing.OutCubic
            }

            delegate: ItemDelegate {
                id: row

                required property int index
                required property var modelData

                width: ListView.view.width - 12
                highlighted: ListView.isCurrentItem
                Accessible.name: modelData.title
                onClicked: dialog.openResult(index)

                background: Rectangle {
                    radius: Theme.controlRadius
                    color: row.highlighted ? Theme.selectedColor
                        : row.hovered ? Theme.hoverColor : "transparent"
                    border.width: row.visualFocus ? 2 : 0
                    border.color: Theme.accent
                }

                contentItem: ColumnLayout {
                    spacing: 3

                    Label {
                        Layout.fillWidth: true
                        text: row.modelData.title
                        textFormat: Text.PlainText
                        font.weight: Font.DemiBold
                        elide: Text.ElideRight
                    }

                    Label {
                        Layout.fillWidth: true
                        visible: text.length > 0
                        text: [row.modelData.folder === "." ? "" : row.modelData.folder,
                               row.modelData.heading].filter(part => part.length > 0).join(" / ")
                        textFormat: Text.PlainText
                        color: Theme.secondaryTextColor
                        elide: Text.ElideMiddle
                    }

                    Label {
                        Layout.fillWidth: true
                        text: row.modelData.snippet
                        textFormat: Text.RichText
                        wrapMode: Text.Wrap
                        maximumLineCount: 3
                        elide: Text.ElideRight
                    }
                }
            }
        }
    }

    ConfirmationDialog {
        id: confirmClear

        parent: Overlay.overlay
    }

    FileDialog {
        id: dictionary

        parentWindow: dialog.parent ? dialog.parent.Window.window : null
        title: qsTr("Import a search dictionary")
        nameFilters: [qsTr("JSON files (*.json)")]
        onAccepted: dialog.search.importDictionary(selectedFile)
    }
}
