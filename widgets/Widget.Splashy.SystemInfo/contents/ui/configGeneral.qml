import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami

Kirigami.FormLayout {
    id: cfgRoot

    property alias cfg_displayMode: modeCombo.currentValue
    property alias cfg_showBars: barsCheck.checked
    property string cfg_hiddenMetrics: ""
    property alias cfg_columns: colSpin.value
    property alias cfg_showSystem: sysCheck.checked
    property alias cfg_showCpu: cpuCheck.checked
    property alias cfg_showIgpu: igpuCheck.checked
    property alias cfg_showDgpu: dgpuCheck.checked
    property alias cfg_showRam: ramCheck.checked
    property alias cfg_showSwap: swapCheck.checked
    property alias cfg_showBattery: batCheck.checked
    property alias cfg_showNetwork: netCheck.checked
    property alias cfg_showDisks: diskCheck.checked
    property alias cfg_customMounts: mountsField.text
    property alias cfg_manualRamFreqMhz: ramFreqField.text
    property alias cfg_historySize: histSpin.value

    readonly property var metricDefs: [
        { id: "sys_computer", label: "Sistem: Bilgisayar Adı" },
        { id: "sys_user",     label: "Sistem: Kullanıcı@Host" },
        { id: "sys_os",       label: "Sistem: İşletim Sistemi & Sürüm" },
        { id: "sys_uptime",   label: "Sistem: Uptime" },
        { id: "cpu_model",    label: "CPU: Model" },
        { id: "cpu_arch",     label: "CPU: Mimari / Çekirdek / Thread" },
        { id: "cpu_usage",    label: "CPU: Kullanım (%)" },
        { id: "cpu_temp",     label: "CPU: Sıcaklık (°C)" },
        { id: "cpu_freq",     label: "CPU: Frekans (GHz)" },
        { id: "cpu_watt",     label: "CPU: Güç (W)" },
        { id: "igpu_usage",   label: "iGPU: Kullanım (%)" },
        { id: "igpu_temp",    label: "iGPU: Sıcaklık (°C)" },
        { id: "igpu_freq",    label: "iGPU: Frekans (MHz)" },
        { id: "igpu_watt",    label: "iGPU: Güç (W)" },
        { id: "igpu_mem",     label: "iGPU: Bellek" },
        { id: "dgpu_usage",   label: "dGPU: Kullanım (%)" },
        { id: "dgpu_temp",    label: "dGPU: Sıcaklık (°C)" },
        { id: "dgpu_freq",    label: "dGPU: Frekans (MHz)" },
        { id: "dgpu_watt",    label: "dGPU: Güç (W)" },
        { id: "dgpu_mem",     label: "dGPU: Bellek (VRAM)" },
        { id: "ram_used",     label: "RAM: Kullanılan / Toplam (%)" },
        { id: "ram_free",     label: "RAM: Boş & Frekans (MHz)" },
        { id: "swap_used",    label: "Swap: Kullanılan / Toplam (%)" },
        { id: "swap_free",    label: "Swap: Boş" },
        { id: "battery",      label: "Pil / Şarj Durumu" },
        { id: "net_iface",    label: "Ağ: Bağlı Arayüz" },
        { id: "net_speed",    label: "Ağ: İndirme / Yükleme Hızı" },
        { id: "net_total",    label: "Ağ: Toplam Trafik (RX/TX)" }
    ]

    function hiddenSet() {
        const set = {}
        const parts = String(cfg_hiddenMetrics || "").split(",")
        for (let i = 0; i < parts.length; ++i) {
            const k = parts[i].trim()
            if (k.length > 0) set[k] = true
        }
        return set
    }

    function isRowShown(id) {
        return !hiddenSet()[id]
    }

    function setRowShown(id, shown) {
        const set = hiddenSet()
        if (shown) delete set[id]
        else set[id] = true
        cfg_hiddenMetrics = Object.keys(set).join(",")
    }

    QQC2.ComboBox {
        id: modeCombo
        Kirigami.FormData.label: "Görünüm Modu:"
        textRole: "text"
        valueRole: "value"
        model: [
            { text: "Bar / Metrik Listesi", value: "Bar" },
            { text: "Text (HTML / Metin)", value: "Text" },
            { text: "Tablo (Table)", value: "Table" },
            { text: "Çizgi Grafik (LineChart)", value: "LineChart" },
            { text: "Pasta Grafiği (PieChart)", value: "PieChart" }
        ]
    }

    QQC2.CheckBox {
        id: barsCheck
        Kirigami.FormData.label: "Doluluk Barları:"
        text: "Yüzde barlarını göster (kapatılırsa sade metin olur)"
    }

    QQC2.SpinBox {
        id: colSpin
        Kirigami.FormData.label: "Sütun Sayısı:"
        from: 1
        to: 3
    }

    QQC2.SpinBox {
        id: histSpin
        Kirigami.FormData.label: "Grafik Geçmişi (örnek):"
        from: 15
        to: 240
        stepSize: 15
    }

    Kirigami.Separator {
        Kirigami.FormData.isSection: true
        Kirigami.FormData.label: "Hızlı Grup Anahtarları"
    }

    RowLayout {
        QQC2.CheckBox { id: sysCheck; text: "Sistem" }
        QQC2.CheckBox { id: cpuCheck; text: "CPU" }
        QQC2.CheckBox { id: igpuCheck; text: "iGPU" }
        QQC2.CheckBox { id: dgpuCheck; text: "dGPU" }
        QQC2.CheckBox { id: ramCheck; text: "RAM" }
    }
    RowLayout {
        QQC2.CheckBox { id: swapCheck; text: "Swap" }
        QQC2.CheckBox { id: batCheck; text: "Pil" }
        QQC2.CheckBox { id: netCheck; text: "Ağ" }
        QQC2.CheckBox { id: diskCheck; text: "Diskler" }
    }

    Kirigami.Separator {
        Kirigami.FormData.isSection: true
        Kirigami.FormData.label: "Satır Bazlı Seçim (Tek Tek Aç / Kapat)"
    }

    RowLayout {
        QQC2.Button {
            text: "Tüm Satırları Aç"
            onClicked: cfgRoot.cfg_hiddenMetrics = ""
        }
        QQC2.Button {
            text: "N/A Olabilecekleri Gizle (Güç/iGPU Bellek)"
            onClicked: {
                cfgRoot.setRowShown("cpu_watt", false)
                cfgRoot.setRowShown("igpu_watt", false)
                cfgRoot.setRowShown("igpu_mem", false)
            }
        }
    }

    QQC2.ScrollView {
        Layout.preferredWidth: 360
        Layout.preferredHeight: 190
        clip: true

        ColumnLayout {
            width: parent.width
            spacing: 2

            Repeater {
                model: cfgRoot.metricDefs
                QQC2.CheckBox {
                    required property var modelData
                    text: modelData.label
                    checked: cfgRoot.isRowShown(modelData.id)
                    onToggled: cfgRoot.setRowShown(modelData.id, checked)
                }
            }
        }
    }

    Kirigami.Separator {
        Kirigami.FormData.isSection: true
        Kirigami.FormData.label: "Diskler & RAM"
    }

    QQC2.TextField {
        id: mountsField
        Kirigami.FormData.label: "Özel Disk/Klasör Listesi:"
        placeholderText: "Boş = Otomatik (örn: Root:/,Sata:/mnt/sata)"
        Layout.preferredWidth: 260
    }

    QQC2.TextField {
        id: ramFreqField
        Kirigami.FormData.label: "RAM Frekansı (MHz override):"
        placeholderText: "Boş = Otomatik DMI (örn: 2666)"
        Layout.preferredWidth: 160
    }
}
