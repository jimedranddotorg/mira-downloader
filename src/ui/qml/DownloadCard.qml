import QtQuick

Item {
    id: root
    property string titleText: "Ready"
    property string subtitleText: "Paste a URL to start downloading"
    property real progressValue: 0.0
    property bool darkMode: false

    readonly property color cardBg: darkMode ? "#1b1e21" : "#fcfcfc"
    readonly property color cardBorder: darkMode ? "#3b4046" : "#c3c7cb"
    readonly property color textPrimary: darkMode ? "#eff0f1" : "#232629"
    readonly property color textSecondary: darkMode ? "#9a9fa5" : "#6e7378"
    readonly property color trackColor: darkMode ? "#2d3136" : "#dde0e3"
    readonly property color accentColor: "#3daee9"

    Rectangle {
        anchors.fill: parent
        radius: 10
        color: root.cardBg
        border.color: root.cardBorder
        border.width: 1
        antialiasing: true

        Column {
            anchors.fill: parent
            anchors.margins: 14
            spacing: 7

            Text {
                width: parent.width
                text: root.titleText
                elide: Text.ElideRight
                font.bold: true
                font.pointSize: 10
                color: root.textPrimary
            }

            Text {
                width: parent.width
                text: root.subtitleText
                elide: Text.ElideRight
                font.pointSize: 9
                color: root.textSecondary
            }

            Rectangle {
                width: parent.width
                height: 6
                radius: 3
                color: root.trackColor
                antialiasing: true

                Rectangle {
                    width: Math.max(0, Math.min(1, root.progressValue)) * parent.width
                    height: parent.height
                    radius: 3
                    color: root.accentColor
                    antialiasing: true

                    Behavior on width {
                        NumberAnimation { duration: 150 }
                    }
                }
            }
        }
    }
}
