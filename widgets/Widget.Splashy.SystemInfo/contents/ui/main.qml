import QtQuick
import QtQuick.Layouts
import org.kde.plasma.plasmoid
import org.kde.plasma.core as PlasmaCore
import "splashy"

PlasmoidItem {
    id: root

    Plasmoid.backgroundHints: PlasmaCore.Types.NoBackground
    preferredRepresentation: fullRepresentation

    readonly property var cfg: plasmoid.configuration
    readonly property string widgetId: "Widget.Splashy.SystemInfo"
    readonly property string mode: cfg.displayMode || "Bar"

    SplashyLifecycle {
        id: lifecycle
        widgetId: root.widgetId
        customThemePath: cfg.customThemePath
        sleepOnLock: cfg.sleepOnLock
        sleepOnFullscreen: cfg.sleepOnFullscreen
        sleepOnMaximized: cfg.sleepOnMaximized
        widgetVisible: root.visible
    }

    SplashySystemInfo {
        id: sys
        active: lifecycle.active
        pollRateMs: cfg.pollRateMs
        historySize: cfg.historySize
        customMounts: cfg.customMounts
        manualRamFreqMhz: cfg.manualRamFreqMhz
    }

    function fmt(val, suffix, digits) {
        if (val === undefined || val === null || val < 0) return "N/A"
        return Number(val).toFixed(digits === undefined ? 1 : digits) + suffix
    }

    // Build flat structured metric list filtered by group switches AND per-row metricModes (bar_text | bar | text | off)
    function buildRows() {
        const modes = {}
        // Backwards compatibility with legacy hiddenMetrics
        const hParts = String(cfg.hiddenMetrics || "").split(",")
        for (let i = 0; i < hParts.length; ++i) {
            const k = hParts[i].trim()
            if (k.length > 0) modes[k] = "off"
        }
        const mParts = String(cfg.metricModes || "").split(",")
        for (let i = 0; i < mParts.length; ++i) {
            const seg = mParts[i].trim()
            const colon = seg.indexOf(":")
            if (colon > 0) {
                modes[seg.substring(0, colon).trim()] = seg.substring(colon + 1).trim()
            }
        }

        const rows = []
        const add = (id, group, label, value, pct) => {
            const hasBar = pct !== undefined && pct >= 0
            const rm = modes[id] || (hasBar ? "bar_text" : "text")
            if (rm === "off") return
            rows.push({
                id: id,
                group: group,
                label: label,
                value: value,
                pct: pct === undefined ? -1 : pct,
                rowMode: rm
            })
        }

        const tr = lifecycle.theme.tr || {}
        const L = (k, fb) => tr[k] || fb
        const pctStr = (v, d) => lifecycle.theme.resolvedLanguage === "tr" ? ("%" + v.toFixed(d)) : (v.toFixed(d) + "%")

        if (cfg.showSystem) {
            add("sys_computer", "SYS", L("sys_computer", "Computer"), sys.computerName)
            add("sys_user", "SYS", L("sys_user", "User"), sys.userName + "@" + sys.hostName)
            add("sys_os", "SYS", L("sys_os", "OS"), sys.osName + (sys.osVersion ? (" " + sys.osVersion) : ""))
            add("sys_uptime", "SYS", L("sys_uptime", "Uptime"), sys.uptimeText)
        }
        if (cfg.showCpu) {
            add("cpu_model", "CPU", L("sys_cpu_model", "CPU Model"), sys.cpuModel)
            add("cpu_arch", "CPU", L("sys_cpu_arch", "Arch / Cores"), sys.cpuArch + " · " + sys.cpuCores + "C/" + sys.cpuThreads + "T")
            add("cpu_usage", "CPU", L("sys_cpu_usage", "CPU Usage"), pctStr(sys.cpuUsage, 1), sys.cpuUsage / 100.0)
            add("cpu_temp", "CPU", L("sys_cpu_temp", "CPU Temp"), fmt(sys.cpuTemp, " °C", 1), sys.cpuTemp >= 0 ? sys.cpuTemp / 100.0 : -1)
            add("cpu_freq", "CPU", L("sys_cpu_freq", "CPU Freq"), sys.cpuFreqGhz.toFixed(2) + " GHz")
            add("cpu_watt", "CPU", L("sys_cpu_watt", "CPU Power"), fmt(sys.cpuWatt, " W", 1))
        }
        if (cfg.showIgpu) {
            add("igpu_usage", "iGPU", L("sys_igpu_usage", "iGPU Usage"), fmt(sys.igpuUsage, "%", 1), sys.igpuUsage >= 0 ? sys.igpuUsage / 100.0 : -1)
            add("igpu_temp", "iGPU", L("sys_igpu_temp", "iGPU Temp"), fmt(sys.igpuTemp, " °C", 0))
            add("igpu_freq", "iGPU", L("sys_igpu_freq", "iGPU Freq"), fmt(sys.igpuFreqMhz, " MHz", 0))
            add("igpu_watt", "iGPU", L("sys_igpu_watt", "iGPU Power"), fmt(sys.igpuWatt, " W", 1))
            add("igpu_mem", "iGPU", L("sys_igpu_mem", "iGPU Memory"), sys.igpuMemUsedMb >= 0 ? (sys.igpuMemUsedMb.toFixed(0) + (sys.igpuMemTotalMb > 0 ? "/" + sys.igpuMemTotalMb.toFixed(0) : "") + " MiB") : L("common_shared", "Shared"))
        }
        if (cfg.showDgpu) {
            add("dgpu_usage", "dGPU", L("sys_dgpu_usage", "dGPU Usage"), fmt(sys.dgpuUsage, "%", 0), sys.dgpuUsage >= 0 ? sys.dgpuUsage / 100.0 : -1)
            add("dgpu_temp", "dGPU", L("sys_dgpu_temp", "dGPU Temp"), fmt(sys.dgpuTemp, " °C", 0), sys.dgpuTemp >= 0 ? sys.dgpuTemp / 100.0 : -1)
            add("dgpu_freq", "dGPU", L("sys_dgpu_freq", "dGPU Freq"), fmt(sys.dgpuFreqMhz, " MHz", 0))
            add("dgpu_watt", "dGPU", L("sys_dgpu_watt", "dGPU Power"), fmt(sys.dgpuWatt, " W", 1))
            add("dgpu_mem", "dGPU", L("sys_dgpu_mem", "dGPU VRAM"), sys.dgpuMemUsedMb >= 0 ? (sys.dgpuMemUsedMb.toFixed(0) + " / " + sys.dgpuMemTotalMb.toFixed(0) + " MiB") : "N/A", sys.dgpuMemTotalMb > 0 ? sys.dgpuMemPercent / 100.0 : -1)
        }
        if (cfg.showRam) {
            add("ram_used", "RAM", L("sys_ram_used", "RAM Used"), sys.ramUsedGb.toFixed(2) + " / " + sys.ramTotalGb.toFixed(2) + " GiB (" + pctStr(sys.ramPercent, 1) + ")", sys.ramPercent / 100.0)
            add("ram_free", "RAM", L("sys_ram_free", "RAM Free / MHz"), sys.ramFreeGb.toFixed(2) + " GiB" + (sys.ramFreqMhz > 0 ? (" · " + sys.ramFreqMhz + " MHz") : ""))
        }
        if (cfg.showSwap) {
            add("swap_used", "SWAP", L("sys_swap_used", "Swap Used"), sys.swapUsedGb.toFixed(2) + " / " + sys.swapTotalGb.toFixed(2) + " GiB (" + pctStr(sys.swapPercent, 1) + ")", sys.swapPercent / 100.0)
            add("swap_free", "SWAP", L("sys_swap_free", "Swap Free"), sys.swapFreeGb.toFixed(2) + " GiB")
        }
        if (cfg.showBattery && sys.batteryPresent) {
            add("battery", "BAT", L("sys_battery", "Battery"), pctStr(sys.batteryPercent, 0) + " · " + sys.batteryStatus + (sys.batteryWatt >= 0 ? (" (" + sys.batteryWatt.toFixed(1) + "W)") : ""), sys.batteryPercent / 100.0)
        }
        if (cfg.showNetwork) {
            add("net_iface", "NET", L("sys_net_iface", "Interface"), sys.netInterface)
            add("net_speed", "NET", L("sys_net_speed", "Down / Up"), "↓ " + sys.formatSpeed(sys.netDownKbps) + "  ↑ " + sys.formatSpeed(sys.netUpKbps))
            add("net_total", "NET", L("sys_net_total", "Total Traffic"), "RX " + sys.netTotalRxGb.toFixed(2) + " GiB · TX " + sys.netTotalTxGb.toFixed(2) + " GiB")
        }
        if (cfg.showDisks && sys.disks) {
            const freeLbl = L("common_free", "Free")
            for (let i = 0; i < sys.disks.length; ++i) {
                const d = sys.disks[i]
                add("disk_" + i, "DISK", d.name + " (" + d.mountPoint + ")",
                    d.usedGb.toFixed(1) + "/" + d.totalGb.toFixed(1) + " GiB · " + freeLbl + " " + d.freeGb.toFixed(1) + " GiB (" + pctStr(d.percent, 1) + ")",
                    d.percent / 100.0)
            }
        }
        return rows
    }

    property var metricRows: []
    Connections {
        target: sys
        function onUpdated() { root.metricRows = root.buildRows() }
    }
    Connections {
        target: plasmoid.configuration
        function onValueChanged() { root.metricRows = root.buildRows() }
    }
    Connections {
        target: lifecycle.theme
        function onThemeChanged() { root.metricRows = root.buildRows() }
    }
    Component.onCompleted: root.metricRows = root.buildRows()

    fullRepresentation: Item {
        implicitWidth: 520
        implicitHeight: 320

        SplashyFrame {
            id: frame
            anchors.fill: parent
            theme: lifecycle.theme
            widgetId: root.widgetId
            defaultTitle: "wired::sysinfo"
            defaultFooter: "cpu / gpu / mem / net"
            titleOverride: cfg.titleOverride
            footerOverride: cfg.footerOverride
            frameStyleOverride: cfg.frameStyleOverride
            overflowModeOverride: cfg.overflowModeOverride
            cornerRadiusOverride: cfg.cornerRadiusOverride
            borderWidthOverride: cfg.borderWidthOverride
            paddingOverride: cfg.paddingOverride
            cornerLengthOverride: cfg.cornerLengthOverride
            cornerThicknessOverride: cfg.cornerThicknessOverride
            insetXOverride: cfg.insetXOverride
            insetYOverride: cfg.insetYOverride
            offsetXOverride: cfg.offsetXOverride
            offsetYOverride: cfg.offsetYOverride

            // MODE 1: TEXT (HTML-templated rows)
            GridLayout {
                visible: root.mode === "Text"
                width: parent.width
                height: visible ? implicitHeight : 0
                columns: Math.max(1, cfg.columns)
                columnSpacing: 18
                rowSpacing: 3

                readonly property string rowTpl: lifecycle.theme.widgetTemplate(
                    root.widgetId, "Text",
                    "<span style='color:{{muted}};'>{{label}}:</span> <span style='color:{{text}};'>{{value}}</span>"
                )

                Repeater {
                    model: root.metricRows
                    Text {
                        required property var modelData
                        Layout.fillWidth: true
                        wrapMode: frame.textWrapMode
                        textFormat: Text.RichText
                        font.family: lifecycle.theme.monoFont
                        font.pixelSize: lifecycle.theme.baseFontSize
                        text: lifecycle.theme.renderHtml(parent.rowTpl, {
                            group: modelData.group,
                            label: modelData.label,
                            value: modelData.value
                        })
                    }
                }
            }

            // MODE 2: BAR (Label + SplashyBar + Value)
            GridLayout {
                visible: root.mode === "Bar"
                width: parent.width
                height: visible ? implicitHeight : 0
                columns: Math.max(1, cfg.columns)
                columnSpacing: 18
                rowSpacing: 4

                Repeater {
                    model: root.metricRows
                    RowLayout {
                        required property var modelData
                        Layout.fillWidth: true
                        spacing: 8

                        Text {
                            text: modelData.label
                            color: lifecycle.theme.textSecondary
                            font.family: lifecycle.theme.monoFont
                            font.pixelSize: lifecycle.theme.baseFontSize
                            Layout.minimumWidth: 110
                            wrapMode: frame.textWrapMode
                        }

                        SplashyBar {
                            readonly property bool wantsBar: cfg.showBars && modelData.pct >= 0 && (modelData.rowMode === "bar_text" || modelData.rowMode === "bar")
                            visible: wantsBar
                            theme: lifecycle.theme
                            value: Math.max(0, modelData.pct)
                            Layout.fillWidth: true
                            Layout.minimumWidth: 46
                        }

                        Item {
                            visible: !(cfg.showBars && modelData.pct >= 0 && (modelData.rowMode === "bar_text" || modelData.rowMode === "bar"))
                            Layout.fillWidth: true
                        }

                        Text {
                            visible: modelData.rowMode !== "bar"
                            text: modelData.value
                            color: lifecycle.theme.text
                            font.family: lifecycle.theme.monoFont
                            font.pixelSize: lifecycle.theme.baseFontSize
                            horizontalAlignment: Text.AlignRight
                            wrapMode: frame.textWrapMode
                        }
                    }
                }
            }

            // MODE 3: TABLE (Tablo)
            ColumnLayout {
                visible: root.mode === "Table"
                width: parent.width
                height: visible ? implicitHeight : 0
                spacing: 2

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8
                    Text {
                        text: lifecycle.theme.tr.sys_tbl_group || "GROUP"
                        color: lifecycle.theme.accent
                        font.family: lifecycle.theme.monoFont
                        font.pixelSize: lifecycle.theme.baseFontSize
                        font.bold: true
                        Layout.preferredWidth: 46
                    }
                    Text {
                        text: lifecycle.theme.tr.sys_tbl_metric || "METRIC"
                        color: lifecycle.theme.accent
                        font.family: lifecycle.theme.monoFont
                        font.pixelSize: lifecycle.theme.baseFontSize
                        font.bold: true
                        Layout.preferredWidth: 140
                    }
                    Text {
                        text: lifecycle.theme.tr.sys_tbl_value || "VALUE"
                        color: lifecycle.theme.accent
                        font.family: lifecycle.theme.monoFont
                        font.pixelSize: lifecycle.theme.baseFontSize
                        font.bold: true
                        Layout.fillWidth: true
                        horizontalAlignment: Text.AlignRight
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    height: 1
                    color: lifecycle.theme.border
                }

                Repeater {
                    model: root.metricRows
                    Rectangle {
                        required property var modelData
                        required property int index
                        Layout.fillWidth: true
                        implicitHeight: rowLay.implicitHeight + 4
                        color: index % 2 === 1 ? lifecycle.theme.withAlpha(lifecycle.theme.surface, 0.25) : "transparent"

                        RowLayout {
                            id: rowLay
                            anchors.fill: parent
                            anchors.leftMargin: 2
                            anchors.rightMargin: 2
                            spacing: 8

                            Text {
                                text: modelData.group
                                color: lifecycle.theme.muted
                                font.family: lifecycle.theme.monoFont
                                font.pixelSize: lifecycle.theme.baseFontSize
                                Layout.preferredWidth: 46
                            }
                            Text {
                                text: modelData.label
                                color: lifecycle.theme.textSecondary
                                font.family: lifecycle.theme.monoFont
                                font.pixelSize: lifecycle.theme.baseFontSize
                                Layout.preferredWidth: 140
                                wrapMode: frame.textWrapMode
                            }
                            Text {
                                text: modelData.value
                                color: lifecycle.theme.text
                                font.family: lifecycle.theme.monoFont
                                font.pixelSize: lifecycle.theme.baseFontSize
                                Layout.fillWidth: true
                                horizontalAlignment: Text.AlignRight
                                wrapMode: frame.textWrapMode
                            }
                        }
                    }
                }
            }

            // MODE 4: LINE CHART (ÇizgiGrafik)
            GridLayout {
                visible: root.mode === "LineChart"
                width: parent.width
                height: visible ? implicitHeight : 0
                columns: Math.max(1, cfg.columns)
                columnSpacing: 14
                rowSpacing: 10

                SplashyLineChart {
                    visible: cfg.showCpu
                    Layout.fillWidth: true
                    theme: lifecycle.theme
                    label: "CPU %"
                    valueText: "%" + sys.cpuUsage.toFixed(1) + " · " + sys.cpuFreqGhz.toFixed(2) + "GHz"
                    samples: sys.cpuHistory
                }
                SplashyLineChart {
                    visible: cfg.showCpu
                    Layout.fillWidth: true
                    theme: lifecycle.theme
                    label: "CPU Temp"
                    valueText: root.fmt(sys.cpuTemp, " °C", 1)
                    samples: sys.cpuTempHistory
                    maxValue: 105
                }
                SplashyLineChart {
                    visible: cfg.showIgpu
                    Layout.fillWidth: true
                    theme: lifecycle.theme
                    label: "iGPU"
                    valueText: root.fmt(sys.igpuUsage, "%", 1) + " · " + root.fmt(sys.igpuFreqMhz, "MHz", 0)
                    samples: sys.igpuHistory
                }
                SplashyLineChart {
                    visible: cfg.showDgpu
                    Layout.fillWidth: true
                    theme: lifecycle.theme
                    label: "dGPU"
                    valueText: root.fmt(sys.dgpuUsage, "%", 0) + " · " + root.fmt(sys.dgpuTemp, "°C", 0)
                    samples: sys.dgpuHistory
                }
                SplashyLineChart {
                    visible: cfg.showRam
                    Layout.fillWidth: true
                    theme: lifecycle.theme
                    label: "RAM"
                    valueText: sys.ramUsedGb.toFixed(1) + "/" + sys.ramTotalGb.toFixed(1) + " GiB"
                    samples: sys.ramHistory
                }
                SplashyLineChart {
                    visible: cfg.showSwap
                    Layout.fillWidth: true
                    theme: lifecycle.theme
                    label: "Swap"
                    valueText: sys.swapUsedGb.toFixed(1) + "/" + sys.swapTotalGb.toFixed(1) + " GiB"
                    samples: sys.swapHistory
                }
                SplashyLineChart {
                    visible: cfg.showNetwork
                    Layout.fillWidth: true
                    theme: lifecycle.theme
                    label: "Net ↓ (" + sys.netInterface + ")"
                    valueText: sys.formatSpeed(sys.netDownKbps)
                    samples: sys.netDownHistory
                    autoScale: true
                }
                SplashyLineChart {
                    visible: cfg.showNetwork
                    Layout.fillWidth: true
                    theme: lifecycle.theme
                    label: "Net ↑"
                    valueText: sys.formatSpeed(sys.netUpKbps)
                    samples: sys.netUpHistory
                    autoScale: true
                }
            }

            // MODE 5: PIE CHART (PastaGrafiği)
            Flow {
                visible: root.mode === "PieChart"
                width: parent.width
                height: visible ? implicitHeight : 0
                spacing: 12

                SplashyPieChart {
                    visible: cfg.showCpu
                    theme: lifecycle.theme
                    label: "CPU"
                    centerText: Math.round(sys.cpuUsage) + "%"
                    value: sys.cpuUsage / 100.0
                }
                SplashyPieChart {
                    visible: cfg.showIgpu && sys.igpuUsage >= 0
                    theme: lifecycle.theme
                    label: "iGPU"
                    centerText: Math.round(sys.igpuUsage) + "%"
                    value: sys.igpuUsage / 100.0
                }
                SplashyPieChart {
                    visible: cfg.showDgpu && sys.dgpuUsage >= 0
                    theme: lifecycle.theme
                    label: "dGPU"
                    centerText: Math.round(sys.dgpuUsage) + "%"
                    value: sys.dgpuUsage / 100.0
                }
                SplashyPieChart {
                    visible: cfg.showRam
                    theme: lifecycle.theme
                    label: "RAM"
                    centerText: Math.round(sys.ramPercent) + "%"
                    value: sys.ramPercent / 100.0
                }
                SplashyPieChart {
                    visible: cfg.showSwap && sys.swapTotalGb > 0
                    theme: lifecycle.theme
                    label: "Swap"
                    centerText: Math.round(sys.swapPercent) + "%"
                    value: sys.swapPercent / 100.0
                }
                SplashyPieChart {
                    visible: cfg.showBattery && sys.batteryPresent
                    theme: lifecycle.theme
                    label: lifecycle.theme.tr.sys_pie_battery || "Battery"
                    centerText: Math.round(sys.batteryPercent) + "%"
                    value: sys.batteryPercent / 100.0
                }
                Repeater {
                    model: cfg.showDisks ? sys.disks : []
                    SplashyPieChart {
                        required property var modelData
                        theme: lifecycle.theme
                        label: modelData.name
                        centerText: Math.round(modelData.percent) + "%"
                        value: modelData.percent / 100.0
                    }
                }
            }
        }
    }
}
