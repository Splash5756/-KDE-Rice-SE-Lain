import QtQuick
import org.kde.plasma.configuration

ConfigModel {
    ConfigCategory {
        name: Qt.locale().name.startsWith("tr") ? "Uygulama Adası" : "Apps Island"
        icon: "start-here-kde"
        source: "configGeneral.qml"
    }
}
