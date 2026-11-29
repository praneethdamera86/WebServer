// UserFormField.qml
// Reusable "label above field" row used by the Add/Edit User dialogs.
// Usage: UserFormField { id: usernameField; labelText: "Username" }
//        then read/write usernameField.text directly.
import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import Theme 1.0

ColumnLayout {
    id: root
    spacing: 4
    Layout.fillWidth: true

    property string labelText: ""
    property bool isPassword: false
    property bool readOnlyField: false
    property string placeholder: ""
    property alias text: innerField.text

    Label { text: root.labelText; color: Theme.subTextColor; font.pixelSize: 12 }

    TextField {
        id: innerField
        Layout.fillWidth: true
        placeholderText: root.placeholder.length > 0 ? root.placeholder : ("Enter " + root.labelText.toLowerCase())
        echoMode: root.isPassword ? TextInput.Password : TextInput.Normal
        readOnly: root.readOnlyField
        opacity: root.readOnlyField ? 0.6 : 1.0
        color: Theme.textColor
        background: Rectangle { color: Theme.fieldBgColor; border.color: Theme.fieldBorderColor; radius: 6 }
    }
}
