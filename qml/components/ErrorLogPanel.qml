import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Error-only log drawer: visible ONLY when controller.hasError is true.
Frame {
    id: root
    required property var controller

    property bool expanded: true

    background: Rectangle {
        color: "#14ef4444"
        border.color: "#88ef4444"
        border.width: 1
        radius: 6
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 6

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Label {
                Layout.fillWidth: true
                text: qsTr("Error Log: %1").arg(root.controller.errorSummary)
                font.bold: true
                elide: Text.ElideRight
            }

            Button {
                text: qsTr("Copy Log")
                flat: true
                onClicked: root.controller.copyErrorLog()
            }

            Button {
                text: root.expanded ? qsTr("Collapse") : qsTr("Expand")
                flat: true
                onClicked: root.expanded = !root.expanded
            }

            Button {
                text: qsTr("Dismiss")
                flat: true
                onClicked: root.controller.dismissError()
            }
        }

        ScrollView {
            visible: root.expanded
            Layout.fillWidth: true
            Layout.preferredHeight: 140
            clip: true

            TextArea {
                readOnly: true
                selectByMouse: true
                wrapMode: TextEdit.Wrap
                font.family: "monospace"
                font.pixelSize: 12
                text: root.controller.errorLog
            }
        }
    }
}
