import QtQuick
import org.kde.plasma.configuration

ConfigModel {
    ConfigCategory {
        name: Qt.locale().name.startsWith("tr") ? "Bilgi Adası" : "Info Island"
        icon: "notifications"
        source: "configGeneral.qml"
    }
}
