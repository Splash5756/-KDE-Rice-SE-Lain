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

    // Build flat structured metric list filtered by group switches AND per-row hiddenMetrics
    function buildRows() {
        const hidden = {}
        const hParts = String(cfg.hiddenMetrics || "").split(",")
        for (let i = 0; i < hParts.length; ++i) {
            const k = hParts[i].trim()
            if (k.length > 0) hidden[k] = true
        }

        const rows = []
        const add = (id, group, label, value, pct) => {
            if (hidden[id]) return
            rows.push({
                id: id,
                group: group,
                label: label,
                value: value,
                pct: pct === undefined ? -1 : pct
            })
        }

        if (cfg.showSystem) {
            add("sys_computer", "SYS", "Bilgisayar", sys.computerName)
            add("sys_user", "SYS", "Kullanıcı", sys.userName + "@" + sys.hostName)
            add("sys_os", "SYS", "OS", sys.osName + (sys.osVersion ? (" " + sys.osVersion) : ""))
            add("sys_uptime", "SYS", "Uptime", sys.uptimeText)
        }
        if (cfg.showCpu) {
            add("cpu_model", "CPU", "CPU Model", sys.cpuModel)
            add("cpu_arch", "CPU", "Mimari / Çekirdek", sys.cpuArch + " · " + sys.cpuCores + "C/" + sys.cpuThreads + "T")
            add("cpu_usage", "CPU", "CPU Kullanım", "%" + sys.cpuUsage.toFixed(1), sys.cpuUsage / 100.0)
            add("cpu_temp", "CPU", "CPU Sıcaklık", fmt(sys.cpuTemp, " °C", 1), sys.cpuTemp >= 0 ? sys.cpuTemp / 100.0 : -1)
            add("cpu_freq", "CPU", "CPU Frekans", sys.cpuFreqGhz.toFixed(2) + " GHz")
            add("cpu_watt", "CPU", "CPU Güç", fmt(sys.cpuWatt, " W", 1))
        }
        if (cfg.showIgpu) {
            add("igpu_usage", "iGPU", "iGPU Kullanım", fmt(sys.igpuUsage, "%", 1), sys.igpuUsage >= 0 ? sys.igpuUsage / 100.0 : -1)
            add("igpu_temp", "iGPU", "iGPU Sıcaklık", fmt(sys.igpuTemp, " °C", 0))
            add("igpu_freq", "iGPU", "iGPU Frekans", fmt(sys.igpuFreqMhz, " MHz", 0))
            add("igpu_watt", "iGPU", "iGPU Güç", fmt(sys.igpuWatt, " W", 1))
            add("igpu_mem", "iGPU", "iGPU Bellek", sys.igpuMemUsedMb >= 0 ? (sys.igpuMemUsedMb.toFixed(0) + (sys.igpuMemTotalMb > 0 ? "/" + sys.igpuMemTotalMb.toFixed(0) : "") + " MiB") : "Paylaşımlı")
        }
        if (cfg.showDgpu) {
            add("dgpu_usage", "dGPU", "dGPU Kullanım", fmt(sys.dgpuUsage, "%", 0), sys.dgpuUsage >= 0 ? sys.dgpuUsage / 100.0 : -1)
            add("dgpu_temp", "dGPU", "dGPU Sıcaklık", fmt(sys.dgpuTemp, " °C", 0), sys.dgpuTemp >= 0 ? sys.dgpuTemp / 100.0 : -1)
            add("dgpu_freq", "dGPU", "dGPU Frekans", fmt(sys.dgpuFreqMhz, " MHz", 0))
            add("dgpu_watt", "dGPU", "dGPU Güç", fmt(sys.dgpuWatt, " W", 1))
            add("dgpu_mem", "dGPU", "dGPU Bellek", sys.dgpuMemUsedMb >= 0 ? (sys.dgpuMemUsedMb.toFixed(0) + " / " + sys.dgpuMemTotalMb.toFixed(0) + " MiB") : "N/A", sys.dgpuMemTotalMb > 0 ? sys.dgpuMemPercent / 100.0 : -1)
        }
        if (cfg.showRam) {
            add("ram_used", "RAM", "RAM Kullanılan", sys.ramUsedGb.toFixed(2) + " / " + sys.ramTotalGb.toFixed(2) + " GiB (%" + sys.ramPercent.toFixed(1) + ")", sys.ramPercent / 100.0)
            add("ram_free", "RAM", "RAM Boş / MHz", sys.ramFreeGb.toFixed(2) + " GiB" + (sys.ramFreqMhz > 0 ? (" · " + sys.ramFreqMhz + " MHz") : ""))
        }
        if (cfg.showSwap) {
            add("swap_used", "SWAP", "Swap Kullanılan", sys.swapUsedGb.toFixed(2) + " / " + sys.swapTotalGb.toFixed(2) + " GiB (%" + sys.swapPercent.toFixed(1) + ")", sys.swapPercent / 100.0)
            add("swap_free", "SWAP", "Swap Boş", sys.swapFreeGb.toFixed(2) + " GiB")
        }
        if (cfg.showBattery && sys.batteryPresent) {
            add("battery", "BAT", "Şarj / Pil", "%" + sys.batteryPercent.toFixed(0) + " · " + sys.batteryStatus + (sys.batteryWatt >= 0 ? (" (" + sys.batteryWatt.toFixed(1) + "W)") : ""), sys.batteryPercent / 100.0)
        }
        if (cfg.showNetwork) {
            add("net_iface", "NET", "Ağ Arayüzü", sys.netInterface)
            add("net_speed", "NET", "İndirme / Yükleme", "↓ " + sys.formatSpeed(sys.netDownKbps) + "  ↑ " + sys.formatSpeed(sys.netUpKbps))
            add("net_total", "NET", "Toplam Trafik", "RX " + sys.netTotalRxGb.toFixed(2) + " GiB · TX " + sys.netTotalTxGb.toFixed(2) + " GiB")
        }
        if (cfg.showDisks && sys.disks) {
            for (let i = 0; i < sys.disks.length; ++i) {
                const d = sys.disks[i]
                add("disk_" + i, "DISK", d.name + " (" + d.mountPoint + ")",
                    d.usedGb.toFixed(1) + "/" + d.totalGb.toFixed(1) + " GiB · Boş " + d.freeGb.toFixed(1) + " GiB (%" + d.percent.toFixed(1) + ")",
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
                            visible: cfg.showBars && modelData.pct >= 0
                            theme: lifecycle.theme
                            value: Math.max(0, modelData.pct)
                            Layout.fillWidth: true
                            Layout.minimumWidth: 46
                        }

                        Item {
                            visible: !cfg.showBars || modelData.pct < 0
                            Layout.fillWidth: true
                        }

                        Text {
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
                        text: "GRUP"
                        color: lifecycle.theme.accent
                        font.family: lifecycle.theme.monoFont
                        font.pixelSize: lifecycle.theme.baseFontSize
                        font.bold: true
                        Layout.preferredWidth: 46
                    }
                    Text {
                        text: "METRİK"
                        color: lifecycle.theme.accent
                        font.family: lifecycle.theme.monoFont
                        font.pixelSize: lifecycle.theme.baseFontSize
                        font.bold: true
                        Layout.preferredWidth: 140
                    }
                    Text {
                        text: "DEĞER"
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
                    label: "Pil"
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
