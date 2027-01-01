import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

RowLayout {
    id: root
    spacing: 12

    required property var controller
    signal openClicked()

    Rectangle {
        Layout.preferredWidth: 48
        Layout.preferredHeight: 48
        Layout.alignment: Qt.AlignVCenter
        radius: 10
        color: palette.alternateBase
        border.color: palette.mid
        border.width: 1

        Label {
            anchors.centerIn: parent
            text: "DEB"
            font.pixelSize: 12
            font.bold: true
            color: palette.highlight
        }
    }

    ColumnLayout {
        Layout.fillWidth: true
        spacing: 2

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            Label {
                text: root.controller.packageName || qsTr("Package")
                font.pixelSize: 18
                font.bold: true
                elide: Text.ElideRight
            }

            Rectangle {
                visible: root.controller.version.length > 0
                color: palette.alternateBase
                border.color: palette.mid
                border.width: 1
                radius: 4
                implicitWidth: versionLabel.implicitWidth + 12
                implicitHeight: versionLabel.implicitHeight + 4

                Label {
                    id: versionLabel
                    anchors.centerIn: parent
                    text: root.controller.version
                    font.pixelSize: 11
                }
            }

            Rectangle {
                visible: root.controller.architecture.length > 0
                color: palette.alternateBase
                border.color: palette.mid
                border.width: 1
                radius: 4
                implicitWidth: archLabel.implicitWidth + 12
                implicitHeight: archLabel.implicitHeight + 4

                Label {
                    id: archLabel
                    anchors.centerIn: parent
                    text: root.controller.architecture
                    font.pixelSize: 11
                    opacity: 0.85
                }
            }

            Rectangle {
                visible: root.controller.isMockMode
                color: "#33f59e0b"
                border.color: "#f59e0b"
                border.width: 1
                radius: 4
                implicitWidth: mockLabel.implicitWidth + 10
                implicitHeight: mockLabel.implicitHeight + 4

                Label {
                    id: mockLabel
                    anchors.centerIn: parent
                    text: qsTr("MOCK")
                    font.pixelSize: 10
                    font.bold: true
                }
            }

            Item { Layout.fillWidth: true }
        }

        Label {
            Layout.fillWidth: true
            text: root.controller.shortDescription
            opacity: 0.8
            elide: Text.ElideRight
        }
    }

    Button {
        text: qsTr("Open...")
        enabled: !root.controller.busy
        onClicked: root.openClicked()
    }
}
