import QtQuick
import org.kde.plasma.configuration

ConfigModel {
    ConfigCategory {
        name: Qt.locale().name.startsWith("tr") ? "Sistem Adası" : "System Island"
        icon: "preferences-system"
        source: "configGeneral.qml"
    }
}
