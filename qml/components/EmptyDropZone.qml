import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root
    signal openClicked()

    ColumnLayout {
        anchors.centerIn: parent
        width: Math.min(parent.width - 48, 420)
        spacing: 14

        Rectangle {
            Layout.alignment: Qt.AlignHCenter
            width: 72
            height: 72
            radius: 16
            color: palette.alternateBase
            border.color: palette.mid
            border.width: 1

            Label {
                anchors.centerIn: parent
                text: ".deb"
                font.pixelSize: 20
                font.bold: true
                color: palette.highlight
            }
        }

        Label {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            text: qsTr("Drop a Debian (.deb) package here")
            font.pixelSize: 18
            font.bold: true
            wrapMode: Text.WordWrap
        }

        Label {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            text: qsTr("Inspect package details, dependencies, and included files, or install directly onto your system.")
            opacity: 0.75
            wrapMode: Text.WordWrap
        }

        Button {
            Layout.alignment: Qt.AlignHCenter
            Layout.topMargin: 6
            text: qsTr("Open .deb File...")
            highlighted: true
            onClicked: root.openClicked()
        }
    }
}
