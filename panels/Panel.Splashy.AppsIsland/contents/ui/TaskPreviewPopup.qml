import QtQuick
import QtQuick.Layouts
import org.kde.plasma.core as PlasmaCore
import org.kde.kirigami as Kirigami
import org.kde.taskmanager as TaskManager
import org.kde.pipewire as PipeWire

PlasmaCore.Dialog {
    id: previewDialog

    required property var theme
    required property var taskModel

    visible: false
    type: PlasmaCore.Dialog.Tooltip
    backgroundHints: PlasmaCore.Dialog.NoBackground
    outputOnly: false
    hideOnWindowDeactivate: false
    floating: 1
    color: "transparent"

    property int targetRow: -1
    property Item targetItem: null
    property bool triggerHovered: false
    readonly property bool popupHovered: popupHover.hovered

    property string appName: ""
    property var appIcon: ""
    property var windows: []
    property int activeDeckIndex: 0
    property int wheelAccum: 0
    property int slideDir: 1

    readonly property bool hasWindows: windows.length > 0
    readonly property var activeWindow: (hasWindows && activeDeckIndex >= 0 && activeDeckIndex < windows.length)
        ? windows[activeDeckIndex]
        : null
    readonly property string activeWinId: activeWindow ? String(activeWindow.winId || "") : ""

    readonly property int cardWidth: theme.previewCardWidth
    readonly property int headerHeight: 46
    readonly property int thumbHeight: Math.round(cardWidth * 0.55)
    readonly property int frontHeight: headerHeight + thumbHeight + 12
    readonly property int maxVisibleSteps: theme.previewMaxSteps
    readonly property int visibleSteps: Math.min(Math.max(0, windows.length - 1), maxVisibleSteps)
    readonly property int stepPeek: theme.previewStepPeek
    readonly property int outerPad: 6

    function collectTaskState(rowIndex, preserveSelection) {
        if (!taskModel || rowIndex < 0 || rowIndex >= taskModel.count) {
            return false
        }
        const parentIdx = taskModel.index(rowIndex, 0)
        if (!parentIdx.valid) {
            return false
        }

        const pAppName = String(taskModel.data(parentIdx, TaskManager.AbstractTasksModel.AppName) || "")
        const pDisplay = String(taskModel.data(parentIdx, Qt.DisplayRole) || "")
        const pIcon = taskModel.data(parentIdx, Qt.DecorationRole)
        const isWin = Boolean(taskModel.data(parentIdx, TaskManager.AbstractTasksModel.IsWindow))
        const childCount = taskModel.rowCount(parentIdx)

        const list = []
        if (childCount > 0) {
            for (let c = 0; c < childCount; ++c) {
                const cIdx = taskModel.index(c, 0, parentIdx)
                const winIds = taskModel.data(cIdx, TaskManager.AbstractTasksModel.WinIdList)
                const uuid = (winIds && winIds.length > 0) ? String(winIds[0]) : ""
                const cTitle = String(taskModel.data(cIdx, Qt.DisplayRole) || "")
                const cApp = String(taskModel.data(cIdx, TaskManager.AbstractTasksModel.AppName) || pAppName || pDisplay)
                list.push({
                    modelIndex: cIdx,
                    childRow: c,
                    title: cTitle,
                    appName: cApp,
                    icon: taskModel.data(cIdx, Qt.DecorationRole) || pIcon,
                    winId: uuid,
                    isActive: Boolean(taskModel.data(cIdx, TaskManager.AbstractTasksModel.IsActive)),
                    isMinimized: Boolean(taskModel.data(cIdx, TaskManager.AbstractTasksModel.IsMinimized)),
                    isClosable: Boolean(taskModel.data(cIdx, TaskManager.AbstractTasksModel.IsClosable))
                })
            }
        } else if (isWin) {
            const winIds = taskModel.data(parentIdx, TaskManager.AbstractTasksModel.WinIdList)
            const uuid = (winIds && winIds.length > 0) ? String(winIds[0]) : ""
            list.push({
                modelIndex: parentIdx,
                childRow: -1,
                title: pDisplay,
                appName: pAppName || pDisplay,
                icon: pIcon,
                winId: uuid,
                isActive: Boolean(taskModel.data(parentIdx, TaskManager.AbstractTasksModel.IsActive)),
                isMinimized: Boolean(taskModel.data(parentIdx, TaskManager.AbstractTasksModel.IsMinimized)),
                isClosable: Boolean(taskModel.data(parentIdx, TaskManager.AbstractTasksModel.IsClosable))
            })
        }

        const prevWinId = (preserveSelection && activeWindow) ? activeWindow.winId : ""

        appName = pAppName || pDisplay || (list.length > 0 ? list[0].appName : "")
        appIcon = pIcon
        windows = list

        if (list.length === 0) {
            activeDeckIndex = 0
        } else if (preserveSelection && prevWinId.length > 0) {
            let found = -1
            for (let i = 0; i < list.length; ++i) {
                if (list[i].winId === prevWinId) {
                    found = i
                    break
                }
            }
            activeDeckIndex = found >= 0 ? found : Math.min(activeDeckIndex, list.length - 1)
        } else {
            let activeIdx = 0
            for (let i = 0; i < list.length; ++i) {
                if (list[i].isActive) {
                    activeIdx = i
                    break
                }
            }
            activeDeckIndex = activeIdx
        }
        return true
    }

    function onTaskEntered(rowIndex, item) {
        closeTimer.stop()
        const switchedTask = (targetRow !== rowIndex || targetItem !== item)
        targetRow = rowIndex
        targetItem = item
        triggerHovered = true
        wheelAccum = 0

        if (!collectTaskState(rowIndex, !switchedTask)) {
            hideNow()
            return
        }

        if (visible) {
            openTimer.stop()
            visualParent = item
        } else {
            openTimer.restart()
        }
    }

    function onTaskExited(rowIndex) {
        if (targetRow === rowIndex) {
            triggerHovered = false
            openTimer.stop()
            if (visible) {
                closeTimer.restart()
            }
        }
    }

    function hideNow() {
        openTimer.stop()
        closeTimer.stop()
        triggerHovered = false
        visible = false
        wheelAccum = 0
    }

    function selectDeckIndex(newIdx, dir) {
        if (windows.length <= 1) return
        const count = windows.length
        const clamped = ((newIdx % count) + count) % count
        if (clamped === activeDeckIndex) return
        slideDir = dir >= 0 ? 1 : -1
        activeDeckIndex = clamped
        frontSlideAnim.restart()
    }

    function stepDeck(deltaSteps) {
        if (windows.length <= 1) return
        selectDeckIndex(activeDeckIndex + deltaSteps, deltaSteps >= 0 ? 1 : -1)
    }

    function handleWheel(angleDeltaY) {
        if (windows.length <= 1) return
        wheelAccum += angleDeltaY
        if (Math.abs(wheelAccum) >= 60) {
            // Scroll down (negative angleDelta.y) -> next window in stack; scroll up -> previous
            const dir = wheelAccum < 0 ? 1 : -1
            wheelAccum = 0
            stepDeck(dir)
        }
    }

    function activateWindowAt(deckIdx) {
        if (deckIdx < 0 || deckIdx >= windows.length) return
        const win = windows[deckIdx]
        if (win && win.modelIndex && win.modelIndex.valid) {
            taskModel.requestActivate(win.modelIndex)
        }
        hideNow()
    }

    function closeWindowAt(deckIdx) {
        if (deckIdx < 0 || deckIdx >= windows.length) return
        const win = windows[deckIdx]
        if (win && win.modelIndex && win.modelIndex.valid) {
            taskModel.requestClose(win.modelIndex)
        }
    }

    function activeWindowModelIndex() {
        if (!activeWindow || !activeWindow.modelIndex || !activeWindow.modelIndex.valid) return null
        return activeWindow.modelIndex
    }

    onPopupHoveredChanged: {
        if (popupHovered) {
            closeTimer.stop()
        } else if (!triggerHovered && visible) {
            closeTimer.restart()
        }
    }

    mainItem: Item {
        id: popupRoot

        Timer {
            id: openTimer
            interval: previewDialog.theme.hoverOpenDelayMs
            onTriggered: {
                if (previewDialog.triggerHovered && previewDialog.targetItem && previewDialog.targetRow >= 0) {
                    if (previewDialog.collectTaskState(previewDialog.targetRow, false)) {
                        previewDialog.visualParent = previewDialog.targetItem
                        previewDialog.visible = true
                    }
                }
            }
        }

        Timer {
            id: closeTimer
            interval: previewDialog.theme.hoverCloseDelayMs
            onTriggered: {
                if (!previewDialog.triggerHovered && !previewDialog.popupHovered) {
                    previewDialog.visible = false
                    previewDialog.wheelAccum = 0
                }
            }
        }

        Timer {
            id: refreshTimer
            interval: 35
            onTriggered: {
                if (!previewDialog.visible) return
                if (!previewDialog.collectTaskState(previewDialog.targetRow, true)) {
                    previewDialog.hideNow()
                }
            }
        }

        Connections {
            target: previewDialog.taskModel
            function onRowsInserted() { if (previewDialog.visible) refreshTimer.restart() }
            function onRowsRemoved() { if (previewDialog.visible) refreshTimer.restart() }
            function onDataChanged() { if (previewDialog.visible) refreshTimer.restart() }
            function onModelReset() { if (previewDialog.visible) previewDialog.hideNow() }
            function onLayoutChanged() { if (previewDialog.visible) refreshTimer.restart() }
        }

        TaskManager.ScreencastingRequest {
            id: screencasting
            uuid: (previewDialog.visible && previewDialog.activeWinId.length > 0) ? previewDialog.activeWinId : ""
        }

        readonly property int pillWidth: Math.max(120, Math.min(260, launcherPillRow.implicitWidth + 24))
        readonly property int pillHeight: 38

        readonly property int deckWidth: previewDialog.cardWidth + previewDialog.outerPad * 2
        readonly property int deckHeight: previewDialog.frontHeight + previewDialog.visibleSteps * previewDialog.stepPeek + previewDialog.outerPad * 2

        implicitWidth: previewDialog.hasWindows ? deckWidth : (pillWidth + previewDialog.outerPad * 2)
        implicitHeight: previewDialog.hasWindows ? deckHeight : (pillHeight + previewDialog.outerPad * 2)
        width: implicitWidth
        height: implicitHeight

        HoverHandler {
            id: popupHover
        }

        WheelHandler {
            id: popupWheel
            acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
            onWheel: event => {
                if (previewDialog.windows.length > 1) {
                    previewDialog.handleWheel(event.angleDelta.y)
                    event.accepted = true
                }
            }
        }

        // ── MODE A: Pinned Launcher Name Pill (0 open windows) ────────────────
        Rectangle {
            id: launcherPill
            visible: !previewDialog.hasWindows
            anchors.centerIn: parent
            width: popupRoot.pillWidth
            height: popupRoot.pillHeight
            radius: Math.max(9, previewDialog.theme.runnerCornerRadius - 2)
            border.width: 1
            border.color: previewDialog.theme.withAlpha(previewDialog.theme.runnerBorderColor, 0.72)

            gradient: Gradient {
                GradientStop { position: 0.0; color: previewDialog.theme.withAlpha(previewDialog.theme.runnerBg, 0.94) }
                GradientStop { position: 1.0; color: previewDialog.theme.withAlpha(previewDialog.theme.runnerBgBottom, 0.96) }
            }

            // Subtle Aero top glass reflection
            Rectangle {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.margins: 1
                height: parent.height * 0.48
                radius: Math.max(0, parent.radius - 1)
                gradient: Gradient {
                    GradientStop { position: 0.0; color: Qt.rgba(1, 1, 1, 0.09) }
                    GradientStop { position: 1.0; color: Qt.rgba(1, 1, 1, 0.0) }
                }
            }

            Row {
                id: launcherPillRow
                anchors.centerIn: parent
                spacing: 8

                Kirigami.Icon {
                    width: 16
                    height: 16
                    source: previewDialog.appIcon
                    anchors.verticalCenter: parent.verticalCenter
                }

                Text {
                    text: previewDialog.appName
                    color: previewDialog.theme.text
                    font.family: previewDialog.theme.monoFont
                    font.pixelSize: previewDialog.theme.baseFontSize + 1
                    font.bold: true
                    elide: Text.ElideRight
                    width: Math.min(implicitWidth, 200)
                    anchors.verticalCenter: parent.verticalCenter
                }
            }
        }

        // ── MODE B: Single Preview Card + Cascading Stepped Deck ("Basamak") ──
        Item {
            id: deckRoot
            visible: previewDialog.hasWindows
            anchors.fill: parent
            anchors.margins: previewDialog.outerPad

            // Stepped background cards peeking underneath the front card
            Repeater {
                model: previewDialog.visibleSteps

                Rectangle {
                    id: stepCard
                    required property int index

                    readonly property int depth: index + 1
                    readonly property int deckIdx: previewDialog.windows.length > 0
                        ? ((previewDialog.activeDeckIndex + depth) % previewDialog.windows.length)
                        : 0
                    readonly property var winData: (deckIdx >= 0 && deckIdx < previewDialog.windows.length)
                        ? previewDialog.windows[deckIdx]
                        : null
                    readonly property bool isLastVisibleStep: index === (previewDialog.visibleSteps - 1)
                    readonly property int hiddenOverflowCount: Math.max(0, previewDialog.windows.length - previewDialog.maxVisibleSteps - 1)

                    z: 10 - depth
                    width: previewDialog.cardWidth - depth * 16
                    height: 36
                    anchors.horizontalCenter: parent.horizontalCenter
                    y: previewDialog.frontHeight + (depth - 1) * previewDialog.stepPeek - 12
                    radius: Math.max(8, previewDialog.theme.runnerCornerRadius - 2)

                    readonly property real bgAlpha: Math.max(0.68, 0.90 - depth * 0.06)
                    border.width: 1
                    border.color: stepMa.containsMouse
                        ? previewDialog.theme.withAlpha(previewDialog.theme.runnerAccent, 0.85)
                        : previewDialog.theme.withAlpha(previewDialog.theme.runnerBorderColor, Math.max(0.28, 0.56 - depth * 0.07))

                    gradient: Gradient {
                        GradientStop {
                            position: 0.0
                            color: previewDialog.theme.withAlpha(
                                stepMa.containsMouse ? previewDialog.theme.panelHover : previewDialog.theme.runnerBg,
                                stepCard.bgAlpha
                            )
                        }
                        GradientStop {
                            position: 1.0
                            color: previewDialog.theme.withAlpha(previewDialog.theme.runnerBgBottom, Math.min(0.95, stepCard.bgAlpha + 0.04))
                        }
                    }

                    Behavior on border.color { ColorAnimation { duration: 110 } }

                    // Exposed 24px bottom ledge content
                    RowLayout {
                        anchors.left: parent.left
                        anchors.right: parent.right
                        anchors.bottom: parent.bottom
                        anchors.leftMargin: 10
                        anchors.rightMargin: 10
                        height: previewDialog.stepPeek
                        spacing: 6

                        Rectangle {
                            Layout.preferredWidth: 5
                            Layout.preferredHeight: 5
                            radius: 2.5
                            color: (stepCard.winData && stepCard.winData.isActive)
                                ? previewDialog.theme.runnerAccent
                                : (stepMa.containsMouse ? previewDialog.theme.text : previewDialog.theme.muted)
                        }

                        Text {
                            Layout.fillWidth: true
                            text: stepCard.winData
                                ? (stepCard.winData.title || stepCard.winData.appName || "")
                                : ""
                            color: stepMa.containsMouse
                                ? previewDialog.theme.text
                                : previewDialog.theme.withAlpha(previewDialog.theme.textSecondary, Math.max(0.62, 0.96 - stepCard.depth * 0.08))
                            font.family: previewDialog.theme.monoFont
                            font.pixelSize: Math.max(9, previewDialog.theme.baseFontSize - 1)
                            elide: Text.ElideRight
                        }

                        Text {
                            visible: stepCard.isLastVisibleStep && stepCard.hiddenOverflowCount > 0
                            text: "+" + stepCard.hiddenOverflowCount
                            color: previewDialog.theme.runnerAccent
                            font.family: previewDialog.theme.monoFont
                            font.pixelSize: Math.max(8, previewDialog.theme.baseFontSize - 2)
                            font.bold: true
                        }
                    }

                    MouseArea {
                        id: stepMa
                        anchors.fill: parent
                        hoverEnabled: true
                        acceptedButtons: Qt.LeftButton | Qt.MiddleButton
                        cursorShape: Qt.PointingHandCursor
                        onClicked: mouse => {
                            if (mouse.button === Qt.MiddleButton) {
                                previewDialog.closeWindowAt(stepCard.deckIdx)
                            } else {
                                previewDialog.selectDeckIndex(stepCard.deckIdx, 1)
                            }
                            mouse.accepted = true
                        }
                    }
                }
            }

            // ── FRONT ACTIVE PREVIEW CARD ────────────────────────────────────
            Rectangle {
                id: frontCard
                z: 20
                width: previewDialog.cardWidth
                height: previewDialog.frontHeight
                anchors.horizontalCenter: parent.horizontalCenter
                y: frontSlideOffset
                radius: Math.max(10, previewDialog.theme.runnerCornerRadius)
                border.width: 1
                border.color: frontCardMa.containsMouse
                    ? previewDialog.theme.withAlpha(previewDialog.theme.runnerAccent, 0.85)
                    : previewDialog.theme.withAlpha(previewDialog.theme.runnerBorderColor, 0.72)

                property real frontSlideOffset: 0

                NumberAnimation {
                    id: frontSlideAnim
                    target: frontCard
                    property: "frontSlideOffset"
                    from: previewDialog.slideDir * 9
                    to: 0
                    duration: 155
                    easing.type: Easing.OutCubic
                }

                gradient: Gradient {
                    GradientStop {
                        position: 0.0
                        color: previewDialog.theme.withAlpha(previewDialog.theme.runnerBg, Math.max(0.90, previewDialog.theme.runnerOpacity))
                    }
                    GradientStop {
                        position: 1.0
                        color: previewDialog.theme.withAlpha(previewDialog.theme.runnerBgBottom, Math.max(0.94, previewDialog.theme.runnerOpacity + 0.04))
                    }
                }

                Behavior on border.color { ColorAnimation { duration: 120 } }

                // Aero glass top reflection sheen
                Rectangle {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: 1
                    height: 36
                    radius: Math.max(0, parent.radius - 1)
                    gradient: Gradient {
                        GradientStop { position: 0.0; color: Qt.rgba(1, 1, 1, 0.09) }
                        GradientStop { position: 1.0; color: Qt.rgba(1, 1, 1, 0.0) }
                    }
                }

                // Hairline inner top highlight
                Rectangle {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.leftMargin: parent.radius
                    anchors.rightMargin: parent.radius
                    anchors.topMargin: 1
                    height: 1
                    color: Qt.rgba(1, 1, 1, 0.16)
                }

                // Click/middle-click card background to focus or close window
                MouseArea {
                    id: frontCardMa
                    anchors.fill: parent
                    hoverEnabled: true
                    acceptedButtons: Qt.LeftButton | Qt.MiddleButton
                    cursorShape: Qt.PointingHandCursor
                    onClicked: mouse => {
                        if (mouse.button === Qt.MiddleButton) {
                            previewDialog.closeWindowAt(previewDialog.activeDeckIndex)
                        } else {
                            previewDialog.activateWindowAt(previewDialog.activeDeckIndex)
                        }
                        mouse.accepted = true
                    }
                }

                ColumnLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 9
                    anchors.rightMargin: 9
                    anchors.topMargin: 7
                    anchors.bottomMargin: 8
                    spacing: 6

                    // ── Header: App Icon + App Name + Window Title + Deck Counter + Close ──
                    RowLayout {
                        Layout.fillWidth: true
                        Layout.preferredHeight: previewDialog.headerHeight - 8
                        spacing: 8

                        Kirigami.Icon {
                            Layout.preferredWidth: 20
                            Layout.preferredHeight: 20
                            source: (previewDialog.activeWindow && previewDialog.activeWindow.icon)
                                ? previewDialog.activeWindow.icon
                                : previewDialog.appIcon
                        }

                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 1

                            Text {
                                Layout.fillWidth: true
                                text: (previewDialog.activeWindow && previewDialog.activeWindow.appName)
                                    ? previewDialog.activeWindow.appName
                                    : previewDialog.appName
                                color: previewDialog.theme.text
                                font.family: previewDialog.theme.monoFont
                                font.pixelSize: previewDialog.theme.baseFontSize + 1
                                font.bold: true
                                elide: Text.ElideRight
                            }

                            Text {
                                Layout.fillWidth: true
                                readonly property string rawTitle: previewDialog.activeWindow ? (previewDialog.activeWindow.title || "") : ""
                                readonly property string rawApp: previewDialog.activeWindow ? (previewDialog.activeWindow.appName || previewDialog.appName) : previewDialog.appName
                                visible: rawTitle.length > 0 && rawTitle !== rawApp
                                text: rawTitle
                                color: previewDialog.theme.textSecondary
                                font.family: previewDialog.theme.monoFont
                                font.pixelSize: Math.max(9, previewDialog.theme.baseFontSize - 1)
                                elide: Text.ElideRight
                            }
                        }

                        // Deck position badge (only when 2+ windows are stacked)
                        Rectangle {
                            visible: previewDialog.windows.length > 1
                            Layout.preferredWidth: counterLbl.implicitWidth + 12
                            Layout.preferredHeight: 20
                            radius: 6
                            color: previewDialog.theme.withAlpha(previewDialog.theme.panelActive, 0.65)
                            border.width: 1
                            border.color: previewDialog.theme.withAlpha(previewDialog.theme.runnerAccent, 0.55)

                            Text {
                                id: counterLbl
                                anchors.centerIn: parent
                                text: (previewDialog.activeDeckIndex + 1) + "/" + previewDialog.windows.length + " ↕"
                                color: previewDialog.theme.text
                                font.family: previewDialog.theme.monoFont
                                font.pixelSize: Math.max(8, previewDialog.theme.baseFontSize - 2)
                                font.bold: true
                            }
                        }

                        // Subtle close window button (crimson ONLY on hover)
                        Rectangle {
                            visible: !previewDialog.activeWindow || previewDialog.activeWindow.isClosable
                            Layout.preferredWidth: 22
                            Layout.preferredHeight: 22
                            radius: 6
                            color: closeBtnMa.containsMouse
                                ? previewDialog.theme.withAlpha(previewDialog.theme.critical, 0.55)
                                : "transparent"
                            border.width: closeBtnMa.containsMouse ? 1 : 0
                            border.color: previewDialog.theme.withAlpha(previewDialog.theme.critical, 0.8)
                            Behavior on color { ColorAnimation { duration: 100 } }

                            Text {
                                anchors.centerIn: parent
                                text: "×"
                                color: closeBtnMa.containsMouse ? "#ffffff" : previewDialog.theme.muted
                                font.family: previewDialog.theme.monoFont
                                font.pixelSize: 13
                                font.bold: true
                            }

                            MouseArea {
                                id: closeBtnMa
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: mouse => {
                                    previewDialog.closeWindowAt(previewDialog.activeDeckIndex)
                                    mouse.accepted = true
                                }
                            }
                        }
                    }

                    // ── Live PipeWire Window Preview Viewport ──
                    Rectangle {
                        id: previewFrame
                        Layout.fillWidth: true
                        Layout.preferredHeight: previewDialog.thumbHeight
                        radius: 8
                        color: "#090611"
                        border.width: 1
                        border.color: frontCardMa.containsMouse
                            ? previewDialog.theme.withAlpha(previewDialog.theme.runnerAccent, 0.55)
                            : previewDialog.theme.withAlpha(previewDialog.theme.runnerBorderColor, 0.42)
                        clip: true

                        PipeWire.PipeWireSourceItem {
                            id: pipeWireSource
                            anchors.fill: parent
                            anchors.margins: 2
                            nodeId: screencasting.nodeId
                            objectSerial: screencasting.objectSerial
                            visible: screencasting.nodeId > 0
                        }

                        // Graceful fallback while connecting or when window is minimized
                        Column {
                            anchors.centerIn: parent
                            spacing: 6
                            visible: screencasting.nodeId === 0 || !pipeWireSource.ready

                            Kirigami.Icon {
                                anchors.horizontalCenter: parent.horizontalCenter
                                width: 42
                                height: 42
                                source: (previewDialog.activeWindow && previewDialog.activeWindow.icon)
                                    ? previewDialog.activeWindow.icon
                                    : previewDialog.appIcon
                                opacity: 0.85
                            }

                            Text {
                                anchors.horizontalCenter: parent.horizontalCenter
                                text: (previewDialog.activeWindow && previewDialog.activeWindow.isMinimized)
                                    ? (previewDialog.theme.tr.apps_preview_minimized || "Minimized")
                                    : ""
                                visible: text.length > 0
                                color: previewDialog.theme.muted
                                font.family: previewDialog.theme.monoFont
                                font.pixelSize: Math.max(9, previewDialog.theme.baseFontSize - 1)
                            }
                        }

                        // Subtle state pill in bottom-right corner (Active / Minimized)
                        Rectangle {
                            visible: previewDialog.activeWindow !== null && (previewDialog.activeWindow.isActive || previewDialog.activeWindow.isMinimized)
                            anchors.right: parent.right
                            anchors.bottom: parent.bottom
                            anchors.margins: 6
                            width: stateLbl.implicitWidth + 10
                            height: 16
                            radius: 4
                            color: previewDialog.theme.withAlpha("#0a0712", 0.78)
                            border.width: 1
                            border.color: (previewDialog.activeWindow && previewDialog.activeWindow.isActive)
                                ? previewDialog.theme.withAlpha(previewDialog.theme.runnerAccent, 0.7)
                                : previewDialog.theme.withAlpha(previewDialog.theme.muted, 0.45)

                            Text {
                                id: stateLbl
                                anchors.centerIn: parent
                                text: (previewDialog.activeWindow && previewDialog.activeWindow.isActive)
                                    ? (previewDialog.theme.tr.apps_preview_active || "Active")
                                    : (previewDialog.theme.tr.apps_preview_minimized || "Minimized")
                                color: (previewDialog.activeWindow && previewDialog.activeWindow.isActive)
                                    ? previewDialog.theme.text
                                    : previewDialog.theme.muted
                                font.family: previewDialog.theme.monoFont
                                font.pixelSize: 8
                                font.bold: true
                            }
                        }
                    }
                }
            }
        }
    }
}
