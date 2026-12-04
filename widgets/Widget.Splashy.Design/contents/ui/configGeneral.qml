import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import QtQuick.Dialogs
import org.kde.kirigami as Kirigami

Kirigami.FormLayout {
    property alias cfg_designMode: modeCombo.currentValue
    property alias cfg_contentText: contentArea.text
    property alias cfg_externalFilePath: extFileField.text
    property alias cfg_alignment: alignCombo.currentValue
    property alias cfg_fontSizeOverride: fontSpin.value
    property alias cfg_useSerifFont: serifCheck.checked
    property alias cfg_lineOrientation: lineOrientCombo.currentValue
    property alias cfg_lineStyle: lineStyleCombo.currentValue
    property alias cfg_lineThickness: lineThickSpin.value
    property alias cfg_lineColorToken: lineColorField.text
    property alias cfg_lineLabel: lineLabelField.text
    property alias cfg_swatchWidth: swWSpin.value
    property alias cfg_swatchHeight: swHSpin.value
    property alias cfg_swatchSpacing: swSSpin.value
    property alias cfg_widgetOpacity: opacitySlider.value
    property alias cfg_rotationAngle: rotSpin.value

    readonly property var presets: [
        {
            name: "Lain — Orijinal Seri Logosu (SVG, Tema Renkli)",
            mode: 1, // svg
            align: 0,
            extFile: "~/.local/share/splashy/assets/lain-logo.svg",
            text: ""
        },
        {
            name: "Lain — Yazı Başlığı (serial experiments + çizgi + lain)",
            mode: 0, // html
            align: 0,
            fontSize: 16,
            serif: false,
            text: '<div style="font-family:{{monoFont}}; font-size:18px; letter-spacing:2px; color:{{text}};">&nbsp;serial experiments</div><div style="font-size:4px; line-height:4px;">&nbsp;</div><hr style="color:{{borderStrong}};"/><div style="font-family:{{serifFont}}; font-size:78px; color:{{text}};">lain</div>'
        },
        {
            name: "Lain — Üst Etiket (serial experiments)",
            mode: 0,
            align: 0,
            fontSize: 18,
            serif: false,
            text: '<span style="font-family:{{monoFont}}; font-size:18px; letter-spacing:2px; color:{{text}};">serial experiments</span>'
        },
        {
            name: "Lain — Büyük Serif Logo (lain)",
            mode: 0,
            align: 0,
            fontSize: 78,
            serif: true,
            text: '<span style="font-family:{{serifFont}}; font-size:78px; color:{{text}};">lain</span>'
        },
        {
            name: "Lain — Terminal Başlığı (lain@wired:~$ fastfetch)",
            mode: 0,
            align: 0,
            fontSize: 12,
            serif: false,
            text: '<div style="font-family:{{monoFont}}; font-size:13px;"><span style="color:{{muted}};">lain@wired:~$</span> <span style="color:{{text}};">fastfetch</span></div><div style="font-family:{{monoFont}}; font-size:12px; font-weight:bold; color:{{textSecondary}}; margin-top:4px;">lain@wired</div><hr style="color:{{border}};"/>'
        },
        {
            name: "Lain — Alt Terminal Prompt (lain@wired:~$ _)",
            mode: 0,
            align: 0,
            fontSize: 13,
            serif: false,
            text: '<span style="font-family:{{monoFont}}; font-size:13px; color:{{muted}};">lain@wired:~$</span> <span style="font-family:{{monoFont}}; font-size:13px; color:{{accent}};">_</span>'
        },
        {
            name: "Lain — İnce Yatay Ayırıcı Çizgi",
            mode: 2, // line
            lineOrient: 0,
            lineStyle: 0,
            lineThick: 1,
            lineColor: "borderStrong",
            lineLabel: ""
        },
        {
            name: "Lain — 7'li Palet Şeridi (Swatch)",
            mode: 3, // swatch
            swW: 22,
            swH: 8,
            swS: 4
        },
        {
            name: "Örnek — Çok Renkli Etiket ([accent] / [#hex])",
            mode: 0,
            align: 0,
            fontSize: 13,
            serif: false,
            text: '[muted]lain@wired:~$[/] [accent]connected[/] · [#e07a9a]layer 07[/]'
        },
        {
            name: "Örnek — Wired SVG Nişangah Çizimi",
            mode: 1, // svg
            text: '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 240 80"><line x1="0" y1="40" x2="90" y2="40" stroke="{{borderStrong}}" stroke-width="1.5"/><circle cx="120" cy="40" r="18" fill="none" stroke="{{accent}}" stroke-width="1.5"/><circle cx="120" cy="40" r="3" fill="{{text}}"/><line x1="150" y1="40" x2="240" y2="40" stroke="{{borderStrong}}" stroke-width="1.5"/></svg>'
        }
    ]

    function applyPreset(idx) {
        if (idx < 0 || idx >= presets.length) return
        const p = presets[idx]
        modeCombo.currentIndex = p.mode
        extFileField.text = p.extFile !== undefined ? p.extFile : ""
        if (p.text !== undefined) contentArea.text = p.text
        if (p.align !== undefined) alignCombo.currentIndex = p.align
        if (p.fontSize !== undefined) fontSpin.value = p.fontSize
        if (p.serif !== undefined) serifCheck.checked = p.serif
        if (p.lineOrient !== undefined) lineOrientCombo.currentIndex = p.lineOrient
        if (p.lineStyle !== undefined) lineStyleCombo.currentIndex = p.lineStyle
        if (p.lineThick !== undefined) lineThickSpin.value = p.lineThick
        if (p.lineColor !== undefined) lineColorField.text = p.lineColor
        if (p.lineLabel !== undefined) lineLabelField.text = p.lineLabel
        if (p.swW !== undefined) swWSpin.value = p.swW
        if (p.swH !== undefined) swHSpin.value = p.swH
        if (p.swS !== undefined) swSSpin.value = p.swS
    }

    RowLayout {
        Kirigami.FormData.label: "Hazır Önseçenek:"
        QQC2.ComboBox {
            id: presetCombo
            Layout.preferredWidth: 270
            textRole: "name"
            model: presets
        }
        QQC2.Button {
            text: "Uygula"
            onClicked: applyPreset(presetCombo.currentIndex)
        }
    }

    QQC2.ComboBox {
        id: modeCombo
        Kirigami.FormData.label: "Tasarım Modu:"
        textRole: "text"
        valueRole: "value"
        model: [
            { text: "Çok Renkli Etiket / HTML", value: "html" },
            { text: "SVG / XML Çizim", value: "svg" },
            { text: "Çizgi / Ayırıcı (Line)", value: "line" },
            { text: "Tema Palet Şeridi (Swatch)", value: "swatch" }
        ]
    }

    RowLayout {
        visible: modeCombo.currentValue === "html" || modeCombo.currentValue === "svg"
        Kirigami.FormData.label: "Harici HTML/XML/SVG:"
        QQC2.TextField {
            id: extFileField
            Layout.preferredWidth: 230
            placeholderText: "Boş = Aşağıdaki metni kullan"
        }
        QQC2.Button {
            text: "Dosya..."
            onClicked: fileDlg.open()
        }
        QQC2.ToolButton {
            icon.name: "edit-clear"
            onClicked: extFileField.text = ""
        }
    }

    QQC2.ScrollView {
        visible: modeCombo.currentValue === "html" || modeCombo.currentValue === "svg"
        Kirigami.FormData.label: modeCombo.currentValue === "svg" ? "SVG / XML Kodu:" : "HTML / Renkli Metin:"
        Layout.preferredWidth: 340
        Layout.preferredHeight: 130

        QQC2.TextArea {
            id: contentArea
            font.family: "monospace"
            wrapMode: TextEdit.Wrap
        }
    }

    QQC2.Label {
        visible: modeCombo.currentValue === "html" || modeCombo.currentValue === "svg"
        text: "İpucu: {{text}}, {{muted}}, {{accent}}, {{borderStrong}}, {{monoFont}}, {{serifFont}} değişkenleri ve [accent]...[/] veya [#ff88aa]...[/] kısayolları kullanılabilir."
        wrapMode: Text.WordWrap
        Layout.maximumWidth: 340
        opacity: 0.75
    }

    QQC2.ComboBox {
        id: alignCombo
        visible: modeCombo.currentValue === "html" || modeCombo.currentValue === "svg"
        Kirigami.FormData.label: "Hizalama:"
        textRole: "text"
        valueRole: "value"
        model: [
            { text: "Sol", value: "left" },
            { text: "Orta", value: "center" },
            { text: "Sağ", value: "right" }
        ]
    }

    QQC2.SpinBox {
        id: fontSpin
        visible: modeCombo.currentValue === "html" || modeCombo.currentValue === "line"
        Kirigami.FormData.label: "Varsayılan Font Boyutu:"
        from: 8
        to: 120
    }

    QQC2.CheckBox {
        id: serifCheck
        visible: modeCombo.currentValue === "html" || modeCombo.currentValue === "line"
        text: "Varsayılan font olarak Serif kullan"
    }

    // Line options
    QQC2.ComboBox {
        id: lineOrientCombo
        visible: modeCombo.currentValue === "line"
        Kirigami.FormData.label: "Çizgi Yönü:"
        textRole: "text"
        valueRole: "value"
        model: [
            { text: "Yatay", value: "horizontal" },
            { text: "Dikey", value: "vertical" }
        ]
    }

    QQC2.ComboBox {
        id: lineStyleCombo
        visible: modeCombo.currentValue === "line"
        Kirigami.FormData.label: "Çizgi Stili:"
        textRole: "text"
        valueRole: "value"
        model: [
            { text: "Düz (solid)", value: "solid" },
            { text: "Kesikli (dashed)", value: "dashed" },
            { text: "Uçları Soluk (gradient)", value: "gradient" }
        ]
    }

    QQC2.SpinBox {
        id: lineThickSpin
        visible: modeCombo.currentValue === "line"
        Kirigami.FormData.label: "Çizgi Kalınlığı (px):"
        from: 1
        to: 16
    }

    QQC2.TextField {
        id: lineColorField
        visible: modeCombo.currentValue === "line"
        Kirigami.FormData.label: "Renk (token veya #hex):"
        placeholderText: "borderStrong / accent / text / #dad2e7"
    }

    QQC2.TextField {
        id: lineLabelField
        visible: modeCombo.currentValue === "line"
        Kirigami.FormData.label: "Çizgi Üstü Etiket:"
        placeholderText: "Opsiyonel (örn: wired::07)"
    }

    // Swatch options
    RowLayout {
        visible: modeCombo.currentValue === "swatch"
        Kirigami.FormData.label: "Kutu Boyutu (G x Y / Boşluk):"
        QQC2.SpinBox { id: swWSpin; from: 6; to: 80 }
        QQC2.SpinBox { id: swHSpin; from: 4; to: 60 }
        QQC2.SpinBox { id: swSSpin; from: 0; to: 24 }
    }

    Kirigami.Separator {
        Kirigami.FormData.isSection: true
        Kirigami.FormData.label: "Dönüşüm & Opaklık"
    }

    QQC2.Slider {
        id: opacitySlider
        Kirigami.FormData.label: "Opaklık (" + Math.round(value * 100) + "%):"
        from: 0.1
        to: 1.0
        stepSize: 0.05
    }

    QQC2.SpinBox {
        id: rotSpin
        Kirigami.FormData.label: "Döndürme Açısı (°):"
        from: 0
        to: 359
        stepSize: 15
    }

    FileDialog {
        id: fileDlg
        title: "HTML / XML / SVG Tasarım Dosyası Seç"
        nameFilters: ["Tasarım Dosyaları (*.html *.xml *.svg)", "Tüm Dosyalar (*)"]
        onAccepted: {
            const s = selectedFile.toString()
            extFileField.text = s.startsWith("file://") ? s.substring(7) : s
        }
    }
}
