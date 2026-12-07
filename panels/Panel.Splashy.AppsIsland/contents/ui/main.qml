import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import QtQuick.Effects
import org.kde.plasma.plasmoid
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.extras as PlasmaExtras
import org.kde.kirigami as Kirigami
import org.kde.taskmanager as TaskManager
import "splashy"

PlasmoidItem {
    id: root

    Plasmoid.backgroundHints: PlasmaCore.Types.NoBackground
    toolTipMainText: ""
    toolTipSubText: ""
    readonly property var cfg: plasmoid.configuration

    SplashyThemeEngine {
        id: splashyTheme
        themeFilePath: cfg.customThemePath
    }

    SplashySystemControl {
        id: sysCtrl
        active: false
    }

    TaskManager.TasksModel {
        id: tasksModel
        sortMode: TaskManager.TasksModel.SortManual
        groupMode: TaskManager.TasksModel.GroupApplications
        separateLaunchers: false
        filterByVirtualDesktop: true
        filterByActivity: true
        launcherList: cfg.pinnedLaunchers
        onLauncherListChanged: cfg.pinnedLaunchers = launcherList
    }

    // Center Floating Panel content
    compactRepresentation: Item {
        id: compactRep
        Layout.preferredWidth: barRow.implicitWidth + 12
        Layout.minimumWidth: barRow.implicitWidth + 12
        Layout.fillHeight: true

        property int menuTaskIndex: -1
        property bool menuIsWindow: false
        property bool menuIsLauncher: false
        property bool menuIsGroupParent: false
        property bool menuIsMinimized: false
        property bool menuIsMaximized: false
        property bool menuIsKeepAbove: false
        property bool isDraggingTask: false

        function findDropSlot(rowX) {
            for (let i = 0; i < tasksRepeater.count; ++i) {
                const it = tasksRepeater.itemAt(i)
                if (!it) continue
                if (rowX >= it.x && rowX <= it.x + it.width) {
                    return i
                }
            }
            if (tasksRepeater.count > 0) {
                const first = tasksRepeater.itemAt(0)
                const last = tasksRepeater.itemAt(tasksRepeater.count - 1)
                if (first && rowX < first.x) return 0
                if (last && rowX > last.x + last.width) return tasksRepeater.count - 1
            }
            return -1
        }

        function resolveActionIndex(rowIndex) {
            const idx = tasksModel.index(rowIndex, 0)
            const children = tasksModel.rowCount(idx)
            if (children > 0) {
                // Return currently active child if any, else first child
                for (let c = 0; c < children; ++c) {
                    const cIdx = tasksModel.index(c, 0, idx)
                    if (Boolean(tasksModel.data(cIdx, TaskManager.AbstractTasksModel.IsActive))) return cIdx
                }
                return tasksModel.index(0, 0, idx)
            }
            return idx
        }

        function activateTask(rowIndex, isLauncher, isActive, isGroupParent) {
            const idx = tasksModel.index(rowIndex, 0)
            if (isLauncher) {
                tasksModel.requestActivate(idx)
                return
            }
            const children = tasksModel.rowCount(idx)
            if ((isGroupParent || children > 0) && children > 0) {
                let activeChild = -1
                for (let c = 0; c < children; ++c) {
                    const cIdx = tasksModel.index(c, 0, idx)
                    if (Boolean(tasksModel.data(cIdx, TaskManager.AbstractTasksModel.IsActive))) {
                        activeChild = c
                        break
                    }
                }
                const nextChild = activeChild >= 0 ? ((activeChild + 1) % children) : 0
                tasksModel.requestActivate(tasksModel.index(nextChild, 0, idx))
                return
            }
            if (isActive) tasksModel.requestToggleMinimized(idx)
            else tasksModel.requestActivate(idx)
        }

        TaskPreviewPopup {
            id: taskPreview
            theme: splashyTheme
            taskModel: tasksModel
            location: Plasmoid.location
        }

        Connections {
            target: root
            function onExpandedChanged() {
                if (root.expanded) {
                    taskPreview.hideNow()
                }
            }
        }

        PlasmaExtras.Menu {
            id: contextMenu

            PlasmaExtras.MenuItem {
                visible: compactRep.menuIsWindow || compactRep.menuIsGroupParent
                text: splashyTheme.tr.apps_menu_activate || "Bring to Front / Focus"
                icon: "window-restore"
                onClicked: tasksModel.requestActivate(compactRep.resolveActionIndex(compactRep.menuTaskIndex))
            }
            PlasmaExtras.MenuItem {
                visible: compactRep.menuIsWindow || compactRep.menuIsGroupParent
                text: compactRep.menuIsMinimized ? (splashyTheme.tr.apps_menu_restore || "Restore") : (splashyTheme.tr.apps_menu_minimize || "Minimize")
                icon: "window-minimize"
                onClicked: tasksModel.requestToggleMinimized(compactRep.resolveActionIndex(compactRep.menuTaskIndex))
            }
            PlasmaExtras.MenuItem {
                visible: compactRep.menuIsWindow || compactRep.menuIsGroupParent
                text: compactRep.menuIsMaximized ? (splashyTheme.tr.apps_menu_unmaximize || "Restore Size") : (splashyTheme.tr.apps_menu_maximize || "Maximize")
                icon: "window-maximize"
                onClicked: tasksModel.requestToggleMaximized(compactRep.resolveActionIndex(compactRep.menuTaskIndex))
            }
            PlasmaExtras.MenuItem {
                visible: compactRep.menuIsWindow || compactRep.menuIsGroupParent
                text: compactRep.menuIsKeepAbove ? (splashyTheme.tr.apps_menu_unkeep_above || "Unpin from Top") : (splashyTheme.tr.apps_menu_keep_above || "Keep Above Others")
                icon: "window-pin"
                onClicked: tasksModel.requestToggleKeepAbove(compactRep.resolveActionIndex(compactRep.menuTaskIndex))
            }
            PlasmaExtras.MenuItem {
                text: splashyTheme.tr.apps_menu_new_window || "Open New Window"
                icon: "window-new"
                onClicked: tasksModel.requestNewInstance(tasksModel.index(compactRep.menuTaskIndex, 0))
            }
            PlasmaExtras.MenuItem { separator: true }
            PlasmaExtras.MenuItem {
                text: compactRep.menuIsLauncher ? (splashyTheme.tr.apps_menu_unpin || "Unpin from Panel") : (splashyTheme.tr.apps_menu_pin || "Pin to Panel")
                icon: compactRep.menuIsLauncher ? "window-unpin" : "pin"
                onClicked: {
                    const idx = tasksModel.index(compactRep.menuTaskIndex, 0)
                    const url = tasksModel.data(idx, TaskManager.AbstractTasksModel.LauncherUrlWithoutIcon)
                    if (!url) return
                    if (compactRep.menuIsLauncher) tasksModel.requestRemoveLauncher(url)
                    else tasksModel.requestAddLauncher(url)
                }
            }
            PlasmaExtras.MenuItem {
                visible: compactRep.menuIsWindow || compactRep.menuIsGroupParent
                text: compactRep.menuIsGroupParent ? (splashyTheme.tr.apps_menu_close_all || "Close All Windows") : (splashyTheme.tr.apps_menu_close || "Close Window")
                icon: "window-close"
                onClicked: tasksModel.requestClose(tasksModel.index(compactRep.menuTaskIndex, 0))
            }
        }

        Row {
            id: barRow
            anchors.centerIn: parent
            spacing: 6

            // Minimal 2x2 Bento Start Menu Button
            Rectangle {
                width: startRow.implicitWidth + 14
                height: Math.max(34, cfg.iconSize + 10)
                radius: Math.max(6, splashyTheme.panelCornerRadius - 4)
                color: root.expanded
                    ? splashyTheme.panelActive
                    : (startMa.containsMouse ? splashyTheme.panelHover : "transparent")
                Behavior on color { ColorAnimation { duration: 120 } }

                Row {
                    id: startRow
                    anchors.centerIn: parent
                    spacing: 6
                    Kirigami.Icon {
                        source: "start-here-kde"
                        width: cfg.iconSize
                        height: cfg.iconSize
                        anchors.verticalCenter: parent.verticalCenter
                        scale: startMa.containsMouse ? 1.08 : 1.0
                        Behavior on scale { NumberAnimation { duration: 110 } }
                    }
                    Text {
                        visible: cfg.showLauncherText
                        text: cfg.launcherLabel
                        color: splashyTheme.text
                        font.family: splashyTheme.monoFont
                        font.pixelSize: splashyTheme.baseFontSize + 1
                        anchors.verticalCenter: parent.verticalCenter
                    }
                }

                MouseArea {
                    id: startMa
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        taskPreview.hideNow()
                        root.expanded = !root.expanded
                    }
                }
            }

            Rectangle {
                width: 1
                height: 20
                anchors.verticalCenter: parent.verticalCenter
                color: splashyTheme.withAlpha(splashyTheme.panelSeparatorColor, 0.85)
                visible: tasksRepeater.count > 0
            }

            Repeater {
                id: tasksRepeater
                model: tasksModel

                Rectangle {
                    id: taskItem
                    required property int index
                    required property var model

                    readonly property bool isActive: Boolean(model.IsActive)
                    readonly property bool isWindow: Boolean(model.IsWindow)
                    readonly property bool isLauncher: Boolean(model.IsLauncher)
                    readonly property bool isGroupParent: Boolean(model.IsGroupParent)
                    readonly property int childCount: Number(model.ChildCount || 0)

                    width: taskRow.implicitWidth + 14
                    height: Math.max(34, cfg.iconSize + 10)
                    radius: Math.max(6, splashyTheme.panelCornerRadius - 4)
                    z: taskMa.dragging ? 40 : 1
                    scale: taskMa.dragging ? 1.08 : 1.0
                    opacity: taskMa.dragging ? 0.85 : 1.0
                    border.width: taskMa.dragging ? 1 : 0
                    border.color: splashyTheme.withAlpha(splashyTheme.runnerAccent, 0.8)
                    color: taskMa.dragging
                        ? splashyTheme.withAlpha(splashyTheme.panelActive, 0.92)
                        : (isActive
                            ? splashyTheme.withAlpha(splashyTheme.panelActive, 0.78)
                            : (taskMa.containsMouse ? splashyTheme.panelHover : "transparent"))
                    Behavior on color { ColorAnimation { duration: 120 } }
                    Behavior on scale { NumberAnimation { duration: 100 } }

                    Row {
                        id: taskRow
                        anchors.centerIn: parent
                        spacing: 7
                        Item {
                            width: cfg.iconSize
                            height: cfg.iconSize
                            anchors.verticalCenter: parent.verticalCenter

                            Kirigami.Icon {
                                anchors.fill: parent
                                source: model.decoration
                                scale: taskMa.containsMouse ? 1.1 : 1.0
                                Behavior on scale { NumberAnimation { duration: 110 } }
                            }

                            // Subtle badge when 2+ windows of the same app (e.g. multiple terminals) are open
                            Rectangle {
                                visible: taskItem.childCount > 1
                                anchors.top: parent.top
                                anchors.right: parent.right
                                anchors.topMargin: -3
                                anchors.rightMargin: -4
                                width: 14; height: 14; radius: 7
                                color: splashyTheme.panelActive
                                border.width: 1
                                border.color: splashyTheme.accent
                                Text {
                                    anchors.centerIn: parent
                                    text: String(taskItem.childCount)
                                    color: splashyTheme.text
                                    font.family: splashyTheme.monoFont
                                    font.pixelSize: 8
                                    font.bold: true
                                }
                            }
                        }

                        Text {
                            visible: cfg.showTaskLabels && (taskItem.isWindow || taskItem.isGroupParent)
                            text: model.display || ""
                            color: taskItem.isActive ? splashyTheme.text : splashyTheme.textSecondary
                            font.family: splashyTheme.monoFont
                            font.pixelSize: splashyTheme.baseFontSize
                            elide: Text.ElideRight
                            width: Math.min(implicitWidth, 120)
                            anchors.verticalCenter: parent.verticalCenter
                        }
                    }

                    Rectangle {
                        visible: taskItem.isWindow || taskItem.isGroupParent
                        anchors.horizontalCenter: parent.horizontalCenter
                        anchors.bottom: parent.bottom
                        anchors.bottomMargin: 2
                        width: taskItem.isActive ? 16 : (taskItem.childCount > 1 ? 10 : 5)
                        height: 2.5
                        radius: 1.5
                        color: taskItem.isActive ? splashyTheme.accent : splashyTheme.muted
                        Behavior on width { NumberAnimation { duration: 140 } }
                    }

                    MouseArea {
                        id: taskMa
                        anchors.fill: parent
                        hoverEnabled: true
                        acceptedButtons: Qt.LeftButton | Qt.MiddleButton | Qt.RightButton
                        cursorShape: dragging ? Qt.ClosedHandCursor : Qt.PointingHandCursor
                        property bool dragging: false
                        property bool justDragged: false
                        property real pressRowX: 0

                        onEntered: {
                            if (!root.expanded && !compactRep.isDraggingTask) {
                                taskPreview.onTaskEntered(taskItem.index, taskItem)
                            }
                        }
                        onExited: taskPreview.onTaskExited(taskItem.index)
                        onPressed: mouse => {
                            if (mouse.button === Qt.LeftButton) {
                                pressRowX = taskItem.mapToItem(barRow, mouse.x, 0).x
                                dragging = false
                                justDragged = false
                            }
                        }
                        onPositionChanged: mouse => {
                            if (!(mouse.buttons & Qt.LeftButton)) return
                            const curRowX = taskItem.mapToItem(barRow, mouse.x, 0).x
                            if (!dragging && Math.abs(curRowX - pressRowX) >= 8) {
                                dragging = true
                                compactRep.isDraggingTask = true
                                taskPreview.hideNow()
                            }
                            if (dragging) {
                                const targetSlot = compactRep.findDropSlot(curRowX)
                                if (targetSlot >= 0 && targetSlot !== taskItem.index) {
                                    tasksModel.move(taskItem.index, targetSlot)
                                }
                            }
                        }
                        onReleased: mouse => {
                            if (dragging) {
                                dragging = false
                                compactRep.isDraggingTask = false
                                justDragged = true
                                tasksModel.syncLaunchers()
                            }
                        }
                        onCanceled: {
                            if (dragging) {
                                dragging = false
                                compactRep.isDraggingTask = false
                                tasksModel.syncLaunchers()
                            }
                        }
                        onWheel: wheel => {
                            if (taskItem.childCount > 1 && !root.expanded && !compactRep.isDraggingTask) {
                                if (!taskPreview.visible || taskPreview.targetRow !== taskItem.index) {
                                    taskPreview.onTaskEntered(taskItem.index, taskItem)
                                }
                                taskPreview.handleWheel(wheel.angleDelta.y)
                                wheel.accepted = true
                            }
                        }
                        onClicked: mouse => {
                            if (justDragged) {
                                justDragged = false
                                return
                            }
                            if (mouse.button === Qt.MiddleButton) {
                                taskPreview.hideNow()
                                tasksModel.requestNewInstance(tasksModel.index(taskItem.index, 0))
                            } else if (mouse.button === Qt.RightButton) {
                                taskPreview.hideNow()
                                compactRep.menuTaskIndex = taskItem.index
                                compactRep.menuIsWindow = taskItem.isWindow
                                compactRep.menuIsLauncher = taskItem.isLauncher
                                compactRep.menuIsGroupParent = taskItem.isGroupParent
                                compactRep.menuIsMinimized = Boolean(taskItem.model.IsMinimized)
                                compactRep.menuIsMaximized = Boolean(taskItem.model.IsMaximized)
                                compactRep.menuIsKeepAbove = Boolean(taskItem.model.IsKeepAbove)
                                contextMenu.visualParent = taskItem
                                contextMenu.openRelative()
                            } else {
                                if (taskPreview.visible && taskPreview.targetRow === taskItem.index && taskPreview.windows.length > 1) {
                                    const chosenIdx = taskPreview.activeWindowModelIndex()
                                    taskPreview.hideNow()
                                    if (chosenIdx) {
                                        tasksModel.requestActivate(chosenIdx)
                                        return
                                    }
                                }
                                taskPreview.hideNow()
                                compactRep.activateTask(taskItem.index, taskItem.isLauncher, taskItem.isActive, taskItem.isGroupParent)
                            }
                        }
                    }
                }
            }
        }
    }

    // Unified Translucent-Purple Launcher Popup with per-app right-click menu!
    fullRepresentation: Item {
        id: launcherPopup
        Layout.minimumWidth: 520
        Layout.preferredWidth: 520
        Layout.minimumHeight: 480
        Layout.preferredHeight: 490
        implicitWidth: 520
        implicitHeight: 490

        property string selectedCat: "all"
        property var filteredApps: sysCtrl.filterApps(searchBox.text, selectedCat)
        property var menuApp: null

        PlasmaExtras.Menu {
            id: appMenu
            PlasmaExtras.MenuItem {
                text: splashyTheme.tr.apps_menu_run || "Launch"
                icon: "system-run"
                onClicked: {
                    if (launcherPopup.menuApp) {
                        sysCtrl.launchApp(launcherPopup.menuApp.exec, launcherPopup.menuApp.terminal)
                        root.expanded = false
                    }
                }
            }
            PlasmaExtras.MenuItem {
                text: splashyTheme.tr.apps_menu_pin || "Pin to Panel"
                icon: "pin"
                onClicked: {
                    if (launcherPopup.menuApp && launcherPopup.menuApp.desktopId) {
                        tasksModel.requestAddLauncher("applications:" + launcherPopup.menuApp.desktopId)
                    }
                }
            }
            PlasmaExtras.MenuItem {
                text: splashyTheme.tr.apps_menu_run_terminal || "Run in Terminal"
                icon: "utilities-terminal"
                onClicked: {
                    if (launcherPopup.menuApp) {
                        sysCtrl.launchApp(launcherPopup.menuApp.exec, true)
                        root.expanded = false
                    }
                }
            }
        }

        PlasmaExtras.Menu {
            id: userAccountMenu
            PlasmaExtras.MenuItem {
                text: splashyTheme.tr.apps_account_settings || "Account Settings (Users)"
                icon: "user-identity"
                onClicked: {
                    sysCtrl.openUserSettings()
                    root.expanded = false
                }
            }
            PlasmaExtras.MenuItem { separator: true }
            PlasmaExtras.MenuItem {
                text: splashyTheme.tr.power_lock_screen || "Lock Screen"
                icon: "system-lock-screen"
                onClicked: {
                    sysCtrl.powerAction("lock")
                    root.expanded = false
                }
            }
            PlasmaExtras.MenuItem {
                text: splashyTheme.tr.power_logout || "Log Out"
                icon: "system-log-out"
                onClicked: {
                    sysCtrl.powerAction("logout")
                    root.expanded = false
                }
            }
        }

        // Prevent right-clicking empty popup space from opening Plasma "Paneli Yapılandır"
        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.RightButton
            onClicked: mouse => { mouse.accepted = true }
        }

        Connections {
            target: root
            function onExpandedChanged() {
                if (root.expanded) {
                    sysCtrl.refreshUserInfo()
                    searchBox.text = ""
                    launcherPopup.selectedCat = "all"
                    launcherPopup.filteredApps = sysCtrl.filterApps("", "all")
                    searchBox.forceActiveFocus()
                }
            }
        }

        SplashyPanelIsland {
            anchors.fill: parent
            theme: splashyTheme
            drawBackground: false
            extraPaddingX: 2
            extraPaddingY: 4

            ColumnLayout {
                anchors.fill: parent
                spacing: 10

                // Search bar
                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: 38
                    radius: 10
                    color: splashyTheme.withAlpha(splashyTheme.panelHover, 0.45)

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 12
                        anchors.rightMargin: 12
                        spacing: 8

                        Kirigami.Icon {
                            source: "edit-find"
                            Layout.preferredWidth: 16
                            Layout.preferredHeight: 16
                        }

                        TextInput {
                            id: searchBox
                            Layout.fillWidth: true
                            color: splashyTheme.text
                            font.family: splashyTheme.monoFont
                            font.pixelSize: splashyTheme.baseFontSize + 1
                            clip: true
                            onTextChanged: launcherPopup.filteredApps = sysCtrl.filterApps(text, launcherPopup.selectedCat)
                            onAccepted: {
                                if (launcherPopup.filteredApps.length > 0) {
                                    const app = launcherPopup.filteredApps[0]
                                    sysCtrl.launchApp(app.exec, app.terminal)
                                    root.expanded = false
                                }
                            }
                            Text {
                                anchors.fill: parent
                                visible: searchBox.text.length === 0
                                text: splashyTheme.tr.apps_search_placeholder || "Search applications..."
                                color: splashyTheme.withAlpha(splashyTheme.muted, 0.8)
                                font: searchBox.font
                            }
                        }
                    }
                }

                // Category filter pills
                Flickable {
                    Layout.fillWidth: true
                    implicitHeight: 28
                    contentWidth: catRow.implicitWidth
                    clip: true
                    Row {
                        id: catRow
                        spacing: 6
                        Repeater {
                            model: sysCtrl.categories
                            Rectangle {
                                required property string modelData
                                width: cLbl.implicitWidth + 18
                                height: 26
                                radius: 8
                                color: launcherPopup.selectedCat === modelData
                                    ? splashyTheme.panelActive
                                    : (cMa.containsMouse ? splashyTheme.panelHover : splashyTheme.withAlpha(splashyTheme.panelHover, 0.25))
                                Behavior on color { ColorAnimation { duration: 110 } }
                                Text {
                                    id: cLbl
                                    anchors.centerIn: parent
                                    text: splashyTheme.tr["cat_" + modelData] || modelData
                                    color: launcherPopup.selectedCat === modelData ? splashyTheme.text : splashyTheme.textSecondary
                                    font.family: splashyTheme.monoFont
                                    font.pixelSize: Math.max(9, splashyTheme.baseFontSize)
                                }
                                MouseArea {
                                    id: cMa
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    acceptedButtons: Qt.LeftButton | Qt.RightButton
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: mouse => {
                                        if (mouse.button === Qt.LeftButton) {
                                            launcherPopup.selectedCat = modelData
                                            launcherPopup.filteredApps = sysCtrl.filterApps(searchBox.text, modelData)
                                        }
                                        mouse.accepted = true
                                    }
                                }
                            }
                        }
                    }
                }

                // 2-Column Clean App Grid (with right-click context menu!)
                GridView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    cellWidth: Math.floor(width / 2)
                    cellHeight: 44
                    model: launcherPopup.filteredApps

                    delegate: Item {
                        id: appCell
                        required property var modelData
                        width: GridView.view.cellWidth
                        height: GridView.view.cellHeight

                        Rectangle {
                            anchors.fill: parent
                            anchors.margins: 3
                            radius: 9
                            color: appMa.containsMouse ? splashyTheme.withAlpha(splashyTheme.panelHover, 0.75) : "transparent"
                            Behavior on color { ColorAnimation { duration: 100 } }

                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 10
                                anchors.rightMargin: 10
                                spacing: 10

                                Kirigami.Icon {
                                    source: modelData.icon
                                    Layout.preferredWidth: 24
                                    Layout.preferredHeight: 24
                                }
                                Text {
                                    text: modelData.name
                                    color: splashyTheme.text
                                    font.family: splashyTheme.monoFont
                                    font.pixelSize: splashyTheme.baseFontSize + 1
                                    Layout.fillWidth: true
                                    elide: Text.ElideRight
                                }
                            }

                            MouseArea {
                                id: appMa
                                anchors.fill: parent
                                hoverEnabled: true
                                acceptedButtons: Qt.LeftButton | Qt.RightButton
                                cursorShape: Qt.PointingHandCursor
                                onClicked: mouse => {
                                    if (mouse.button === Qt.RightButton) {
                                        launcherPopup.menuApp = appCell.modelData
                                        appMenu.visualParent = appCell
                                        appMenu.openRelative()
                                    } else {
                                        sysCtrl.launchApp(appCell.modelData.exec, appCell.modelData.terminal)
                                        root.expanded = false
                                    }
                                    mouse.accepted = true
                                }
                            }
                        }
                    }
                }

                Rectangle { Layout.fillWidth: true; height: 1; color: splashyTheme.withAlpha(splashyTheme.panelSeparatorColor, 0.55) }

                // Clean Bottom Action Bar (KDE Kickoff-style User Profile + Icon-only Theme Manager + Power)
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8

                    // KDE Kickoff-style User Account Pill
                    Rectangle {
                        id: userPill
                        Layout.maximumWidth: 250
                        implicitWidth: Math.min(250, userRow.implicitWidth + 16)
                        implicitHeight: 38
                        radius: 10
                        color: userMa.containsMouse
                            ? splashyTheme.panelHover
                            : splashyTheme.withAlpha(splashyTheme.panelHover, 0.28)
                        Behavior on color { ColorAnimation { duration: 110 } }

                        RowLayout {
                            id: userRow
                            anchors.fill: parent
                            anchors.leftMargin: 6
                            anchors.rightMargin: 10
                            spacing: 9

                            // Circular User Avatar (reads ~/.face.icon / AccountsService)
                            Item {
                                Layout.preferredWidth: 28
                                Layout.preferredHeight: 28

                                Rectangle {
                                    anchors.fill: parent
                                    radius: width / 2
                                    color: splashyTheme.withAlpha(splashyTheme.panelActive, 0.55)
                                }

                                Image {
                                    id: avatarImg
                                    anchors.fill: parent
                                    visible: false
                                    source: sysCtrl.userAvatarUrl
                                    fillMode: Image.PreserveAspectCrop
                                    cache: false
                                    smooth: true
                                    mipmap: true
                                }

                                Item {
                                    id: avatarMask
                                    anchors.fill: parent
                                    visible: false
                                    layer.enabled: true
                                    Rectangle {
                                        anchors.fill: parent
                                        radius: width / 2
                                        color: "#ffffff"
                                    }
                                }

                                MultiEffect {
                                    anchors.fill: parent
                                    visible: sysCtrl.userAvatarUrl.length > 0 && avatarImg.status === Image.Ready
                                    source: avatarImg
                                    maskEnabled: true
                                    maskSource: avatarMask
                                    maskThresholdMin: 0.5
                                    maskSpreadAtMin: 1.0
                                }

                                Kirigami.Icon {
                                    anchors.centerIn: parent
                                    width: 18
                                    height: 18
                                    visible: !(sysCtrl.userAvatarUrl.length > 0 && avatarImg.status === Image.Ready)
                                    source: "user-identity"
                                }

                                // Subtle circular accent ring
                                Rectangle {
                                    anchors.fill: parent
                                    radius: width / 2
                                    color: "transparent"
                                    border.width: 1
                                    border.color: splashyTheme.withAlpha(splashyTheme.accent, userMa.containsMouse ? 0.85 : 0.45)
                                    Behavior on border.color { ColorAnimation { duration: 120 } }
                                }
                            }

                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 0

                                Text {
                                    Layout.fillWidth: true
                                    text: sysCtrl.userFullName
                                    color: splashyTheme.text
                                    font.family: splashyTheme.monoFont
                                    font.pixelSize: splashyTheme.baseFontSize + 1
                                    font.bold: true
                                    elide: Text.ElideRight
                                }
                                Text {
                                    Layout.fillWidth: true
                                    text: sysCtrl.userName + "@" + sysCtrl.userHost
                                    color: splashyTheme.muted
                                    font.family: splashyTheme.monoFont
                                    font.pixelSize: Math.max(8, splashyTheme.baseFontSize - 2)
                                    elide: Text.ElideRight
                                }
                            }
                        }

                        MouseArea {
                            id: userMa
                            anchors.fill: parent
                            hoverEnabled: true
                            acceptedButtons: Qt.LeftButton | Qt.RightButton
                            cursorShape: Qt.PointingHandCursor
                            onClicked: mouse => {
                                if (mouse.button === Qt.RightButton) {
                                    userAccountMenu.visualParent = userPill
                                    userAccountMenu.openRelative()
                                } else {
                                    sysCtrl.openUserSettings()
                                    root.expanded = false
                                }
                                mouse.accepted = true
                            }
                        }

                        QQC2.ToolTip.visible: userMa.containsMouse
                        QQC2.ToolTip.delay: 450
                        QQC2.ToolTip.text: splashyTheme.tr.apps_account_tooltip || "User Account Settings (Right-click: Session)"
                    }

                    // Icon-only Theme Manager Button right next to User Profile
                    Rectangle {
                        implicitWidth: 34
                        implicitHeight: 34
                        radius: 9
                        color: tmMa.containsMouse
                            ? splashyTheme.panelHover
                            : splashyTheme.withAlpha(splashyTheme.panelHover, 0.35)
                        Behavior on color { ColorAnimation { duration: 110 } }

                        Kirigami.Icon {
                            anchors.centerIn: parent
                            width: 17
                            height: 17
                            source: "preferences-desktop-theme"
                        }

                        MouseArea {
                            id: tmMa
                            anchors.fill: parent
                            hoverEnabled: true
                            acceptedButtons: Qt.LeftButton | Qt.RightButton
                            cursorShape: Qt.PointingHandCursor
                            onClicked: mouse => {
                                if (mouse.button === Qt.LeftButton) {
                                    sysCtrl.launchThemeManager()
                                    root.expanded = false
                                }
                                mouse.accepted = true
                            }
                        }

                        QQC2.ToolTip.visible: tmMa.containsMouse
                        QQC2.ToolTip.delay: 350
                        QQC2.ToolTip.text: splashyTheme.tr.apps_theme_manager_tooltip || "Splashy Theme Manager"
                    }

                    Item { Layout.fillWidth: true }

                    Repeater {
                        model: [
                            { icon: "system-lock-screen", act: "lock", tipKey: "power_lock_screen", tipDef: "Lock Screen" },
                            { icon: "system-suspend", act: "suspend", tipKey: "power_suspend", tipDef: "Sleep" },
                            { icon: "system-reboot", act: "reboot", tipKey: "power_restart", tipDef: "Restart" },
                            { icon: "system-shutdown", act: "poweroff", tipKey: "power_shutdown", tipDef: "Shut Down" }
                        ]
                        Rectangle {
                            required property var modelData
                            implicitWidth: 34
                            implicitHeight: 34
                            radius: 9
                            color: pMa.containsMouse
                                ? (modelData.act === "poweroff" ? splashyTheme.withAlpha(splashyTheme.critical, 0.4) : splashyTheme.panelHover)
                                : splashyTheme.withAlpha(splashyTheme.panelHover, 0.35)
                            Behavior on color { ColorAnimation { duration: 110 } }
                            Kirigami.Icon {
                                anchors.centerIn: parent
                                width: 16; height: 16
                                source: modelData.icon
                            }
                            MouseArea {
                                id: pMa
                                anchors.fill: parent; hoverEnabled: true; acceptedButtons: Qt.LeftButton | Qt.RightButton; cursorShape: Qt.PointingHandCursor
                                onClicked: mouse => {
                                    if (mouse.button === Qt.LeftButton) { sysCtrl.powerAction(modelData.act); root.expanded = false }
                                    mouse.accepted = true
                                }
                            }
                            QQC2.ToolTip.visible: pMa.containsMouse
                            QQC2.ToolTip.delay: 350
                            QQC2.ToolTip.text: splashyTheme.tr[modelData.tipKey] || modelData.tipDef
                        }
                    }
                }
            }
        }
    }
}
