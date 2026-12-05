import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import QtQuick.Dialogs
import org.kde.kirigami as Kirigami
import "splashy"

SplashyConfigPage {
    id: cfgScrollRoot

    SplashyThemeEngine { id: splashyTheme }
    readonly property var tr: splashyTheme.tr

    property alias cfg_designMode: modeCombo.currentValue
    property alias cfg_contentText: contentArea.text
    property alias cfg_externalFilePath: extFileField.text
    property alias cfg_alignment: alignCombo.currentValue
    property alias cfg_fontSizeOverride: fontSpin.value
    property alias cfg_useSerifFont: serifCheck.checked
    property alias cfg_lineOrientation: lineOrientCombo.currentValue
    property alias cfg_lineStyle: lineStyleCombo.currentValue
    property alias cfg_lineThickness: lineThickSpin.value
    property alias cfg_lineColorToken: lineColorField.text
    property alias cfg_lineLabel: lineLabelField.text
    property alias cfg_swatchWidth: swWSpin.value
    property alias cfg_swatchHeight: swHSpin.value
    property alias cfg_swatchSpacing: swSSpin.value
    property alias cfg_widgetOpacity: opacitySlider.value
    property alias cfg_rotationAngle: rotSpin.value
    property alias cfg_animationType: animCombo.currentValue
    property alias cfg_animationSpeed: animSpeedSlider.value
    property alias cfg_cursorChar: cursorField.text

    readonly property var presets: [
        {
            name: tr.cfg_des_preset_logo || "Lain — Original Series Logo (SVG, Theme-Colored)",
            mode: 1, align: 0, anim: 0,
            extFile: "~/.local/share/splashy/assets/lain-logo.svg",
            text: ""
        },
        {
            name: tr.cfg_des_preset_full || "Lain — Text Header (serial experiments + line + lain)",
            mode: 0, align: 0, anim: 0, fontSize: 16, serif: false,
            text: '<div style="font-family:{{monoFont}}; font-size:18px; letter-spacing:2px; color:{{text}};">&nbsp;serial experiments</div><div style="font-size:4px; line-height:4px;">&nbsp;</div><hr style="color:{{borderStrong}};"/><div style="font-family:{{serifFont}}; font-size:78px; color:{{text}};">lain</div>'
        },
        {
            name: tr.cfg_des_preset_top || "Lain — Top Label (serial experiments)",
            mode: 0, align: 0, anim: 0, fontSize: 18, serif: false,
            text: '<span style="font-family:{{monoFont}}; font-size:18px; letter-spacing:2px; color:{{text}};">serial experiments</span>'
        },
        {
            name: tr.cfg_des_preset_serif || "Lain — Large Serif Wordmark (lain)",
            mode: 0, align: 0, anim: 0, fontSize: 78, serif: true,
            text: '<span style="font-family:{{serifFont}}; font-size:78px; color:{{text}};">lain</span>'
        },
        {
            name: tr.cfg_des_preset_term || "Lain — Terminal Header (lain@wired:~$ fastfetch)",
            mode: 0, align: 0, anim: 0, fontSize: 12, serif: false,
            text: '<div style="font-family:{{monoFont}}; font-size:13px;"><span style="color:{{muted}};">lain@wired:~$</span> <span style="color:{{text}};">fastfetch</span></div><div style="font-family:{{monoFont}}; font-size:12px; font-weight:bold; color:{{textSecondary}}; margin-top:4px;">lain@wired</div><hr style="color:{{border}};"/>'
        },
        {
            name: tr.cfg_des_preset_prompt || "Lain — Bottom Prompt (lain@wired:~$ _)",
            mode: 0, align: 0, anim: 1, cursor: "_", fontSize: 13, serif: false,
            text: '<span style="font-family:{{monoFont}}; font-size:13px; color:{{muted}};">lain@wired:~$</span> {{cursor}}'
        },
        {
            name: tr.cfg_des_preset_line || "Lain — Thin Horizontal Divider",
            mode: 2, anim: 0, lineOrient: 0, lineStyle: 0, lineThick: 1, lineColor: "borderStrong", lineLabel: ""
        },
        {
            name: tr.cfg_des_preset_swatch || "Lain — 7-Color Palette Swatch",
            mode: 3, anim: 0, swW: 22, swH: 8, swS: 4
        },
        {
            name: tr.cfg_des_preset_rich || "Example — Multi-Color Label ([accent] / [#hex])",
            mode: 0, align: 0, anim: 0, fontSize: 13, serif: false,
            text: '[muted]lain@wired:~$[/] [accent]connected[/] · [#e07a9a]layer 07[/]'
        },
        {
            name: tr.cfg_des_preset_svg || "Example — Wired SVG Crosshair",
            mode: 1, anim: 2,
            text: '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 240 80"><line x1="0" y1="40" x2="90" y2="40" stroke="{{borderStrong}}" stroke-width="1.5"/><circle cx="120" cy="40" r="18" fill="none" stroke="{{accent}}" stroke-width="1.5"/><circle cx="120" cy="40" r="3" fill="{{text}}"/><line x1="150" y1="40" x2="240" y2="40" stroke="{{borderStrong}}" stroke-width="1.5"/></svg>'
        }
    ]

    function applyPreset(idx) {
        if (idx < 0 || idx >= presets.length) return
        const p = presets[idx]
        modeCombo.currentIndex = p.mode
        extFileField.text = p.extFile !== undefined ? p.extFile : ""
        if (p.text !== undefined) contentArea.text = p.text
        if (p.align !== undefined) alignCombo.currentIndex = p.align
        if (p.anim !== undefined) animCombo.currentIndex = p.anim
        if (p.cursor !== undefined) cursorField.text = p.cursor
        if (p.fontSize !== undefined) fontSpin.value = p.fontSize
        if (p.serif !== undefined) serifCheck.checked = p.serif
        if (p.lineOrient !== undefined) lineOrientCombo.currentIndex = p.lineOrient
        if (p.lineStyle !== undefined) lineStyleCombo.currentIndex = p.lineStyle
        if (p.lineThick !== undefined) lineThickSpin.value = p.lineThick
        if (p.lineColor !== undefined) lineColorField.text = p.lineColor
        if (p.lineLabel !== undefined) lineLabelField.text = p.lineLabel
        if (p.swW !== undefined) swWSpin.value = p.swW
        if (p.swH !== undefined) swHSpin.value = p.swH
        if (p.swS !== undefined) swSSpin.value = p.swS
    }

    RowLayout {
        Kirigami.FormData.label: tr.cfg_des_preset || "Preset:"
            Layout.fillWidth: true
            QQC2.ComboBox {
                id: presetCombo
                Layout.fillWidth: true
                textRole: "name"
                model: presets
            }
            QQC2.Button {
                text: tr.common_apply || "Apply"
                onClicked: applyPreset(presetCombo.currentIndex)
            }
        }

        QQC2.ComboBox {
            id: modeCombo
            Layout.fillWidth: true
            Kirigami.FormData.label: tr.cfg_des_mode || "Design Mode:"
            textRole: "text"
            valueRole: "value"
            model: [
                { text: tr.cfg_des_mode_html || "Multi-Color Label / HTML", value: "html" },
                { text: tr.cfg_des_mode_svg || "SVG / XML Drawing", value: "svg" },
                { text: tr.cfg_des_mode_line || "Line / Divider", value: "line" },
                { text: tr.cfg_des_mode_swatch || "Theme Palette Swatch", value: "swatch" }
            ]
        }

        RowLayout {
            visible: modeCombo.currentValue === "html" || modeCombo.currentValue === "svg"
            Layout.fillWidth: true
            Kirigami.FormData.label: tr.cfg_des_ext_file || "External HTML/XML/SVG:"
            QQC2.TextField {
                id: extFileField
                Layout.fillWidth: true
                placeholderText: tr.cfg_des_ext_ph || "Empty = Use inline content below"
            }
            QQC2.Button {
                text: tr.cfg_des_file_btn || "File..."
                onClicked: fileDlg.open()
            }
            QQC2.ToolButton {
                icon.name: "edit-clear"
                onClicked: extFileField.text = ""
            }
        }

        Rectangle {
            visible: modeCombo.currentValue === "html" || modeCombo.currentValue === "svg"
            Kirigami.FormData.label: modeCombo.currentValue === "svg" ? (tr.cfg_des_svg_code || "SVG / XML Code:") : (tr.cfg_des_html_code || "HTML / Rich Text:")
            Layout.fillWidth: true
            implicitWidth: 320
            implicitHeight: 124
            Layout.preferredHeight: 124
            Layout.maximumHeight: 124
            radius: 5
            color: Qt.rgba(Kirigami.Theme.backgroundColor.r, Kirigami.Theme.backgroundColor.g, Kirigami.Theme.backgroundColor.b, 0.55)
            border.width: 1
            border.color: Qt.rgba(Kirigami.Theme.textColor.r, Kirigami.Theme.textColor.g, Kirigami.Theme.textColor.b, 0.2)
            clip: true

            Flickable {
                id: codeFlick
                anchors.fill: parent
                anchors.margins: 2
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                flickableDirection: Flickable.VerticalFlick
                contentWidth: width
                contentHeight: Math.max(height, contentArea.implicitHeight + 8)

                QQC2.TextArea {
                    id: contentArea
                    width: Math.max(120, codeFlick.width - 16)
                    font.family: "monospace"
                    wrapMode: TextEdit.Wrap
                    background: null
                }

                QQC2.ScrollBar.vertical: QQC2.ScrollBar {
                    policy: codeFlick.contentHeight > codeFlick.height + 2 ? QQC2.ScrollBar.AlwaysOn : QQC2.ScrollBar.AsNeeded
                    interactive: true
                }
            }
        }

        QQC2.Label {
            visible: modeCombo.currentValue === "html" || modeCombo.currentValue === "svg"
            Layout.fillWidth: true
            text: tr.cfg_des_hint || "Tip: Use {{text}}, {{muted}}, {{accent}}, {{borderStrong}}, {{monoFont}}, {{serifFont}}, {{cursor}} tokens."
            wrapMode: Text.WordWrap
            opacity: 0.75
        }

        QQC2.ComboBox {
            id: alignCombo
            Layout.fillWidth: true
            visible: modeCombo.currentValue === "html" || modeCombo.currentValue === "svg"
            Kirigami.FormData.label: tr.cfg_cw_align || "Alignment:"
            textRole: "text"
            valueRole: "value"
            model: [
                { text: tr.common_left || "Left", value: "left" },
                { text: tr.common_center || "Center", value: "center" },
                { text: tr.common_right || "Right", value: "right" }
            ]
        }

        QQC2.SpinBox {
            id: fontSpin
            visible: modeCombo.currentValue === "html" || modeCombo.currentValue === "line"
            Kirigami.FormData.label: tr.cfg_des_font_size || "Default Font Size:"
            from: 8
            to: 120
        }

        QQC2.CheckBox {
            id: serifCheck
            Layout.fillWidth: true
            visible: modeCombo.currentValue === "html" || modeCombo.currentValue === "line"
            text: tr.cfg_des_use_serif || "Use Serif as default font"
        }

        // Line options
        QQC2.ComboBox {
            id: lineOrientCombo
            Layout.fillWidth: true
            visible: modeCombo.currentValue === "line"
            Kirigami.FormData.label: tr.cfg_des_line_orient || "Line Orientation:"
            textRole: "text"
            valueRole: "value"
            model: [
                { text: tr.cfg_des_horiz || "Horizontal", value: "horizontal" },
                { text: tr.cfg_des_vert || "Vertical", value: "vertical" }
            ]
        }

        QQC2.ComboBox {
            id: lineStyleCombo
            Layout.fillWidth: true
            visible: modeCombo.currentValue === "line"
            Kirigami.FormData.label: tr.cfg_des_line_style || "Line Style:"
            textRole: "text"
            valueRole: "value"
            model: [
                { text: tr.cfg_des_solid || "Solid", value: "solid" },
                { text: tr.cfg_des_dashed || "Dashed", value: "dashed" },
                { text: tr.cfg_des_gradient || "Faded Ends (Gradient)", value: "gradient" }
            ]
        }

        QQC2.SpinBox {
            id: lineThickSpin
            visible: modeCombo.currentValue === "line"
            Kirigami.FormData.label: tr.cfg_des_line_thick || "Line Thickness (px):"
            from: 1
            to: 16
        }

        QQC2.TextField {
            id: lineColorField
            Layout.fillWidth: true
            visible: modeCombo.currentValue === "line"
            Kirigami.FormData.label: tr.cfg_des_line_color || "Color (token or #hex):"
            placeholderText: "borderStrong / accent / text / #dad2e7"
        }

        QQC2.TextField {
            id: lineLabelField
            Layout.fillWidth: true
            visible: modeCombo.currentValue === "line"
            Kirigami.FormData.label: tr.cfg_des_line_label || "Inline Label:"
            placeholderText: tr.cfg_des_line_label_ph || "Optional (e.g. wired::07)"
        }

        // Swatch options
        RowLayout {
            visible: modeCombo.currentValue === "swatch"
            Kirigami.FormData.label: tr.cfg_des_swatch_size || "Swatch Size (W × H / Gap):"
            QQC2.SpinBox { id: swWSpin; from: 6; to: 80 }
            QQC2.SpinBox { id: swHSpin; from: 4; to: 60 }
            QQC2.SpinBox { id: swSSpin; from: 0; to: 24 }
        }

        Kirigami.Separator {
            Kirigami.FormData.isSection: true
            Kirigami.FormData.label: tr.cfg_des_anim_section || "Animation & Terminal Cursor"
        }

        QQC2.ComboBox {
            id: animCombo
            Layout.fillWidth: true
            Kirigami.FormData.label: tr.cfg_des_anim_type || "Animation:"
            textRole: "text"
            valueRole: "value"
            model: [
                { text: tr.cfg_des_anim_none || "None", value: "none" },
                { text: tr.cfg_des_anim_cursor || "Blinking Terminal Pointer (_ / █)", value: "cursor_blink" },
                { text: tr.cfg_des_anim_pulse || "Pulse (Breathing Opacity)", value: "pulse" },
                { text: tr.cfg_des_anim_flicker || "CRT Flicker", value: "flicker" },
                { text: tr.cfg_des_anim_glitch || "Wired Glitch", value: "glitch" },
                { text: tr.cfg_des_anim_scanline || "CRT Scanline Sweep", value: "scanline" },
                { text: tr.cfg_des_anim_float || "Gentle Float", value: "float" }
            ]
        }

        QQC2.Slider {
            id: animSpeedSlider
            Layout.fillWidth: true
            visible: animCombo.currentValue !== "none"
            Kirigami.FormData.label: (tr.cfg_des_anim_speed || "Animation Speed") + " (" + value.toFixed(1) + "x):"
            from: 0.2
            to: 3.0
            stepSize: 0.1
        }

        QQC2.TextField {
            id: cursorField
            Layout.fillWidth: true
            visible: animCombo.currentValue === "cursor_blink"
            Kirigami.FormData.label: tr.cfg_des_cursor_char || "Pointer Character:"
            placeholderText: "_ / █ / ▌ / |"
        }

        Kirigami.Separator {
            Kirigami.FormData.isSection: true
            Kirigami.FormData.label: tr.cfg_des_transform || "Transform & Opacity"
        }

        QQC2.Slider {
            id: opacitySlider
            Layout.fillWidth: true
            Kirigami.FormData.label: (tr.cfg_des_opacity || "Opacity") + " (" + Math.round(value * 100) + "%):"
            from: 0.1
            to: 1.0
            stepSize: 0.05
        }

        QQC2.SpinBox {
            id: rotSpin
            Kirigami.FormData.label: tr.cfg_des_rotation || "Rotation Angle (°):"
            from: 0
            to: 359
            stepSize: 15
        }

        FileDialog {
            id: fileDlg
            title: tr.cfg_des_pick_title || "Select HTML / XML / SVG Design File"
            nameFilters: [tr.cfg_des_file_filter || "Design Files (*.html *.xml *.svg)", tr.common_all_files || "All Files (*)"]
            onAccepted: {
                const s = selectedFile.toString()
                extFileField.text = s.startsWith("file://") ? s.substring(7) : s
            }
        }
}
