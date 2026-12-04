import QtQuick
import QtQuick.Layouts
import org.kde.plasma.plasmoid
import org.kde.plasma.core as PlasmaCore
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

    SplashyQuickRun {
        id: runner
        terminalCommand: cfg.terminalCommand
    }

    readonly property string promptLabel: {
        if (cfg.promptPrefix && cfg.promptPrefix.length > 0) return cfg.promptPrefix
        return lifecycle.theme.widgetAttr(root.widgetId, "promptPrefix", "lain@wired:~$")
    }

    Connections {
        target: Plasmoid
        function onActivated() {
            root.focusCounter = root.focusCounter + 1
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
            defaultFooter: root.inputFocused ? "enter :: çalıştır" : "tıkla / kısayol"
            titleOverride: cfg.titleOverride
            footerOverride: cfg.footerOverride
            frameStyleOverride: cfg.frameStyleOverride
            overflowModeOverride: cfg.overflowModeOverride
            cornerRadiusOverride: cfg.cornerRadiusOverride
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
                            text: root.statusToast.length > 0 ? root.statusToast : "komut veya uygulama..."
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
