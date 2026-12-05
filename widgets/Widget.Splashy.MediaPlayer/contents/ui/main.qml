import QtQuick
import QtQuick.Layouts
import org.kde.plasma.plasmoid
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.private.mpris as Mpris
import "splashy"

PlasmoidItem {
    id: root

    Plasmoid.backgroundHints: PlasmaCore.Types.NoBackground
    preferredRepresentation: fullRepresentation

    readonly property var cfg: plasmoid.configuration
    readonly property string widgetId: "Widget.Splashy.MediaPlayer"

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

    readonly property var player: mprisModel.currentPlayer
    readonly property bool hasPlayer: player !== null && player !== undefined
    readonly property bool isPlaying: hasPlayer && player.playbackStatus === Mpris.PlaybackStatus.Playing
    readonly property real progress: (hasPlayer && player.length > 0) ? Math.max(0, Math.min(1, player.position / player.length)) : 0

    Timer {
        interval: Math.max(500, cfg.pollRateMs)
        running: lifecycle.active && root.isPlaying
        repeat: true
        onTriggered: if (root.player) root.player.updatePosition()
    }

    function fmtTime(us) {
        if (!us || us <= 0) return "00:00"
        const s = Math.floor(us / 1000000)
        const m = Math.floor(s / 60)
        const r = s % 60
        return (m < 10 ? "0" : "") + m + ":" + (r < 10 ? "0" : "") + r
    }

    fullRepresentation: Item {
        implicitWidth: 340
        implicitHeight: 118
        visible: !(cfg.hideWhenIdle && !root.hasPlayer) && !(cfg.hideWhenPaused && (!root.hasPlayer || !root.isPlaying))

        SplashyFrame {
            id: frame
            anchors.fill: parent
            theme: lifecycle.theme
            widgetId: root.widgetId
            defaultTitle: "wired::media"
            defaultFooter: root.hasPlayer ? (root.player.identity || "mpris2") : "idle"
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

            ColumnLayout {
                width: parent.width
                spacing: 8

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10

                    // Optional album cover
                    Rectangle {
                        visible: cfg.coverMode !== "none" && root.hasPlayer && String(root.player.artUrl || "").length > 0
                        Layout.preferredWidth: 52
                        Layout.preferredHeight: 52
                        color: lifecycle.theme.surface
                        border.width: 1
                        border.color: lifecycle.theme.border
                        clip: true

                        Image {
                            anchors.fill: parent
                            anchors.margins: 1
                            source: root.hasPlayer ? (root.player.artUrl || "") : ""
                            fillMode: Image.PreserveAspectCrop
                            opacity: cfg.coverMode === "tinted" ? 0.72 : 1.0
                        }
                        Rectangle {
                            anchors.fill: parent
                            visible: cfg.coverMode === "tinted"
                            color: lifecycle.theme.withAlpha(lifecycle.theme.surface, 0.42)
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        Layout.minimumWidth: 0
                        spacing: 3

                        // Single-line eliding track title (never wraps or pushes buttons down!)
                        Text {
                            Layout.fillWidth: true
                            maximumLineCount: 1
                            wrapMode: Text.NoWrap
                            elide: Text.ElideRight
                            color: root.hasPlayer ? lifecycle.theme.text : lifecycle.theme.muted
                            font.family: lifecycle.theme.monoFont
                            font.pixelSize: lifecycle.theme.baseFontSize + 1
                            font.bold: root.hasPlayer
                            text: root.hasPlayer ? (root.player.track || (lifecycle.theme.tr.media_unknown_track || "Unknown Track")) : (lifecycle.theme.tr.media_no_signal || "wired :: no signal")
                        }

                        // Single-line eliding artist
                        Text {
                            visible: root.hasPlayer
                            Layout.fillWidth: true
                            maximumLineCount: 1
                            wrapMode: Text.NoWrap
                            elide: Text.ElideRight
                            color: lifecycle.theme.muted
                            font.family: lifecycle.theme.monoFont
                            font.pixelSize: Math.max(9, lifecycle.theme.baseFontSize)
                            text: root.hasPlayer ? (root.player.artist || root.player.identity || "") : ""
                        }

                        // Minimal terminal controls
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 10
                            visible: root.hasPlayer

                            Text {
                                text: "|<"
                                color: (root.hasPlayer && root.player.canGoPrevious) ? lifecycle.theme.textSecondary : lifecycle.theme.muted
                                font.family: lifecycle.theme.monoFont
                                font.pixelSize: lifecycle.theme.baseFontSize + 2
                                MouseArea {
                                    anchors.fill: parent
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: if (root.player) root.player.Previous()
                                }
                            }
                            Text {
                                text: root.isPlaying ? "||" : "▶"
                                color: lifecycle.theme.accent
                                font.family: lifecycle.theme.monoFont
                                font.pixelSize: lifecycle.theme.baseFontSize + 2
                                font.bold: true
                                MouseArea {
                                    anchors.fill: parent
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: if (root.player) root.player.PlayPause()
                                }
                            }
                            Text {
                                text: ">|"
                                color: (root.hasPlayer && root.player.canGoNext) ? lifecycle.theme.textSecondary : lifecycle.theme.muted
                                font.family: lifecycle.theme.monoFont
                                font.pixelSize: lifecycle.theme.baseFontSize + 2
                                MouseArea {
                                    anchors.fill: parent
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: if (root.player) root.player.Next()
                                }
                            }

                            Item { Layout.fillWidth: true }

                            Text {
                                visible: cfg.showProgress && root.hasPlayer && root.player.length > 0
                                text: root.fmtTime(root.player.position) + " / " + root.fmtTime(root.player.length)
                                color: lifecycle.theme.muted
                                font.family: lifecycle.theme.monoFont
                                font.pixelSize: Math.max(9, lifecycle.theme.baseFontSize - 1)
                            }
                        }
                    }
                }

                // Seekable progress bar
                Item {
                    visible: cfg.showProgress && root.hasPlayer && root.player.length > 0
                    Layout.fillWidth: true
                    implicitHeight: 12

                    SplashyBar {
                        anchors.fill: parent
                        theme: lifecycle.theme
                        value: root.progress
                        alertColors: false
                    }

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: mouse => {
                            if (root.player && root.player.canSeek && root.player.length > 0) {
                                const ratio = Math.max(0, Math.min(1, mouse.x / width))
                                const targetUs = Math.round(ratio * root.player.length)
                                root.player.Seek(targetUs - root.player.position)
                            }
                        }
                    }
                }
            }
        }
    }
}
