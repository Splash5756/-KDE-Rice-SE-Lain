import QtQuick
import org.kde.plasma.configuration

ConfigModel {
    ConfigCategory {
        name: "Metrikler & Mod"
        icon: "utilities-system-monitor"
        source: "configGeneral.qml"
    }
    ConfigCategory {
        name: "Tema & Performans"
        icon: "preferences-desktop-theme"
        source: "configTheme.qml"
    }
}
