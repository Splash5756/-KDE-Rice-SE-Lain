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
    property alias cfg_pollRateMs: pollSpin.value

    QQC2.TextField { id: themeField; Layout.fillWidth: true; Kirigami.FormData.label: tr.cfg_custom_theme || "Custom XML/HTML Theme:"; placeholderText: tr.cfg_custom_theme_ph || "Empty = Global ThemeManager" }
        QQC2.SpinBox { id: pollSpin; Kirigami.FormData.label: tr.cfg_sysp_poll || "Status Refresh (ms):"; from: 1000; to: 30000; stepSize: 500 }
}
