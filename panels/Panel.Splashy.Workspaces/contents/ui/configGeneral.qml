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
    property alias cfg_displayStyle: styleCombo.currentValue
    property alias cfg_showWindowDots: dotsCheck.checked
    property alias cfg_showAddButton: addBtnCheck.checked
    property alias cfg_hideWhenSingle: hideSingleCheck.checked
    property alias cfg_wheelSwitch: wheelCheck.checked
    property alias cfg_wrapAround: wrapCheck.checked

    QQC2.TextField {
        id: themeField
        Layout.fillWidth: true
        Kirigami.FormData.label: tr.cfg_custom_theme || "Custom XML/HTML Theme:"
        placeholderText: tr.cfg_custom_theme_ph || "Empty = Global ThemeManager"
    }

    QQC2.ComboBox {
        id: styleCombo
        Layout.fillWidth: true
        Kirigami.FormData.label: tr.cfg_ws_style || "Display Style:"
        textRole: "text"
        valueRole: "value"
        model: [
            { text: tr.cfg_ws_style_pills || "Numbered Pills (1, 2, 3)", value: "pills" },
            { text: tr.cfg_ws_style_dots || "Minimal Dots (Hyprland / Wired)", value: "dots" },
            { text: tr.cfg_ws_style_roman || "Roman Numerals (I, II, III)", value: "roman" },
            { text: tr.cfg_ws_style_names || "Desktop Names", value: "names" }
        ]
    }

    QQC2.CheckBox {
        id: dotsCheck
        Layout.fillWidth: true
        text: tr.cfg_ws_window_dots || "Show indicator dot on workspaces with open windows"
    }

    QQC2.CheckBox {
        id: addBtnCheck
        Layout.fillWidth: true
        text: tr.cfg_ws_add_btn || "Show quick '+' button to create a new virtual desktop"
    }

    QQC2.CheckBox {
        id: hideSingleCheck
        Layout.fillWidth: true
        text: tr.cfg_ws_hide_single || "Auto-hide when only 1 virtual desktop exists"
    }

    QQC2.CheckBox {
        id: wheelCheck
        Layout.fillWidth: true
        text: tr.cfg_ws_wheel || "Switch virtual desktops with mouse wheel"
    }

    QQC2.CheckBox {
        id: wrapCheck
        Layout.fillWidth: true
        enabled: wheelCheck.checked
        text: tr.cfg_ws_wrap || "Wrap around at first/last virtual desktop"
    }
}
