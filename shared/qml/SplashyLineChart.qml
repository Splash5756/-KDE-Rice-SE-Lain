import QtQuick
import "."

// Theme-driven real-time Canvas line chart for SystemInfo LineChart mode.
Item {
    id: chart

    required property SplashyThemeEngine theme
    property string label: ""
    property string valueText: ""
    property var samples: []
    property real minValue: 0
    property real maxValue: 100
    property bool autoScale: false
    property color lineColor: theme.chartLine
    property color fillColor: theme.chartFill

    implicitWidth: 180
    implicitHeight: 54

    onSamplesChanged: canvas.requestPaint()
    onLineColorChanged: canvas.requestPaint()
    onFillColorChanged: canvas.requestPaint()

    Row {
        id: headerRow
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        spacing: 6

        Text {
            text: chart.label
            color: chart.theme.muted
            font.family: chart.theme.monoFont
            font.pixelSize: Math.max(9, chart.theme.baseFontSize - 1)
        }
        Item { width: Math.max(4, parent.width - parent.children[0].implicitWidth - parent.children[2].implicitWidth - 12); height: 1 }
        Text {
            text: chart.valueText
            color: chart.theme.text
            font.family: chart.theme.monoFont
            font.pixelSize: Math.max(9, chart.theme.baseFontSize - 1)
        }
    }

    Canvas {
        id: canvas
        anchors.top: headerRow.bottom
        anchors.topMargin: 3
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom

        onWidthChanged: requestPaint()
        onHeightChanged: requestPaint()

        onPaint: {
            const ctx = getContext("2d")
            ctx.reset()
            if (width <= 2 || height <= 2) return

            // Subtle grid
            if (chart.theme.showGrid) {
                ctx.strokeStyle = chart.theme.chartGrid
                ctx.lineWidth = 1
                ctx.beginPath()
                ctx.moveTo(0, height * 0.5); ctx.lineTo(width, height * 0.5)
                ctx.moveTo(0, height - 0.5); ctx.lineTo(width, height - 0.5)
                ctx.stroke()
            }

            const data = chart.samples
            if (!data || data.length < 2) return

            let lo = chart.minValue
            let hi = chart.maxValue
            if (chart.autoScale) {
                lo = 0
                hi = 1
                for (let i = 0; i < data.length; ++i) {
                    if (data[i] > hi) hi = data[i]
                }
                hi *= 1.15
            }
            const span = Math.max(0.0001, hi - lo)
            const stepX = width / (data.length - 1)

            ctx.beginPath()
            for (let i = 0; i < data.length; ++i) {
                const x = i * stepX
                const norm = Math.max(0, Math.min(1, (data[i] - lo) / span))
                const y = height - norm * (height - 2) - 1
                if (i === 0) ctx.moveTo(x, y)
                else ctx.lineTo(x, y)
            }

            ctx.strokeStyle = chart.lineColor
            ctx.lineWidth = Math.max(1, chart.theme.lineWidth)
            ctx.stroke()

            if (chart.theme.fillArea) {
                ctx.lineTo(width, height)
                ctx.lineTo(0, height)
                ctx.closePath()
                ctx.fillStyle = chart.theme.withAlpha(chart.fillColor, 0.35)
                ctx.fill()
            }
        }
    }
}
