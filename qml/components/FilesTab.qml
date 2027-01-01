import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ColumnLayout {
    id: root
    required property var fileModel
    spacing: 8

    RowLayout {
        Layout.fillWidth: true
        spacing: 8

        TextField {
            id: searchField
            Layout.fillWidth: true
            placeholderText: qsTr("Filter included files...")
            onTextChanged: root.fileModel.filterText = text
        }

        Button {
            visible: searchField.text.length > 0
            text: qsTr("Clear")
            flat: true
            onClicked: searchField.clear()
        }

        Label {
            text: qsTr("%1 item(s)").arg(root.fileModel.count)
            opacity: 0.75
        }
    }

    Frame {
        Layout.fillWidth: true
        Layout.fillHeight: true
        padding: 1

        ListView {
            id: fileList
            anchors.fill: parent
            clip: true
            model: root.fileModel
            ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

            delegate: Rectangle {
                required property int index
                required property string path
                required property string formattedSize
                required property string permissions
                required property string linkTarget
                required property bool isDirectory

                width: fileList.width
                height: rowLayout.implicitHeight + 8
                color: index % 2 === 0 ? "transparent" : palette.alternateBase

                RowLayout {
                    id: rowLayout
                    anchors.fill: parent
                    anchors.leftMargin: 8
                    anchors.rightMargin: 8
                    spacing: 10

                    Label {
                        text: permissions
                        font.family: "monospace"
                        font.pixelSize: 11
                        opacity: 0.65
                    }

                    Label {
                        Layout.fillWidth: true
                        text: linkTarget.length > 0 ? (path + " -> " + linkTarget) : path
                        font.bold: isDirectory
                        elide: Text.ElideMiddle
                    }

                    Label {
                        text: formattedSize
                        opacity: 0.75
                        horizontalAlignment: Text.AlignRight
                    }
                }
            }
        }
    }
}
