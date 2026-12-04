import QtQuick
import org.kde.plasma.configuration

ConfigModel {
    ConfigCategory {
        name: "Ses & Spektrum"
        icon: "audio-volume-high"
        source: "configGeneral.qml"
    }
    ConfigCategory {
        name: "Tema & Performans"
        icon: "preferences-desktop-theme"
        source: "configTheme.qml"
    }
}
