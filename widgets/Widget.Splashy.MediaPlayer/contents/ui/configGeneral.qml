import QtQuick
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami

Kirigami.FormLayout {
    property alias cfg_coverMode: coverCombo.currentValue
    property alias cfg_showProgress: progCheck.checked
    property alias cfg_hideWhenIdle: hideCheck.checked

    QQC2.ComboBox {
        id: coverCombo
        Kirigami.FormData.label: "Albüm Kapağı:"
        textRole: "text"
        valueRole: "value"
        model: [
            { text: "Tema Tonlu / Düşük Kontrast", value: "tinted" },
            { text: "Orijinal Renkli", value: "normal" },
            { text: "Kapalı", value: "none" }
        ]
    }

    QQC2.CheckBox { id: progCheck; text: "İlerleme çubuğu ve süreyi göster" }
    QQC2.CheckBox { id: hideCheck; text: "Aktif oynatıcı yokken gizle" }
}
