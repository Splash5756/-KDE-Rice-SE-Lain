import QtQuick
import org.kde.plasma.configuration

ConfigModel {
    ConfigCategory {
        name: Qt.locale().name.startsWith("tr") ? "Metrikler & Mod" : "Metrics & Mode"
        icon: "utilities-system-monitor"
        source: "configGeneral.qml"
    }
    ConfigCategory {
        name: Qt.locale().name.startsWith("tr") ? "Tema & Performans" : "Theme & Performance"
        icon: "preferences-desktop-theme"
        source: "configTheme.qml"
    }
}
