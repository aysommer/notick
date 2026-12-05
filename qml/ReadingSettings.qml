import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

/*
 * Lets the reader set a comfortable line width and type size.
 */
Dialog {
    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(405, parent ? parent.width - 32 : 405)
    title: qsTr("Reading settings")
    modal: true
    background: DialogSurface {}
    standardButtons: Dialog.Close
    closePolicy: Popup.CloseOnEscape

    contentItem: GridLayout {
        columns: 2
        columnSpacing: Theme.inset
        rowSpacing: Theme.spacing

        Label {
            text: qsTr("Text size")
            Layout.fillWidth: true
        }

        SpinBox {
            from: 12
            to: 28
            editable: true
            value: Theme.textSize
            Accessible.name: qsTr("Text size")
            onValueModified: Theme.textSize = value
        }

        Label {
            text: qsTr("Reading width")
            Layout.fillWidth: true
        }

        SpinBox {
            from: 440
            to: 1200
            stepSize: 40
            editable: true
            value: Theme.readingWidth
            Accessible.name: qsTr("Reading width")
            onValueModified: Theme.readingWidth = value
        }
    }
}
