import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import QDebi

ApplicationWindow {
    id: root
    width: 740
    height: 560
    minimumWidth: 580
    minimumHeight: 440
    visible: true
    title: packageController.hasPackage
           ? qsTr("%1 (%2) — QDebi").arg(packageController.packageName, packageController.version)
           : qsTr("QDebi — Debian Package Installer")

    FileDialog {
        id: fileDialog
        title: qsTr("Open Debian Package")
        nameFilters: [qsTr("Debian packages (*.deb)"), qsTr("All files (*)")]
        onAccepted: packageController.openUrl(selectedFile)
    }

    Dialog {
        id: downgradeDialog
        title: qsTr("Confirm Package Downgrade")
        modal: true
        standardButtons: Dialog.Yes | Dialog.No
        anchors.centerIn: parent
        width: 420

        Label {
            width: parent.width
            wrapMode: Text.WordWrap
            text: qsTr("A newer version (%1) of \"%2\" is currently installed.\n\nAre you sure you want to downgrade to %3?")
                  .arg(packageController.installedVersion,
                       packageController.packageName,
                       packageController.version)
        }

        onAccepted: packageController.installPackage()
    }

    DependencyDialog {
        id: dependencyDialog
        anchors.centerIn: parent
        dependencyModel: packageController.dependencyModel
    }

    DropArea {
        anchors.fill: parent
        onDropped: function(drop) {
            if (drop.hasUrls && drop.urls.length > 0 && !packageController.busy) {
                packageController.openUrl(drop.urls[0])
            }
        }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 12

        // Landing view when no package is loaded and no load error is active
        EmptyDropZone {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: !packageController.hasPackage && !packageController.busy && !packageController.hasError
            onOpenClicked: fileDialog.open()
        }

        // Loading / error-without-package header
        RowLayout {
            Layout.fillWidth: true
            visible: !packageController.hasPackage && (packageController.busy || packageController.hasError)
            spacing: 10

            BusyIndicator {
                Layout.preferredWidth: 24
                Layout.preferredHeight: 24
                running: packageController.busy
                visible: running
            }

            Label {
                Layout.fillWidth: true
                text: packageController.statusText
                font.bold: true
            }

            Button {
                text: qsTr("Open .deb...")
                enabled: !packageController.busy
                onClicked: fileDialog.open()
            }
        }

        // Loaded package view
        PackageHeader {
            Layout.fillWidth: true
            visible: packageController.hasPackage
            controller: packageController
            onOpenClicked: fileDialog.open()
        }

        StatusBanner {
            Layout.fillWidth: true
            visible: packageController.hasPackage
            controller: packageController
            onViewDependenciesClicked: dependencyDialog.open()
        }

        TabBar {
            id: tabBar
            Layout.fillWidth: true
            visible: packageController.hasPackage

            TabButton { text: qsTr("Description") }
            TabButton { text: qsTr("Details") }
            TabButton { text: qsTr("Included Files (%1)").arg(packageController.fileCount) }
        }

        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            visible: packageController.hasPackage
            currentIndex: tabBar.currentIndex

            DescriptionTab { controller: packageController }
            DetailsTab { controller: packageController }
            FilesTab { fileModel: packageController.fileModel }
        }

        // Clean progress bar shown ONLY while installing/removing
        ProgressBarSection {
            Layout.fillWidth: true
            visible: packageController.state === PackageController.Working
            controller: packageController
        }

        // Error-only log drawer: hidden on normal/success/cancelled runs
        ErrorLogPanel {
            Layout.fillWidth: true
            visible: packageController.hasError
            controller: packageController
        }

        // Action footer
        RowLayout {
            Layout.fillWidth: true
            visible: packageController.hasPackage
            spacing: 10

            Button {
                text: qsTr("Remove Package")
                visible: packageController.canRemove
                enabled: !packageController.busy
                onClicked: packageController.removePackage()
            }

            Item { Layout.fillWidth: true }

            Button {
                text: packageController.primaryActionLabel
                highlighted: true
                enabled: packageController.canInstall
                onClicked: {
                    if (packageController.needsDowngradeConfirmation) {
                        downgradeDialog.open()
                    } else {
                        packageController.installPackage()
                    }
                }
            }
        }
    }
}
