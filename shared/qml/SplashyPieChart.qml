import QtQuick
import "."

// Theme-driven donut/pie chart for SystemInfo PieChart mode.
Item {
    id: pie

    required property SplashyThemeEngine theme
    property string label: ""
    property string centerText: ""
    property real value: 0.0 // 0.0 .. 1.0 (used vs free)
    property color sliceColor: theme.accent
    property color trackColor: theme.barTrack

    implicitWidth: 92
    implicitHeight: 102

    onValueChanged: canvas.requestPaint()
    onSliceColorChanged: canvas.requestPaint()
    onTrackColorChanged: canvas.requestPaint()

    Canvas {
        id: canvas
        anchors.top: parent.top
        anchors.horizontalCenter: parent.horizontalCenter
        width: Math.min(parent.width, parent.height - labelText.implicitHeight - 4)
        height: width

        onWidthChanged: requestPaint()
        onPaint: {
            const ctx = getContext("2d")
            ctx.reset()
            const cx = width / 2
            const cy = height / 2
            const r = Math.min(cx, cy) - 2
            if (r <= 4) return

            const innerRatio = Math.max(0.0, Math.min(0.85, pie.theme.pieInnerRatio))
            const ringW = Math.max(3, r * (1.0 - innerRatio))
            const midR = r - ringW / 2
            const v = Math.max(0.0, Math.min(1.0, pie.value))

            ctx.lineWidth = ringW
            ctx.strokeStyle = pie.trackColor
            ctx.beginPath()
            ctx.arc(cx, cy, midR, 0, Math.PI * 2)
            ctx.stroke()

            if (v > 0.001) {
                ctx.strokeStyle = pie.sliceColor
                ctx.beginPath()
                ctx.arc(cx, cy, midR, -Math.PI / 2, -Math.PI / 2 + Math.PI * 2 * v)
                ctx.stroke()
            }
        }

        Text {
            anchors.centerIn: parent
            text: pie.centerText
            color: pie.theme.text
            font.family: pie.theme.monoFont
            font.pixelSize: Math.max(9, pie.theme.baseFontSize)
        }
    }

    Text {
        id: labelText
        anchors.bottom: parent.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        text: pie.label
        color: pie.theme.muted
        font.family: pie.theme.monoFont
        font.pixelSize: Math.max(9, pie.theme.baseFontSize - 1)
    }
}
