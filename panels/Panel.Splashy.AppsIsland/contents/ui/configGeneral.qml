import QtQuick
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami

Kirigami.FormLayout {
    property alias cfg_customThemePath: themeField.text
    property alias cfg_launcherLabel: labelField.text
    property alias cfg_showLauncherText: showTextCheck.checked
    property alias cfg_showTaskLabels: taskLblCheck.checked
    property alias cfg_iconSize: iconSpin.value

    QQC2.TextField {
        id: themeField
        Kirigami.FormData.label: "Özel XML Tema:"
        placeholderText: "Boş = Global ThemeManager"
    }
    QQC2.CheckBox { id: showTextCheck; Kirigami.FormData.label: "Başlat Butonu:"; text: "İkon yanında metin göster" }
    QQC2.TextField { id: labelField; Kirigami.FormData.label: "Başlat Metni:"; enabled: showTextCheck.checked }
    QQC2.CheckBox { id: taskLblCheck; Kirigami.FormData.label: "Görev Çubuğu:"; text: "Açık pencere başlıklarını göster" }
    QQC2.SpinBox { id: iconSpin; Kirigami.FormData.label: "İkon Boyutu (px):"; from: 16; to: 36 }
}
