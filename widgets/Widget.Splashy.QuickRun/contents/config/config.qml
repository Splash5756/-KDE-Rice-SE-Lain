import QtQuick
import org.kde.plasma.configuration

ConfigModel {
    ConfigCategory {
        name: "QuickRun Ayarları"
        icon: "system-run"
        source: "configGeneral.qml"
    }
    ConfigCategory {
        name: "Tema & Performans"
        icon: "preferences-desktop-theme"
        source: "configTheme.qml"
    }
}
