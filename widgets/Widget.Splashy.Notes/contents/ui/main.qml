import QtQuick
import QtQuick.Layouts
import org.kde.plasma.plasmoid
import org.kde.plasma.core as PlasmaCore
import "splashy"

PlasmoidItem {
    id: root

    property bool inputFocused: false

    Plasmoid.backgroundHints: PlasmaCore.Types.NoBackground
    Plasmoid.status: root.inputFocused
        ? PlasmaCore.Types.AcceptingInputStatus
        : PlasmaCore.Types.PassiveStatus
    preferredRepresentation: fullRepresentation

    readonly property var cfg: plasmoid.configuration
    readonly property string widgetId: "Widget.Splashy.Notes"

    SplashyLifecycle {
        id: lifecycle
        widgetId: root.widgetId
        customThemePath: cfg.customThemePath
        sleepOnLock: cfg.sleepOnLock
        sleepOnFullscreen: cfg.sleepOnFullscreen
        sleepOnMaximized: cfg.sleepOnMaximized
        widgetVisible: root.visible
    }

    SplashyNotesStore {
        id: store
        filePath: cfg.notesFilePath
    }

    readonly property string promptLabel: {
        if (cfg.promptPrefix && cfg.promptPrefix.length > 0) return cfg.promptPrefix
        return lifecycle.theme.widgetAttr(root.widgetId, "promptPrefix", "lain@wired:~$")
    }

    fullRepresentation: Item {
        implicitWidth: 340
        implicitHeight: 180

        SplashyFrame {
            id: frame
            anchors.fill: parent
            theme: lifecycle.theme
            widgetId: root.widgetId
            defaultTitle: "wired::notes"
            defaultFooter: "todo"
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

                Repeater {
                    model: store.notes
                    RowLayout {
                        required property var modelData
                        required property int index
                        visible: cfg.showCompleted || !modelData.done
                        Layout.fillWidth: true
                        spacing: 6

                        Text {
                            text: modelData.done ? "[x]" : "[ ]"
                            color: modelData.done ? lifecycle.theme.muted : lifecycle.theme.accent
                            font.family: lifecycle.theme.monoFont
                            font.pixelSize: lifecycle.theme.baseFontSize
                            MouseArea {
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                onClicked: store.toggleNote(index)
                            }
                        }

                        Text {
                            Layout.fillWidth: true
                            text: modelData.text
                            color: modelData.done ? lifecycle.theme.muted : lifecycle.theme.text
                            font.family: lifecycle.theme.monoFont
                            font.pixelSize: lifecycle.theme.baseFontSize
                            font.strikeout: Boolean(modelData.done)
                            wrapMode: frame.textWrapMode
                            MouseArea {
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                onClicked: store.toggleNote(index)
                            }
                        }

                        Text {
                            text: "×"
                            color: lifecycle.theme.muted
                            font.family: lifecycle.theme.monoFont
                            font.pixelSize: lifecycle.theme.baseFontSize + 1
                            MouseArea {
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                onClicked: store.removeNote(index)
                            }
                        }
                    }
                }

                Text {
                    visible: store.notes.length === 0
                    text: lifecycle.theme.tr.notes_empty_hint || "no notes yet — click below to type, press Enter to add"
                    color: lifecycle.theme.muted
                    font.family: lifecycle.theme.monoFont
                    font.pixelSize: Math.max(9, lifecycle.theme.baseFontSize - 1)
                    wrapMode: frame.textWrapMode
                }

                // Proven click-to-type terminal prompt
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 6

                    Text {
                        text: root.promptLabel
                        color: noteInput.activeFocus ? lifecycle.theme.accent : lifecycle.theme.muted
                        font.family: lifecycle.theme.monoFont
                        font.pixelSize: lifecycle.theme.baseFontSize
                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.IBeamCursor
                            onClicked: noteInput.forceActiveFocus()
                        }
                    }

                    TextInput {
                        id: noteInput
                        Layout.fillWidth: true
                        color: lifecycle.theme.text
                        selectionColor: lifecycle.theme.surface
                        selectedTextColor: lifecycle.theme.accent
                        font.family: lifecycle.theme.monoFont
                        font.pixelSize: lifecycle.theme.baseFontSize
                        clip: true

                        onActiveFocusChanged: root.inputFocused = activeFocus

                        onAccepted: {
                            if (text.trim().length > 0) {
                                store.addNote(text)
                                text = ""
                            }
                        }

                        Keys.onEscapePressed: event => {
                            text = ""
                            focus = false
                            event.accepted = true
                        }

                        Text {
                            anchors.fill: parent
                            visible: noteInput.text.length === 0 && !noteInput.activeFocus
                            text: lifecycle.theme.tr.notes_placeholder || "new task..."
                            color: lifecycle.theme.withAlpha(lifecycle.theme.muted, 0.55)
                            font: noteInput.font
                        }
                    }

                    Text {
                        visible: store.notes.some(n => n.done)
                        text: lifecycle.theme.tr.notes_clear_done || "[clear]"
                        color: lifecycle.theme.muted
                        font.family: lifecycle.theme.monoFont
                        font.pixelSize: Math.max(9, lifecycle.theme.baseFontSize - 1)
                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: store.clearDone()
                        }
                    }
                }
            }
        }
    }
}
