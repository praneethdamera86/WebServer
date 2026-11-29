// FtpConfig.qml - FTP/FTPS server (RFC 959 subset + RFC 4217 AUTH TLS)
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

            Label { text: "FTP Configuration"; font.pixelSize: 20; font.bold: true; color: Theme.textColor }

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
                        text: "2121"
                        color: Theme.textColor
                        enabled: !ftpController.running
                        validator: IntValidator { bottom: 1; top: 65535 }
                        background: Rectangle { color: Theme.fieldBgColor; border.color: Theme.fieldBorderColor; radius: 6 }
                    }

                    Label { text: "FTP Root Directory"; color: Theme.subTextColor; font.pixelSize: 12 }
                    RowLayout {
                        spacing: 10
                        Layout.fillWidth: true
                        TextField {
                            id: dirField
                            placeholderText: "FTP Root Directory"
                            text: "/var/ftp"
                            color: Theme.textColor
                            enabled: !ftpController.running
                            Layout.fillWidth: true
                            background: Rectangle { color: Theme.fieldBgColor; border.color: Theme.fieldBorderColor; radius: 6 }
                        }
                        Button {
                            text: "\uD83D\uDCC1"
                            implicitWidth: 40
                            enabled: !ftpController.running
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
                        text: "Each user is isolated to its own subdirectory here (created automatically on first login)."
                        color: Theme.subTextColor
                        font.pixelSize: 12
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                    }

                    Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.panelBorderColor }

                    RowLayout {
                        Label { text: "Enable FTPS (AUTH TLS)"; color: Theme.textColor; Layout.fillWidth: true }
                        Switch { id: ftpsSwitch; enabled: !ftpController.running }
                    }
                    Label {
                        visible: ftpsSwitch.checked
                        text: "Clients may upgrade with AUTH TLS; a self-signed certificate is generated automatically on first start, unless a custom path is given below."
                        color: Theme.subTextColor
                        font.pixelSize: 11
                        font.italic: true
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                    }

                    ColumnLayout {
                        visible: ftpsSwitch.checked
                        Layout.fillWidth: true
                        spacing: 8
                        Layout.topMargin: 4

                        Label { text: "Custom Certificate Path (optional)"; color: Theme.subTextColor; font.pixelSize: 12 }
                        TextField {
                            id: certPathField
                            Layout.fillWidth: true
                            placeholderText: "Leave blank to auto-generate"
                            color: Theme.textColor
                            enabled: !ftpController.running
                            background: Rectangle { color: Theme.fieldBgColor; border.color: Theme.fieldBorderColor; radius: 6 }
                        }
                        Label { text: "Custom Private Key Path (optional)"; color: Theme.subTextColor; font.pixelSize: 12 }
                        TextField {
                            id: keyPathField
                            Layout.fillWidth: true
                            placeholderText: "Leave blank to auto-generate"
                            color: Theme.textColor
                            enabled: !ftpController.running
                            background: Rectangle { color: Theme.fieldBgColor; border.color: Theme.fieldBorderColor; radius: 6 }
                        }
                    }

                    Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.panelBorderColor }

                    RowLayout {
                        spacing: 10
                        Rectangle {
                            width: 10; height: 10; radius: 5
                            color: ftpController.running ? Theme.successColor : Theme.dangerColor
                        }
                        ColumnLayout {
                            spacing: 0
                            Label { text: "FTP Server Status"; color: Theme.textColor }
                            Label {
                                text: ftpController.status
                                color: ftpController.running ? Theme.successColor : Theme.accentColor
                                wrapMode: Text.WordWrap
                                Layout.maximumWidth: 400
                            }
                        }
                    }

                    Button {
                        Layout.fillWidth: true
                        Layout.topMargin: 6
                        text: ftpController.running ? "Stop FTP Server" : "Start FTP Server"
                        background: Rectangle {
                            color: ftpController.running ? Theme.dangerColor : Theme.accentColor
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
                            if (ftpController.running) {
                                ftpController.stopServer()
                            } else {
                                ftpController.startServer(parseInt(portField.text, 10), dirField.text, {
                                    useFtps: ftpsSwitch.checked,
                                    certPath: certPathField.text,
                                    keyPath: keyPathField.text,
                                    welcomeBanner: bannerField.text,
                                    passivePortMin: parseInt(passiveMinField.text, 10) || 0,
                                    passivePortMax: parseInt(passiveMaxField.text, 10) || 0
                                })
                            }
                        }
                    }

                    Label {
                        text: "Sign-ins use the accounts from the User Management tab (Authentication Enabled must be on)."
                        color: Theme.subTextColor
                        font.pixelSize: 11
                        font.italic: true
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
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

                    Label { text: "Welcome Banner"; color: Theme.subTextColor; font.pixelSize: 12 }
                    TextField {
                        id: bannerField
                        Layout.fillWidth: true
                        text: "Custom FTP Server ready."
                        color: Theme.textColor
                        enabled: !ftpController.running
                        background: Rectangle { color: Theme.fieldBgColor; border.color: Theme.fieldBorderColor; radius: 6 }
                    }
                    Label {
                        text: "Sent as the 220 greeting to every connecting client, before login."
                        color: Theme.subTextColor; font.pixelSize: 11; font.italic: true
                        Layout.fillWidth: true; wrapMode: Text.WordWrap
                    }

                    Label { text: "Passive Port Range (optional)"; color: Theme.subTextColor; font.pixelSize: 12 }
                    RowLayout {
                        spacing: 10
                        Layout.fillWidth: true
                        TextField {
                            id: passiveMinField
                            Layout.fillWidth: true
                            placeholderText: "Min (e.g. 50000)"
                            color: Theme.textColor
                            enabled: !ftpController.running
                            validator: IntValidator { bottom: 0; top: 65535 }
                            background: Rectangle { color: Theme.fieldBgColor; border.color: Theme.fieldBorderColor; radius: 6 }
                        }
                        Label { text: "\u2013"; color: Theme.subTextColor }
                        TextField {
                            id: passiveMaxField
                            Layout.fillWidth: true
                            placeholderText: "Max (e.g. 50100)"
                            color: Theme.textColor
                            enabled: !ftpController.running
                            validator: IntValidator { bottom: 0; top: 65535 }
                            background: Rectangle { color: Theme.fieldBgColor; border.color: Theme.fieldBorderColor; radius: 6 }
                        }
                    }
                    Label {
                        text: "Leave both blank to let the OS assign any free port per transfer (simplest). Set a range to confine passive-mode data connections to specific firewall-forwarded ports."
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
        title: "Select FTP Root Directory"
        onAccepted: dirField.text = String(selectedFolder).replace("file://", "")
    }
}
