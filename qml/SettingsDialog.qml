import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

/*
 * Hosts the appearance, language and reading preferences of the application.
 */
Dialog {
    id: dialog

    property var workspace: null

    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(430, parent ? parent.width - 32 : 430)
    title: qsTr("Settings")
    modal: true
    background: DialogSurface {}
    standardButtons: Dialog.Close
    closePolicy: Popup.CloseOnEscape

    contentItem: GridLayout {
        columns: 2
        columnSpacing: Theme.inset
        rowSpacing: Theme.spacing

        Label {
            text: qsTr("Appearance")
            Layout.fillWidth: true
        }

        RowLayout {
            spacing: 2

            ActionButton {
                text: qsTr("System")
                checkable: true
                checked: Theme.colorMode === "system"
                segment: true
                onClicked: Theme.colorMode = "system"
            }

            ActionButton {
                text: qsTr("Light")
                checkable: true
                checked: Theme.colorMode === "light"
                segment: true
                onClicked: Theme.colorMode = "light"
            }

            ActionButton {
                text: qsTr("Dark")
                checkable: true
                checked: Theme.colorMode === "dark"
                segment: true
                onClicked: Theme.colorMode = "dark"
            }
        }

        Label {
            text: qsTr("Language")
            Layout.fillWidth: true
        }

        RowLayout {
            spacing: 2

            ActionButton {
                text: qsTr("System")
                checkable: true
                checked: AppSettings.languageMode === "system"
                segment: true
                onClicked: AppSettings.languageMode = "system"
            }

            ActionButton {
                text: qsTr("English")
                checkable: true
                checked: AppSettings.languageMode === "en"
                segment: true
                onClicked: AppSettings.languageMode = "en"
            }

            ActionButton {
                text: qsTr("Русский")
                checkable: true
                checked: AppSettings.languageMode === "ru"
                segment: true
                onClicked: AppSettings.languageMode = "ru"
            }
        }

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

        ActionButton {
            Layout.columnSpan: 2
            text: qsTr("Reopen last project on startup")
            checkable: true
            checked: dialog.workspace ? dialog.workspace.restoreLastProject : false
            onToggled: dialog.workspace.restoreLastProject = checked
            visible: dialog.workspace !== null
        }
    }
}