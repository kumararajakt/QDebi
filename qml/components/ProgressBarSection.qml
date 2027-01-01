import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

RowLayout {
    id: root
    required property var controller
    spacing: 10

    ProgressBar {
        Layout.fillWidth: true
        indeterminate: root.controller.progress < 0
        from: 0.0
        to: 1.0
        value: root.controller.progress >= 0 ? root.controller.progress : 0.0
    }

    Label {
        text: root.controller.progressText
        opacity: 0.85
        elide: Text.ElideRight
        Layout.maximumWidth: 260
    }

    Button {
        text: qsTr("Cancel")
        onClicked: root.controller.cancelOperation()
    }
}
