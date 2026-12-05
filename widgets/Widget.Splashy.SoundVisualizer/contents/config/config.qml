import QtQuick
import org.kde.plasma.configuration

ConfigModel {
    ConfigCategory {
        name: Qt.locale().name.startsWith("tr") ? "Ses & Spektrum" : "Audio & Spectrum"
        icon: "audio-volume-high"
        source: "configGeneral.qml"
    }
    ConfigCategory {
        name: Qt.locale().name.startsWith("tr") ? "Tema & Performans" : "Theme & Performance"
        icon: "preferences-desktop-theme"
        source: "configTheme.qml"
    }
}
