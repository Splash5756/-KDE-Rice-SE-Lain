import QtQuick
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami

Kirigami.FormLayout {
    property alias cfg_customThemePath: themeField.text
    property alias cfg_pollRateMs: pollSpin.value

    QQC2.TextField { id: themeField; Kirigami.FormData.label: "Özel XML Tema:"; placeholderText: "Boş = Global ThemeManager" }
    QQC2.SpinBox { id: pollSpin; Kirigami.FormData.label: "Durum Güncelleme (ms):"; from: 1000; to: 30000; stepSize: 500 }
}
