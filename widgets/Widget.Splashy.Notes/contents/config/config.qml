import QtQuick
import org.kde.plasma.configuration

ConfigModel {
    ConfigCategory {
        name: "Not Ayarları"
        icon: "knotes"
        source: "configGeneral.qml"
    }
    ConfigCategory {
        name: "Tema & Performans"
        icon: "preferences-desktop-theme"
        source: "configTheme.qml"
    }
}
