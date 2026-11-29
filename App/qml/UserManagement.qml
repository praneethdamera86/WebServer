// UserManagement.qml
import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import Theme 1.0
import "../qml_common"

Item {
    id: root
    property string selectedUsername: ""

    Rectangle {
        anchors.fill: parent
        color: Theme.bgColor

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 24
            spacing: 14

            Label { text: "User Management"; font.pixelSize: 20; font.bold: true; color: Theme.textColor }

            RowLayout {
                spacing: 10

                Button {
                    text: "+  Add User"
                    background: Rectangle { color: Theme.accentColor; radius: 6 }
                    contentItem: Text { text: parent.text; color: Theme.textColor; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                    onClicked: {
                        addUsernameField.text = ""; addFullNameField.text = ""; addEmailField.text = ""
                        addPasswordField.text = ""; addConfirmPasswordField.text = ""; addAuth.checked = true
                        addErrorLabel.text = ""
                        addDialog.open()
                    }
                }
                Button {
                    text: "\u270E  Edit User"
                    enabled: root.selectedUsername !== ""
                    opacity: enabled ? 1.0 : 0.5
                    background: Rectangle { color: Theme.accentColor; radius: 6 }
                    contentItem: Text { text: parent.text; color: Theme.textColor; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                    onClicked: {
                        var idx = userModel.indexOfUsername(root.selectedUsername)
                        if (idx < 0) return
                        var item = userListView.itemAtIndex(idx)
                        editUsernameField.text = root.selectedUsername
                        editFullNameField.text = item ? item.fullNameValue : ""
                        editEmailField.text = item ? item.emailValue : ""
                        editPasswordField.text = ""; editConfirmPasswordField.text = ""
                        editAuth.checked = item ? item.authValue : true
                        editErrorLabel.text = ""
                        editDialog.open()
                    }
                }
                Button {
                    text: "\uD83D\uDDD1  Remove User"
                    enabled: root.selectedUsername !== ""
                    opacity: enabled ? 1.0 : 0.5
                    background: Rectangle { color: Theme.dangerColor; radius: 6 }
                    contentItem: Text { text: parent.text; color: Theme.textColor; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                    onClicked: removeDialog.open()
                }
            }

            Rectangle {
                color: Theme.panelColor
                radius: Theme.radius
                border.color: Theme.panelBorderColor
                border.width: 1
                Layout.fillWidth: true
                Layout.fillHeight: true

                ColumnLayout {
                    anchors.fill: parent
                    anchors.margins: 16
                    spacing: 0

                    RowLayout {
                        Layout.fillWidth: true
                        Layout.bottomMargin: 8
                        Label { text: "Username";     color: Theme.subTextColor; font.bold: true; Layout.preferredWidth: 140 }
                        Label { text: "Full Name";    color: Theme.subTextColor; font.bold: true; Layout.preferredWidth: 160 }
                        Label { text: "Email";        color: Theme.subTextColor; font.bold: true; Layout.fillWidth: true }
                        Label { text: "Auth Enabled"; color: Theme.subTextColor; font.bold: true; Layout.preferredWidth: 100 }
                    }
                    Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.panelBorderColor }

                    ListView {
                        id: userListView
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        model: userModel
                        delegate: Rectangle {
                            id: rowDelegate
                            width: userListView.width
                            height: 44
                            property string fullNameValue: fullName
                            property string emailValue: email
                            property bool authValue: authEnabled
                            color: root.selectedUsername === username
                                   ? Qt.rgba(0, 0.47, 0.83, 0.18)
                                   : (index % 2 === 0 ? "transparent" : Qt.rgba(1, 1, 1, 0.02))

                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 4
                                Label { text: username; color: Theme.textColor; Layout.preferredWidth: 140; elide: Text.ElideRight }
                                Label { text: fullName; color: Theme.textColor; Layout.preferredWidth: 160; elide: Text.ElideRight }
                                Label { text: email;    color: Theme.textColor; Layout.fillWidth: true; elide: Text.ElideRight }
                                Switch {
                                    checked: authEnabled
                                    Layout.preferredWidth: 100
                                    enabled: false // read-only indicator; toggled via Edit User dialog
                                }
                            }

                            MouseArea {
                                anchors.fill: parent
                                onClicked: root.selectedUsername = username
                            }
                        }

                        Label {
                            anchors.centerIn: parent
                            visible: userModel.count === 0
                            text: "No users yet. Click \"Add User\" to create one."
                            color: Theme.subTextColor
                        }
                    }
                }
            }

            Label { text: "Total Users: " + userModel.count; color: Theme.subTextColor }
        }
    }

    // --- Add User Dialog ---
    Dialog {
        id: addDialog
        title: "Add User"
        modal: true
        anchors.centerIn: parent
        width: 380
        standardButtons: Dialog.NoButton
        background: Rectangle { color: Theme.panelColor; radius: Theme.radius; border.color: Theme.panelBorderColor }

        contentItem: ColumnLayout {
            spacing: 10

            UserFormField { id: addUsernameField; labelText: "Username" }
            UserFormField { id: addFullNameField; labelText: "Full Name" }
            UserFormField { id: addEmailField; labelText: "Email" }
            UserFormField { id: addPasswordField; labelText: "Password"; isPassword: true }
            UserFormField { id: addConfirmPasswordField; labelText: "Confirm Password"; isPassword: true }

            RowLayout {
                Label { text: "Authentication Enabled"; color: Theme.textColor; Layout.fillWidth: true }
                Switch { id: addAuth; checked: true }
            }

            Label { id: addErrorLabel; color: Theme.dangerColor; visible: text.length > 0; wrapMode: Text.WordWrap; Layout.fillWidth: true }

            RowLayout {
                Layout.fillWidth: true
                Layout.topMargin: 6
                Item { Layout.fillWidth: true }
                Button {
                    text: "Cancel"
                    background: Rectangle { color: "transparent"; border.color: Theme.panelBorderColor; radius: 6 }
                    contentItem: Text { text: parent.text; color: Theme.textColor; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                    onClicked: addDialog.close()
                }
                Button {
                    text: "Submit"
                    background: Rectangle { color: Theme.accentColor; radius: 6 }
                    contentItem: Text { text: parent.text; color: Theme.textColor; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                    onClicked: {
                        if (addPasswordField.text !== addConfirmPasswordField.text) {
                            addErrorLabel.text = "Passwords do not match."
                            return
                        }
                        if (addUsernameField.text.trim() === "") {
                            addErrorLabel.text = "Username is required."
                            return
                        }
                        var ok = userController.addUser(addUsernameField.text, addFullNameField.text,
                                                         addEmailField.text, addPasswordField.text, addAuth.checked)
                        if (ok) { addErrorLabel.text = ""; addDialog.close() }
                        else { addErrorLabel.text = "Could not add user (username may already exist)." }
                    }
                }
            }
        }
    }

    // --- Edit User Dialog ---
    Dialog {
        id: editDialog
        title: "Update User"
        modal: true
        anchors.centerIn: parent
        width: 380
        standardButtons: Dialog.NoButton
        background: Rectangle { color: Theme.panelColor; radius: Theme.radius; border.color: Theme.panelBorderColor }

        contentItem: ColumnLayout {
            spacing: 10

            UserFormField { id: editUsernameField; labelText: "Username"; readOnlyField: true }
            UserFormField { id: editFullNameField; labelText: "Full Name" }
            UserFormField { id: editEmailField; labelText: "Email" }
            UserFormField { id: editPasswordField; labelText: "Password"; isPassword: true; placeholder: "Leave blank to keep current password" }
            UserFormField { id: editConfirmPasswordField; labelText: "Confirm Password"; isPassword: true }

            RowLayout {
                Label { text: "Authentication Enabled"; color: Theme.textColor; Layout.fillWidth: true }
                Switch { id: editAuth }
            }

            Label { id: editErrorLabel; color: Theme.dangerColor; visible: text.length > 0; wrapMode: Text.WordWrap; Layout.fillWidth: true }

            RowLayout {
                Layout.fillWidth: true
                Layout.topMargin: 6
                Item { Layout.fillWidth: true }
                Button {
                    text: "Cancel"
                    background: Rectangle { color: "transparent"; border.color: Theme.panelBorderColor; radius: 6 }
                    contentItem: Text { text: parent.text; color: Theme.textColor; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                    onClicked: editDialog.close()
                }
                Button {
                    text: "Update"
                    background: Rectangle { color: Theme.accentColor; radius: 6 }
                    contentItem: Text { text: parent.text; color: Theme.textColor; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                    onClicked: {
                        if (editPasswordField.text !== editConfirmPasswordField.text) {
                            editErrorLabel.text = "Passwords do not match."
                            return
                        }
                        var ok = userController.updateUser(editUsernameField.text, editFullNameField.text,
                                                            editEmailField.text, editPasswordField.text, editAuth.checked)
                        if (ok) { editErrorLabel.text = ""; editDialog.close() }
                        else { editErrorLabel.text = "Could not update user." }
                    }
                }
            }
        }
    }

    // --- Remove User Dialog ---
    Dialog {
        id: removeDialog
        title: "Remove User"
        modal: true
        anchors.centerIn: parent
        width: 360
        standardButtons: Dialog.NoButton
        background: Rectangle { color: Theme.panelColor; radius: Theme.radius; border.color: Theme.panelBorderColor }

        contentItem: ColumnLayout {
            spacing: 14
            Label {
                text: "Are you sure you want to remove the user \"" + root.selectedUsername + "\"?"
                color: Theme.textColor
                wrapMode: Text.WordWrap
                Layout.fillWidth: true
            }
            Label { text: "This action cannot be undone."; color: Theme.subTextColor }

            RowLayout {
                Layout.fillWidth: true
                Item { Layout.fillWidth: true }
                Button {
                    text: "Cancel"
                    background: Rectangle { color: "transparent"; border.color: Theme.panelBorderColor; radius: 6 }
                    contentItem: Text { text: parent.text; color: Theme.textColor; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                    onClicked: removeDialog.close()
                }
                Button {
                    text: "Remove"
                    background: Rectangle { color: Theme.dangerColor; radius: 6 }
                    contentItem: Text { text: parent.text; color: Theme.textColor; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                    onClicked: {
                        userController.removeUser(root.selectedUsername)
                        root.selectedUsername = ""
                        removeDialog.close()
                    }
                }
            }
        }
    }
}
