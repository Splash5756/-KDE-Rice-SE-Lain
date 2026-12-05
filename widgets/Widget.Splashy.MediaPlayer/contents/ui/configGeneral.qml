import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import "splashy"

SplashyConfigPage {
    id: cfgScrollRoot

    SplashyThemeEngine { id: splashyTheme }
    readonly property var tr: splashyTheme.tr

    property alias cfg_coverMode: coverCombo.currentValue
    property alias cfg_showProgress: progCheck.checked
    property alias cfg_hideWhenIdle: hideCheck.checked
    property alias cfg_hideWhenPaused: hidePausedCheck.checked

    QQC2.ComboBox {
            id: coverCombo
            Layout.fillWidth: true
            Kirigami.FormData.label: tr.cfg_media_cover || "Album Art:"
            textRole: "text"
            valueRole: "value"
            model: [
                { text: tr.cfg_media_tinted || "Theme-Tinted / Low Contrast", value: "tinted" },
                { text: tr.cfg_media_normal || "Original Colors", value: "normal" },
                { text: tr.cfg_media_none || "Hidden", value: "none" }
            ]
        }

        QQC2.CheckBox { id: progCheck; Layout.fillWidth: true; text: tr.cfg_media_progress || "Show progress bar and duration" }
        QQC2.CheckBox { id: hideCheck; Layout.fillWidth: true; text: tr.cfg_media_hide_idle || "Hide when no active player" }
        QQC2.CheckBox { id: hidePausedCheck; Layout.fillWidth: true; text: tr.cfg_media_hide_paused || "Also hide when media is paused / stopped" }
}
