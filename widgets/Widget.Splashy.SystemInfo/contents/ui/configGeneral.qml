import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import "splashy"

SplashyConfigPage {
    id: cfgRoot

    SplashyThemeEngine { id: splashyTheme }
    readonly property var tr: splashyTheme.tr

    property alias cfg_displayMode: modeCombo.currentValue
    property alias cfg_showBars: barsCheck.checked
    property string cfg_hiddenMetrics: ""
    property string cfg_metricModes: ""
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
        { id: "sys_computer", key: "sys_computer",  def: "Computer",       hasBar: false },
        { id: "sys_user",     key: "sys_user",      def: "User",           hasBar: false },
        { id: "sys_os",       key: "sys_os",        def: "OS",             hasBar: false },
        { id: "sys_uptime",   key: "sys_uptime",    def: "Uptime",         hasBar: false },
        { id: "cpu_model",    key: "sys_cpu_model", def: "CPU Model",      hasBar: false },
        { id: "cpu_arch",     key: "sys_cpu_arch",  def: "Arch / Cores",   hasBar: false },
        { id: "cpu_usage",    key: "sys_cpu_usage", def: "CPU Usage",      hasBar: true  },
        { id: "cpu_temp",     key: "sys_cpu_temp",  def: "CPU Temp",       hasBar: true  },
        { id: "cpu_freq",     key: "sys_cpu_freq",  def: "CPU Freq",       hasBar: false },
        { id: "cpu_watt",     key: "sys_cpu_watt",  def: "CPU Power",      hasBar: false },
        { id: "igpu_usage",   key: "sys_igpu_usage",def: "iGPU Usage",     hasBar: true  },
        { id: "igpu_temp",    key: "sys_igpu_temp", def: "iGPU Temp",      hasBar: false },
        { id: "igpu_freq",    key: "sys_igpu_freq", def: "iGPU Freq",      hasBar: false },
        { id: "igpu_watt",    key: "sys_igpu_watt", def: "iGPU Power",     hasBar: false },
        { id: "igpu_mem",     key: "sys_igpu_mem",  def: "iGPU Memory",    hasBar: false },
        { id: "dgpu_usage",   key: "sys_dgpu_usage",def: "dGPU Usage",     hasBar: true  },
        { id: "dgpu_temp",    key: "sys_dgpu_temp", def: "dGPU Temp",      hasBar: true  },
        { id: "dgpu_freq",    key: "sys_dgpu_freq", def: "dGPU Freq",      hasBar: false },
        { id: "dgpu_watt",    key: "sys_dgpu_watt", def: "dGPU Power",     hasBar: false },
        { id: "dgpu_mem",     key: "sys_dgpu_mem",  def: "dGPU VRAM",      hasBar: true  },
        { id: "ram_used",     key: "sys_ram_used",  def: "RAM Used",       hasBar: true  },
        { id: "ram_free",     key: "sys_ram_free",  def: "RAM Free / MHz", hasBar: false },
        { id: "swap_used",    key: "sys_swap_used", def: "Swap Used",      hasBar: true  },
        { id: "swap_free",    key: "sys_swap_free", def: "Swap Free",      hasBar: false },
        { id: "battery",      key: "sys_battery",   def: "Battery",        hasBar: true  },
        { id: "net_iface",    key: "sys_net_iface", def: "Interface",      hasBar: false },
        { id: "net_speed",    key: "sys_net_speed", def: "Down / Up",      hasBar: false },
        { id: "net_total",    key: "sys_net_total", def: "Total Traffic",  hasBar: false }
    ]

    function parseModes() {
        const map = {}
        const hParts = String(cfg_hiddenMetrics || "").split(",")
        for (let i = 0; i < hParts.length; ++i) {
            const k = hParts[i].trim()
            if (k.length > 0) map[k] = "off"
        }
        const mParts = String(cfg_metricModes || "").split(",")
        for (let i = 0; i < mParts.length; ++i) {
            const seg = mParts[i].trim()
            const c = seg.indexOf(":")
            if (c > 0) map[seg.substring(0, c).trim()] = seg.substring(c + 1).trim()
        }
        return map
    }

    function rowMode(id, hasBar) {
        const map = parseModes()
        return map[id] || (hasBar ? "bar_text" : "text")
    }

    function setRowMode(id, mode) {
        const map = parseModes()
        map[id] = mode
        const pairs = []
        const hidden = []
        const keys = Object.keys(map)
        for (let i = 0; i < keys.length; ++i) {
            const k = keys[i]
            pairs.push(k + ":" + map[k])
            if (map[k] === "off") hidden.push(k)
        }
        cfg_metricModes = pairs.join(",")
        cfg_hiddenMetrics = hidden.join(",")
    }

    QQC2.ComboBox {
            id: modeCombo
            Layout.fillWidth: true
            Kirigami.FormData.label: tr.cfg_sys_mode || "Display Mode:"
            textRole: "text"
            valueRole: "value"
            model: [
                { text: tr.cfg_sys_mode_bar || "Bars / Metric List", value: "Bar" },
                { text: tr.cfg_sys_mode_text || "Text (HTML / Plain)", value: "Text" },
                { text: tr.cfg_sys_mode_table || "Table", value: "Table" },
                { text: tr.cfg_sys_mode_line || "Line Chart", value: "LineChart" },
                { text: tr.cfg_sys_mode_pie || "Pie Chart", value: "PieChart" }
            ]
        }

        QQC2.CheckBox {
            id: barsCheck
            Layout.fillWidth: true
            Kirigami.FormData.label: tr.cfg_sys_bars || "Progress Bars:"
            text: tr.cfg_sys_bars_desc || "Show percentage bars (uncheck for clean text)"
        }

        QQC2.SpinBox {
            id: colSpin
            Kirigami.FormData.label: tr.cfg_sys_columns || "Columns:"
            from: 1
            to: 3
        }

        QQC2.SpinBox {
            id: histSpin
            Kirigami.FormData.label: tr.cfg_sys_history || "Chart History (samples):"
            from: 15
            to: 240
            stepSize: 15
        }

        Kirigami.Separator {
            Kirigami.FormData.isSection: true
            Kirigami.FormData.label: tr.cfg_sys_groups || "Quick Group Toggles"
        }

        Flow {
            Layout.fillWidth: true
            spacing: 10
            QQC2.CheckBox { id: sysCheck; text: tr.cfg_sys_grp_system || "System" }
            QQC2.CheckBox { id: cpuCheck; text: "CPU" }
            QQC2.CheckBox { id: igpuCheck; text: "iGPU" }
            QQC2.CheckBox { id: dgpuCheck; text: "dGPU" }
            QQC2.CheckBox { id: ramCheck; text: "RAM" }
            QQC2.CheckBox { id: swapCheck; text: "Swap" }
            QQC2.CheckBox { id: batCheck; text: tr.cfg_sys_grp_battery || "Battery" }
            QQC2.CheckBox { id: netCheck; text: tr.cfg_sys_grp_network || "Network" }
            QQC2.CheckBox { id: diskCheck; text: tr.cfg_sys_grp_disks || "Disks" }
        }

        Kirigami.Separator {
            Kirigami.FormData.isSection: true
            Kirigami.FormData.label: tr.cfg_sys_rows || "Per-Row Visibility (Toggle Individually)"
        }

        Flow {
            Layout.fillWidth: true
            spacing: 6
            QQC2.Button {
                text: tr.cfg_sys_rows_all || "Show All Rows"
                onClicked: {
                    cfgRoot.cfg_metricModes = ""
                    cfgRoot.cfg_hiddenMetrics = ""
                }
            }
            QQC2.Button {
                text: tr.cfg_sys_rows_text_only || "All Text Only"
                onClicked: {
                    const pairs = []
                    for (let i = 0; i < cfgRoot.metricDefs.length; ++i) {
                        const m = cfgRoot.metricDefs[i]
                        if (cfgRoot.rowMode(m.id, m.hasBar) !== "off") {
                            pairs.push(m.id + ":text")
                        } else {
                            pairs.push(m.id + ":off")
                        }
                    }
                    cfgRoot.cfg_metricModes = pairs.join(",")
                }
            }
            QQC2.Button {
                text: tr.cfg_sys_rows_hide_na || "Hide N/A-Prone Rows (Power / iGPU Mem)"
                onClicked: {
                    cfgRoot.setRowMode("cpu_watt", "off")
                    cfgRoot.setRowMode("igpu_watt", "off")
                    cfgRoot.setRowMode("igpu_mem", "off")
                }
            }
        }

        SplashyScrollBox {
            maxBoxHeight: 215
            spacing: 4

            Repeater {
                model: cfgRoot.metricDefs
                RowLayout {
                    required property var modelData
                    Layout.fillWidth: true
                    spacing: 8

                    QQC2.Label {
                        Layout.fillWidth: true
                        text: tr[modelData.key] || modelData.def
                        elide: Text.ElideRight
                    }

                    QQC2.ComboBox {
                        id: rowModeCombo
                        Layout.preferredWidth: 145
                        textRole: "text"
                        valueRole: "value"
                        model: modelData.hasBar
                            ? [
                                { text: tr.cfg_sys_row_bar_text || "Bar + Text", value: "bar_text" },
                                { text: tr.cfg_sys_row_bar || "Bar Only", value: "bar" },
                                { text: tr.cfg_sys_row_text || "Text Only", value: "text" },
                                { text: tr.cfg_sys_row_off || "Hidden", value: "off" }
                            ]
                            : [
                                { text: tr.cfg_sys_row_shown || "Shown", value: "text" },
                                { text: tr.cfg_sys_row_off || "Hidden", value: "off" }
                            ]
                        readonly property string curVal: cfgRoot.rowMode(modelData.id, modelData.hasBar)
                        currentIndex: {
                            for (let i = 0; i < model.length; ++i) {
                                if (model[i].value === curVal) return i
                            }
                            return 0
                        }
                        onActivated: idx => cfgRoot.setRowMode(modelData.id, model[idx].value)
                    }
                }
            }
        }

        Kirigami.Separator {
            Kirigami.FormData.isSection: true
            Kirigami.FormData.label: tr.cfg_sys_disks_ram || "Disks & RAM"
        }

        QQC2.TextField {
            id: mountsField
            Layout.fillWidth: true
            Kirigami.FormData.label: tr.cfg_sys_mounts || "Custom Disk/Mount List:"
            placeholderText: tr.cfg_sys_mounts_ph || "Empty = Auto (e.g. Root:/,Data:/mnt/data)"
        }

        QQC2.TextField {
            id: ramFreqField
            Layout.fillWidth: true
            Kirigami.FormData.label: tr.cfg_sys_ram_mhz || "RAM Frequency (MHz override):"
            placeholderText: tr.cfg_sys_ram_mhz_ph || "Empty = Auto DMI (e.g. 3200)"
        }
}
