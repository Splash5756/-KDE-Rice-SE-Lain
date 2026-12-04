import QtQuick
import "."

Item {
    id: bar

    required property SplashyThemeEngine theme
    property real value: 0.0 // 0.0 .. 1.0
    property string styleOverride: "" // "" = inherit XML, or "line" | "segmented" | "ascii"
    property bool alertColors: true
    property real warningThreshold: 0.75
    property real criticalThreshold: 0.90

    readonly property string style: styleOverride.length > 0 ? styleOverride : theme.barStyle
    readonly property int segments: Math.max(4, theme.barSegments)
    readonly property int barH: Math.max(3, theme.barHeight)
    readonly property real clamped: Math.max(0.0, Math.min(1.0, value))
    readonly property color activeColor: {
        if (!alertColors) return theme.barFill
        if (clamped >= criticalThreshold) return theme.critical
        if (clamped >= warningThreshold) return theme.warning
        return theme.barFill
    }

    implicitWidth: style === "ascii" ? asciiText.implicitWidth : 84
    implicitHeight: style === "ascii" ? asciiText.implicitHeight : Math.max(6, barH)

    Rectangle {
        visible: bar.style === "line"
        anchors.verticalCenter: parent.verticalCenter
        width: parent.width
        height: bar.barH
        color: bar.theme.barTrack

        Rectangle {
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            width: Math.round(parent.width * bar.clamped)
            color: bar.activeColor
        }
    }

    Row {
        visible: bar.style === "segmented"
        anchors.verticalCenter: parent.verticalCenter
        width: parent.width
        height: bar.barH
        spacing: 2

        Repeater {
            model: bar.segments
            Rectangle {
                required property int index
                readonly property bool filled: ((index + 0.5) / bar.segments) <= bar.clamped
                width: Math.max(2, (parent.width - (bar.segments - 1) * 2) / bar.segments)
                height: bar.barH
                color: filled ? bar.activeColor : bar.theme.barTrack
            }
        }
    }

    Text {
        id: asciiText
        visible: bar.style === "ascii"
        anchors.verticalCenter: parent.verticalCenter
        font.family: bar.theme.monoFont
        font.pixelSize: Math.max(9, bar.theme.baseFontSize)
        color: bar.activeColor
        text: {
            const filled = Math.round(bar.clamped * bar.segments)
            return "[" + "█".repeat(filled) + "░".repeat(bar.segments - filled) + "]"
        }
    }
}
