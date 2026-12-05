import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import QtQuick.Dialogs
import org.kde.kirigami as Kirigami

// Responsive Plasma 6 config page for theme override, poll rate, sleep, and hitbox/border fine-tuning.
SplashyConfigPage {
    id: root

    SplashyThemeEngine { id: splashyTheme }
    readonly property var tr: splashyTheme.tr

    property alias cfg_customThemePath: themePathField.text
    property alias cfg_pollRateMs: pollRateSpin.value
    property alias cfg_sleepOnLock: sleepLockCheck.checked
    property alias cfg_sleepOnFullscreen: sleepFsCheck.checked
    property alias cfg_sleepOnMaximized: sleepMaxCheck.checked
    property alias cfg_titleOverride: titleField.text
    property alias cfg_footerOverride: footerField.text
    property alias cfg_frameStyleOverride: frameStyleCombo.currentValue
    property alias cfg_overflowModeOverride: overflowCombo.currentValue
    property alias cfg_cornerRadiusOverride: radiusSpin.value
    property alias cfg_borderWidthOverride: borderWidthSpin.value
    property alias cfg_paddingOverride: paddingSpin.value
    property alias cfg_cornerLengthOverride: cornerLenSpin.value
    property alias cfg_cornerThicknessOverride: cornerThickSpin.value
    property alias cfg_insetXOverride: insetXSpin.value
    property alias cfg_insetYOverride: insetYSpin.value
    property alias cfg_offsetXOverride: offsetXSpin.value
    property alias cfg_offsetYOverride: offsetYSpin.value

    property int minPollMs: 250
    property int maxPollMs: 60000
    property int pollStepMs: 250
    property bool showPollRate: true

    RowLayout {
        Kirigami.FormData.label: tr.cfg_custom_theme || "Custom XML/HTML Theme:"
            Layout.fillWidth: true
            QQC2.TextField {
                id: themePathField
                Layout.fillWidth: true
                placeholderText: tr.cfg_custom_theme_ph || "Empty = Global ThemeManager"
            }
            QQC2.Button {
                text: tr.common_browse || "Browse..."
                onClicked: fileDlg.open()
            }
            QQC2.ToolButton {
                icon.name: "edit-clear"
                onClicked: themePathField.text = ""
            }
        }

        QQC2.SpinBox {
            id: pollRateSpin
            visible: root.showPollRate
            Kirigami.FormData.label: tr.cfg_poll_rate || "Update Interval (ms):"
            from: root.minPollMs
            to: root.maxPollMs
            stepSize: root.pollStepMs
            editable: true
        }

        QQC2.CheckBox {
            id: sleepLockCheck
            Kirigami.FormData.label: tr.cfg_power_sleep || "Power / Sleep:"
            Layout.fillWidth: true
            text: tr.cfg_sleep_lock || "Sleep on lock screen"
        }

        QQC2.CheckBox {
            id: sleepFsCheck
            Layout.fillWidth: true
            text: tr.cfg_sleep_fs || "Sleep when fullscreen window is active (trim memory)"
        }

        QQC2.CheckBox {
            id: sleepMaxCheck
            Layout.fillWidth: true
            text: tr.cfg_sleep_max || "Sleep when maximized window is active (trim memory)"
        }

        Kirigami.Separator {
            Kirigami.FormData.isSection: true
            Kirigami.FormData.label: tr.cfg_frame_section || "Frame & Overflow Overrides"
        }

        QQC2.ComboBox {
            id: frameStyleCombo
            Kirigami.FormData.label: tr.cfg_frame_style || "Frame Style:"
            Layout.fillWidth: true
            textRole: "text"
            valueRole: "value"
            model: [
                { text: tr.common_theme_default || "Theme Default", value: "" },
                { text: tr.cfg_frame_box || "Box (box)", value: "box" },
                { text: tr.cfg_frame_brackets || "Corner Brackets (brackets)", value: "brackets" },
                { text: tr.cfg_frame_none || "Frameless (none)", value: "none" }
            ]
        }

        QQC2.ComboBox {
            id: overflowCombo
            Kirigami.FormData.label: tr.cfg_overflow_label || "Text / Frame Overflow:"
            Layout.fillWidth: true
            textRole: "text"
            valueRole: "value"
            model: [
                { text: tr.common_theme_default || "Theme Default", value: "" },
                { text: tr.cfg_overflow_expand || "Expand Frame (expand)", value: "expand" },
                { text: tr.cfg_overflow_fit || "Match Hitbox Strictly (fit)", value: "fit" },
                { text: tr.cfg_overflow_wrap || "Wrap Inside (wrap)", value: "wrap" },
                { text: tr.cfg_overflow_overflow || "Allow Overflow (overflow)", value: "overflow" }
            ]
        }

        QQC2.TextField {
            id: titleField
            Layout.fillWidth: true
            Kirigami.FormData.label: tr.cfg_title_override || "Title (override):"
            placeholderText: tr.cfg_empty_theme_xml || "Empty = Theme XML"
        }

        QQC2.TextField {
            id: footerField
            Layout.fillWidth: true
            Kirigami.FormData.label: tr.cfg_footer_override || "Footer (override):"
            placeholderText: tr.cfg_empty_theme_xml || "Empty = Theme XML"
        }

        Kirigami.Separator {
            Kirigami.FormData.isSection: true
            Kirigami.FormData.label: tr.cfg_hitbox_section || "Hitbox & Border Fine-Tuning"
        }

        SplashyScrollBox {
            maxBoxHeight: 200
            spacing: 6

            RowLayout {
                Layout.fillWidth: true
                QQC2.Label { Layout.fillWidth: true; text: tr.cfg_corner_radius || "Corner Radius (-1 = Theme):"; elide: Text.ElideRight }
                QQC2.SpinBox { id: radiusSpin; from: -1; to: 32 }
            }

            RowLayout {
                Layout.fillWidth: true
                QQC2.Label { Layout.fillWidth: true; text: tr.cfg_border_width || "Border Width (-1 = Theme):"; elide: Text.ElideRight }
                QQC2.SpinBox { id: borderWidthSpin; from: -1; to: 6 }
            }

            RowLayout {
                Layout.fillWidth: true
                QQC2.Label { Layout.fillWidth: true; text: tr.cfg_padding_ov || "Inner Padding (-1 = Theme):"; elide: Text.ElideRight }
                QQC2.SpinBox { id: paddingSpin; from: -1; to: 40 }
            }

            RowLayout {
                Layout.fillWidth: true
                QQC2.Label { Layout.fillWidth: true; text: tr.cfg_corner_len_ov || "Corner Length (-1 = Theme):"; elide: Text.ElideRight }
                QQC2.SpinBox { id: cornerLenSpin; from: -1; to: 48 }
            }

            RowLayout {
                Layout.fillWidth: true
                QQC2.Label { Layout.fillWidth: true; text: tr.cfg_corner_thick_ov || "Corner Thickness (-1 = Theme):"; elide: Text.ElideRight }
                QQC2.SpinBox { id: cornerThickSpin; from: -1; to: 8 }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 6
                QQC2.Label { Layout.fillWidth: true; text: tr.cfg_inset_xy || "Frame Inset X / Y (px):"; elide: Text.ElideRight }
                QQC2.SpinBox { id: insetXSpin; from: 0; to: 48; editable: true }
                QQC2.SpinBox { id: insetYSpin; from: 0; to: 48; editable: true }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 6
                QQC2.Label { Layout.fillWidth: true; text: tr.cfg_offset_xy || "Frame Offset X / Y (px):"; elide: Text.ElideRight }
                QQC2.SpinBox { id: offsetXSpin; from: -48; to: 48; editable: true }
                QQC2.SpinBox { id: offsetYSpin; from: -48; to: 48; editable: true }
            }
        }

        FileDialog {
            id: fileDlg
            title: tr.cfg_pick_theme_title || "Select Splashy XML/HTML Theme File"
            nameFilters: [tr.cfg_theme_filter || "Splashy Theme (*.xml *.html)", tr.common_all_files || "All Files (*)"]
            onAccepted: {
                const urlStr = selectedFile.toString()
                themePathField.text = urlStr.startsWith("file://") ? urlStr.substring(7) : urlStr
            }
        }
}
