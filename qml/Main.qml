import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

/*
 * Provides the main window and the initial project workspace.
 * The Projects heading stays visible as the window is resized.
 */
ApplicationWindow {
    title: qsTr("notick")
    visible: true
    width: 1024
    height: 720
    minimumWidth: 480
    minimumHeight: 360
    color: Theme.windowColor

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: Theme.inset
        spacing: Theme.spacing

        Label {
            text: qsTr("Projects")
            color: Theme.textColor
            font.pixelSize: 28
            font.weight: Font.DemiBold
            Accessible.role: Accessible.Heading
        }

        Panel {
            Layout.fillWidth: true
            Layout.fillHeight: true

            Label {
                anchors.centerIn: parent
                text: qsTr("No projects yet.")
                color: Theme.secondaryTextColor
            }
        }
    }
}
