import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ApplicationWindow {
    id: root
    width: 720
    height: 540
    minimumWidth: 560
    minimumHeight: 420
    visible: true
    title: qsTr("QDebi — Debian Package Installer")

    ColumnLayout {
        anchors.centerIn: parent
        spacing: 12

        Label {
            Layout.alignment: Qt.AlignHCenter
            text: qsTr("QDebi")
            font.pixelSize: 28
            font.bold: true
        }

        Label {
            Layout.alignment: Qt.AlignHCenter
            text: qsTr("Qt 6 Debian (.deb) Package Installer — Phase 1 Scaffold Ready")
            opacity: 0.75
        }
    }
}
