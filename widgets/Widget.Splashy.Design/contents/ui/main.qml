import QtQuick
import QtQuick.Layouts
import org.kde.plasma.plasmoid
import org.kde.plasma.core as PlasmaCore
import "splashy"

PlasmoidItem {
    id: root

    Plasmoid.backgroundHints: PlasmaCore.Types.NoBackground
    preferredRepresentation: fullRepresentation

    readonly property var cfg: plasmoid.configuration
    readonly property string widgetId: "Widget.Splashy.Design"
    readonly property string mode: cfg.designMode || "html"

    SplashyLifecycle {
        id: lifecycle
        widgetId: root.widgetId
        customThemePath: cfg.customThemePath
        sleepOnLock: cfg.sleepOnLock
        sleepOnFullscreen: cfg.sleepOnFullscreen
        sleepOnMaximized: cfg.sleepOnMaximized
        widgetVisible: root.visible
    }

    function resolveTokenColor(token) {
        const t = String(token || "").trim()
        if (t.startsWith("#")) return t
        const map = {
            "text": lifecycle.theme.text,
            "textSecondary": lifecycle.theme.textSecondary,
            "muted": lifecycle.theme.muted,
            "accent": lifecycle.theme.accent,
            "border": lifecycle.theme.border,
            "borderStrong": lifecycle.theme.borderStrong,
            "surface": lifecycle.theme.surface,
            "background": lifecycle.theme.background,
            "warning": lifecycle.theme.warning,
            "critical": lifecycle.theme.critical
        }
        return map[t] !== undefined ? map[t] : lifecycle.theme.borderStrong
    }

    // Expands quick color tags like [accent]hello[/] or [#ff88aa]pink[/] AND Splashy {{token}} placeholders
    function renderRich(raw) {
        let s = String(raw || "")
        s = s.replace(/\[(#?[a-zA-Z0-9]+)\]([\s\S]*?)\[\/\]/g, function(_, tok, inner) {
            const col = tok.startsWith("#") ? tok : ("{{" + tok + "}}")
            return "<span style='color:" + col + ";'>" + inner + "</span>"
        })
        return lifecycle.theme.renderHtml(s)
    }

    readonly property string rawSource: {
        if (cfg.externalFilePath && cfg.externalFilePath.trim().length > 0) {
            const loaded = lifecycle.theme.readTextFile(cfg.externalFilePath)
            if (loaded && loaded.length > 0) return loaded
        }
        return cfg.contentText || ""
    }

    readonly property string renderedHtml: renderRich(rawSource)

    readonly property string renderedSvgDataUrl: {
        if (mode !== "svg") return ""
        const svg = lifecycle.theme.renderHtml(rawSource)
        if (!svg || svg.trim().length === 0) return ""
        return "data:image/svg+xml;utf8," + encodeURIComponent(svg)
    }

    readonly property int hAlign: cfg.alignment === "center" ? Text.AlignHCenter
                                : (cfg.alignment === "right" ? Text.AlignRight : Text.AlignLeft)

    fullRepresentation: Item {
        implicitWidth: 280
        implicitHeight: 96
        opacity: cfg.widgetOpacity
        rotation: cfg.rotationAngle

        SplashyFrame {
            id: frame
            anchors.fill: parent
            theme: lifecycle.theme
            widgetId: root.widgetId
            defaultTitle: "wired::design"
            defaultFooter: ""
            titleOverride: cfg.titleOverride
            footerOverride: cfg.footerOverride
            frameStyleOverride: cfg.frameStyleOverride
            overflowModeOverride: cfg.overflowModeOverride
            cornerRadiusOverride: cfg.cornerRadiusOverride

            // MODE 1: Multi-color HTML / RichText label
            Text {
                visible: root.mode === "html"
                width: parent.width
                textFormat: Text.RichText
                horizontalAlignment: root.hAlign
                wrapMode: frame.textWrapMode
                color: lifecycle.theme.text
                font.family: cfg.useSerifFont ? lifecycle.theme.serifFont : lifecycle.theme.monoFont
                font.pixelSize: Math.max(8, cfg.fontSizeOverride)
                text: root.renderedHtml
            }

            // MODE 2: Theme-aware SVG / XML drawing
            Image {
                visible: root.mode === "svg"
                width: parent.width
                height: visible ? Math.max(parent.height, 96) : 0
                source: root.renderedSvgDataUrl
                fillMode: Image.PreserveAspectFit
                horizontalAlignment: cfg.alignment === "center" ? Image.AlignHCenter
                                   : (cfg.alignment === "right" ? Image.AlignRight : Image.AlignLeft)
                verticalAlignment: Image.AlignVCenter
                sourceSize.width: Math.max(256, Math.round(width * 2))
                sourceSize.height: Math.max(128, Math.round(height * 2))
                smooth: true
                mipmap: true
            }

            // MODE 3: Design Line / Divider (with optional colored label)
            Item {
                visible: root.mode === "line"
                width: parent.width
                height: Math.max(parent.height, cfg.lineLabel.length > 0 ? (lineLbl.implicitHeight + 4) : (cfg.lineThickness + 8))
                implicitWidth: cfg.lineOrientation === "vertical" ? Math.max(16, cfg.lineThickness + 6) : 260
                implicitHeight: cfg.lineOrientation === "vertical" ? 160 : Math.max(12, cfg.lineThickness + 8)

                Canvas {
                    id: lineCanvas
                    anchors.fill: parent
                    property color strokeCol: root.resolveTokenColor(cfg.lineColorToken)
                    property string orient: cfg.lineOrientation
                    property string style: cfg.lineStyle
                    property int thick: Math.max(1, cfg.lineThickness)
                    property real gapW: cfg.lineLabel.length > 0 ? (lineLbl.implicitWidth + 14) : 0

                    onStrokeColChanged: requestPaint()
                    onOrientChanged: requestPaint()
                    onStyleChanged: requestPaint()
                    onThickChanged: requestPaint()
                    onGapWChanged: requestPaint()
                    onWidthChanged: requestPaint()
                    onHeightChanged: requestPaint()

                    onPaint: {
                        const ctx = getContext("2d")
                        ctx.reset()
                        ctx.lineWidth = thick
                        if (style === "dashed") ctx.setLineDash([6, 4])
                        else ctx.setLineDash([])

                        if (orient === "vertical") {
                            const x = width / 2
                            if (style === "gradient") {
                                const g = ctx.createLinearGradient(0, 0, 0, height)
                                g.addColorStop(0.0, "transparent")
                                g.addColorStop(0.2, strokeCol)
                                g.addColorStop(0.8, strokeCol)
                                g.addColorStop(1.0, "transparent")
                                ctx.strokeStyle = g
                            } else {
                                ctx.strokeStyle = strokeCol
                            }
                            ctx.beginPath()
                            ctx.moveTo(x, 0); ctx.lineTo(x, height)
                            ctx.stroke()
                        } else {
                            const y = height / 2
                            if (style === "gradient") {
                                const g = ctx.createLinearGradient(0, 0, width, 0)
                                g.addColorStop(0.0, "transparent")
                                g.addColorStop(0.15, strokeCol)
                                g.addColorStop(0.85, strokeCol)
                                g.addColorStop(1.0, "transparent")
                                ctx.strokeStyle = g
                            } else {
                                ctx.strokeStyle = strokeCol
                            }
                            ctx.beginPath()
                            if (gapW > 0 && gapW < width - 16) {
                                const leftEnd = (width - gapW) / 2
                                const rightStart = (width + gapW) / 2
                                ctx.moveTo(0, y); ctx.lineTo(leftEnd, y)
                                ctx.moveTo(rightStart, y); ctx.lineTo(width, y)
                            } else {
                                ctx.moveTo(0, y); ctx.lineTo(width, y)
                            }
                            ctx.stroke()
                        }
                    }
                }

                Text {
                    id: lineLbl
                    visible: cfg.lineOrientation !== "vertical" && cfg.lineLabel.length > 0
                    anchors.centerIn: parent
                    textFormat: Text.RichText
                    color: lifecycle.theme.textSecondary
                    font.family: cfg.useSerifFont ? lifecycle.theme.serifFont : lifecycle.theme.monoFont
                    font.pixelSize: Math.max(8, cfg.fontSizeOverride)
                    text: root.renderRich(cfg.lineLabel)
                }
            }

            // MODE 4: Theme Palette Swatch Bar
            Row {
                visible: root.mode === "swatch"
                spacing: cfg.swatchSpacing
                Repeater {
                    model: lifecycle.theme.paletteRamp
                    Rectangle {
                        required property string modelData
                        width: cfg.swatchWidth
                        height: cfg.swatchHeight
                        color: modelData
                    }
                }
            }
        }
    }
}
