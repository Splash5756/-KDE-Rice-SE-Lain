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
    readonly property string animType: cfg.animationType || "none"
    readonly property real animSpeed: Math.max(0.2, cfg.animationSpeed || 1.0)
    property bool cursorVisible: true
    property real animOpacityMul: 1.0
    property real animShiftX: 0.0
    property real animShiftY: 0.0
    property real scanPos: 0.0

    Timer {
        id: cursorTimer
        interval: Math.max(120, Math.round(520 / root.animSpeed))
        running: lifecycle.active && root.animType === "cursor_blink"
        repeat: true
        onTriggered: root.cursorVisible = !root.cursorVisible
    }

    Timer {
        id: fxTimer
        interval: root.animType === "glitch" ? Math.max(60, Math.round(110 / root.animSpeed))
                : Math.max(30, Math.round(40 / root.animSpeed))
        running: lifecycle.active && (root.animType === "pulse" || root.animType === "flicker" || root.animType === "glitch" || root.animType === "scanline" || root.animType === "float")
        repeat: true
        property real phase: 0
        onTriggered: {
            phase += 0.08 * root.animSpeed
            if (root.animType === "pulse") {
                root.animOpacityMul = 0.65 + 0.35 * (0.5 + 0.5 * Math.sin(phase * 1.4))
                root.animShiftX = 0; root.animShiftY = 0
            } else if (root.animType === "flicker") {
                const r = Math.random()
                root.animOpacityMul = r < 0.08 ? 0.58 : (r < 0.22 ? 0.86 : 1.0)
                root.animShiftX = 0; root.animShiftY = 0
            } else if (root.animType === "glitch") {
                const hit = Math.random() < 0.14
                root.animShiftX = hit ? ((Math.random() - 0.5) * 8) : 0
                root.animShiftY = hit ? ((Math.random() - 0.5) * 2) : 0
                root.animOpacityMul = hit ? (0.72 + Math.random() * 0.25) : 1.0
            } else if (root.animType === "scanline") {
                root.scanPos = (root.scanPos + 0.025 * root.animSpeed) % 1.0
                root.animOpacityMul = 1.0; root.animShiftX = 0; root.animShiftY = 0
            } else if (root.animType === "float") {
                root.animShiftY = Math.sin(phase) * 3.5
                root.animShiftX = 0; root.animOpacityMul = 1.0
            }
        }
        onRunningChanged: {
            if (!running) {
                root.animOpacityMul = 1.0
                root.animShiftX = 0.0
                root.animShiftY = 0.0
            }
        }
    }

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

    // Expands quick color tags like [accent]hello[/] or [#ff88aa]pink[/], {{cursor}}, AND Splashy {{token}} placeholders
    function renderRich(raw, blinkOn) {
        let s = String(raw || "")
        const ch = (cfg.cursorChar && cfg.cursorChar.length > 0) ? cfg.cursorChar : "_"
        const cursorSpan = "<span style='color:" + (blinkOn ? "{{accent}}" : "transparent") + ";'>" + ch + "</span>"
        if (s.indexOf("{{cursor}}") >= 0) {
            s = s.replace(/\{\{cursor\}\}/g, cursorSpan)
        } else if (root.animType === "cursor_blink") {
            s = s + " " + cursorSpan
        }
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

    readonly property string renderedHtml: renderRich(rawSource, root.animType !== "cursor_blink" || root.cursorVisible)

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
        opacity: cfg.widgetOpacity * root.animOpacityMul
        rotation: cfg.rotationAngle

        SplashyFrame {
            id: frame
            anchors.fill: parent
            transform: Translate { x: root.animShiftX; y: root.animShiftY }
            theme: lifecycle.theme
            widgetId: root.widgetId
            defaultTitle: "wired::design"
            defaultFooter: ""
            titleOverride: cfg.titleOverride
            footerOverride: cfg.footerOverride
            frameStyleOverride: cfg.frameStyleOverride
            overflowModeOverride: cfg.overflowModeOverride
            cornerRadiusOverride: cfg.cornerRadiusOverride
            borderWidthOverride: cfg.borderWidthOverride
            paddingOverride: cfg.paddingOverride
            cornerLengthOverride: cfg.cornerLengthOverride
            cornerThicknessOverride: cfg.cornerThicknessOverride
            insetXOverride: cfg.insetXOverride
            insetYOverride: cfg.insetYOverride
            offsetXOverride: cfg.offsetXOverride
            offsetYOverride: cfg.offsetYOverride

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
                    text: root.renderRich(cfg.lineLabel, true)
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

                // Optional CRT scanline sweep overlay
                Rectangle {
                    visible: root.animType === "scanline" && lifecycle.active
                    x: 0
                    y: root.scanPos * parent.height
                    width: parent.width
                    height: 3
                    z: 20
                    color: lifecycle.theme.withAlpha(lifecycle.theme.accent, 0.35)
                }
        }
    }
}
