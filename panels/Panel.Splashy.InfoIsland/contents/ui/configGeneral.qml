import QtQuick
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami

Kirigami.FormLayout {
    property alias cfg_customThemePath: themeField.text
    property alias cfg_showClock: clockCheck.checked
    property alias cfg_clockFormat: fmtField.text
    property alias cfg_showWeather: wCheck.checked
    property alias cfg_weatherPluginPath: soField.text
    property alias cfg_weatherLocation: locField.text
    property alias cfg_showNotifications: nCheck.checked

    QQC2.TextField { id: themeField; Kirigami.FormData.label: "Özel XML Tema:"; placeholderText: "Boş = Global ThemeManager" }
    QQC2.CheckBox { id: clockCheck; text: "Saat & Tarih göster" }
    QQC2.TextField { id: fmtField; Kirigami.FormData.label: "Saat/Tarih Formatı:"; enabled: clockCheck.checked }
    QQC2.CheckBox { id: wCheck; text: "Hava durumunu göster" }
    QQC2.TextField { id: locField; Kirigami.FormData.label: "Şehir:"; enabled: wCheck.checked }
    QQC2.TextField { id: soField; Kirigami.FormData.label: "WeatherAPI.so:"; placeholderText: "Boş = Varsayılan"; enabled: wCheck.checked }
    QQC2.CheckBox { id: nCheck; text: "Bildirim göstergesini göster" }
}
