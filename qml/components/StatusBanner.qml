import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QDebi

Rectangle {
    id: root
    required property var controller
    signal viewDependenciesClicked()

    implicitHeight: row.implicitHeight + 16
    radius: 6
    border.width: 1

    color: {
        switch (controller.statusSeverity) {
        case PackageController.Success: return "#1a22c55e"
        case PackageController.Warning: return "#1af59e0b"
        case PackageController.Error:   return "#1aef4444"
        default:                        return palette.alternateBase
        }
    }

    border.color: {
        switch (controller.statusSeverity) {
        case PackageController.Success: return "#6622c55e"
        case PackageController.Warning: return "#66f59e0b"
        case PackageController.Error:   return "#66ef4444"
        default:                        return palette.mid
        }
    }

    RowLayout {
        id: row
        anchors.fill: parent
        anchors.margins: 8
        spacing: 10

        BusyIndicator {
            Layout.preferredWidth: 18
            Layout.preferredHeight: 18
            running: root.controller.state === PackageController.Loading ||
                     root.controller.state === PackageController.CheckingDeps
            visible: running
        }

        Label {
            Layout.fillWidth: true
            text: root.controller.statusText
            wrapMode: Text.WordWrap
            font.bold: root.controller.statusSeverity === PackageController.Error
        }

        Button {
            visible: root.controller.hasDependencyChanges
            text: qsTr("Details (%1)").arg(root.controller.dependencyCount)
            flat: true
            onClicked: root.viewDependenciesClicked()
        }
    }
}
