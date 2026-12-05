import QtQuick
import org.kde.plasma.plasmoid
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.private.mpris as Mpris
import "splashy"

PlasmoidItem {
    id: root

    Plasmoid.backgroundHints: PlasmaCore.Types.NoBackground
    preferredRepresentation: fullRepresentation

    readonly property var cfg: plasmoid.configuration
    readonly property string widgetId: "Widget.Splashy.SoundVisualizer"

    SplashyLifecycle {
        id: lifecycle
        widgetId: root.widgetId
        customThemePath: cfg.customThemePath
        sleepOnLock: cfg.sleepOnLock
        sleepOnFullscreen: cfg.sleepOnFullscreen
        sleepOnMaximized: cfg.sleepOnMaximized
        widgetVisible: root.visible
    }

    Mpris.Mpris2Model {
        id: mprisModel
    }

    readonly property bool hasMediaPlayer: mprisModel.currentPlayer !== null && mprisModel.currentPlayer !== undefined

    SplashyAudioVis {
        id: vis
        active: lifecycle.active
        pollRateMs: cfg.pollRateMs
        barCount: cfg.barCount
        smoothing: cfg.smoothing
        gain: cfg.gain
        sourceDevice: cfg.sourceDevice
    }

    readonly property string effectiveStyle: {
        if (cfg.visualizerStyle && cfg.visualizerStyle.length > 0) return cfg.visualizerStyle
        return lifecycle.theme.widgetAttr(root.widgetId, "visualizerStyle", "bars")
    }

    fullRepresentation: Item {
        implicitWidth: 340
        implicitHeight: 96
        visible: !cfg.hideWhenSilent || !vis.silent || (cfg.keepVisibleWithMedia && root.hasMediaPlayer)

        SplashyFrame {
            id: frame
            anchors.fill: parent
            theme: lifecycle.theme
            widgetId: root.widgetId
            defaultTitle: "wired::audio"
            defaultFooter: "fft"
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

            Canvas {
                id: spectrum
                anchors.fill: parent

                Connections {
                    target: vis
                    function onBandsChanged() { spectrum.requestPaint() }
                }
                Connections {
                    target: lifecycle.theme
                    function onThemeChanged() { spectrum.requestPaint() }
                }

                onWidthChanged: requestPaint()
                onHeightChanged: requestPaint()

                function bandColor(idx, total) {
                    if (!cfg.useRampColors) return lifecycle.theme.accent
                    const ramp = lifecycle.theme.paletteRamp
                    if (!ramp || ramp.length === 0) return lifecycle.theme.accent
                    const rIdx = Math.min(ramp.length - 1, Math.floor((idx / Math.max(1, total)) * ramp.length))
                    return ramp[rIdx]
                }

                onPaint: {
                    const ctx = getContext("2d")
                    ctx.reset()
                    if (width <= 2 || height <= 2) return

                    const bands = vis.bands
                    if (!bands || bands.length === 0) return
                    const n = bands.length
                    const style = root.effectiveStyle

                    if (style === "wave") {
                        const stepX = width / Math.max(1, n - 1)
                        ctx.beginPath()
                        for (let i = 0; i < n; ++i) {
                            const x = i * stepX
                            const y = height - Math.max(1, bands[i] * (height - 2))
                            if (i === 0) ctx.moveTo(x, y)
                            else ctx.lineTo(x, y)
                        }
                        ctx.strokeStyle = lifecycle.theme.chartLine
                        ctx.lineWidth = Math.max(1.5, lifecycle.theme.lineWidth)
                        ctx.stroke()

                        if (lifecycle.theme.fillArea) {
                            ctx.lineTo(width, height)
                            ctx.lineTo(0, height)
                            ctx.closePath()
                            ctx.fillStyle = lifecycle.theme.withAlpha(lifecycle.theme.chartFill, 0.4)
                            ctx.fill()
                        }
                        return
                    }

                    const gap = 2
                    const bw = Math.max(2, (width - (n - 1) * gap) / n)

                    for (let i = 0; i < n; ++i) {
                        const v = Math.max(0.02, bands[i])
                        const x = i * (bw + gap)
                        ctx.fillStyle = bandColor(i, n)

                        if (style === "mirror") {
                            const bh = Math.max(2, v * height)
                            ctx.fillRect(x, (height - bh) / 2, bw, bh)
                        } else if (style === "dots") {
                            const cell = 5
                            const maxRows = Math.max(2, Math.floor(height / cell))
                            const activeRows = Math.max(1, Math.round(v * maxRows))
                            for (let r = 0; r < activeRows; ++r) {
                                ctx.fillRect(x, height - (r + 1) * cell, bw, cell - 2)
                            }
                        } else {
                            // Default "bars"
                            const bh = Math.max(2, v * height)
                            ctx.fillRect(x, height - bh, bw, bh)
                        }
                    }
                }
            }
        }
    }
}
