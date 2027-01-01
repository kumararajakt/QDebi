import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ScrollView {
    id: root
    required property var controller
    clip: true

    ColumnLayout {
        width: root.availableWidth
        spacing: 12

        TextArea {
            Layout.fillWidth: true
            readOnly: true
            selectByMouse: true
            wrapMode: TextEdit.WordWrap
            background: null
            padding: 0
            text: {
                if (root.controller.longDescription.length > 0) {
                    return root.controller.longDescription
                }
                return root.controller.shortDescription
            }
        }

        RowLayout {
            visible: root.controller.homepage.length > 0
            spacing: 6

            Label {
                text: qsTr("Homepage:")
                font.bold: true
                opacity: 0.8
            }

            Label {
                text: "<a href=\"" + root.controller.homepage + "\">" + root.controller.homepage + "</a>"
                textFormat: Text.RichText
                onLinkActivated: function(link) { Qt.openUrlExternally(link) }
                MouseArea {
                    anchors.fill: parent
                    acceptedButtons: Qt.NoButton
                    cursorShape: parent.hoveredLink ? Qt.PointingHandCursor : Qt.ArrowCursor
                }
            }
        }
    }
}
