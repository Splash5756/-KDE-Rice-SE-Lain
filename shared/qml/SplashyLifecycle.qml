import QtQuick
import org.kde.taskmanager as TaskManager
import "."

// Shared lifecycle + theme + power/fullscreen/maximized sleep controller for all Splashy widgets.
Item {
    id: root
    visible: false

    property string widgetId: ""
    property string customThemePath: ""
    property bool sleepOnLock: true
    property bool sleepOnFullscreen: true
    property bool sleepOnMaximized: true
    property bool ignorePowerSleep: false // true for lockscreen widgets!
    property bool widgetVisible: true

    readonly property alias theme: themeEngine
    readonly property alias power: powerMonitor
    readonly property bool sleeping: powerMonitor.shouldSleep
    readonly property bool active: widgetVisible && !powerMonitor.shouldSleep

    SplashyThemeEngine {
        id: themeEngine
        themeFilePath: root.customThemePath
    }

    SplashyPowerMonitor {
        id: powerMonitor
        sleepOnLock: root.sleepOnLock
        sleepOnFullscreen: root.sleepOnFullscreen
        sleepOnMaximized: root.sleepOnMaximized
        ignorePowerSleep: root.ignorePowerSleep
        fullscreenActive: windowWatcher.anyFullscreen
        maximizedActive: windowWatcher.anyMaximized
    }

    // Native KWin Wayland fullscreen + maximized detector (event-driven, zero polling!)
    Item {
        id: windowWatcher
        property bool anyFullscreen: false
        property bool anyMaximized: false

        function recompute() {
            let foundFs = false
            let foundMax = false
            const n = tasksModel.count
            for (let i = 0; i < n; ++i) {
                const idx = tasksModel.index(i, 0)
                const isMin = Boolean(tasksModel.data(idx, TaskManager.AbstractTasksModel.IsMinimized))
                if (isMin) continue
                if (Boolean(tasksModel.data(idx, TaskManager.AbstractTasksModel.IsFullScreen))) foundFs = true
                if (Boolean(tasksModel.data(idx, TaskManager.AbstractTasksModel.IsMaximized))) foundMax = true
                if (foundFs && foundMax) break
            }
            anyFullscreen = foundFs
            anyMaximized = foundMax
        }

        TaskManager.TasksModel {
            id: tasksModel
            filterByVirtualDesktop: true
            filterByActivity: true
            groupMode: TaskManager.TasksModel.GroupDisabled
            onCountChanged: windowWatcher.recompute()
            onDataChanged: windowWatcher.recompute()
            onModelReset: windowWatcher.recompute()
        }

        Component.onCompleted: recompute()
    }
}
