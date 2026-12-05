import QtQuick
import org.kde.plasma.configuration

ConfigModel {
    ConfigCategory {
        name: Qt.locale().name.startsWith("tr") ? "Tasarım & İçerik" : "Design & Content"
        icon: "draw-freehand"
        source: "configGeneral.qml"
    }
    ConfigCategory {
        name: Qt.locale().name.startsWith("tr") ? "Tema & Çerçeve" : "Theme & Frame"
        icon: "preferences-desktop-theme"
        source: "configTheme.qml"
    }
}
