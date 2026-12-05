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
    property alias cfg_showClock: clockCheck.checked
    property alias cfg_clockFormat: fmtField.text
    property alias cfg_showWeather: wCheck.checked
    property alias cfg_weatherPluginPath: soField.text
    property alias cfg_weatherLocation: locField.text
    property alias cfg_showNotifications: nCheck.checked

    QQC2.TextField { id: themeField; Layout.fillWidth: true; Kirigami.FormData.label: tr.cfg_custom_theme || "Custom XML/HTML Theme:"; placeholderText: tr.cfg_custom_theme_ph || "Empty = Global ThemeManager" }
        QQC2.CheckBox { id: clockCheck; Layout.fillWidth: true; text: tr.cfg_info_show_clock || "Show clock & date" }
        QQC2.TextField { id: fmtField; Layout.fillWidth: true; Kirigami.FormData.label: tr.cfg_info_clock_fmt || "Clock/Date Format:"; enabled: clockCheck.checked }
        QQC2.CheckBox { id: wCheck; Layout.fillWidth: true; text: tr.cfg_cw_show_weather || "Show weather" }
        QQC2.TextField { id: locField; Layout.fillWidth: true; Kirigami.FormData.label: tr.cfg_cw_city || "City:"; enabled: wCheck.checked }
        QQC2.TextField { id: soField; Layout.fillWidth: true; Kirigami.FormData.label: "WeatherAPI.so:"; placeholderText: tr.cfg_info_default_ph || "Empty = Default"; enabled: wCheck.checked }
        QQC2.CheckBox { id: nCheck; Layout.fillWidth: true; text: tr.cfg_info_show_notif || "Show notification indicator" }
}
