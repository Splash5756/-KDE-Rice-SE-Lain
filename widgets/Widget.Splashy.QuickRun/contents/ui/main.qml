import QtQuick
import QtQuick.Layouts
import org.kde.plasma.plasmoid
import org.kde.plasma.core as PlasmaCore
import org.kde.taskmanager as TaskManager
import "splashy"

PlasmoidItem {
    id: root

    property bool inputFocused: false
    property int focusCounter: 0
    property var suggestions: []
    property int selectedIndex: 0
    property string statusToast: ""

    Plasmoid.backgroundHints: PlasmaCore.Types.NoBackground
    Plasmoid.status: root.inputFocused
        ? PlasmaCore.Types.AcceptingInputStatus
        : PlasmaCore.Types.PassiveStatus
    preferredRepresentation: fullRepresentation

    readonly property var cfg: plasmoid.configuration
    readonly property string widgetId: "Widget.Splashy.QuickRun"

    SplashyLifecycle {
        id: lifecycle
        widgetId: root.widgetId
        customThemePath: cfg.customThemePath
        sleepOnLock: cfg.sleepOnLock
        sleepOnFullscreen: cfg.sleepOnFullscreen
        sleepOnMaximized: cfg.sleepOnMaximized
        widgetVisible: root.visible
    }

    TaskManager.VirtualDesktopInfo {
        id: vdInfo
    }

    TaskManager.TasksModel {
        id: desktopTasks
        filterByVirtualDesktop: true
        virtualDesktop: vdInfo.currentDesktop
        filterByActivity: true
        groupMode: TaskManager.TasksModel.GroupDisabled
        onCountChanged: root.windowRev++
        onDataChanged: root.windowRev++
        onModelReset: root.windowRev++
    }

    property int windowRev: 0

    // True whenever any non-minimized application window is visible on the current virtual desktop.
    readonly property bool hasVisibleAppWindow: {
        const _r = root.windowRev
        if (_r < 0) return false
        for (let i = 0; i < desktopTasks.count; ++i) {
            const idx = desktopTasks.index(i, 0)
            if (Boolean(desktopTasks.data(idx, TaskManager.AbstractTasksModel.IsWindow))
                && !Boolean(desktopTasks.data(idx, TaskManager.AbstractTasksModel.IsMinimized))
                && !Boolean(desktopTasks.data(idx, TaskManager.AbstractTasksModel.SkipTaskbar))) {
                return true
            }
        }
        return false
    }

    // Only focus desktop QuickRun when no visible app window blocks keyboard focus (or desktop already has focus).
    readonly property bool desktopCanTakeTyping: {
        if (!lifecycle.active || !root.visible) return false
        if (root.Window.window && root.Window.window.active) return true
        return !root.hasVisibleAppWindow
    }

    SplashyQuickRun {
        id: runner
        terminalCommand: cfg.terminalCommand
        widgetFocusable: root.desktopCanTakeTyping
        onFocusRequested: root.focusCounter = root.focusCounter + 1
    }

    readonly property string promptLabel: {
        if (cfg.promptPrefix && cfg.promptPrefix.length > 0) return cfg.promptPrefix
        return lifecycle.theme.widgetAttr(root.widgetId, "promptPrefix", "lain@wired:~$")
    }

    Connections {
        target: Plasmoid
        function onActivated() {
            if (root.desktopCanTakeTyping) {
                root.focusCounter = root.focusCounter + 1
            } else {
                runner.openRunnerApp(false)
            }
        }
    }

    Timer {
        id: toastTimer
        interval: 2600
        onTriggered: root.statusToast = ""
    }

    fullRepresentation: Item {
        id: fullRep
        implicitWidth: 380
        implicitHeight: 64

        // React to global shortcut signal without cross-component ID references
        Connections {
            target: root
            function onFocusCounterChanged() {
                if (root.Window.window) root.Window.window.requestActivate()
                cmdInput.forceActiveFocus()
            }
        }

        function runCurrent() {
            const raw = cmdInput.text.trim()
            if (raw.length === 0) {
                cmdInput.focus = false
                return
            }
            if (root.suggestions.length > 0 && root.selectedIndex >= 0 && root.selectedIndex < root.suggestions.length) {
                runner.executeEntry(root.suggestions[root.selectedIndex])
            } else {
                runner.execute(raw)
            }
            // Clear immediately on Enter (never persists a list like Notes)
            cmdInput.text = ""
            root.suggestions = []
            root.selectedIndex = 0
            cmdInput.focus = false

            if (cfg.showStatusHint && runner.lastOutput.length > 0) {
                root.statusToast = runner.lastOutput
                toastTimer.restart()
            }
        }

        SplashyFrame {
            id: frame
            anchors.fill: parent
            theme: lifecycle.theme
            widgetId: root.widgetId
            defaultTitle: "wired::exec"
            defaultFooter: root.inputFocused ? (lifecycle.theme.tr.qr_footer_focused || "enter :: execute") : (lifecycle.theme.tr.qr_footer_idle || "click / shortcut")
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
            focusedHighlight: root.inputFocused

            ColumnLayout {
                width: parent.width
                spacing: 6

                // Proven click-to-type terminal prompt (identical focus flow to Notes)
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 6

                    Text {
                        text: root.promptLabel
                        color: cmdInput.activeFocus ? lifecycle.theme.accent : lifecycle.theme.muted
                        font.family: lifecycle.theme.monoFont
                        font.pixelSize: lifecycle.theme.baseFontSize + 1
                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.IBeamCursor
                            onClicked: cmdInput.forceActiveFocus()
                        }
                    }

                    TextInput {
                        id: cmdInput
                        Layout.fillWidth: true
                        color: lifecycle.theme.text
                        selectionColor: lifecycle.theme.surface
                        selectedTextColor: lifecycle.theme.accent
                        font.family: lifecycle.theme.monoFont
                        font.pixelSize: lifecycle.theme.baseFontSize + 1
                        clip: true

                        onActiveFocusChanged: root.inputFocused = activeFocus

                        onTextChanged: {
                            root.selectedIndex = 0
                            root.suggestions = cfg.showSuggestions && text.trim().length > 0
                                ? runner.search(text, cfg.maxSuggestions)
                                : []
                        }

                        onAccepted: fullRep.runCurrent()

                        Keys.onEscapePressed: event => {
                            text = ""
                            root.suggestions = []
                            focus = false
                            event.accepted = true
                        }
                        Keys.onDownPressed: event => {
                            if (root.suggestions.length > 0)
                                root.selectedIndex = (root.selectedIndex + 1) % root.suggestions.length
                            event.accepted = true
                        }
                        Keys.onUpPressed: event => {
                            if (root.suggestions.length > 0)
                                root.selectedIndex = (root.selectedIndex - 1 + root.suggestions.length) % root.suggestions.length
                            event.accepted = true
                        }

                        // Subtle placeholder / toast when idle
                        Text {
                            anchors.fill: parent
                            visible: cmdInput.text.length === 0 && !cmdInput.activeFocus
                            text: root.statusToast.length > 0 ? root.statusToast : (lifecycle.theme.tr.qr_placeholder || "command or application...")
                            color: root.statusToast.length > 0
                                ? lifecycle.theme.textSecondary
                                : lifecycle.theme.withAlpha(lifecycle.theme.muted, 0.55)
                            font: cmdInput.font
                            elide: Text.ElideRight
                        }
                    }
                }

                // Live suggestions dropdown while typing
                ColumnLayout {
                    visible: root.suggestions.length > 0
                    Layout.fillWidth: true
                    spacing: 2

                    Rectangle {
                        Layout.fillWidth: true
                        height: 1
                        color: lifecycle.theme.border
                    }

                    Repeater {
                        model: root.suggestions
                        Rectangle {
                            required property var modelData
                            required property int index
                            Layout.fillWidth: true
                            implicitHeight: sugRow.implicitHeight + 6
                            color: index === root.selectedIndex
                                ? lifecycle.theme.withAlpha(lifecycle.theme.surface, 0.75)
                                : "transparent"

                            RowLayout {
                                id: sugRow
                                anchors.fill: parent
                                anchors.leftMargin: 4
                                anchors.rightMargin: 4
                                spacing: 8

                                Text {
                                    text: index === root.selectedIndex ? ">" : " "
                                    color: lifecycle.theme.accent
                                    font.family: lifecycle.theme.monoFont
                                    font.pixelSize: lifecycle.theme.baseFontSize
                                }
                                Text {
                                    text: modelData.title
                                    color: lifecycle.theme.text
                                    font.family: lifecycle.theme.monoFont
                                    font.pixelSize: lifecycle.theme.baseFontSize
                                    font.bold: index === root.selectedIndex
                                    wrapMode: frame.textWrapMode
                                }
                                Item { Layout.fillWidth: true }
                                Text {
                                    text: modelData.subtitle
                                    color: lifecycle.theme.muted
                                    font.family: lifecycle.theme.monoFont
                                    font.pixelSize: Math.max(9, lifecycle.theme.baseFontSize - 1)
                                    elide: Text.ElideRight
                                    Layout.maximumWidth: 160
                                }
                            }

                            MouseArea {
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onEntered: root.selectedIndex = index
                                onClicked: {
                                    root.selectedIndex = index
                                    fullRep.runCurrent()
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
