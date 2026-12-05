import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.plasma.plasmoid
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.extras as PlasmaExtras
import org.kde.kirigami as Kirigami
import org.kde.taskmanager as TaskManager
import "splashy"

PlasmoidItem {
    id: root

    Plasmoid.backgroundHints: PlasmaCore.Types.NoBackground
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
                        acceptedButtons: Qt.LeftButton | Qt.RightButton
                        cursorShape: Qt.PointingHandCursor
                        onClicked: mouse => {
                            if (mouse.button === Qt.RightButton) {
                                wsMenu.openRelative()
                            } else {
                                sysCtrl.switchVirtualDesktop(wsItem.index + 1, String(wsItem.deskId))
                            }
                        }
                    }

                    QQC2.ToolTip.visible: wsMa.containsMouse
                    QQC2.ToolTip.delay: 400
                    QQC2.ToolTip.text: {
                        const nm = root.desktopNameAt(wsItem.index)
                        return wsItem.winCount > 0
                            ? nm + " (" + wsItem.winCount + ")"
                            : nm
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
