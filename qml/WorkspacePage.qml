pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

/*
 * Shows the active project's tree, the Read, Visual and Source modes and the optional
 * heading index. Both modes use the same in-memory draft.
 */
ColumnLayout {
    id: page

    required property WorkspaceController workspace
    required property WorkspaceDialogs dialogs
    property string mode: "read"
    readonly property bool hasOutline: readView.headings.length > 0
    property string pendingNewDocument: ""

    function switchMode(nextMode: string): void {
        mode = nextMode
        if (nextMode === "source")
            Qt.callLater(sourceView.focusInput)
    }
    property bool treeVisible: true
    property bool contentsVisible: false
    property real pendingScroll: -1

    function saveScroll(): void {
        if (visible)
            workspace.storeScroll(projectTree.scrollPosition(),
                                  mode === "source" ? sourceView.contentY
                                  : mode === "visual" ? visualView.scrollPosition() : readView.contentY)
    }

    function restoreScroll(): void {
        if (pendingScroll < 0)
            return
        sourceView.restoreScroll(pendingScroll)
        if (mode === "read" && workspace.documentText.length > 0 && !readView.ready)
            return
        readView.restoreScroll(pendingScroll)
        if (mode === "visual")
            visualView.restoreScroll(pendingScroll)
        pendingScroll = -1
    }

    spacing: Theme.spacing

    Connections {
        target: page.workspace

        function onTreeRestored(): void {
            Qt.callLater(() => projectTree.restoreScroll(page.workspace.treeScroll))
        }

        function onDocumentScrollRestored(): void {
            page.pendingScroll = page.workspace.documentScroll
            Qt.callLater(page.restoreScroll)
        }

        function onNewDocumentRequested(entry: string): void {
            page.pendingNewDocument = entry
        }

        function onDocumentChanged(): void {
            if (page.pendingNewDocument && page.pendingNewDocument === page.workspace.openEntry) {
                page.pendingNewDocument = ""
                page.switchMode("source")
            }
        }

        function onHeadingRequested(anchor: string): void {
            page.pendingScroll = -1
            page.switchMode("read")
            readView.goToHeading(anchor)
        }
    }

    Shortcut {
        sequence: StandardKey.Save
        enabled: page.visible && page.workspace.editable && !page.workspace.busy
        onActivated: page.workspace.saveDocument()
    }

    RowLayout {
        Layout.fillWidth: true
        Layout.fillHeight: true
        spacing: Theme.spacing

        SlidingPanel {
            id: filesPanel

            expanded: page.treeVisible && page.workspace.projectFolder.toString().length > 0
            preferredPanelWidth: 270
            minimumPanelWidth: 180

            ProjectTreePane {
                id: projectTree

                anchors.right: parent.right
                height: parent.height
                width: Math.max(parent.width, filesPanel.minimumPanelWidth)

                workspace: page.workspace
                dialogs: page.dialogs

                onOpenDocument: path => {
                    page.saveScroll()
                    page.workspace.openEntryFile(path)
                }
            }
        }

        Panel {
            Layout.fillWidth: true
            Layout.minimumWidth: 160
            Layout.fillHeight: true

            Label {
                anchors.fill: parent
                visible: !page.workspace.editable
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                wrapMode: Text.WordWrap
                text: qsTr("Open a Markdown file from the project tree.")
                color: Theme.secondaryTextColor
            }

            ReadEditor {
                id: readView

                anchors.fill: parent
                visible: page.workspace.editable && page.mode === "read"
                workspace: page.workspace

                onContentHeightChanged: {
                    if (page.pendingScroll >= 0)
                        Qt.callLater(page.restoreScroll)
                }
                onReadyChanged: {
                    if (ready && page.pendingScroll >= 0)
                        Qt.callLater(page.restoreScroll)
                }
            }

            VisualEditor {
                id: visualView

                anchors.fill: parent
                visible: page.workspace.editable && page.mode === "visual"
                workspace: page.workspace

                onSourceRequested: position => {
                    page.switchMode("source")
                    Qt.callLater(() => sourceView.goToPosition(position))
                }
            }

            SourceEditor {
                id: sourceView

                anchors.fill: parent
                visible: page.workspace.editable && page.mode === "source"
                workspace: page.workspace
            }
        }

        SlidingPanel {
            id: outlinePanel

            expanded: page.workspace.editable && page.contentsVisible
                      && page.mode === "read" && page.hasOutline
            preferredPanelWidth: 180

            Panel {
                anchors.left: parent.left
                height: parent.height
                width: outlinePanel.preferredPanelWidth
                padding: Theme.spacing

                ColumnLayout {
                    anchors.fill: parent
                    spacing: Theme.spacing

                    Label {
                        text: qsTr("Outline")
                        font.weight: Font.DemiBold
                        Accessible.role: Accessible.Heading
                    }

                    ListView {
                        id: outline

                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        model: readView.headings
                        clip: true
                        Accessible.name: qsTr("Document outline")

                        ScrollBar.vertical: ScrollBar {}

                        delegate: ItemDelegate {
                            id: headingRow

                            required property var modelData

                            width: ListView.view.width
                            leftPadding: 8 + Math.max(0, modelData.level - 1) * 8
                            text: modelData.title
                            Accessible.name: modelData.title
                            background: Rectangle {
                                radius: Theme.controlRadius
                                color: headingRow.hovered ? Theme.hoverColor : "transparent"
                                border.width: headingRow.visualFocus ? 2 : 0
                                border.color: Theme.accent
                            }
                            contentItem: Label {
                                text: headingRow.text
                                elide: Text.ElideRight
                                verticalAlignment: Text.AlignVCenter
                            }

                            onClicked: readView.goToHeading(modelData.id)
                        }
                    }
                }
            }
        }
    }

    component SlidingPanel: Item {
        required property bool expanded
        required property real preferredPanelWidth
        property real minimumPanelWidth: preferredPanelWidth
        property real reveal: expanded ? 1 : 0

        Layout.fillHeight: true
        Layout.preferredWidth: preferredPanelWidth * reveal
        Layout.minimumWidth: minimumPanelWidth * reveal
        visible: reveal > 0
        enabled: expanded
        opacity: reveal
        clip: true

        Behavior on reveal {
            NumberAnimation {
                duration: Theme.transitionDuration * 2
                easing.type: Easing.OutCubic
            }
        }
    }
}
