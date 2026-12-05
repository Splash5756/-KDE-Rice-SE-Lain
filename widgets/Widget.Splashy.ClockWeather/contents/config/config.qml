import QtQuick
import org.kde.plasma.configuration

ConfigModel {
    ConfigCategory {
        name: Qt.locale().name.startsWith("tr") ? "Saat & WeatherAPI.so" : "Clock & WeatherAPI.so"
        icon: "preferences-system-time"
        source: "configGeneral.qml"
    }
    ConfigCategory {
        name: Qt.locale().name.startsWith("tr") ? "Tema & Performans" : "Theme & Performance"
        icon: "preferences-desktop-theme"
        source: "configTheme.qml"
    }
}
