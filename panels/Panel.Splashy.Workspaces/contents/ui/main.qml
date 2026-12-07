import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.plasma.plasmoid
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.extras as PlasmaExtras
import org.kde.kirigami as Kirigami
import org.kde.taskmanager as TaskManager
import org.kde.pipewire as PipeWire
import "splashy"

PlasmoidItem {
    id: root

    Plasmoid.backgroundHints: PlasmaCore.Types.NoBackground
    toolTipMainText: ""
    toolTipSubText: ""
    preferredRepresentation: fullRepresentation

    readonly property var cfg: plasmoid.configuration
    readonly property var tr: splashyTheme.tr

    SplashyThemeEngine {
        id: splashyTheme
        themeFilePath: cfg.customThemePath
    }

    SplashySystemControl {
        id: sysCtrl
        active: false
    }

    TaskManager.VirtualDesktopInfo {
        id: vdInfo
    }

    TaskManager.TasksModel {
        id: allTasks
        filterByVirtualDesktop: false
        filterByActivity: true
        groupMode: TaskManager.TasksModel.GroupDisabled
        onCountChanged: root.occupiedRev++
        onDataChanged: root.occupiedRev++
        onModelReset: root.occupiedRev++
    }

    property int occupiedRev: 0
    readonly property int desktopCount: Math.max(1, vdInfo.numberOfDesktops)
    readonly property bool hiddenSingle: cfg.hideWhenSingle && desktopCount <= 1

    function desktopIdAt(idx) {
        const ids = vdInfo.desktopIds
        if (ids && idx >= 0 && idx < ids.length) return ids[idx]
        return idx + 1
    }

    function desktopNameAt(idx) {
        const names = vdInfo.desktopNames
        if (names && idx >= 0 && idx < names.length && String(names[idx]).trim().length > 0) {
            return String(names[idx])
        }
        return (tr.ws_desktop_prefix || "Desktop") + " " + (idx + 1)
    }

    function isDesktopCurrent(idx) {
        const id = desktopIdAt(idx)
        return String(vdInfo.currentDesktop) === String(id)
    }

    function currentDesktopIndex() {
        for (let i = 0; i < desktopCount; ++i) {
            if (isDesktopCurrent(i)) return i
        }
        return 0
    }

    function windowsOnDesktop(desktopId) {
        const _rev = root.occupiedRev
        if (_rev < 0) return []
        const target = String(desktopId)
        const list = []
        for (let r = 0; r < allTasks.count; ++r) {
            const idx = allTasks.index(r, 0)
            if (!Boolean(allTasks.data(idx, TaskManager.AbstractTasksModel.IsWindow))) continue
            const onAll = Boolean(allTasks.data(idx, TaskManager.AbstractTasksModel.IsOnAllVirtualDesktops))
            let match = onAll
            if (!match) {
                const vds = allTasks.data(idx, TaskManager.AbstractTasksModel.VirtualDesktops)
                if (vds && vds.length !== undefined) {
                    for (let j = 0; j < vds.length; ++j) {
                        if (String(vds[j]) === target) {
                            match = true
                            break
                        }
                    }
                }
            }
            if (!match) continue
            const winIds = allTasks.data(idx, TaskManager.AbstractTasksModel.WinIdList)
            const uuid = (winIds && winIds.length > 0) ? String(winIds[0]) : ""
            const geom = allTasks.data(idx, TaskManager.AbstractTasksModel.Geometry)
            const scr = allTasks.data(idx, TaskManager.AbstractTasksModel.ScreenGeometry)
            let rx = 0.08, ry = 0.08, rw = 0.84, rh = 0.84, hasGeom = false
            if (geom && scr && scr.width > 0 && scr.height > 0 && geom.width > 0 && geom.height > 0) {
                rx = Math.max(0.0, Math.min(0.9, (geom.x - scr.x) / scr.width))
                ry = Math.max(0.0, Math.min(0.9, (geom.y - scr.y) / scr.height))
                rw = Math.max(0.14, Math.min(1.0 - rx, geom.width / scr.width))
                rh = Math.max(0.14, Math.min(1.0 - ry, geom.height / scr.height))
                hasGeom = true
            }
            list.push({
                winId: uuid,
                title: String(allTasks.data(idx, Qt.DisplayRole) || ""),
                appName: String(allTasks.data(idx, TaskManager.AbstractTasksModel.AppName) || ""),
                icon: allTasks.data(idx, Qt.DecorationRole),
                isActive: Boolean(allTasks.data(idx, TaskManager.AbstractTasksModel.IsActive)),
                isMinimized: Boolean(allTasks.data(idx, TaskManager.AbstractTasksModel.IsMinimized)),
                rx: rx, ry: ry, rw: rw, rh: rh, hasGeom: hasGeom
            })
        }
        return list
    }

    function windowCountOnDesktop(desktopId) {
        // Bind to occupiedRev so changes in TasksModel re-evaluate reactively
        const _rev = root.occupiedRev
        if (_rev < 0) return 0
        let count = 0
        const target = String(desktopId)
        for (let r = 0; r < allTasks.count; ++r) {
            const idx = allTasks.index(r, 0)
            if (!Boolean(allTasks.data(idx, TaskManager.AbstractTasksModel.IsWindow))) continue
            if (Boolean(allTasks.data(idx, TaskManager.AbstractTasksModel.IsOnAllVirtualDesktops))) continue
            const vds = allTasks.data(idx, TaskManager.AbstractTasksModel.VirtualDesktops)
            if (vds && vds.length !== undefined) {
                for (let j = 0; j < vds.length; ++j) {
                    if (String(vds[j]) === target) {
                        count++
                        break
                    }
                }
            }
        }
        return count
    }

    function toRoman(n) {
        const map = ["", "I", "II", "III", "IV", "V", "VI", "VII", "VIII", "IX", "X", "XI", "XII"]
        return (n >= 1 && n < map.length) ? map[n] : String(n)
    }

    function labelFor(idx) {
        const st = cfg.displayStyle || "pills"
        if (st === "roman") return toRoman(idx + 1)
        if (st === "names") return desktopNameAt(idx)
        return String(idx + 1)
    }

    function switchByDelta(delta) {
        if (desktopCount <= 1) return
        const cur = currentDesktopIndex()
        let next = cur + delta
        if (cfg.wrapAround) {
            next = (next % desktopCount + desktopCount) % desktopCount
        } else {
            next = Math.max(0, Math.min(desktopCount - 1, next))
        }
        if (next !== cur) {
            sysCtrl.switchVirtualDesktop(next + 1, String(desktopIdAt(next)))
        }
    }

    fullRepresentation: Item {
        id: barWrap
        visible: !root.hiddenSingle
        Layout.preferredWidth: root.hiddenSingle ? 0 : (barRow.implicitWidth + 14)
        Layout.minimumWidth: root.hiddenSingle ? 0 : (barRow.implicitWidth + 14)
        Layout.maximumWidth: root.hiddenSingle ? 0 : (barRow.implicitWidth + 14)
        Layout.fillHeight: true
        implicitWidth: root.hiddenSingle ? 0 : (barRow.implicitWidth + 14)
        implicitHeight: 36

        property int hoveredDeskIdx: -1
        property var hoveredDeskWindows: []

        function refreshHoveredDesktop() {
            if (hoveredDeskIdx < 0 || hoveredDeskIdx >= root.desktopCount) {
                hoveredDeskWindows = []
                return
            }
            hoveredDeskWindows = root.windowsOnDesktop(root.desktopIdAt(hoveredDeskIdx))
        }

        SplashyHoverPopup {
            id: wsHover
            theme: splashyTheme
            location: Plasmoid.location
            cardPadding: 9
            minCardWidth: 218
            maxCardWidth: 240
            contentWidth: 204
            contentHeight: wsPreviewCol.implicitHeight

            onAboutToShow: barWrap.refreshHoveredDesktop()

            ColumnLayout {
                id: wsPreviewCol
                width: parent.width
                spacing: 6

                // Header
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 6
                    Text {
                        Layout.fillWidth: true
                        text: barWrap.hoveredDeskIdx >= 0 ? root.desktopNameAt(barWrap.hoveredDeskIdx) : ""
                        color: splashyTheme.text
                        font.family: splashyTheme.monoFont
                        font.pixelSize: splashyTheme.baseFontSize
                        font.bold: true
                        elide: Text.ElideRight
                    }
                    Rectangle {
                        visible: barWrap.hoveredDeskIdx >= 0 && root.isDesktopCurrent(barWrap.hoveredDeskIdx)
                        Layout.preferredWidth: curLbl.implicitWidth + 8
                        Layout.preferredHeight: 16
                        radius: 5
                        color: splashyTheme.withAlpha(splashyTheme.runnerAccent, 0.28)
                        border.width: 1
                        border.color: splashyTheme.withAlpha(splashyTheme.runnerAccent, 0.65)
                        Text {
                            id: curLbl
                            anchors.centerIn: parent
                            text: tr.apps_preview_active || "Active"
                            color: splashyTheme.text
                            font.family: splashyTheme.monoFont
                            font.pixelSize: 8
                            font.bold: true
                        }
                    }
                    Text {
                        visible: barWrap.hoveredDeskWindows.length > 0
                        text: String(barWrap.hoveredDeskWindows.length)
                        color: splashyTheme.muted
                        font.family: splashyTheme.monoFont
                        font.pixelSize: Math.max(8, splashyTheme.baseFontSize - 1)
                    }
                }

                // Compact Miniature 16:9 Virtual Desktop Live Preview Canvas
                Rectangle {
                    id: deskCanvas
                    Layout.fillWidth: true
                    Layout.preferredHeight: 114
                    radius: 7
                    color: "#090611"
                    border.width: 1
                    border.color: canvasMa.containsMouse
                        ? splashyTheme.withAlpha(splashyTheme.runnerAccent, 0.72)
                        : splashyTheme.withAlpha(splashyTheme.runnerBorderColor, 0.45)
                    clip: true

                    // Subtle wallpaper-like Aero grid lines
                    Rectangle {
                        anchors.horizontalCenter: parent.horizontalCenter
                        anchors.top: parent.top; anchors.bottom: parent.bottom
                        width: 1; color: Qt.rgba(1, 1, 1, 0.04)
                    }
                    Rectangle {
                        anchors.verticalCenter: parent.verticalCenter
                        anchors.left: parent.left; anchors.right: parent.right
                        height: 1; color: Qt.rgba(1, 1, 1, 0.04)
                    }

                    // Live proportional window thumbnails (up to 4 streamed simultaneously)
                    Repeater {
                        model: barWrap.hoveredDeskWindows.filter(w => !w.isMinimized).slice(0, 4)

                        Rectangle {
                            id: miniWin
                            required property var modelData
                            required property int index

                            readonly property int totalVis: Math.max(1, Math.min(4, barWrap.hoveredDeskWindows.filter(w => !w.isMinimized).length))
                            readonly property real fallbackX: (totalVis === 1) ? 0.05 : ((index % 2) * 0.49 + 0.03)
                            readonly property real fallbackY: (totalVis <= 2) ? 0.06 : (Math.floor(index / 2) * 0.48 + 0.04)
                            readonly property real fallbackW: (totalVis === 1) ? 0.90 : 0.45
                            readonly property real fallbackH: (totalVis <= 2) ? 0.88 : 0.44

                            x: Math.round((modelData.hasGeom ? modelData.rx : fallbackX) * deskCanvas.width)
                            y: Math.round((modelData.hasGeom ? modelData.ry : fallbackY) * deskCanvas.height)
                            width: Math.max(30, Math.round((modelData.hasGeom ? modelData.rw : fallbackW) * deskCanvas.width))
                            height: Math.max(22, Math.round((modelData.hasGeom ? modelData.rh : fallbackH) * deskCanvas.height))
                            radius: 4
                            color: splashyTheme.withAlpha(splashyTheme.runnerBgBottom, 0.92)
                            border.width: 1
                            border.color: modelData.isActive
                                ? splashyTheme.withAlpha(splashyTheme.runnerAccent, 0.85)
                                : splashyTheme.withAlpha(splashyTheme.runnerBorderColor, 0.55)
                            clip: true

                            TaskManager.ScreencastingRequest {
                                id: miniCast
                                uuid: (wsHover.visible && miniWin.modelData.winId.length > 0) ? miniWin.modelData.winId : ""
                            }

                            PipeWire.PipeWireSourceItem {
                                id: miniPw
                                anchors.fill: parent
                                anchors.margins: 1
                                nodeId: miniCast.nodeId
                                objectSerial: miniCast.objectSerial
                                visible: miniCast.nodeId > 0
                            }

                            Kirigami.Icon {
                                anchors.centerIn: parent
                                width: Math.min(22, parent.width * 0.45, parent.height * 0.45)
                                height: width
                                source: miniWin.modelData.icon
                                visible: miniCast.nodeId === 0 || !miniPw.ready
                                opacity: 0.85
                            }
                        }
                    }

                    // Empty workspace state
                    Text {
                        anchors.centerIn: parent
                        visible: barWrap.hoveredDeskWindows.filter(w => !w.isMinimized).length === 0
                        text: barWrap.hoveredDeskWindows.length > 0
                            ? (tr.apps_preview_minimized || "Minimized")
                            : (tr.ws_empty_desktop || "Empty workspace")
                        color: splashyTheme.muted
                        font.family: splashyTheme.monoFont
                        font.pixelSize: Math.max(9, splashyTheme.baseFontSize - 1)
                    }

                    MouseArea {
                        id: canvasMa
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            if (barWrap.hoveredDeskIdx >= 0) {
                                sysCtrl.switchVirtualDesktop(barWrap.hoveredDeskIdx + 1, String(root.desktopIdAt(barWrap.hoveredDeskIdx)))
                                wsHover.hideNow()
                            }
                        }
                    }
                }

                // Compact horizontal row of open app icons (up to 7 icons + '...' overflow badge)
                RowLayout {
                    visible: barWrap.hoveredDeskWindows.length > 0
                    Layout.fillWidth: true
                    spacing: 6

                    Repeater {
                        model: barWrap.hoveredDeskWindows.slice(0, barWrap.hoveredDeskWindows.length > 8 ? 7 : 8)
                        Item {
                            required property var modelData
                            Layout.preferredWidth: 18
                            Layout.preferredHeight: 18
                            Kirigami.Icon {
                                anchors.fill: parent
                                source: modelData.icon
                                opacity: modelData.isMinimized ? 0.55 : 1.0
                            }
                            Rectangle {
                                visible: modelData.isActive
                                anchors.horizontalCenter: parent.horizontalCenter
                                anchors.bottom: parent.bottom
                                anchors.bottomMargin: -2
                                width: 8; height: 2; radius: 1
                                color: splashyTheme.runnerAccent
                            }
                        }
                    }

                    Rectangle {
                        visible: barWrap.hoveredDeskWindows.length > 8
                        Layout.preferredWidth: dotsLbl.implicitWidth + 8
                        Layout.preferredHeight: 16
                        radius: 4
                        color: splashyTheme.withAlpha(splashyTheme.panelActive, 0.65)
                        border.width: 1
                        border.color: splashyTheme.withAlpha(splashyTheme.runnerBorderColor, 0.55)
                        Text {
                            id: dotsLbl
                            anchors.centerIn: parent
                            text: "..."
                            color: splashyTheme.textSecondary
                            font.family: splashyTheme.monoFont
                            font.pixelSize: 9
                            font.bold: true
                        }
                    }

                    Item { Layout.fillWidth: true }
                }
            }
        }

        // Subtle left divider when placed beside Panel.Splashy.InfoIsland on the left floating bar
        Rectangle {
            visible: !root.hiddenSingle
            anchors.left: parent.left
            anchors.verticalCenter: parent.verticalCenter
            width: 1
            height: Math.max(14, parent.height * 0.45)
            color: splashyTheme.withAlpha(splashyTheme.borderStrong, 0.35)
        }

        WheelHandler {
            enabled: cfg.wheelSwitch && !root.hiddenSingle
            property real accum: 0
            onWheel: event => {
                accum += event.angleDelta.y
                if (accum >= 120) {
                    accum = 0
                    root.switchByDelta(-1)
                } else if (accum <= -120) {
                    accum = 0
                    root.switchByDelta(1)
                }
            }
        }

        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.RightButton
            onClicked: wsMenu.openRelative()
        }

        Row {
            id: barRow
            anchors.centerIn: parent
            anchors.horizontalCenterOffset: 2
            spacing: (cfg.displayStyle === "dots") ? 6 : 4

            Repeater {
                model: root.desktopCount

                Item {
                    id: wsItem
                    required property int index
                    readonly property var deskId: root.desktopIdAt(index)
                    readonly property bool isCurrent: root.isDesktopCurrent(index)
                    readonly property int winCount: cfg.showWindowDots ? root.windowCountOnDesktop(deskId) : 0
                    readonly property bool isDots: (cfg.displayStyle === "dots")
                    readonly property string lblText: root.labelFor(index)

                    width: isDots
                        ? (isCurrent ? 22 : 12)
                        : Math.max(24, pillText.implicitWidth + 14)
                    height: 26
                    anchors.verticalCenter: parent.verticalCenter

                    Behavior on width { NumberAnimation { duration: 150; easing.type: Easing.OutCubic } }

                    // Dots mode
                    Rectangle {
                        visible: wsItem.isDots
                        anchors.centerIn: parent
                        width: wsItem.isCurrent ? Math.max(14, splashyTheme.wsUnderlineWidth + 6) : (wsItem.winCount > 0 ? 8 : 6)
                        height: wsItem.isCurrent ? 7 : (wsItem.winCount > 0 ? 8 : 6)
                        radius: height / 2
                        color: wsItem.isCurrent
                            ? splashyTheme.wsActiveColor
                            : (wsItem.winCount > 0
                                ? splashyTheme.withAlpha(splashyTheme.wsActiveColor, 0.65)
                                : splashyTheme.withAlpha(splashyTheme.wsInactiveColor, wsMa.containsMouse ? 0.9 : 0.55))
                        Behavior on width { NumberAnimation { duration: 150; easing.type: Easing.OutCubic } }
                        Behavior on color { ColorAnimation { duration: 120 } }
                    }

                    // Theme-synced Numbers / Roman / Names mode (borderless by default; optional box via ThemeManager)
                    Rectangle {
                        visible: !wsItem.isDots
                        anchors.fill: parent
                        radius: Math.max(5, Math.min(9, splashyTheme.panelCornerRadius - 5))
                        color: (wsItem.isCurrent && splashyTheme.wsShowBox)
                            ? splashyTheme.withAlpha(splashyTheme.accent, 0.25)
                            : (wsMa.containsMouse
                                ? splashyTheme.withAlpha(splashyTheme.panelHover, 0.35)
                                : "transparent")
                        border.width: (wsItem.isCurrent && splashyTheme.wsShowBox) ? 1 : 0
                        border.color: (wsItem.isCurrent && splashyTheme.wsShowBox)
                            ? splashyTheme.withAlpha(splashyTheme.wsUnderlineColor, 0.7)
                            : "transparent"
                        Behavior on color { ColorAnimation { duration: 120 } }

                        Text {
                            id: pillText
                            anchors.centerIn: parent
                            anchors.verticalCenterOffset: -2
                            text: wsItem.lblText
                            color: wsItem.isCurrent
                                ? splashyTheme.wsActiveColor
                                : (wsMa.containsMouse
                                    ? splashyTheme.withAlpha(splashyTheme.wsActiveColor, 0.85)
                                    : (wsItem.winCount > 0
                                        ? splashyTheme.withAlpha(splashyTheme.wsInactiveColor, 0.95)
                                        : splashyTheme.withAlpha(splashyTheme.wsInactiveColor, 0.70)))
                            font.family: (cfg.displayStyle === "roman") ? splashyTheme.serifFont : splashyTheme.monoFont
                            font.pixelSize: Math.max(11, splashyTheme.baseFontSize)
                            font.bold: wsItem.isCurrent
                            Behavior on color { ColorAnimation { duration: 120 } }
                        }

                        // Thin bottom underline for active workspace & subtle dot for occupied inactive workspaces
                        Rectangle {
                            visible: wsItem.isCurrent || (cfg.showWindowDots && wsItem.winCount > 0)
                            anchors.horizontalCenter: parent.horizontalCenter
                            anchors.bottom: parent.bottom
                            anchors.bottomMargin: 2
                            width: wsItem.isCurrent ? splashyTheme.wsUnderlineWidth : 4
                            height: 2.5
                            radius: 1.5
                            color: wsItem.isCurrent
                                ? splashyTheme.wsUnderlineColor
                                : splashyTheme.withAlpha(splashyTheme.wsInactiveColor, 0.75)
                            Behavior on width { NumberAnimation { duration: 140; easing.type: Easing.OutCubic } }
                            Behavior on color { ColorAnimation { duration: 120 } }
                        }
                    }

                    MouseArea {
                        id: wsMa
                        anchors.fill: parent
                        hoverEnabled: true
                        acceptedButtons: Qt.LeftButton | Qt.RightButton | Qt.MiddleButton
                        cursorShape: Qt.PointingHandCursor
                        onEntered: {
                            barWrap.hoveredDeskIdx = wsItem.index
                            barWrap.refreshHoveredDesktop()
                            wsHover.enter("ws-" + wsItem.index, wsItem)
                        }
                        onExited: wsHover.leave("ws-" + wsItem.index)
                        onClicked: mouse => {
                            wsHover.hideNow()
                            if (mouse.button === Qt.RightButton) {
                                wsMenu.openRelative()
                            } else if (mouse.button === Qt.MiddleButton) {
                                if (root.desktopCount > 1) {
                                    sysCtrl.removeVirtualDesktop(String(wsItem.deskId))
                                }
                            } else {
                                sysCtrl.switchVirtualDesktop(wsItem.index + 1, String(wsItem.deskId))
                            }
                        }
                    }
                }
            }

            // Optional '+' quick-add virtual desktop button
            Rectangle {
                visible: cfg.showAddButton
                width: 22
                height: 22
                radius: 6
                anchors.verticalCenter: parent.verticalCenter
                color: addMa.containsMouse ? splashyTheme.withAlpha(splashyTheme.panelHover, 0.8) : "transparent"

                Text {
                    anchors.centerIn: parent
                    text: "+"
                    color: addMa.containsMouse ? splashyTheme.wsActiveColor : splashyTheme.wsInactiveColor
                    font.family: splashyTheme.monoFont
                    font.pixelSize: 13
                    font.bold: true
                }

                MouseArea {
                    id: addMa
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: sysCtrl.createVirtualDesktop(root.desktopCount, "")
                }

                QQC2.ToolTip.visible: addMa.containsMouse
                QQC2.ToolTip.delay: 400
                QQC2.ToolTip.text: tr.ws_add_desktop || "Add Virtual Desktop"
            }
        }

        PlasmaExtras.Menu {
            id: wsMenu
            visualParent: barWrap

            PlasmaExtras.MenuItem {
                text: tr.ws_add_desktop || "Add Virtual Desktop"
                icon: "list-add"
                onClicked: sysCtrl.createVirtualDesktop(root.desktopCount, "")
            }

            PlasmaExtras.MenuItem {
                text: tr.ws_remove_last || "Remove Last Virtual Desktop"
                icon: "list-remove"
                enabled: root.desktopCount > 1
                onClicked: {
                    const lastIdx = root.desktopCount - 1
                    sysCtrl.removeVirtualDesktop(String(root.desktopIdAt(lastIdx)))
                }
            }

            PlasmaExtras.MenuItem { separator: true }

            PlasmaExtras.MenuItem {
                text: tr.ws_configure || "Configure Virtual Desktops..."
                icon: "configure"
                onClicked: sysCtrl.openKcm("kcm_kwin_virtualdesktops")
            }
        }
    }
}
