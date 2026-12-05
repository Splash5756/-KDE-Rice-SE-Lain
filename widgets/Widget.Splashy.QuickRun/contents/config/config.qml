import QtQuick
import org.kde.plasma.configuration

ConfigModel {
    ConfigCategory {
        name: Qt.locale().name.startsWith("tr") ? "QuickRun Ayarları" : "QuickRun Settings"
        icon: "system-run"
        source: "configGeneral.qml"
    }
    ConfigCategory {
        name: Qt.locale().name.startsWith("tr") ? "Tema & Performans" : "Theme & Performance"
        icon: "preferences-desktop-theme"
        source: "configTheme.qml"
    }
}
