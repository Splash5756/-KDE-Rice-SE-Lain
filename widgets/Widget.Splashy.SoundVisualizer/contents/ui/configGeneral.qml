import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import "splashy"

SplashyConfigPage {
    id: cfgScrollRoot

    SplashyThemeEngine { id: splashyTheme }
    readonly property var tr: splashyTheme.tr

    property alias cfg_visualizerStyle: styleCombo.currentValue
    property alias cfg_barCount: barsSpin.value
    property alias cfg_smoothing: smoothSlider.value
    property alias cfg_gain: gainSlider.value
    property alias cfg_sourceDevice: devField.text
    property alias cfg_hideWhenSilent: silentCheck.checked
    property alias cfg_keepVisibleWithMedia: keepMediaCheck.checked
    property alias cfg_useRampColors: rampCheck.checked

    QQC2.ComboBox {
            id: styleCombo
            Layout.fillWidth: true
            Kirigami.FormData.label: tr.cfg_vis_style || "Visualizer Style:"
            textRole: "text"
            valueRole: "value"
            model: [
                { text: tr.cfg_vis_theme_def || "Theme XML Default", value: "" },
                { text: tr.cfg_vis_bars || "Vertical Bars (bars)", value: "bars" },
                { text: tr.cfg_vis_mirror || "Symmetric Mirror (mirror)", value: "mirror" },
                { text: tr.cfg_vis_wave || "Smooth Wave (wave)", value: "wave" },
                { text: tr.cfg_vis_dots || "Retro CRT Dots (dots)", value: "dots" }
            ]
        }

        QQC2.SpinBox {
            id: barsSpin
            Kirigami.FormData.label: tr.cfg_vis_bands || "Frequency Bands:"
            from: 8
            to: 96
            stepSize: 4
        }

        QQC2.Slider {
            id: smoothSlider
            Layout.fillWidth: true
            Kirigami.FormData.label: (tr.cfg_vis_smooth || "Smoothing") + " (" + value.toFixed(2) + "):"
            from: 0.0
            to: 0.92
            stepSize: 0.05
        }

        QQC2.Slider {
            id: gainSlider
            Layout.fillWidth: true
            Kirigami.FormData.label: (tr.cfg_vis_gain || "Sensitivity / Gain") + " (" + value.toFixed(1) + "x):"
            from: 0.4
            to: 5.0
            stepSize: 0.2
        }

        QQC2.TextField {
            id: devField
            Layout.fillWidth: true
            Kirigami.FormData.label: tr.cfg_vis_source || "Audio Source:"
            placeholderText: "@DEFAULT_MONITOR@"
        }

        QQC2.CheckBox { id: rampCheck; Layout.fillWidth: true; text: tr.cfg_vis_ramp || "Use theme palette ramp colors" }
        QQC2.CheckBox { id: silentCheck; Layout.fillWidth: true; text: tr.cfg_vis_hide_silent || "Hide when silent" }
        QQC2.CheckBox {
            id: keepMediaCheck
            Layout.fillWidth: true
            enabled: silentCheck.checked
            text: tr.cfg_vis_keep_media || "Keep visible while a media player is open (even if paused/silent)"
        }
}
