import QtQuick 2.4
import QtQuick.Layouts 1.1
import Ubuntu.Components 1.3
import Shareplugin 0.1
import Ubuntu.Content 1.3

MainView {
    id: root
    applicationName: "ubtd.walex93"
    Component.onCompleted: i18n.domain = "ubtd.walex93"

    width: units.gu(100)
    height: units.gu(75)

    property var fileNames: []
    property bool peerSelected: false

    function formatTransferError() {
        var base = i18n.tr("Transfer failed.");
        if (btTransfer.errorCode === "rejected") {
            return base + "\n" + i18n.tr("Remote device rejected the file or connection dropped.");
        } else if (btTransfer.errorCode === "not_readable") {
            return base + "\n" + i18n.tr("Cannot read selected file.");
        } else if (btTransfer.errorCode === "session_failed") {
            return base + "\n" + i18n.tr("Could not connect to target Bluetooth device.");
        }
        return btTransfer.errorMessage ? (base + "\n" + btTransfer.errorMessage) : base;
    }

    BtTransfer {
        id: btTransfer
    }

    Connections {
        target: ContentHub

        onShareRequested: function(request) {
            var tmp = []
            for (var i = 0; i < request.items.length; i++) {
                var raw = String(request.items[i].url).replace(/^file:\/\//, "")
                var filePath = decodeURIComponent(raw)
                tmp.push(filePath)
            }
            root.fileNames = tmp
        }
    }

    Page {
        id: page
        header: PageHeader {
            title: i18n.tr("Share via Bluetooth")
            leadingActionBar.actions: [
                Action {
                    iconName: "close"
                    onTriggered: Qt.quit()
                }
            ]
            trailingActionBar.actions: [
                Action {
                    iconName: "reload"
                    onTriggered: btTransfer.refreshDevices()
                }
            ]
        }

        GridLayout {
            anchors.fill: parent
            anchors.topMargin: page.header.height
            columns: width > height ? 2 : 1

            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true
                GridLayout {
                    anchors.fill: parent
                    columns: Math.ceil(Math.sqrt(Math.max(1, root.fileNames.length)))

                    Repeater {
                        model: root.fileNames
                        Item {
                            Layout.fillHeight: true
                            Layout.fillWidth: true

                            UbuntuShape {
                                anchors.fill: parent
                                anchors.margins: units.gu(2)
                                aspect: UbuntuShape.DropShadow
                                sourceFillMode: Image.PreserveAspectCrop
                                visible: transferredImage.status === Image.Ready
                                source: Image {
                                    id: transferredImage
                                    source: "file://" + modelData
                                }
                            }

                            ColumnLayout {
                                anchors.centerIn: parent
                                width: parent.width - units.gu(4)
                                spacing: units.gu(1)
                                visible: transferredImage.status !== Image.Ready

                                Icon {
                                    Layout.alignment: Qt.AlignHCenter
                                    width: units.gu(8)
                                    height: units.gu(8)
                                    name: "document-open-symbolic"
                                }
                                Label {
                                    Layout.fillWidth: true
                                    horizontalAlignment: Text.AlignHCenter
                                    wrapMode: Text.WrapAnywhere
                                    text: modelData.split("/").pop()
                                }
                            }
                        }
                    }
                }
            }

            Item {
                Layout.fillHeight: true
                Layout.fillWidth: true

                ListView {
                    anchors.fill: parent
                    model: btTransfer.pairedDevices
                    visible: !root.peerSelected
                    clip: true

                    delegate: ListItem {
                        ListItemLayout {
                            title.text: modelData.name
                            subtitle.text: modelData.address
                        }

                        onClicked: {
                            for (var i = 0; i < root.fileNames.length; i++) {
                                btTransfer.sendFile(modelData.address, root.fileNames[i])
                            }
                            root.peerSelected = true
                        }
                    }
                }

                ColumnLayout {
                    width: parent.width - units.gu(4)
                    anchors.centerIn: parent
                    spacing: units.gu(2)
                    visible: root.peerSelected

                    Label {
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                        text: {
                            if (btTransfer.error) return root.formatTransferError();
                            if (btTransfer.finished) {
                                return root.fileNames.length == 1
                                       ? i18n.tr("File transferred.")
                                       : i18n.tr("All files transferred.");
                            }
                            if (btTransfer.totalFiles > 1) {
                                return i18n.tr("Sending file %1 of %2...").arg(btTransfer.currentFileIndex).arg(btTransfer.totalFiles);
                            }
                            return i18n.tr("Transferring...");
                        }
                        fontSize: "large"
                    }

                    ProgressBar {
                        Layout.fillWidth: true
                        value: btTransfer.progress
                        visible: !btTransfer.finished && !btTransfer.error
                    }

                    Button {
                        Layout.fillWidth: true
                        text: i18n.tr("Close")
                        color: btTransfer.error ? UbuntuColors.red : UbuntuColors.green
                        onClicked: Qt.quit()
                        visible: btTransfer.finished || btTransfer.error
                    }
                }
            }
        }
    }
}
