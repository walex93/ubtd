import QtQuick 2.4
import QtQuick.Layouts 1.1
import Ubuntu.Components 1.3
import Ubuntu.Components.ListItems 1.3
import Ubuntu.Content 1.3
import ubtd 1.0

MainView {
    id: root
    applicationName: "ubtd.walex93"
    Component.onCompleted: i18n.domain = "ubtd.walex93"

    width: units.gu(100)
    height: units.gu(75)

    property string pendingPath: ""
    property string pendingName: ""
    property real pendingSize: 0

    property var outgoingFiles: []
    property bool outgoingStarted: false
    property var selectedFiles: []

    BtTransfer {
        id: btTransfer
    }

    function toggleFileSelection(path) {
        var arr = selectedFiles.slice();
        var idx = arr.indexOf(path);
        if (idx === -1) arr.push(path);
        else arr.splice(idx, 1);
        selectedFiles = arr;
    }

    function clearSelection() {
        selectedFiles = [];
    }

    function browseTo(path) {
        clearSelection();
        fileBrowser.openPath(path);
    }

    function startSendingFiles(files) {
        if (!files || files.length === 0) return;
        outgoingFiles = files.slice();
        outgoingStarted = false;
        btTransfer.refreshDevices();
    }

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

    function formatBytes(bytes) {
        if (!bytes || bytes <= 0) return "0 B";
        if (bytes < 1024) return bytes + " B";
        if (bytes < 1024 * 1024) return (bytes / 1024).toFixed(1) + " KB";
        return (bytes / (1024 * 1024)).toFixed(2) + " MB";
    }

    Connections {
        target: obexd
        onIncomingTransferRequest: {
            pendingPath = path;
            pendingName = fileName;
            pendingSize = fileSize;
        }
    }

    PageStack {
        id: pageStack
        Component.onCompleted: push(mainPage)
    }

    Page {
        id: mainPage
        header: PageHeader {
            title: i18n.tr("Bluetooth file transfer....")
            leadingActionBar.actions: []
            trailingActionBar.actions: [
                Action {
                    iconName: "send"
                    text: i18n.tr("Send file")
                    onTriggered: {
                        root.browseTo(fileBrowser.downloadsPath());
                        pageStack.push(fileBrowserComponent);
                    }
                }
            ]
        }

        ColumnLayout {
            spacing: units.gu(1)
            anchors {
                fill: parent
                topMargin: mainPage.header.height + units.gu(1)
            }

            Column {
                Layout.fillWidth: true
                Layout.preferredHeight: childrenRect.height
                spacing: units.gu(1)

                ColumnLayout {
                    width: parent.width - units.gu(4)
                    anchors.horizontalCenter: parent.horizontalCenter

                    Label {
                        id: label
                        text: i18n.tr("Your Ubuntu Touch device is now ready to receive files via Bluetooth...")
                        fontSize: "large"
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                    }
                    Label {
                        text: i18n.tr("Send a file via Bluetooth to your Ubuntu Touch phone. It will appear in the list below.")
                        fontSize: "x-small"
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                    }
                }
                ThinDivider {}
                Label {
                    text: i18n.tr("Transfers:")
                    anchors { left: parent.left; right: parent.right; margins: units.gu(2) }
                }
            }

            ListView {
                Layout.fillHeight: true
                Layout.fillWidth: true
                clip: true

                model: obexd

                delegate: ListItem {
                    id: listItem
                    height: units.gu(10)
                    onClicked: {
                        if (model.status === Transfer.StatusComplete) {
                            pageStack.push(pickerPageComponent, {contentType: listItem.contentType, filePath: model.filePath + "/" + model.filename})
                        }
                    }

                    leadingActions: ListItemActions {
                        actions: [
                            Action {
                                iconName: "delete"
                                onTriggered: obexd.deleteFile(index)
                            }
                        ]
                    }

                    property var contentType: null

                    RowLayout {
                        anchors { fill: parent; leftMargin: units.gu(2); rightMargin: units.gu(2); topMargin: units.gu(1); bottomMargin: units.gu(1) }

                        Item {
                            Layout.fillHeight: true
                            Layout.preferredWidth: height

                            UbuntuShape {
                                anchors.fill: parent
                                aspect: UbuntuShape.DropShadow
                                sourceFillMode: Image.PreserveAspectCrop
                                source: Image {
                                    id: transferredImage
                                    source: model.status === Transfer.StatusComplete ? "file://" + filePath + "/" + filename : ""
                                }
                            }

                            Icon {
                                anchors.fill: parent
                                visible: status !== Transfer.StatusComplete || transferredImage.status === Image.Error
                                name: {
                                    var extension = filename.split(".").pop().toLowerCase()
                                    switch(extension) {
                                    case "pdf":
                                        listItem.contentType = ContentType.Documents;
                                        return "application-pdf-symbolic";
                                    case "tar":
                                    case "gz":
                                    case "gzip":
                                    case "zip":
                                    case "xz":
                                        listItem.contentType = ContentType.Unknown;
                                        return "application-x-archive-symbolic";
                                    case "mp3":
                                    case "ogg":
                                    case "wav":
                                    case "flac":
                                        listItem.contentType = ContentType.Music;
                                        return "audio-x-generic-symbolic";
                                    case "jpg":
                                    case "gif":
                                    case "jpeg":
                                    case "png":
                                    case "webp":
                                        listItem.contentType = ContentType.Pictures;
                                        return "image-x-generic-symbolic";
                                    case "click":
                                    case "deb":
                                        listItem.contentType = ContentType.Unknown;
                                        return "package-x-generic-symbolic";
                                    case "txt":
                                        listItem.contentType = ContentType.Text;
                                        return "text-generic-symbolic";
                                    case "mp4":
                                    case "mkv":
                                    case "avi":
                                    case "mpeg":
                                    case "mpg":
                                        listItem.contentType = ContentType.Videos;
                                        return "video-x-generic-symbolic";
                                    default:
                                        listItem.contentType = ContentType.Unknown;
                                        return "empty-symbolic";
                                    }
                                }
                            }
                        }

                        ColumnLayout {
                            Label {
                                Layout.fillWidth: true
                                elide: Text.ElideMiddle
                                text: filename
                            }
                            UbuntuShape {
                                Layout.fillWidth: true
                                Layout.preferredHeight: units.dp(6)
                                visible: status == Transfer.StatusActive || status == Transfer.StatusQueued
                                UbuntuShape {
                                    anchors.fill: parent
                                    color: UbuntuColors.blue
                                    anchors.rightMargin: size > 0 ? Math.max(0, parent.width - (transferred * parent.width / size)) : parent.width
                                }
                            }
                            Label {
                                fontSize: "small"
                                text: {
                                    switch (status) {
                                    case Transfer.StatusQueued:
                                        return i18n.tr("Waiting...");
                                    case Transfer.StatusActive:
                                        var pct = size > 0 ? Math.round(transferred * 100 / size) : 0;
                                        return i18n.tr("Transferring...") + " " + pct + "% (" + formatBytes(transferred) + " / " + formatBytes(size) + ")";
                                    case Transfer.StatusSuspended:
                                        return i18n.tr("Paused")
                                    case Transfer.StatusComplete:
                                        return i18n.tr("Completed (%1)").arg(formatBytes(size));
                                    case Transfer.StatusError:
                                        return i18n.tr("Failed");
                                    }
                                    return i18n.tr("Unknown");
                                }
                            }
                        }
                    }
                }
            }
        }

        Rectangle {
            anchors.fill: parent
            color: "#AA000000"
            visible: pendingPath !== ""
            z: 10

            MouseArea { anchors.fill: parent }

            UbuntuShape {
                width: Math.min(parent.width - units.gu(4), units.gu(42))
                height: dialogCol.height + units.gu(4)
                anchors.centerIn: parent
                color: theme.palette.normal.overlay

                ColumnLayout {
                    id: dialogCol
                    anchors {
                        left: parent.left
                        right: parent.right
                        top: parent.top
                        margins: units.gu(2)
                    }
                    spacing: units.gu(1.5)

                    Label {
                        text: i18n.tr("Incoming Bluetooth file")
                        fontSize: "large"
                        font.bold: true
                        Layout.fillWidth: true
                    }
                    Label {
                        text: pendingName + " (" + formatBytes(pendingSize) + ")"
                        Layout.fillWidth: true
                        wrapMode: Text.WrapAnywhere
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: units.gu(1.5)

                        Button {
                            text: i18n.tr("Decline")
                            color: UbuntuColors.red
                            Layout.fillWidth: true
                            onClicked: {
                                var p = pendingPath;
                                pendingPath = "";
                                obexd.rejectTransfer(p);
                            }
                        }
                        Button {
                            text: i18n.tr("Accept")
                            color: UbuntuColors.green
                            Layout.fillWidth: true
                            onClicked: {
                                var p = pendingPath;
                                pendingPath = "";
                                obexd.acceptTransfer(p);
                            }
                        }
                    }
                }
            }
        }
    }

    Rectangle {
        anchors.fill: parent
        color: "#AA000000"
        visible: outgoingFiles.length > 0
        z: 20

        MouseArea { anchors.fill: parent }

        UbuntuShape {
            width: Math.min(parent.width - units.gu(4), units.gu(44))
            height: Math.min(parent.height - units.gu(6), outCol.height + units.gu(4))
            anchors.centerIn: parent
            color: theme.palette.normal.overlay

            ColumnLayout {
                id: outCol
                anchors {
                    left: parent.left
                    right: parent.right
                    top: parent.top
                    margins: units.gu(2)
                }
                spacing: units.gu(1.5)

                Label {
                    text: i18n.tr("Share via Bluetooth")
                    fontSize: "large"
                    font.bold: true
                    Layout.fillWidth: true
                }
                Label {
                    text: outgoingFiles.length === 1
                          ? outgoingFiles[0].split("/").pop()
                          : i18n.tr("Selected files: %1").arg(outgoingFiles.length)
                    Layout.fillWidth: true
                    wrapMode: Text.WrapAnywhere
                }

                Label {
                    text: i18n.tr("No paired Bluetooth devices found")
                    visible: !outgoingStarted && btTransfer.pairedDevices.length === 0
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                }

                ListView {
                    Layout.fillWidth: true
                    Layout.preferredHeight: Math.min(units.gu(28), Math.max(units.gu(7), btTransfer.pairedDevices.length * units.gu(7)))
                    model: btTransfer.pairedDevices
                    visible: !outgoingStarted && btTransfer.pairedDevices.length > 0
                    clip: true

                    delegate: ListItem {
                        ListItemLayout {
                            title.text: modelData.name
                            subtitle.text: modelData.address
                        }
                        onClicked: {
                            outgoingStarted = true;
                            for (var i = 0; i < outgoingFiles.length; i++) {
                                btTransfer.sendFile(modelData.address, outgoingFiles[i]);
                            }
                        }
                    }
                }

                Label {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    visible: outgoingStarted
                    text: {
                        if (btTransfer.error) return root.formatTransferError();
                        if (btTransfer.finished) {
                            return outgoingFiles.length === 1
                                   ? i18n.tr("File transferred.")
                                   : i18n.tr("All files transferred.");
                        }
                        if (btTransfer.totalFiles > 1) {
                            var curName = btTransfer.currentFile ? btTransfer.currentFile.split("/").pop() : "";
                            return i18n.tr("Sending file %1 of %2...").arg(btTransfer.currentFileIndex).arg(btTransfer.totalFiles)
                                   + (curName ? ("\n" + curName) : "");
                        }
                        return i18n.tr("Transferring...");
                    }
                }

                ProgressBar {
                    Layout.fillWidth: true
                    value: btTransfer.progress
                    visible: outgoingStarted && !btTransfer.finished && !btTransfer.error
                }

                Button {
                    Layout.fillWidth: true
                    text: i18n.tr("Close")
                    color: outgoingStarted ? (btTransfer.error ? UbuntuColors.red : UbuntuColors.green) : theme.palette.normal.base
                    visible: !outgoingStarted || btTransfer.finished || btTransfer.error
                    onClicked: {
                        outgoingFiles = [];
                        outgoingStarted = false;
                        root.clearSelection();
                    }
                }
            }
        }
    }

    Component {
        id: fileBrowserComponent

        Page {
            id: browserPage
            Component.onDestruction: root.clearSelection()

            header: PageHeader {
                title: root.selectedFiles.length > 0
                       ? i18n.tr("Selected files: %1").arg(root.selectedFiles.length)
                       : i18n.tr("Select files")
                trailingActionBar.actions: [
                    Action {
                        iconName: "send"
                        text: i18n.tr("Send file")
                        visible: root.selectedFiles.length > 0
                        onTriggered: root.startSendingFiles(root.selectedFiles)
                    },
                    Action {
                        iconName: "edit-clear"
                        text: i18n.tr("Clear selection")
                        visible: root.selectedFiles.length > 0
                        onTriggered: root.clearSelection()
                    }
                ]
            }

            ColumnLayout {
                anchors {
                    fill: parent
                    topMargin: browserPage.header.height + units.gu(0.5)
                }
                spacing: units.gu(0.5)

                Flickable {
                    Layout.fillWidth: true
                    Layout.preferredHeight: units.gu(4.5)
                    Layout.leftMargin: units.gu(1)
                    Layout.rightMargin: units.gu(1)
                    contentWidth: quickRow.width
                    clip: true

                    Row {
                        id: quickRow
                        spacing: units.gu(0.8)

                        Button {
                            text: i18n.tr("Downloads")
                            onClicked: root.browseTo(fileBrowser.downloadsPath())
                        }
                        Button {
                            text: i18n.tr("Home")
                            onClicked: root.browseTo(fileBrowser.homePath())
                        }
                        Button {
                            text: i18n.tr("Pictures")
                            onClicked: root.browseTo(fileBrowser.picturesPath())
                        }
                        Button {
                            text: i18n.tr("Documents")
                            onClicked: root.browseTo(fileBrowser.documentsPath())
                        }
                        Button {
                            text: i18n.tr("Music")
                            onClicked: root.browseTo(fileBrowser.musicPath())
                        }
                        Button {
                            text: i18n.tr("Videos")
                            onClicked: root.browseTo(fileBrowser.videosPath())
                        }
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    Layout.leftMargin: units.gu(1.5)
                    Layout.rightMargin: units.gu(1.5)
                    spacing: units.gu(1)

                    Button {
                        iconName: "go-up"
                        enabled: fileBrowser.canGoUp
                        Layout.preferredWidth: units.gu(5)
                        onClicked: {
                            root.clearSelection();
                            fileBrowser.goUp();
                        }
                    }
                    Label {
                        Layout.fillWidth: true
                        elide: Text.ElideLeft
                        fontSize: "small"
                        text: fileBrowser.currentPath
                    }
                }

                ThinDivider {}

                Item {
                    Layout.fillWidth: true
                    Layout.fillHeight: true

                    Label {
                        anchors.centerIn: parent
                        visible: fileBrowser.entries.length === 0
                        text: i18n.tr("Folder is empty")
                    }

                    ListView {
                        anchors.fill: parent
                        clip: true
                        model: fileBrowser.entries

                        delegate: ListItem {
                            id: fileDelegate
                            height: units.gu(7)
                            property bool isSelected: !modelData.isDir && root.selectedFiles.indexOf(modelData.path) !== -1

                            onClicked: {
                                if (modelData.isDir) {
                                    root.browseTo(modelData.path);
                                } else if (root.selectedFiles.length > 0) {
                                    root.toggleFileSelection(modelData.path);
                                } else {
                                    root.startSendingFiles([modelData.path]);
                                }
                            }

                            RowLayout {
                                anchors {
                                    fill: parent
                                    leftMargin: units.gu(2)
                                    rightMargin: units.gu(1.5)
                                }
                                spacing: units.gu(1.5)

                                Icon {
                                    Layout.preferredWidth: units.gu(3.5)
                                    Layout.preferredHeight: units.gu(3.5)
                                    name: modelData.isDir ? "folder" : "document-open-symbolic"
                                }

                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: units.dp(2)

                                    Label {
                                        Layout.fillWidth: true
                                        elide: Text.ElideMiddle
                                        text: modelData.name
                                    }
                                    Label {
                                        visible: !modelData.isDir
                                        fontSize: "x-small"
                                        text: formatBytes(modelData.size)
                                    }
                                }

                                Item {
                                    visible: !modelData.isDir
                                    Layout.preferredWidth: units.gu(5)
                                    Layout.preferredHeight: units.gu(5)

                                    UbuntuShape {
                                        width: units.gu(3.2)
                                        height: units.gu(3.2)
                                        anchors.centerIn: parent
                                        color: fileDelegate.isSelected ? UbuntuColors.green : theme.palette.normal.base

                                        Icon {
                                            anchors.centerIn: parent
                                            width: units.gu(2.2)
                                            height: units.gu(2.2)
                                            name: "tick"
                                            color: "white"
                                            visible: fileDelegate.isSelected
                                        }
                                    }

                                    MouseArea {
                                        anchors.fill: parent
                                        onClicked: root.toggleFileSelection(modelData.path)
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    ContentItem {
        id: exportItem
        name: i18n.tr("Attachment")
    }

    Component {
        id: pickerPageComponent

        Page {
            id: pickerPage
            property alias contentType: picker.contentType
            property string filePath

            head {
                visible: false
                locked: true
            }

            ContentPeerPicker {
                id: picker
                anchors.fill: parent
                handler: ContentHandler.Destination

                onPeerSelected: {
                     var transfer = peer.request();
                     if (transfer.state === ContentTransfer.InProgress) {
                         var items = new Array()
                         var path = "file://" + pickerPage.filePath;
                         exportItem.url = path
                         items.push(exportItem);
                         transfer.items = items;
                         transfer.stateChanged.connect(function() {
                             if (transfer.state == ContentTransfer.Finalized && pageStack.depth > 1) {
                                 pageStack.pop();
                             }
                         })
                         transfer.state = ContentTransfer.Charged;
                     }
                 }
                 onCancelPressed: pageStack.pop();
            }
        }
    }
}
