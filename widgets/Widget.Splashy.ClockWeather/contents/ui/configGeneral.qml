import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import QtQuick.Dialogs
import org.kde.kirigami as Kirigami

Kirigami.FormLayout {
    property alias cfg_use24Hour: h24Check.checked
    property alias cfg_showSeconds: secCheck.checked
    property alias cfg_dateFormat: dateFmtField.text
    property alias cfg_alignment: alignCombo.currentValue
    property alias cfg_showWeather: weatherCheck.checked
    property alias cfg_weatherPluginPath: soPathField.text
    property alias cfg_weatherLocation: locField.text
    property alias cfg_weatherUseCoords: coordsCheck.checked
    property alias cfg_weatherLat: latSpin.value
    property alias cfg_weatherLon: lonSpin.value
    property alias cfg_weatherFahrenheit: fahrCheck.checked
    property alias cfg_weatherLanguage: langCombo.currentValue
    property alias cfg_weatherExtraArg: extraField.text
    property alias cfg_weatherPollMinutes: wPollSpin.value

    QQC2.CheckBox { id: h24Check; Kirigami.FormData.label: "Saat:"; text: "24 saat formatı" }
    QQC2.CheckBox { id: secCheck; text: "Saniyeyi göster" }

    QQC2.TextField {
        id: dateFmtField
        Kirigami.FormData.label: "Tarih Formatı:"
        placeholderText: "dd.MM.yyyy - ddd"
    }

    QQC2.ComboBox {
        id: alignCombo
        Kirigami.FormData.label: "Hizalama:"
        textRole: "text"
        valueRole: "value"
        model: [
            { text: "Sol", value: "left" },
            { text: "Orta", value: "center" },
            { text: "Sağ", value: "right" }
        ]
    }

    Kirigami.Separator {
        Kirigami.FormData.isSection: true
        Kirigami.FormData.label: "Hava Durumu (Pluggable WeatherAPI.so)"
    }

    QQC2.CheckBox { id: weatherCheck; text: "Hava durumunu göster" }

    RowLayout {
        Kirigami.FormData.label: "WeatherAPI.so Yolu:"
        QQC2.TextField {
            id: soPathField
            Layout.preferredWidth: 230
            placeholderText: "Boş = Varsayılan (~/.local/lib/splashy/WeatherAPI.so)"
        }
        QQC2.Button {
            text: "Seç..."
            onClicked: soDlg.open()
        }
        QQC2.ToolButton {
            icon.name: "edit-clear"
            onClicked: soPathField.text = ""
        }
    }

    QQC2.TextField {
        id: locField
        Kirigami.FormData.label: "Şehir:"
        enabled: !coordsCheck.checked
    }

    QQC2.CheckBox { id: coordsCheck; text: "Manuel enlem / boylam kullan" }

    RowLayout {
        Kirigami.FormData.label: "Koordinatlar:"
        enabled: coordsCheck.checked
        QQC2.SpinBox {
            id: latSpin
            from: -90; to: 90; editable: true
        }
        QQC2.SpinBox {
            id: lonSpin
            from: -180; to: 180; editable: true
        }
    }

    QQC2.CheckBox { id: fahrCheck; text: "Fahrenheit (°F / mph) kullan" }

    QQC2.ComboBox {
        id: langCombo
        Kirigami.FormData.label: "Dil:"
        textRole: "text"
        valueRole: "value"
        model: [
            { text: "Türkçe (tr)", value: "tr" },
            { text: "English (en)", value: "en" }
        ]
    }

    QQC2.TextField {
        id: extraField
        Kirigami.FormData.label: "Ek API Argümanı:"
        placeholderText: "Opsiyonel API key / yerel istasyon URL'si"
        Layout.preferredWidth: 230
    }

    QQC2.SpinBox {
        id: wPollSpin
        Kirigami.FormData.label: "Hava Durumu Yenileme (dk):"
        from: 1
        to: 360
    }

    FileDialog {
        id: soDlg
        title: "WeatherAPI.so Eklentisi Seç"
        nameFilters: ["Paylaşımlı Kütüphane (*.so)", "Tüm Dosyalar (*)"]
        onAccepted: {
            const s = selectedFile.toString()
            soPathField.text = s.startsWith("file://") ? s.substring(7) : s
        }
    }
}
