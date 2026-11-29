// MainWindow.qml
import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15
import Theme 1.0

ApplicationWindow {
    id: mainWin
    visible: true
    width: 1024
    height: 768
    title: "WebServer App"
    color: Theme.bgColor

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        TabBar {
            id: tabBar
            Layout.fillWidth: true
            background: Rectangle { color: Theme.panelColor }

            TabButton {
                text: "Server Config"
                contentItem: Text { text: parent.text; color: tabBar.currentIndex === 0 ? Theme.accentColor : Theme.subTextColor; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                background: Rectangle { color: "transparent" }
            }
            TabButton {
                text: "Service Server"
                contentItem: Text { text: parent.text; color: tabBar.currentIndex === 1 ? Theme.accentColor : Theme.subTextColor; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                background: Rectangle { color: "transparent" }
            }
            TabButton {
                text: "FTP Config"
                contentItem: Text { text: parent.text; color: tabBar.currentIndex === 2 ? Theme.accentColor : Theme.subTextColor; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                background: Rectangle { color: "transparent" }
            }
            TabButton {
                text: "User Management"
                contentItem: Text { text: parent.text; color: tabBar.currentIndex === 3 ? Theme.accentColor : Theme.subTextColor; horizontalAlignment: Text.AlignHCenter; verticalAlignment: Text.AlignVCenter }
                background: Rectangle { color: "transparent" }
            }
        }

        StackLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            currentIndex: tabBar.currentIndex

            ServerConfig {}
            ServiceServerConfig {}
            FtpConfig {}
            UserManagement {}
        }
    }
}
