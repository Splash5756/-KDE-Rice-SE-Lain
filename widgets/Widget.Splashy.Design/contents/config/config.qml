import QtQuick
import org.kde.plasma.configuration

ConfigModel {
    ConfigCategory {
        name: "Tasarım & İçerik"
        icon: "draw-freehand"
        source: "configGeneral.qml"
    }
    ConfigCategory {
        name: "Tema & Çerçeve"
        icon: "preferences-desktop-theme"
        source: "configTheme.qml"
    }
}
