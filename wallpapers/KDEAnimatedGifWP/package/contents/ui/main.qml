/*
    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQuick
import QtQuick.Window
import org.kde.kirigami as Kirigami
import org.kde.kwindowsystem
import org.kde.plasma.plasmoid
import org.kde.taskmanager as TaskManager

import "./backend" as GifBackend

WallpaperItem {
    id: root

    readonly property rect desktopRect: Window.window
        ? Qt.rect(Window.window.x, Window.window.y, Window.window.width, Window.window.height)
        : Qt.rect(0, 0, 0, 0)

    property bool hasFullscreenWindow: false
    property bool hasMaximizedWindow: false
    property bool hasAnyWindow: false
    property bool fullscreenVramPurged: false

    readonly property bool showingDesktop: KWindowSystem.showingDesktop
    readonly property bool effectiveFullscreen: hasFullscreenWindow && !showingDesktop
    readonly property bool effectiveMaximized: hasMaximizedWindow && !showingDesktop
    readonly property bool effectiveAnyWindow: hasAnyWindow && !showingDesktop

    readonly property bool lockedOrSleeping: sysMonitor.screenLocked || sysMonitor.systemSleeping

    readonly property bool shouldSuspend: {
        if (!root.visible) {
            return true;
        }
        if (root.configuration.ReleaseOnLock && lockedOrSleeping) {
            return true;
        }
        if (root.configuration.ReleaseOnFullscreen && fullscreenVramPurged) {
            return true;
        }
        return false;
    }

    readonly property bool shouldPause: {
        if (shouldSuspend) {
            return true;
        }
        if (root.configuration.PauseOnFullscreen && effectiveFullscreen) {
            return true;
        }
        if (root.configuration.PauseOnMaximized && effectiveMaximized) {
            return true;
        }
        if (root.configuration.PauseOnAnyWindow && effectiveAnyWindow) {
            return true;
        }
        if (root.configuration.PauseOnBattery && sysMonitor.onBattery) {
            return true;
        }
        return false;
    }

    // Support drag-and-drop of GIF files directly onto the desktop
    onOpenUrlRequested: (url) => {
        const str = url.toString();
        if (str.toLowerCase().endsWith(".gif")) {
            root.configuration.GifPath = str;
            root.configuration.writeConfig();
        }
    }

    onEffectiveFullscreenChanged: updateFullscreenPurgeTimer()
    onLockedOrSleepingChanged: updateFullscreenPurgeTimer()

    Connections {
        target: root.configuration
        function onValueChanged(key, value) {
            if (key === "ReleaseOnFullscreen" || key === "FullscreenReleaseDelaySec") {
                root.updateFullscreenPurgeTimer();
            }
        }
    }

    function updateFullscreenPurgeTimer() {
        if (effectiveFullscreen && root.configuration.ReleaseOnFullscreen && !lockedOrSleeping) {
            const delaySec = Math.max(0, root.configuration.FullscreenReleaseDelaySec);
            if (delaySec === 0) {
                fullscreenPurgeTimer.stop();
                fullscreenVramPurged = true;
            } else {
                fullscreenPurgeTimer.interval = delaySec * 1000;
                fullscreenPurgeTimer.restart();
            }
        } else {
            fullscreenPurgeTimer.stop();
            fullscreenVramPurged = false;
        }
    }

    Timer {
        id: fullscreenPurgeTimer
        repeat: false
        onTriggered: {
            if (root.effectiveFullscreen && root.configuration.ReleaseOnFullscreen) {
                root.fullscreenVramPurged = true;
            }
        }
    }

    GifBackend.SystemStateMonitor {
        id: sysMonitor
    }

    TaskManager.ActivityInfo {
        id: activityInfo
    }

    TaskManager.VirtualDesktopInfo {
        id: virtualDesktopInfo
    }

    TaskManager.TasksModel {
        id: tasksModel
        sortMode: TaskManager.TasksModel.SortDisabled
        groupMode: TaskManager.TasksModel.GroupDisabled

        filterByScreen: root.desktopRect.width > 0 && root.desktopRect.height > 0
        screenGeometry: root.desktopRect

        filterByVirtualDesktop: true
        virtualDesktop: virtualDesktopInfo.currentDesktop

        filterByActivity: true
        activity: activityInfo.currentActivity

        filterHidden: true

        onRowsInserted: root.recomputeWindowStates()
        onRowsRemoved: root.recomputeWindowStates()
        onDataChanged: root.recomputeWindowStates()
        onModelReset: root.recomputeWindowStates()
        onLayoutChanged: root.recomputeWindowStates()
        onCountChanged: root.recomputeWindowStates()
    }

    function recomputeWindowStates() {
        let fs = false;
        let max = false;
        let anyWin = false;

        const total = tasksModel.count;
        for (let i = 0; i < total; ++i) {
            const idx = tasksModel.index(i, 0);
            const isWindow = Boolean(tasksModel.data(idx, TaskManager.AbstractTasksModel.IsWindow));
            if (!isWindow) {
                continue;
            }
            const isMinimized = Boolean(tasksModel.data(idx, TaskManager.AbstractTasksModel.IsMinimized));
            if (isMinimized) {
                continue;
            }

            anyWin = true;
            if (Boolean(tasksModel.data(idx, TaskManager.AbstractTasksModel.IsFullScreen))) {
                fs = true;
            }
            if (Boolean(tasksModel.data(idx, TaskManager.AbstractTasksModel.IsMaximized))) {
                max = true;
            }
            if (fs && max) {
                break;
            }
        }

        if (root.hasFullscreenWindow !== fs) {
            root.hasFullscreenWindow = fs;
        }
        if (root.hasMaximizedWindow !== max) {
            root.hasMaximizedWindow = max;
        }
        if (root.hasAnyWindow !== anyWin) {
            root.hasAnyWindow = anyWin;
        }
    }

    Component.onCompleted: {
        recomputeWindowStates();
        updateFullscreenPurgeTimer();
    }

    GifBackend.GifWallpaperItem {
        id: gifRenderer
        anchors.fill: parent

        source: root.configuration.GifPath
        fillMode: root.configuration.FillMode
        smoothScaling: root.configuration.SmoothScaling
        backgroundColor: root.configuration.BackgroundColor
        playbackSpeed: root.configuration.PlaybackSpeed
        maxFps: root.configuration.MaxFps

        paused: root.shouldPause
        suspended: root.shouldSuspend
    }

    // Subtle hint when no GIF is configured yet
    Item {
        anchors.centerIn: parent
        visible: root.configuration.GifPath.length === 0
        width: hintColumn.implicitWidth
        height: hintColumn.implicitHeight

        Column {
            id: hintColumn
            spacing: Kirigami.Units.smallSpacing

            Kirigami.Heading {
                anchors.horizontalCenter: parent.horizontalCenter
                level: 2
                color: "#ccffffff"
                text: "Animated GIF Wallpaper"
            }

            Text {
                anchors.horizontalCenter: parent.horizontalCenter
                color: "#99ffffff"
                text: "Masaüstüne sağ tıklayıp Duvar Kâğıdını Yapılandır'dan bir .gif seçin (veya sürükleyip bırakın)"
            }
        }
    }
}
