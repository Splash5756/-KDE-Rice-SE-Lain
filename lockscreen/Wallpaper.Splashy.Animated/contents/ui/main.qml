import QtQuick
import QtCore
import org.kde.plasma.plasmoid

WallpaperItem {
    id: root

    readonly property var cfg: root.configuration
    readonly property string defaultGif: StandardPaths.writableLocation(StandardPaths.GenericDataLocation)
        + "/splashy/lockscreen/lain_lockscreen_4k.gif"

    readonly property string effectiveSource: {
        const p = String(cfg.mediaPath || "").trim()
        if (p.length === 0) return defaultGif
        return (p.startsWith("file://") || p.startsWith("/")) ? (p.startsWith("/") ? ("file://" + p) : p) : p
    }

    Rectangle {
        anchors.fill: parent
        color: cfg.bgColor || "#050408"
    }

    AnimatedImage {
        id: anim
        anchors.fill: parent
        source: root.effectiveSource
        fillMode: cfg.fillMode === "fit" ? Image.PreserveAspectFit
                : (cfg.fillMode === "stretch" ? Image.Stretch : Image.PreserveAspectCrop)
        playing: root.visible
        speed: Math.max(0.2, cfg.playbackSpeed || 1.0)
        asynchronous: true
        cache: false
        smooth: true
    }

    Rectangle {
        anchors.fill: parent
        visible: (cfg.dimOpacity || 0) > 0.005
        color: Qt.rgba(0, 0, 0, cfg.dimOpacity || 0)
    }
}
