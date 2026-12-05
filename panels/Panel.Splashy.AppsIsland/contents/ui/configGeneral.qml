import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import "splashy"

SplashyConfigPage {
    id: cfgScrollRoot

    SplashyThemeEngine { id: splashyTheme }
    readonly property var tr: splashyTheme.tr

    property alias cfg_customThemePath: themeField.text
    property alias cfg_launcherLabel: labelField.text
    property alias cfg_showLauncherText: showTextCheck.checked
    property alias cfg_showTaskLabels: taskLblCheck.checked
    property alias cfg_iconSize: iconSpin.value

    QQC2.TextField {
            id: themeField
            Layout.fillWidth: true
            Kirigami.FormData.label: tr.cfg_custom_theme || "Custom XML/HTML Theme:"
            placeholderText: tr.cfg_custom_theme_ph || "Empty = Global ThemeManager"
        }
        QQC2.CheckBox { id: showTextCheck; Layout.fillWidth: true; Kirigami.FormData.label: tr.cfg_apps_start_btn || "Start Button:"; text: tr.cfg_apps_start_text_chk || "Show label next to icon" }
        QQC2.TextField { id: labelField; Layout.fillWidth: true; Kirigami.FormData.label: tr.cfg_apps_start_label || "Start Label:"; enabled: showTextCheck.checked }
        QQC2.CheckBox { id: taskLblCheck; Layout.fillWidth: true; Kirigami.FormData.label: tr.cfg_apps_taskbar || "Taskbar:"; text: tr.cfg_apps_task_labels || "Show open window titles" }
        QQC2.SpinBox { id: iconSpin; Kirigami.FormData.label: tr.cfg_apps_icon_size || "Icon Size (px):"; from: 16; to: 36 }
}
