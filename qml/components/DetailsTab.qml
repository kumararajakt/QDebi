import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

ScrollView {
    id: root
    required property var controller
    clip: true

    GridLayout {
        width: root.availableWidth
        columns: 2
        columnSpacing: 16
        rowSpacing: 8

        component DetailRow: Item {
            id: rowItem
            property string labelText
            property string valueText
            Layout.columnSpan: 2
            Layout.fillWidth: true
            implicitHeight: Math.max(lbl.implicitHeight, val.implicitHeight)
            visible: valueText.length > 0

            RowLayout {
                anchors.fill: parent
                spacing: 16

                Label {
                    id: lbl
                    Layout.preferredWidth: 130
                    Layout.alignment: Qt.AlignTop
                    text: rowItem.labelText
                    font.bold: true
                    opacity: 0.75
                }

                TextEdit {
                    id: val
                    Layout.fillWidth: true
                    readOnly: true
                    selectByMouse: true
                    wrapMode: TextEdit.WordWrap
                    color: palette.text
                    font: lbl.font
                    text: rowItem.valueText
                }
            }
        }

        DetailRow { labelText: qsTr("Package:"); valueText: root.controller.packageName }
        DetailRow { labelText: qsTr("Version:"); valueText: root.controller.version }
        DetailRow { labelText: qsTr("Installed Version:"); valueText: root.controller.installedVersion }
        DetailRow { labelText: qsTr("Architecture:"); valueText: root.controller.architecture }
        DetailRow { labelText: qsTr("Maintainer:"); valueText: root.controller.maintainer }
        DetailRow { labelText: qsTr("Section:"); valueText: root.controller.section }
        DetailRow { labelText: qsTr("Priority:"); valueText: root.controller.priority }
        DetailRow { labelText: qsTr("Archive Size:"); valueText: root.controller.archiveSizeText }
        DetailRow { labelText: qsTr("Installed Size:"); valueText: root.controller.installedSizeText }
        DetailRow { labelText: qsTr("Depends:"); valueText: root.controller.dependsText }
        DetailRow { labelText: qsTr("Conflicts:"); valueText: root.controller.conflictsText }
        DetailRow { labelText: qsTr("Replaces:"); valueText: root.controller.replacesText }
        DetailRow { labelText: qsTr("File Path:"); valueText: root.controller.filePath }
    }
}
