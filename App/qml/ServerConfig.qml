// ServerConfig.qml - "WebServer" tab
import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import QtQuick.Dialogs
import Theme 1.0

Item {
    property bool showAdvanced: false

    Flickable {
        anchors.fill: parent
        contentWidth: width
        contentHeight: centerCol.implicitHeight + 80
        clip: true

        ColumnLayout {
            id: centerCol
            anchors.horizontalCenter: parent.horizontalCenter
            y: 40
            spacing: 20
            width: 460

            Label {
                text: "Server Configuration"
                font.pixelSize: 20
                font.bold: true
                color: Theme.textColor
            }

            Rectangle {
                color: Theme.panelColor
                radius: Theme.radius
                border.color: Theme.panelBorderColor
                border.width: 1
                Layout.fillWidth: true
                Layout.preferredHeight: contentCol.implicitHeight + 40

                ColumnLayout {
                    id: contentCol
                    anchors.fill: parent
                    anchors.margins: 20
                    spacing: 10

                    Label { text: "Port"; color: Theme.subTextColor; font.pixelSize: 12 }
                    TextField {
                        id: portField
                        Layout.fillWidth: true
                        placeholderText: "Port"
                        text: "8080"
                        color: Theme.textColor
                        enabled: !webServerController.running
                        validator: IntValidator { bottom: 1; top: 65535 }
                        background: Rectangle {
                            color: Theme.fieldBgColor
                            border.color: Theme.fieldBorderColor
                            radius: 6
                        }
                    }

                    Label { text: "Web Files Directory"; color: Theme.subTextColor; font.pixelSize: 12 }
                    RowLayout {
                        spacing: 10
                        Layout.fillWidth: true
                        TextField {
                            id: dirField
                            placeholderText: "Web Files Directory"
                            text: "/var/www/html"
                            color: Theme.textColor
                            enabled: !webServerController.running
                            Layout.fillWidth: true
                            background: Rectangle {
                                color: Theme.fieldBgColor
                                border.color: Theme.fieldBorderColor
                                radius: 6
                            }
                        }
                        Button {
                            text: "\uD83D\uDCC1"
                            implicitWidth: 40
                            enabled: !webServerController.running
                            background: Rectangle { color: Theme.accentColor; radius: 6 }
                            contentItem: Text {
                                text: parent.text
                                color: Theme.textColor
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                            }
                            onClicked: folderDialog.open()
                        }
                    }

                    Label {
                        text: "Default root path where web files are located."
                        color: Theme.subTextColor
                        font.pixelSize: 12
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                    }

                    Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.panelBorderColor }

                    RowLayout {
                        Label { text: "Enable HTTPS"; color: Theme.textColor; Layout.fillWidth: true }
                        Switch { id: httpsSwitch; enabled: !webServerController.running }
                    }
                    Label {
                        visible: httpsSwitch.checked
                        text: "A self-signed certificate is generated automatically on first start, unless a custom path is given below."
                        color: Theme.subTextColor
                        font.pixelSize: 11
                        font.italic: true
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                    }

                    ColumnLayout {
                        visible: httpsSwitch.checked
                        Layout.fillWidth: true
                        spacing: 8
                        Layout.topMargin: 4

                        Label { text: "Custom Certificate Path (optional)"; color: Theme.subTextColor; font.pixelSize: 12 }
                        TextField {
                            id: certPathField
                            Layout.fillWidth: true
                            placeholderText: "Leave blank to auto-generate"
                            color: Theme.textColor
                            enabled: !webServerController.running
                            background: Rectangle { color: Theme.fieldBgColor; border.color: Theme.fieldBorderColor; radius: 6 }
                        }
                        Label { text: "Custom Private Key Path (optional)"; color: Theme.subTextColor; font.pixelSize: 12 }
                        TextField {
                            id: keyPathField
                            Layout.fillWidth: true
                            placeholderText: "Leave blank to auto-generate"
                            color: Theme.textColor
                            enabled: !webServerController.running
                            background: Rectangle { color: Theme.fieldBgColor; border.color: Theme.fieldBorderColor; radius: 6 }
                        }
                    }

                    Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.panelBorderColor }

                    RowLayout {
                        spacing: 10
                        Rectangle {
                            width: 10; height: 10; radius: 5
                            color: webServerController.running ? Theme.successColor : Theme.dangerColor
                        }
                        ColumnLayout {
                            spacing: 0
                            Label { text: "WebServer Status"; color: Theme.textColor }
                            Label {
                                text: webServerController.status
                                color: webServerController.running ? Theme.successColor : Theme.accentColor
                                wrapMode: Text.WordWrap
                                Layout.maximumWidth: 400
                            }
                        }
                    }

                    Button {
                        Layout.fillWidth: true
                        Layout.topMargin: 6
                        text: webServerController.running ? "Stop WebServer" : "Start WebServer"
                        background: Rectangle {
                            color: webServerController.running ? Theme.dangerColor : Theme.accentColor
                            radius: 6
                        }
                        contentItem: Text {
                            text: parent.text
                            color: Theme.textColor
                            font.bold: true
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                        }
                        onClicked: {
                            if (webServerController.running) {
                                webServerController.stopServer()
                            } else {
                                webServerController.startServer(parseInt(portField.text, 10), dirField.text, {
                                    useHttps: httpsSwitch.checked,
                                    certPath: certPathField.text,
                                    keyPath: keyPathField.text,
                                    serverName: serverNameField.text,
                                    defaultDocument: defaultDocField.text,
                                    autoIndex: autoIndexSwitch.checked,
                                    cors: corsSwitch.checked,
                                    maxUploadMB: parseFloat(maxUploadField.text) || 50
                                })
                            }
                        }
                    }
                }
            }

            // ---- Advanced Settings ----
            Button {
                Layout.fillWidth: true
                text: showAdvanced ? "\u25BE Hide Advanced Settings" : "\u25B8 Show Advanced Settings"
                flat: true
                background: Rectangle { color: "transparent" }
                contentItem: Text { text: parent.text; color: Theme.accentColor; horizontalAlignment: Text.AlignHCenter }
                onClicked: showAdvanced = !showAdvanced
            }

            Rectangle {
                visible: showAdvanced
                color: Theme.panelColor
                radius: Theme.radius
                border.color: Theme.panelBorderColor
                border.width: 1
                Layout.fillWidth: true
                Layout.preferredHeight: advCol.implicitHeight + 40

                ColumnLayout {
                    id: advCol
                    anchors.fill: parent
                    anchors.margins: 20
                    spacing: 10

                    Label { text: "Advanced Settings"; color: Theme.textColor; font.bold: true }

                    Label { text: "Server Name (banner)"; color: Theme.subTextColor; font.pixelSize: 12 }
                    TextField {
                        id: serverNameField
                        Layout.fillWidth: true
                        text: "CustomWebServer/1.0"
                        color: Theme.textColor
                        enabled: !webServerController.running
                        background: Rectangle { color: Theme.fieldBgColor; border.color: Theme.fieldBorderColor; radius: 6 }
                    }

                    Label { text: "Default Document"; color: Theme.subTextColor; font.pixelSize: 12 }
                    TextField {
                        id: defaultDocField
                        Layout.fillWidth: true
                        text: "index.html"
                        color: Theme.textColor
                        enabled: !webServerController.running
                        background: Rectangle { color: Theme.fieldBgColor; border.color: Theme.fieldBorderColor; radius: 6 }
                    }

                    Label { text: "Max Upload Size (MB)"; color: Theme.subTextColor; font.pixelSize: 12 }
                    TextField {
                        id: maxUploadField
                        Layout.fillWidth: true
                        text: "50"
                        color: Theme.textColor
                        enabled: !webServerController.running
                        validator: DoubleValidator { bottom: 1; top: 10000 }
                        background: Rectangle { color: Theme.fieldBgColor; border.color: Theme.fieldBorderColor; radius: 6 }
                    }

                    RowLayout {
                        Label { text: "Directory Listing (Auto-Index)"; color: Theme.textColor; Layout.fillWidth: true }
                        Switch { id: autoIndexSwitch; enabled: !webServerController.running }
                    }
                    Label {
                        text: "When on, a folder with no index.html shows a browsable file listing instead of a 404."
                        color: Theme.subTextColor; font.pixelSize: 11; font.italic: true
                        Layout.fillWidth: true; wrapMode: Text.WordWrap
                    }

                    RowLayout {
                        Label { text: "Enable CORS"; color: Theme.textColor; Layout.fillWidth: true }
                        Switch { id: corsSwitch; enabled: !webServerController.running }
                    }
                    Label {
                        text: "Adds Access-Control-Allow-Origin: * so browser apps on other origins can call this server directly."
                        color: Theme.subTextColor; font.pixelSize: 11; font.italic: true
                        Layout.fillWidth: true; wrapMode: Text.WordWrap
                    }

                    Label {
                        text: "Tip: place a custom 404.html in the Web Files Directory to override the built-in error page."
                        color: Theme.subTextColor; font.pixelSize: 11; font.italic: true
                        Layout.fillWidth: true; wrapMode: Text.WordWrap
                    }
                }
            }

            Item { Layout.preferredHeight: 20 }
        }
    }

    FolderDialog {
        id: folderDialog
        title: "Select Web Files Directory"
        onAccepted: dirField.text = String(selectedFolder).replace("file://", "")
    }
}
