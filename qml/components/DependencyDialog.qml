import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Dialog {
    id: root
    required property var dependencyModel
    title: qsTr("Dependency Changes")
    modal: true
    standardButtons: Dialog.Close
    width: Math.min(parent ? parent.width - 40 : 520, 520)
    height: Math.min(parent ? parent.height - 40 : 380, 380)

    ColumnLayout {
        anchors.fill: parent
        spacing: 8

        Label {
            Layout.fillWidth: true
            text: qsTr("The following additional package changes are required:")
            wrapMode: Text.WordWrap
            opacity: 0.85
        }

        Frame {
            Layout.fillWidth: true
            Layout.fillHeight: true
            padding: 1

            ListView {
                anchors.fill: parent
                clip: true
                model: root.dependencyModel
                ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                delegate: RowLayout {
                    required property string packageName
                    required property string version
                    required property string actionLabel
                    required property string reason

                    width: ListView.view.width
                    spacing: 10

                    Item { width: 4; height: 28 }

                    Label {
                        text: actionLabel
                        font.bold: true
                        Layout.preferredWidth: 110
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 1

                        Label {
                            text: version.length > 0 ? (packageName + " (" + version + ")") : packageName
                            elide: Text.ElideRight
                        }

                        Label {
                            visible: reason.length > 0
                            text: reason
                            font.pixelSize: 11
                            opacity: 0.75
                            elide: Text.ElideRight
                        }
                    }
                }
            }
        }
    }
}
