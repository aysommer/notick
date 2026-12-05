import QtQuick.Controls

/*
 * Offers the supported Markdown block kinds at an insertion point.
 */
ActionMenu {
    id: menu

    signal kindSelected(string kind, string label)

    MenuItem {
        text: qsTr("Paragraph")
        onTriggered: menu.kindSelected("paragraph", text)
    }

    MenuItem {
        text: qsTr("Heading")
        onTriggered: menu.kindSelected("heading", text)
    }

    MenuItem {
        text: qsTr("List")
        onTriggered: menu.kindSelected("list", text)
    }

    MenuItem {
        text: qsTr("Quote")
        onTriggered: menu.kindSelected("quote", text)
    }

    MenuItem {
        text: qsTr("Code block")
        onTriggered: menu.kindSelected("code", text)
    }

    MenuItem {
        text: qsTr("Table")
        onTriggered: menu.kindSelected("table", text)
    }
}
