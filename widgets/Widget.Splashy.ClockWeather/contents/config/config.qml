import QtQuick
import org.kde.plasma.configuration

ConfigModel {
    ConfigCategory {
        name: "Saat & WeatherAPI.so"
        icon: "preferences-system-time"
        source: "configGeneral.qml"
    }
    ConfigCategory {
        name: "Tema & Performans"
        icon: "preferences-desktop-theme"
        source: "configTheme.qml"
    }
}
