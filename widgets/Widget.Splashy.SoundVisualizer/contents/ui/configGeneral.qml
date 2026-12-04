import QtQuick
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami

Kirigami.FormLayout {
    property alias cfg_visualizerStyle: styleCombo.currentValue
    property alias cfg_barCount: barsSpin.value
    property alias cfg_smoothing: smoothSlider.value
    property alias cfg_gain: gainSlider.value
    property alias cfg_sourceDevice: devField.text
    property alias cfg_hideWhenSilent: silentCheck.checked
    property alias cfg_useRampColors: rampCheck.checked

    QQC2.ComboBox {
        id: styleCombo
        Kirigami.FormData.label: "Görselleştirme Stili:"
        textRole: "text"
        valueRole: "value"
        model: [
            { text: "Tema XML Varsayılanı", value: "" },
            { text: "Dikey Çubuklar (bars)", value: "bars" },
            { text: "Simetrik Ayna (mirror)", value: "mirror" },
            { text: "Akıcı Dalga (wave)", value: "wave" },
            { text: "Retro CRT Noktalar (dots)", value: "dots" }
        ]
    }

    QQC2.SpinBox {
        id: barsSpin
        Kirigami.FormData.label: "Frekans Bandı Sayısı:"
        from: 8
        to: 96
        stepSize: 4
    }

    QQC2.Slider {
        id: smoothSlider
        Kirigami.FormData.label: "Yumuşatma (" + value.toFixed(2) + "):"
        from: 0.0
        to: 0.92
        stepSize: 0.05
    }

    QQC2.Slider {
        id: gainSlider
        Kirigami.FormData.label: "Hassasiyet / Kazanç (" + value.toFixed(1) + "x):"
        from: 0.4
        to: 5.0
        stepSize: 0.2
    }

    QQC2.TextField {
        id: devField
        Kirigami.FormData.label: "Ses Kaynağı:"
        placeholderText: "@DEFAULT_MONITOR@"
    }

    QQC2.CheckBox { id: rampCheck; text: "Tema palet şeridi (gradient) renklerini kullan" }
    QQC2.CheckBox { id: silentCheck; text: "Sessizken gizle" }
}
