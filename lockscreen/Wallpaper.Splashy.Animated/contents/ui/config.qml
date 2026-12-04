import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import QtQuick.Dialogs
import org.kde.kirigami as Kirigami

Kirigami.FormLayout {
    property alias cfg_mediaPath: pathField.text
    property alias cfg_fillMode: fillCombo.currentValue
    property alias cfg_bgColor: bgField.text
    property alias cfg_playbackSpeed: speedSlider.value
    property alias cfg_dimOpacity: dimSlider.value

    RowLayout {
        Kirigami.FormData.label: "GIF / Görsel Dosyası:"
        QQC2.TextField {
            id: pathField
            Layout.preferredWidth: 260
            placeholderText: "Boş = Varsayılan Lain 4K Kilit Ekranı GIF'i"
        }
        QQC2.Button {
            text: "Gözat..."
            onClicked: fileDlg.open()
        }
        QQC2.ToolButton {
            icon.name: "edit-clear"
            onClicked: pathField.text = ""
        }
    }

    QQC2.ComboBox {
        id: fillCombo
        Kirigami.FormData.label: "Ölçekleme:"
        textRole: "text"
        valueRole: "value"
        model: [
            { text: "Ekranı Doldur (Kırp)", value: "crop" },
            { text: "Oranı Koru (Sığdır)", value: "fit" },
            { text: "Esneme (Stretch)", value: "stretch" }
        ]
    }

    QQC2.Slider {
        id: speedSlider
        Kirigami.FormData.label: "Oynatma Hızı (" + value.toFixed(1) + "x):"
        from: 0.2
        to: 2.5
        stepSize: 0.1
    }

    QQC2.Slider {
        id: dimSlider
        Kirigami.FormData.label: "Karartma (" + Math.round(value * 100) + "%):"
        from: 0.0
        to: 0.7
        stepSize: 0.05
    }

    QQC2.TextField {
        id: bgField
        Kirigami.FormData.label: "Arka Plan Rengi:"
        placeholderText: "#050408"
    }

    FileDialog {
        id: fileDlg
        title: "Hareketli Duvar Kağıdı (GIF/WebP) Seç"
        nameFilters: ["Animasyon & Görsel (*.gif *.webp *.png *.jpg)", "Tüm Dosyalar (*)"]
        onAccepted: {
            const s = selectedFile.toString()
            pathField.text = s.startsWith("file://") ? s.substring(7) : s
        }
    }
}
