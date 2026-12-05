import QtQuick
import org.kde.plasma.configuration

ConfigModel {
    ConfigCategory {
        name: Qt.locale().name.startsWith("tr") ? "Sanal Masaüstleri" : "Workspaces"
        icon: "virtual-desktops"
        source: "configGeneral.qml"
    }
}
