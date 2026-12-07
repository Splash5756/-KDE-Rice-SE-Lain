import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.plasma.plasmoid
import org.kde.plasma.core as PlasmaCore
import org.kde.kirigami as Kirigami
import "splashy"

PlasmoidItem {
    id: root

    Plasmoid.backgroundHints: PlasmaCore.Types.NoBackground
    toolTipMainText: ""
    toolTipSubText: ""
    readonly property var cfg: plasmoid.configuration

    SplashyThemeEngine {
        id: splashyTheme
        themeFilePath: cfg.customThemePath
    }

    SplashySystemControl {
        id: ctrl
        active: true
        pollRateMs: cfg.pollRateMs
    }

    // Right Floating Panel content
    compactRepresentation: Item {
        id: sysCompact
        Layout.preferredWidth: barRow.implicitWidth + 20
        Layout.minimumWidth: barRow.implicitWidth + 20
        Layout.fillHeight: true

        function formatBatteryTime() {
            const mins = ctrl.batteryMinutesRemaining
            if (mins <= 0) return ""
            const h = Math.floor(mins / 60)
            const m = mins % 60
            const isTr = splashyTheme.resolvedLanguage === "tr"
            let dur = ""
            if (h > 0 && m > 0) dur = isTr ? (h + " sa " + m + " dk") : (h + "h " + m + "m")
            else if (h > 0) dur = isTr ? (h + " sa") : (h + "h")
            else dur = isTr ? (m + " dk") : (m + "m")
            const charging = ctrl.batteryStatus.toLowerCase().indexOf("charging") >= 0
                && ctrl.batteryStatus.toLowerCase().indexOf("discharging") < 0
            if (charging) {
                return dur + " " + (splashyTheme.tr.hover_bat_until_full || "until full")
            }
            return dur + " " + (splashyTheme.tr.hover_bat_remaining || "remaining")
        }

        function localizedBtMode(mode) {
            const isTr = splashyTheme.resolvedLanguage === "tr"
            if (!isTr) return mode
            return String(mode)
                .replace("Call / Mic", "Arama / Mik")
                .replace("Audio", "Ses")
                .replace("Call", "Arama")
                .replace("Input", "Giriş")
        }

        function localizedBatStatus() {
            const s = String(ctrl.batteryStatus || "").toLowerCase()
            if (s.indexOf("discharging") >= 0) return splashyTheme.tr.hover_bat_discharging || "Discharging"
            if (s.indexOf("charging") >= 0) return splashyTheme.tr.hover_bat_charging || "Charging"
            if (s.indexOf("full") >= 0) return splashyTheme.tr.hover_bat_full || "Full"
            return ctrl.batteryStatus
        }

        Connections {
            target: root
            function onExpandedChanged() {
                if (root.expanded) sysHover.hideNow()
            }
        }

        SplashyHoverPopup {
            id: sysHover
            theme: splashyTheme
            location: Plasmoid.location
            minCardWidth: 230
            maxCardWidth: 330
            contentWidth: {
                if (activeTag === "audio") return 260
                if (activeTag === "wifi") return 235
                if (activeTag === "bluetooth") return 275
                return 245
            }
            contentHeight: {
                if (activeTag === "audio") return audioHoverCol.implicitHeight
                if (activeTag === "wifi") return wifiHoverCol.implicitHeight
                if (activeTag === "bluetooth") return btHoverCol.implicitHeight
                return batHoverCol.implicitHeight
            }

            onAboutToShow: ctrl.refreshHoverDetails()

            // 1. Audio Hover: Volume + Output & Input Devices
            ColumnLayout {
                id: audioHoverCol
                visible: sysHover.activeTag === "audio"
                width: parent.width
                spacing: 7

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 7
                    Kirigami.Icon { Layout.preferredWidth: 16; Layout.preferredHeight: 16; source: ctrl.audioIconName }
                    Text {
                        text: splashyTheme.tr.cc_audio || "Audio"
                        color: splashyTheme.text
                        font.family: splashyTheme.monoFont
                        font.pixelSize: splashyTheme.baseFontSize + 1
                        font.bold: true
                    }
                    Item { Layout.fillWidth: true }
                    Text {
                        text: ctrl.muted ? (splashyTheme.tr.common_muted || "Muted") : (ctrl.volume + "%")
                        color: ctrl.muted ? splashyTheme.muted : splashyTheme.runnerAccent
                        font.family: splashyTheme.monoFont
                        font.pixelSize: splashyTheme.baseFontSize + 1
                        font.bold: true
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    height: 4
                    radius: 2
                    color: splashyTheme.withAlpha(splashyTheme.panelHover, 0.7)
                    Rectangle {
                        height: parent.height
                        radius: 2
                        width: ctrl.muted ? 0 : Math.min(parent.width, parent.width * (ctrl.volume / 100.0))
                        color: ctrl.volume > 100 ? splashyTheme.warning : splashyTheme.runnerAccent
                    }
                }

                Rectangle { Layout.fillWidth: true; height: 1; color: splashyTheme.withAlpha(splashyTheme.panelSeparatorColor, 0.55) }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2
                    Text {
                        text: splashyTheme.tr.hover_audio_output || "Output"
                        color: splashyTheme.muted
                        font.family: splashyTheme.monoFont
                        font.pixelSize: Math.max(8, splashyTheme.baseFontSize - 2)
                    }
                    Text {
                        Layout.fillWidth: true
                        text: ctrl.defaultOutputName.length > 0 ? ctrl.defaultOutputName : "—"
                        color: splashyTheme.textSecondary
                        font.family: splashyTheme.monoFont
                        font.pixelSize: splashyTheme.baseFontSize
                        elide: Text.ElideRight
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2
                    RowLayout {
                        Layout.fillWidth: true
                        Text {
                            text: splashyTheme.tr.hover_audio_input || "Input"
                            color: splashyTheme.muted
                            font.family: splashyTheme.monoFont
                            font.pixelSize: Math.max(8, splashyTheme.baseFontSize - 2)
                        }
                        Item { Layout.fillWidth: true }
                        Text {
                            text: ctrl.micMuted ? (splashyTheme.tr.common_muted || "Muted") : (ctrl.micVolume + "%")
                            color: ctrl.micMuted ? splashyTheme.muted : splashyTheme.textSecondary
                            font.family: splashyTheme.monoFont
                            font.pixelSize: Math.max(8, splashyTheme.baseFontSize - 2)
                        }
                    }
                    Text {
                        Layout.fillWidth: true
                        text: ctrl.defaultInputName.length > 0 ? ctrl.defaultInputName : "—"
                        color: splashyTheme.textSecondary
                        font.family: splashyTheme.monoFont
                        font.pixelSize: splashyTheme.baseFontSize
                        elide: Text.ElideRight
                    }
                }
            }

            // 2. Wi-Fi Hover: Status, SSID, Signal, IP
            ColumnLayout {
                id: wifiHoverCol
                visible: sysHover.activeTag === "wifi"
                width: parent.width
                spacing: 7

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 7
                    Kirigami.Icon { Layout.preferredWidth: 16; Layout.preferredHeight: 16; source: ctrl.wifiIconName }
                    Text {
                        text: "Wi-Fi"
                        color: splashyTheme.text
                        font.family: splashyTheme.monoFont
                        font.pixelSize: splashyTheme.baseFontSize + 1
                        font.bold: true
                    }
                    Item { Layout.fillWidth: true }
                    Text {
                        text: !ctrl.wifiEnabled
                            ? (splashyTheme.tr.common_off || "Off")
                            : (ctrl.wifiName.length > 0 ? (splashyTheme.tr.hover_connected || "Connected") : (splashyTheme.tr.hover_disconnected || "Disconnected"))
                        color: (ctrl.wifiEnabled && ctrl.wifiName.length > 0) ? splashyTheme.runnerAccent : splashyTheme.muted
                        font.family: splashyTheme.monoFont
                        font.pixelSize: Math.max(9, splashyTheme.baseFontSize - 1)
                        font.bold: true
                    }
                }

                Rectangle { visible: ctrl.wifiEnabled && ctrl.wifiName.length > 0; Layout.fillWidth: true; height: 1; color: splashyTheme.withAlpha(splashyTheme.panelSeparatorColor, 0.55) }

                ColumnLayout {
                    visible: ctrl.wifiEnabled && ctrl.wifiName.length > 0
                    Layout.fillWidth: true
                    spacing: 4
                    RowLayout {
                        Layout.fillWidth: true
                        Text {
                            Layout.fillWidth: true
                            text: ctrl.wifiName
                            color: splashyTheme.text
                            font.family: splashyTheme.monoFont
                            font.pixelSize: splashyTheme.baseFontSize
                            font.bold: true
                            elide: Text.ElideRight
                        }
                        Text {
                            text: ctrl.wifiSignal + "%"
                            color: splashyTheme.textSecondary
                            font.family: splashyTheme.monoFont
                            font.pixelSize: Math.max(9, splashyTheme.baseFontSize - 1)
                        }
                    }
                    Rectangle {
                        Layout.fillWidth: true
                        height: 4
                        radius: 2
                        color: splashyTheme.withAlpha(splashyTheme.panelHover, 0.7)
                        Rectangle {
                            height: parent.height
                            radius: 2
                            width: parent.width * Math.max(0, Math.min(1, ctrl.wifiSignal / 100.0))
                            color: splashyTheme.runnerAccent
                        }
                    }
                    Text {
                        visible: ctrl.wifiIp.length > 0
                        text: "IP: " + ctrl.wifiIp
                        color: splashyTheme.muted
                        font.family: splashyTheme.monoFont
                        font.pixelSize: Math.max(9, splashyTheme.baseFontSize - 1)
                    }
                }
            }

            // 3. Bluetooth Hover: Connected Devices + Connection Modes + Battery
            ColumnLayout {
                id: btHoverCol
                visible: sysHover.activeTag === "bluetooth"
                width: parent.width
                spacing: 7

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 7
                    Kirigami.Icon { Layout.preferredWidth: 16; Layout.preferredHeight: 16; source: ctrl.bluetoothIconName }
                    Text {
                        text: "Bluetooth"
                        color: splashyTheme.text
                        font.family: splashyTheme.monoFont
                        font.pixelSize: splashyTheme.baseFontSize + 1
                        font.bold: true
                    }
                    Item { Layout.fillWidth: true }
                    Text {
                        text: !ctrl.bluetoothEnabled
                            ? (splashyTheme.tr.common_off || "Off")
                            : (ctrl.connectedBluetoothDevices.length > 0
                                ? (ctrl.connectedBluetoothDevices.length + " " + (splashyTheme.tr.hover_bt_connected_short || "connected"))
                                : (splashyTheme.tr.common_on || "On"))
                        color: ctrl.bluetoothConnected ? splashyTheme.runnerAccent : splashyTheme.muted
                        font.family: splashyTheme.monoFont
                        font.pixelSize: Math.max(9, splashyTheme.baseFontSize - 1)
                        font.bold: true
                    }
                }

                Rectangle { visible: ctrl.bluetoothEnabled; Layout.fillWidth: true; height: 1; color: splashyTheme.withAlpha(splashyTheme.panelSeparatorColor, 0.55) }

                Repeater {
                    model: ctrl.bluetoothEnabled ? ctrl.connectedBluetoothDevices : []
                    ColumnLayout {
                        required property var modelData
                        Layout.fillWidth: true
                        spacing: 3

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 6
                            Kirigami.Icon { Layout.preferredWidth: 15; Layout.preferredHeight: 15; source: modelData.icon || "bluetooth-connected" }
                            Text {
                                Layout.fillWidth: true
                                text: modelData.name || ""
                                color: splashyTheme.text
                                font.family: splashyTheme.monoFont
                                font.pixelSize: splashyTheme.baseFontSize
                                font.bold: true
                                elide: Text.ElideRight
                            }
                            Rectangle {
                                visible: Number(modelData.battery) >= 0
                                Layout.preferredWidth: btBatLbl.implicitWidth + 10
                                Layout.preferredHeight: 17
                                radius: 5
                                color: Number(modelData.battery) <= 20
                                    ? splashyTheme.withAlpha(splashyTheme.critical, 0.35)
                                    : splashyTheme.withAlpha(splashyTheme.panelActive, 0.65)
                                border.width: 1
                                border.color: Number(modelData.battery) <= 20
                                    ? splashyTheme.withAlpha(splashyTheme.critical, 0.7)
                                    : splashyTheme.withAlpha(splashyTheme.runnerBorderColor, 0.55)
                                Text {
                                    id: btBatLbl
                                    anchors.centerIn: parent
                                    text: Number(modelData.battery) + "%"
                                    color: Number(modelData.battery) <= 20 ? splashyTheme.critical : splashyTheme.text
                                    font.family: splashyTheme.monoFont
                                    font.pixelSize: 9
                                    font.bold: true
                                }
                            }
                        }

                        Flow {
                            visible: modelData.modes && modelData.modes.length > 0
                            Layout.fillWidth: true
                            Layout.leftMargin: 21
                            spacing: 4
                            Repeater {
                                model: modelData.modes || []
                                Rectangle {
                                    required property string modelData
                                    width: modeLbl.implicitWidth + 10
                                    height: 16
                                    radius: 4
                                    color: splashyTheme.withAlpha(splashyTheme.runnerAccent, 0.20)
                                    border.width: 1
                                    border.color: splashyTheme.withAlpha(splashyTheme.runnerAccent, 0.45)
                                    Text {
                                        id: modeLbl
                                        anchors.centerIn: parent
                                        text: sysCompact.localizedBtMode(modelData)
                                        color: splashyTheme.textSecondary
                                        font.family: splashyTheme.monoFont
                                        font.pixelSize: 8
                                    }
                                }
                            }
                        }
                    }
                }

                Text {
                    visible: ctrl.bluetoothEnabled && ctrl.connectedBluetoothDevices.length === 0
                    text: splashyTheme.tr.hover_bt_none || "No devices connected"
                    color: splashyTheme.muted
                    font.family: splashyTheme.monoFont
                    font.pixelSize: Math.max(9, splashyTheme.baseFontSize - 1)
                }
            }

            // 4. Battery Hover: Percent, Status, Remaining Time, Watts, Power Profile
            ColumnLayout {
                id: batHoverCol
                visible: sysHover.activeTag === "battery"
                width: parent.width
                spacing: 7

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 7
                    Kirigami.Icon { Layout.preferredWidth: 16; Layout.preferredHeight: 16; source: ctrl.batteryIconName }
                    Text {
                        text: splashyTheme.tr.cc_battery_prefix || "Battery"
                        color: splashyTheme.text
                        font.family: splashyTheme.monoFont
                        font.pixelSize: splashyTheme.baseFontSize + 1
                        font.bold: true
                    }
                    Item { Layout.fillWidth: true }
                    Text {
                        text: ctrl.batteryPercent + "%"
                        color: ctrl.batteryPercent <= 20 ? splashyTheme.critical : splashyTheme.runnerAccent
                        font.family: splashyTheme.monoFont
                        font.pixelSize: splashyTheme.baseFontSize + 1
                        font.bold: true
                    }
                }

                Rectangle {
                    Layout.fillWidth: true
                    height: 4
                    radius: 2
                    color: splashyTheme.withAlpha(splashyTheme.panelHover, 0.7)
                    Rectangle {
                        height: parent.height
                        radius: 2
                        width: parent.width * Math.max(0, Math.min(1, ctrl.batteryPercent / 100.0))
                        color: ctrl.batteryPercent <= 20 ? splashyTheme.critical : splashyTheme.runnerAccent
                    }
                }

                Rectangle { Layout.fillWidth: true; height: 1; color: splashyTheme.withAlpha(splashyTheme.panelSeparatorColor, 0.55) }

                Text {
                    text: sysCompact.localizedBatStatus() + (sysCompact.formatBatteryTime().length > 0 ? (" · " + sysCompact.formatBatteryTime()) : "")
                    color: splashyTheme.textSecondary
                    font.family: splashyTheme.monoFont
                    font.pixelSize: Math.max(9, splashyTheme.baseFontSize - 1)
                    Layout.fillWidth: true
                    elide: Text.ElideRight
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8
                    Text {
                        visible: ctrl.batteryPowerWatts > 0.1
                        text: ctrl.batteryPowerWatts.toFixed(1) + " W"
                        color: splashyTheme.muted
                        font.family: splashyTheme.monoFont
                        font.pixelSize: Math.max(9, splashyTheme.baseFontSize - 1)
                    }
                    Item { Layout.fillWidth: true }
                    Text {
                        text: (splashyTheme.tr.cc_power_profile || "Power Mode") + ": " + ctrl.powerProfile
                        color: splashyTheme.muted
                        font.family: splashyTheme.monoFont
                        font.pixelSize: Math.max(9, splashyTheme.baseFontSize - 1)
                    }
                }
            }
        }

        Rectangle {
            anchors.fill: parent
            anchors.margins: 3
            radius: Math.max(6, splashyTheme.panelCornerRadius - 4)
            color: root.expanded
                ? splashyTheme.withAlpha(splashyTheme.panelActive, 0.7)
                : ((audioZoneMa.containsMouse || wifiZoneMa.containsMouse || btZoneMa.containsMouse || batZoneMa.containsMouse || pwrZoneMa.containsMouse)
                    ? splashyTheme.withAlpha(splashyTheme.panelHover, 0.55)
                    : "transparent")
            Behavior on color { ColorAnimation { duration: 120 } }

            Row {
                id: barRow
                anchors.centerIn: parent
                spacing: 4

                // Audio zone
                Rectangle {
                    id: audioZone
                    width: audioInnerRow.implicitWidth + 8
                    height: 28
                    radius: Math.max(5, splashyTheme.panelCornerRadius - 5)
                    anchors.verticalCenter: parent.verticalCenter
                    color: audioZoneMa.containsMouse ? splashyTheme.withAlpha(splashyTheme.panelHover, 0.75) : "transparent"
                    Behavior on color { ColorAnimation { duration: 100 } }

                    Row {
                        id: audioInnerRow
                        anchors.centerIn: parent
                        spacing: 4
                        Kirigami.Icon {
                            width: 17; height: 17
                            source: ctrl.audioIconName
                            opacity: ctrl.muted ? 0.5 : 1.0
                            anchors.verticalCenter: parent.verticalCenter
                        }
                        Text {
                            text: ctrl.volume + "%"
                            color: ctrl.muted ? splashyTheme.muted : splashyTheme.text
                            font.family: splashyTheme.monoFont
                            font.pixelSize: splashyTheme.baseFontSize
                            anchors.verticalCenter: parent.verticalCenter
                        }
                    }

                    MouseArea {
                        id: audioZoneMa
                        anchors.fill: parent
                        hoverEnabled: true
                        acceptedButtons: Qt.LeftButton | Qt.MiddleButton
                        cursorShape: Qt.PointingHandCursor
                        onEntered: if (!root.expanded) sysHover.enter("audio", audioZone)
                        onExited: sysHover.leave("audio")
                        onClicked: mouse => {
                            if (mouse.button === Qt.MiddleButton) {
                                ctrl.toggleMute()
                            } else {
                                sysHover.hideNow()
                                ctrl.refreshNow()
                                root.expanded = !root.expanded
                            }
                        }
                        onWheel: wheel => {
                            ctrl.setVolume(ctrl.volume + (wheel.angleDelta.y > 0 ? 5 : -5))
                        }
                    }
                }

                // Wi-Fi zone
                Rectangle {
                    id: wifiZone
                    width: 26
                    height: 28
                    radius: Math.max(5, splashyTheme.panelCornerRadius - 5)
                    anchors.verticalCenter: parent.verticalCenter
                    color: wifiZoneMa.containsMouse ? splashyTheme.withAlpha(splashyTheme.panelHover, 0.75) : "transparent"
                    Behavior on color { ColorAnimation { duration: 100 } }

                    Kirigami.Icon {
                        anchors.centerIn: parent
                        width: 17; height: 17
                        source: ctrl.wifiIconName
                        opacity: ctrl.wifiEnabled ? 1.0 : 0.65
                    }

                    MouseArea {
                        id: wifiZoneMa
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onEntered: if (!root.expanded) sysHover.enter("wifi", wifiZone)
                        onExited: sysHover.leave("wifi")
                        onClicked: {
                            sysHover.hideNow()
                            ctrl.refreshNow()
                            root.expanded = !root.expanded
                        }
                    }
                }

                // Bluetooth zone
                Rectangle {
                    id: btZone
                    width: 26
                    height: 28
                    radius: Math.max(5, splashyTheme.panelCornerRadius - 5)
                    anchors.verticalCenter: parent.verticalCenter
                    color: btZoneMa.containsMouse ? splashyTheme.withAlpha(splashyTheme.panelHover, 0.75) : "transparent"
                    Behavior on color { ColorAnimation { duration: 100 } }

                    Kirigami.Icon {
                        anchors.centerIn: parent
                        width: 16; height: 16
                        source: ctrl.bluetoothIconName
                        opacity: ctrl.bluetoothEnabled ? 1.0 : 0.55
                    }

                    MouseArea {
                        id: btZoneMa
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onEntered: if (!root.expanded) sysHover.enter("bluetooth", btZone)
                        onExited: sysHover.leave("bluetooth")
                        onClicked: {
                            sysHover.hideNow()
                            ctrl.refreshNow()
                            root.expanded = !root.expanded
                        }
                    }
                }

                // Battery zone
                Rectangle {
                    id: batZone
                    visible: ctrl.batteryPresent
                    width: batInnerRow.implicitWidth + 8
                    height: 28
                    radius: Math.max(5, splashyTheme.panelCornerRadius - 5)
                    anchors.verticalCenter: parent.verticalCenter
                    color: batZoneMa.containsMouse ? splashyTheme.withAlpha(splashyTheme.panelHover, 0.75) : "transparent"
                    Behavior on color { ColorAnimation { duration: 100 } }

                    Row {
                        id: batInnerRow
                        anchors.centerIn: parent
                        spacing: 4
                        Kirigami.Icon {
                            width: 17; height: 17
                            source: ctrl.batteryIconName
                            anchors.verticalCenter: parent.verticalCenter
                        }
                        Text {
                            text: ctrl.batteryPercent + "%"
                            color: ctrl.batteryPercent <= 20 ? splashyTheme.critical : splashyTheme.textSecondary
                            font.family: splashyTheme.monoFont
                            font.pixelSize: splashyTheme.baseFontSize
                            anchors.verticalCenter: parent.verticalCenter
                        }
                    }

                    MouseArea {
                        id: batZoneMa
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        property int wheelAccum: 0
                        onEntered: if (!root.expanded) sysHover.enter("battery", batZone)
                        onExited: { wheelAccum = 0; sysHover.leave("battery") }
                        onWheel: wheel => {
                            wheelAccum += wheel.angleDelta.y
                            if (Math.abs(wheelAccum) >= 60) {
                                ctrl.stepPowerProfile(wheelAccum > 0 ? 1 : -1)
                                wheelAccum = 0
                            }
                            wheel.accepted = true
                        }
                        onClicked: {
                            sysHover.hideNow()
                            ctrl.refreshNow()
                            root.expanded = !root.expanded
                        }
                    }
                }

                // Power button zone
                Rectangle {
                    id: pwrZone
                    width: 26
                    height: 28
                    radius: Math.max(5, splashyTheme.panelCornerRadius - 5)
                    anchors.verticalCenter: parent.verticalCenter
                    color: pwrZoneMa.containsMouse ? splashyTheme.withAlpha(splashyTheme.panelHover, 0.75) : "transparent"
                    Behavior on color { ColorAnimation { duration: 100 } }

                    Kirigami.Icon {
                        anchors.centerIn: parent
                        width: 17; height: 17
                        source: "system-shutdown"
                    }

                    MouseArea {
                        id: pwrZoneMa
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onEntered: sysHover.hideNow()
                        onClicked: {
                            sysHover.hideNow()
                            ctrl.refreshNow()
                            root.expanded = !root.expanded
                        }
                    }
                }
            }
        }
    }

    // Unified Translucent-Purple Pro Control Center with expandable Wi-Fi, Bluetooth & Audio Sink sub-pages!
    fullRepresentation: Item {
        id: ccPopup
        Layout.minimumWidth: 386
        Layout.preferredWidth: 386
        Layout.minimumHeight: 492
        Layout.preferredHeight: 492
        implicitWidth: 386
        implicitHeight: 492

        property string activePage: "main" // "main" | "wifi" | "bluetooth" | "audio"
        property string pendingWifiSsid: ""

        // Block Plasma's "Paneli Yapılandır" menu when right-clicking anywhere inside Control Center!
        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.RightButton
            onClicked: mouse => { mouse.accepted = true }
        }

        Connections {
            target: root
            function onExpandedChanged() {
                if (root.expanded) {
                    ccPopup.activePage = "main"
                    ccPopup.pendingWifiSsid = ""
                    ctrl.refreshNow()
                }
            }
        }

        SplashyPanelIsland {
            anchors.fill: parent
            theme: splashyTheme
            drawBackground: false
            extraPaddingX: 2
            extraPaddingY: 4

            // ================= PAGE 0: MAIN CONTROL CENTER =================
            ColumnLayout {
                visible: ccPopup.activePage === "main"
                anchors.fill: parent
                spacing: 11

                // Header
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8

                    Column {
                        Text {
                            text: splashyTheme.tr.cc_title || "Control Center"
                            color: splashyTheme.text
                            font.family: splashyTheme.monoFont
                            font.pixelSize: splashyTheme.baseFontSize + 2
                            font.bold: true
                        }
                        Text {
                            text: ctrl.batteryPresent
                                ? ((splashyTheme.tr.cc_battery_prefix || "Battery") + " " + ctrl.batteryPercent + "% · " + ctrl.batteryStatus)
                                : "wired::control"
                            color: splashyTheme.muted
                            font.family: splashyTheme.monoFont
                            font.pixelSize: Math.max(9, splashyTheme.baseFontSize - 1)
                        }
                    }

                    Item { Layout.fillWidth: true }

                    Rectangle {
                        width: 32; height: 32; radius: 9
                        color: emBtnMa.containsMouse ? splashyTheme.panelHover : splashyTheme.withAlpha(splashyTheme.panelHover, 0.4)
                        Behavior on color { ColorAnimation { duration: 110 } }
                        Kirigami.Icon { anchors.centerIn: parent; width: 16; height: 16; source: "document-edit" }
                        MouseArea {
                            id: emBtnMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                            onClicked: { ctrl.toggleSafeEditMode(); root.expanded = false }
                        }
                        QQC2.ToolTip.visible: emBtnMa.containsMouse
                        QQC2.ToolTip.delay: 350
                        QQC2.ToolTip.text: splashyTheme.tr.cc_edit_mode_tip || "Toggle KDE Edit Mode safely"
                    }

                    Rectangle {
                        width: 32; height: 32; radius: 9
                        color: tmBtnMa.containsMouse ? splashyTheme.panelHover : splashyTheme.withAlpha(splashyTheme.panelHover, 0.4)
                        Behavior on color { ColorAnimation { duration: 110 } }
                        Kirigami.Icon { anchors.centerIn: parent; width: 17; height: 17; source: "preferences-desktop-theme" }
                        MouseArea {
                            id: tmBtnMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                            onClicked: { ctrl.launchThemeManager(); root.expanded = false }
                        }
                        QQC2.ToolTip.visible: tmBtnMa.containsMouse
                        QQC2.ToolTip.delay: 350
                        QQC2.ToolTip.text: splashyTheme.tr.apps_theme_manager_tooltip || "Splashy Theme Manager"
                    }

                    Rectangle {
                        width: 32; height: 32; radius: 9
                        color: lkBtnMa.containsMouse ? splashyTheme.panelHover : splashyTheme.withAlpha(splashyTheme.panelHover, 0.4)
                        Behavior on color { ColorAnimation { duration: 110 } }
                        Kirigami.Icon { anchors.centerIn: parent; width: 17; height: 17; source: "system-lock-screen" }
                        MouseArea {
                            id: lkBtnMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                            onClicked: { ctrl.powerAction("lock"); root.expanded = false }
                        }
                        QQC2.ToolTip.visible: lkBtnMa.containsMouse
                        QQC2.ToolTip.delay: 350
                        QQC2.ToolTip.text: splashyTheme.tr.power_lock_screen || "Lock Screen"
                    }
                }

                // 2x2 Tactile Quick-Toggle Cards (perfect left alignment + right › arrow for sub-menu!)
                GridLayout {
                    Layout.fillWidth: true
                    columns: 2
                    columnSpacing: 10
                    rowSpacing: 10

                    // 1. Wi-Fi Card + sub-page arrow
                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 58
                        radius: 12
                        color: ctrl.wifiEnabled
                            ? splashyTheme.withAlpha(splashyTheme.panelActive, 0.72)
                            : splashyTheme.withAlpha(splashyTheme.panelHover, 0.35)
                        Behavior on color { ColorAnimation { duration: 120 } }

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 10
                            anchors.rightMargin: 6
                            spacing: 8

                            Item {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                RowLayout {
                                    anchors.fill: parent
                                    spacing: 9
                                    Rectangle {
                                        Layout.preferredWidth: 32; Layout.preferredHeight: 32; radius: 16
                                        color: splashyTheme.withAlpha(splashyTheme.panelBg, 0.55)
                                        Kirigami.Icon { anchors.centerIn: parent; width: 17; height: 17; source: ctrl.wifiIconName; opacity: ctrl.wifiEnabled ? 1 : 0.65 }
                                    }
                                    ColumnLayout {
                                        Layout.fillWidth: true
                                        spacing: 1
                                        Text {
                                            Layout.fillWidth: true
                                            horizontalAlignment: Text.AlignLeft
                                            text: "Wi-Fi"
                                            color: splashyTheme.text
                                            font.family: splashyTheme.monoFont
                                            font.pixelSize: splashyTheme.baseFontSize + 1
                                            font.bold: true
                                        }
                                        Text {
                                            Layout.fillWidth: true
                                            horizontalAlignment: Text.AlignLeft
                                            text: ctrl.wifiEnabled ? (ctrl.wifiName || (splashyTheme.tr.common_on || "On")) : (splashyTheme.tr.common_off || "Off")
                                            color: splashyTheme.textSecondary
                                            font.family: splashyTheme.monoFont
                                            font.pixelSize: Math.max(9, splashyTheme.baseFontSize - 1)
                                            elide: Text.ElideRight
                                        }
                                    }
                                }
                                MouseArea {
                                    anchors.fill: parent
                                    acceptedButtons: Qt.LeftButton | Qt.RightButton
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: mouse => {
                                        if (mouse.button === Qt.RightButton) { ccPopup.activePage = "wifi"; ctrl.scanWifi() }
                                        else ctrl.toggleWifi()
                                        mouse.accepted = true
                                    }
                                }
                            }

                            Rectangle {
                                Layout.preferredWidth: 26; Layout.preferredHeight: 38; radius: 8
                                color: wfArrMa.containsMouse ? splashyTheme.withAlpha(splashyTheme.text, 0.15) : "transparent"
                                Text { anchors.centerIn: parent; text: "›"; color: splashyTheme.accent; font.pixelSize: 18 }
                                MouseArea {
                                    id: wfArrMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                                    onClicked: { ccPopup.activePage = "wifi"; ctrl.scanWifi() }
                                }
                            }
                        }
                    }

                    // 2. Bluetooth Card + sub-page arrow
                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 58
                        radius: 12
                        color: ctrl.bluetoothEnabled
                            ? splashyTheme.withAlpha(splashyTheme.panelActive, 0.72)
                            : splashyTheme.withAlpha(splashyTheme.panelHover, 0.35)
                        Behavior on color { ColorAnimation { duration: 120 } }

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 10
                            anchors.rightMargin: 6
                            spacing: 8

                            Item {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                RowLayout {
                                    anchors.fill: parent
                                    spacing: 9
                                    Rectangle {
                                        Layout.preferredWidth: 32; Layout.preferredHeight: 32; radius: 16
                                        color: splashyTheme.withAlpha(splashyTheme.panelBg, 0.55)
                                        Kirigami.Icon { anchors.centerIn: parent; width: 17; height: 17; source: ctrl.bluetoothIconName; opacity: ctrl.bluetoothEnabled ? 1 : 0.65 }
                                    }
                                    ColumnLayout {
                                        Layout.fillWidth: true
                                        spacing: 1
                                        Text {
                                            Layout.fillWidth: true
                                            horizontalAlignment: Text.AlignLeft
                                            text: "Bluetooth"
                                            color: splashyTheme.text
                                            font.family: splashyTheme.monoFont
                                            font.pixelSize: splashyTheme.baseFontSize + 1
                                            font.bold: true
                                        }
                                        Text {
                                            Layout.fillWidth: true
                                            horizontalAlignment: Text.AlignLeft
                                            text: ctrl.bluetoothEnabled ? (splashyTheme.tr.common_on || "On") : (splashyTheme.tr.common_off || "Off")
                                            color: splashyTheme.textSecondary
                                            font.family: splashyTheme.monoFont
                                            font.pixelSize: Math.max(9, splashyTheme.baseFontSize - 1)
                                            elide: Text.ElideRight
                                        }
                                    }
                                }
                                MouseArea {
                                    anchors.fill: parent
                                    acceptedButtons: Qt.LeftButton | Qt.RightButton
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: mouse => {
                                        if (mouse.button === Qt.RightButton) { ccPopup.activePage = "bluetooth"; ctrl.refreshBluetoothDevices() }
                                        else ctrl.toggleBluetooth()
                                        mouse.accepted = true
                                    }
                                }
                            }

                            Rectangle {
                                Layout.preferredWidth: 26; Layout.preferredHeight: 38; radius: 8
                                color: btArrMa.containsMouse ? splashyTheme.withAlpha(splashyTheme.text, 0.15) : "transparent"
                                Text { anchors.centerIn: parent; text: "›"; color: splashyTheme.accent; font.pixelSize: 18 }
                                MouseArea {
                                    id: btArrMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                                    onClicked: { ccPopup.activePage = "bluetooth"; ctrl.refreshBluetoothDevices() }
                                }
                            }
                        }
                    }

                    // 3. Audio Card + output sink picker arrow
                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 58
                        radius: 12
                        color: !ctrl.muted
                            ? splashyTheme.withAlpha(splashyTheme.panelActive, 0.72)
                            : splashyTheme.withAlpha(splashyTheme.panelHover, 0.35)
                        Behavior on color { ColorAnimation { duration: 120 } }

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 10
                            anchors.rightMargin: 6
                            spacing: 8

                            Item {
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                RowLayout {
                                    anchors.fill: parent
                                    spacing: 9
                                    Rectangle {
                                        Layout.preferredWidth: 32; Layout.preferredHeight: 32; radius: 16
                                        color: splashyTheme.withAlpha(splashyTheme.panelBg, 0.55)
                                        Kirigami.Icon { anchors.centerIn: parent; width: 17; height: 17; source: ctrl.muted ? "audio-volume-muted" : "audio-volume-high" }
                                    }
                                    ColumnLayout {
                                        Layout.fillWidth: true
                                        spacing: 1
                                        Text {
                                            Layout.fillWidth: true
                                            horizontalAlignment: Text.AlignLeft
                                            text: splashyTheme.tr.cc_audio || "Audio"
                                            color: splashyTheme.text
                                            font.family: splashyTheme.monoFont
                                            font.pixelSize: splashyTheme.baseFontSize + 1
                                            font.bold: true
                                        }
                                        Text {
                                            Layout.fillWidth: true
                                            horizontalAlignment: Text.AlignLeft
                                            text: ctrl.muted ? (splashyTheme.tr.common_muted || "Muted") : (ctrl.volume + "%")
                                            color: splashyTheme.textSecondary
                                            font.family: splashyTheme.monoFont
                                            font.pixelSize: Math.max(9, splashyTheme.baseFontSize - 1)
                                            elide: Text.ElideRight
                                        }
                                    }
                                }
                                MouseArea {
                                    anchors.fill: parent
                                    acceptedButtons: Qt.LeftButton | Qt.RightButton
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: mouse => {
                                        if (mouse.button === Qt.RightButton) { ccPopup.activePage = "audio"; ctrl.refreshAudioSinks() }
                                        else ctrl.toggleMute()
                                        mouse.accepted = true
                                    }
                                }
                            }

                            Rectangle {
                                Layout.preferredWidth: 26; Layout.preferredHeight: 38; radius: 8
                                color: auArrMa.containsMouse ? splashyTheme.withAlpha(splashyTheme.text, 0.15) : "transparent"
                                Text { anchors.centerIn: parent; text: "›"; color: splashyTheme.accent; font.pixelSize: 18 }
                                MouseArea {
                                    id: auArrMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                                    onClicked: { ccPopup.activePage = "audio"; ctrl.refreshAudioSinks() }
                                }
                            }
                        }
                    }

                    // 4. Power Profile Card
                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 58
                        radius: 12
                        color: ppMa.containsMouse
                            ? splashyTheme.panelActive
                            : splashyTheme.withAlpha(splashyTheme.panelActive, 0.55)
                        Behavior on color { ColorAnimation { duration: 120 } }

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 10
                            anchors.rightMargin: 10
                            spacing: 9
                            Rectangle {
                                Layout.preferredWidth: 32; Layout.preferredHeight: 32; radius: 16
                                color: splashyTheme.withAlpha(splashyTheme.panelBg, 0.55)
                                Kirigami.Icon { anchors.centerIn: parent; width: 17; height: 17; source: "power-profile" }
                            }
                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 1
                                Text {
                                    Layout.fillWidth: true
                                    horizontalAlignment: Text.AlignLeft
                                    text: splashyTheme.tr.cc_power_profile || "Power Mode"
                                    color: splashyTheme.text
                                    font.family: splashyTheme.monoFont
                                    font.pixelSize: splashyTheme.baseFontSize + 1
                                    font.bold: true
                                }
                                Text {
                                    Layout.fillWidth: true
                                    horizontalAlignment: Text.AlignLeft
                                    text: ctrl.powerProfile
                                    color: splashyTheme.textSecondary
                                    font.family: splashyTheme.monoFont
                                    font.pixelSize: Math.max(9, splashyTheme.baseFontSize - 1)
                                    elide: Text.ElideRight
                                }
                            }
                        }
                        MouseArea {
                            id: ppMa; anchors.fill: parent; hoverEnabled: true; acceptedButtons: Qt.LeftButton | Qt.RightButton; cursorShape: Qt.PointingHandCursor
                            onClicked: mouse => { if (mouse.button === Qt.LeftButton) ctrl.cyclePowerProfile(); mouse.accepted = true }
                        }
                    }
                }

                // Compact 2-pill KDE Quick Toggles: Night Light + Do Not Disturb
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10

                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 36
                        radius: 10
                        color: ctrl.nightLightEnabled
                            ? splashyTheme.withAlpha(splashyTheme.panelActive, 0.72)
                            : (nlMa.containsMouse ? splashyTheme.panelHover : splashyTheme.withAlpha(splashyTheme.panelHover, 0.35))
                        Behavior on color { ColorAnimation { duration: 120 } }
                        RowLayout {
                            anchors.fill: parent; anchors.leftMargin: 10; anchors.rightMargin: 10; spacing: 8
                            Kirigami.Icon { width: 16; height: 16; source: "redshift-status-on"; opacity: ctrl.nightLightEnabled ? 1.0 : 0.55 }
                            Text {
                                Layout.fillWidth: true
                                text: splashyTheme.tr.cc_night_light || "Night Light"
                                color: ctrl.nightLightEnabled ? splashyTheme.text : splashyTheme.textSecondary
                                font.family: splashyTheme.monoFont
                                font.pixelSize: splashyTheme.baseFontSize
                                elide: Text.ElideRight
                            }
                        }
                        MouseArea {
                            id: nlMa; anchors.fill: parent; hoverEnabled: true; acceptedButtons: Qt.LeftButton | Qt.RightButton; cursorShape: Qt.PointingHandCursor
                            onClicked: mouse => {
                                if (mouse.button === Qt.RightButton) { ctrl.openKcm("kcm_nightlight"); root.expanded = false }
                                else ctrl.toggleNightLight()
                                mouse.accepted = true
                            }
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 36
                        radius: 10
                        color: ctrl.dndEnabled
                            ? splashyTheme.withAlpha(splashyTheme.panelActive, 0.72)
                            : (dndMa.containsMouse ? splashyTheme.panelHover : splashyTheme.withAlpha(splashyTheme.panelHover, 0.35))
                        Behavior on color { ColorAnimation { duration: 120 } }
                        RowLayout {
                            anchors.fill: parent; anchors.leftMargin: 10; anchors.rightMargin: 10; spacing: 8
                            Kirigami.Icon { width: 16; height: 16; source: "notifications-disabled"; opacity: ctrl.dndEnabled ? 1.0 : 0.55 }
                            Text {
                                Layout.fillWidth: true
                                text: splashyTheme.tr.cc_dnd || "Do Not Disturb"
                                color: ctrl.dndEnabled ? splashyTheme.text : splashyTheme.textSecondary
                                font.family: splashyTheme.monoFont
                                font.pixelSize: splashyTheme.baseFontSize
                                elide: Text.ElideRight
                            }
                        }
                        MouseArea {
                            id: dndMa; anchors.fill: parent; hoverEnabled: true; acceptedButtons: Qt.LeftButton | Qt.RightButton; cursorShape: Qt.PointingHandCursor
                            onClicked: mouse => {
                                if (mouse.button === Qt.RightButton) { ctrl.openKcm("kcm_notifications"); root.expanded = false }
                                else ctrl.toggleDnd()
                                mouse.accepted = true
                            }
                        }
                    }
                }

                // Soft purple-glass Sliders Card (Volume, Microphone & Brightness — all themed!)
                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: slidersCol.implicitHeight + 20
                    radius: 12
                    color: splashyTheme.withAlpha(splashyTheme.panelHover, 0.38)

                    ColumnLayout {
                        id: slidersCol
                        anchors.fill: parent
                        anchors.margins: 10
                        spacing: 9

                        SplashySlider {
                            Layout.fillWidth: true
                            theme: splashyTheme
                            iconName: ctrl.audioIconName
                            value: ctrl.volume
                            from: 0
                            to: 120
                            muted: ctrl.muted
                            onMoved: newValue => ctrl.setVolume(Math.round(newValue))
                            onIconClicked: ctrl.toggleMute()
                        }

                        SplashySlider {
                            Layout.fillWidth: true
                            theme: splashyTheme
                            iconName: ctrl.micMuted ? "microphone-sensitivity-muted" : "audio-input-microphone"
                            value: ctrl.micVolume
                            from: 0
                            to: 120
                            muted: ctrl.micMuted
                            onMoved: newValue => ctrl.setMicVolume(Math.round(newValue))
                            onIconClicked: ctrl.toggleMicMute()
                        }

                        SplashySlider {
                            visible: ctrl.brightnessAvailable
                            Layout.fillWidth: true
                            theme: splashyTheme
                            iconName: ctrl.brightnessIconName
                            value: ctrl.brightness
                            from: 5
                            to: 100
                            onMoved: newValue => ctrl.setBrightness(Math.round(newValue))
                        }
                    }
                }

                Item { Layout.fillHeight: true }

                // Soft purple-glass Bottom Power Bar
                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: 54
                    radius: 12
                    color: splashyTheme.withAlpha(splashyTheme.panelHover, 0.38)

                    RowLayout {
                        anchors.fill: parent
                        anchors.margins: 6
                        spacing: 6

                        Repeater {
                            model: [
                                { lblKey: "power_lock", lblDef: "Lock", icon: "system-lock-screen", act: "lock" },
                                { lblKey: "power_suspend", lblDef: "Sleep", icon: "system-suspend", act: "suspend" },
                                { lblKey: "power_reboot", lblDef: "Reboot", icon: "system-reboot", act: "reboot" },
                                { lblKey: "power_poweroff_short", lblDef: "Power Off", icon: "system-shutdown", act: "poweroff" }
                            ]
                            Rectangle {
                                required property var modelData
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                radius: 9
                                color: paMa.containsMouse
                                    ? (modelData.act === "poweroff" ? splashyTheme.withAlpha(splashyTheme.critical, 0.38) : splashyTheme.panelHover)
                                    : "transparent"
                                Behavior on color { ColorAnimation { duration: 110 } }

                                Column {
                                    anchors.centerIn: parent
                                    spacing: 3
                                    Kirigami.Icon { anchors.horizontalCenter: parent.horizontalCenter; width: 16; height: 16; source: modelData.icon }
                                    Text {
                                        anchors.horizontalCenter: parent.horizontalCenter
                                        text: splashyTheme.tr[modelData.lblKey] || modelData.lblDef
                                        color: modelData.act === "poweroff" ? splashyTheme.critical : splashyTheme.textSecondary
                                        font.family: splashyTheme.monoFont
                                        font.pixelSize: Math.max(8, splashyTheme.baseFontSize - 1)
                                    }
                                }

                                MouseArea {
                                    id: paMa; anchors.fill: parent; hoverEnabled: true; acceptedButtons: Qt.LeftButton | Qt.RightButton; cursorShape: Qt.PointingHandCursor
                                    onClicked: mouse => { if (mouse.button === Qt.LeftButton) { ctrl.powerAction(modelData.act); root.expanded = false } mouse.accepted = true }
                                }
                            }
                        }
                    }
                }
            }

            // ================= PAGE 1: WI-FI NETWORKS =================
            ColumnLayout {
                visible: ccPopup.activePage === "wifi"
                anchors.fill: parent
                spacing: 8

                RowLayout {
                    Layout.fillWidth: true
                    Rectangle {
                        implicitWidth: 64; implicitHeight: 28; radius: 8
                        color: wfBackMa.containsMouse ? splashyTheme.panelHover : splashyTheme.withAlpha(splashyTheme.panelHover, 0.38)
                        Text { anchors.centerIn: parent; text: "‹ " + (splashyTheme.tr.common_back || "Back"); color: splashyTheme.accent; font.family: splashyTheme.monoFont; font.pixelSize: splashyTheme.baseFontSize }
                        MouseArea { id: wfBackMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: { ccPopup.pendingWifiSsid = ""; ccPopup.activePage = "main" } }
                    }
                    Text {
                        Layout.fillWidth: true
                        horizontalAlignment: Text.AlignHCenter
                        text: splashyTheme.tr.cc_wifi_networks || "Wi-Fi Networks"
                        color: splashyTheme.text
                        font.family: splashyTheme.monoFont
                        font.pixelSize: splashyTheme.baseFontSize + 1
                        font.bold: true
                    }
                    Rectangle {
                        implicitWidth: 56; implicitHeight: 28; radius: 8
                        color: wfScanMa.containsMouse ? splashyTheme.panelHover : splashyTheme.withAlpha(splashyTheme.panelHover, 0.38)
                        Text { anchors.centerIn: parent; text: splashyTheme.tr.common_scan || "Scan"; color: splashyTheme.textSecondary; font.family: splashyTheme.monoFont; font.pixelSize: splashyTheme.baseFontSize }
                        MouseArea { id: wfScanMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: ctrl.scanWifi() }
                    }
                    Rectangle {
                        implicitWidth: 28; implicitHeight: 28; radius: 8
                        color: wfSetMa.containsMouse ? splashyTheme.panelHover : splashyTheme.withAlpha(splashyTheme.panelHover, 0.38)
                        Kirigami.Icon { anchors.centerIn: parent; width: 15; height: 15; source: "systemsettings" }
                        MouseArea { id: wfSetMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: { ctrl.openKcm("kcm_networkmanagement"); root.expanded = false } }
                    }
                }

                // Active Wi-Fi info strip (IP + Disconnect + Forget)
                Rectangle {
                    visible: ctrl.wifiEnabled && ctrl.wifiName.length > 0
                    Layout.fillWidth: true
                    implicitHeight: 34
                    radius: 9
                    color: splashyTheme.withAlpha(splashyTheme.panelActive, 0.45)
                    RowLayout {
                        anchors.fill: parent; anchors.leftMargin: 10; anchors.rightMargin: 8; spacing: 6
                        Text {
                            Layout.fillWidth: true
                            text: ctrl.wifiName + (ctrl.wifiIp.length > 0 ? (" · " + ctrl.wifiIp) : "")
                            color: splashyTheme.accent
                            font.family: splashyTheme.monoFont
                            font.pixelSize: Math.max(9, splashyTheme.baseFontSize - 1)
                            elide: Text.ElideRight
                        }
                        Rectangle {
                            implicitWidth: dcLbl.implicitWidth + 10; implicitHeight: 22; radius: 6
                            color: dcMa.containsMouse ? splashyTheme.panelHover : splashyTheme.withAlpha(splashyTheme.panelBg, 0.5)
                            Text { id: dcLbl; anchors.centerIn: parent; text: splashyTheme.tr.cc_disconnect || "Disconnect"; color: splashyTheme.textSecondary; font.family: splashyTheme.monoFont; font.pixelSize: 9 }
                            MouseArea { id: dcMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: ctrl.disconnectWifi() }
                        }
                        Rectangle {
                            implicitWidth: fgLbl.implicitWidth + 10; implicitHeight: 22; radius: 6
                            color: fgMa.containsMouse ? splashyTheme.withAlpha(splashyTheme.critical, 0.4) : splashyTheme.withAlpha(splashyTheme.panelBg, 0.5)
                            Text { id: fgLbl; anchors.centerIn: parent; text: splashyTheme.tr.cc_forget || "Forget"; color: splashyTheme.critical; font.family: splashyTheme.monoFont; font.pixelSize: 9 }
                            MouseArea { id: fgMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: ctrl.forgetWifi(ctrl.wifiName) }
                        }
                    }
                }

                // Inline Wi-Fi password bar when connecting to a new secured network
                Rectangle {
                    visible: ccPopup.pendingWifiSsid.length > 0
                    Layout.fillWidth: true
                    implicitHeight: 40
                    radius: 9
                    color: splashyTheme.withAlpha(splashyTheme.panelActive, 0.55)
                    RowLayout {
                        anchors.fill: parent; anchors.margins: 8; spacing: 8
                        TextInput {
                            id: wifiPassInput
                            Layout.fillWidth: true
                            echoMode: TextInput.Password
                            color: splashyTheme.text
                            font.family: splashyTheme.monoFont
                            font.pixelSize: splashyTheme.baseFontSize
                            clip: true
                            onAccepted: {
                                ctrl.connectWifi(ccPopup.pendingWifiSsid, text)
                                text = ""
                                ccPopup.pendingWifiSsid = ""
                            }
                            Text {
                                anchors.fill: parent
                                visible: wifiPassInput.text.length === 0
                                text: (splashyTheme.tr.cc_wifi_pass_placeholder || "Password for {ssid} (Enter)...").replace("{ssid}", ccPopup.pendingWifiSsid)
                                color: splashyTheme.textSecondary
                                font: wifiPassInput.font
                            }
                        }
                        Text {
                            text: splashyTheme.tr.common_connect || "Connect"
                            color: splashyTheme.accent
                            font.family: splashyTheme.monoFont
                            font.pixelSize: splashyTheme.baseFontSize
                            MouseArea {
                                anchors.fill: parent; cursorShape: Qt.PointingHandCursor
                                onClicked: {
                                    ctrl.connectWifi(ccPopup.pendingWifiSsid, wifiPassInput.text)
                                    wifiPassInput.text = ""
                                    ccPopup.pendingWifiSsid = ""
                                }
                            }
                        }
                    }
                }

                Text {
                    visible: ctrl.actionStatus.length > 0
                    text: ctrl.actionStatus
                    color: splashyTheme.accent
                    font.family: splashyTheme.monoFont
                    font.pixelSize: Math.max(9, splashyTheme.baseFontSize - 1)
                }

                ListView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    spacing: 5
                    model: ctrl.wifiNetworks

                    delegate: Rectangle {
                        required property var modelData
                        width: ListView.view.width
                        height: 42
                        radius: 9
                        color: modelData.active
                            ? splashyTheme.withAlpha(splashyTheme.panelActive, 0.72)
                            : (wItemMa.containsMouse ? splashyTheme.panelHover : splashyTheme.withAlpha(splashyTheme.panelHover, 0.32))

                        RowLayout {
                            anchors.fill: parent; anchors.leftMargin: 10; anchors.rightMargin: 10; spacing: 8
                            Kirigami.Icon { source: "network-wireless"; Layout.preferredWidth: 16; Layout.preferredHeight: 16 }
                            Text {
                                text: modelData.ssid
                                color: splashyTheme.text
                                font.family: splashyTheme.monoFont
                                font.pixelSize: splashyTheme.baseFontSize
                                font.bold: modelData.active
                                Layout.fillWidth: true
                                elide: Text.ElideRight
                            }
                            Text {
                                text: (modelData.active ? ((splashyTheme.tr.common_connected || "Connected") + " · ") : "") + modelData.signal + "%"
                                color: modelData.active ? splashyTheme.accent : splashyTheme.muted
                                font.family: splashyTheme.monoFont
                                font.pixelSize: Math.max(9, splashyTheme.baseFontSize - 1)
                            }
                        }

                        MouseArea {
                            id: wItemMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                if (modelData.active) {
                                    ctrl.disconnectWifi()
                                } else if (modelData.secured) {
                                    ccPopup.pendingWifiSsid = modelData.ssid
                                    wifiPassInput.forceActiveFocus()
                                } else {
                                    ctrl.connectWifi(modelData.ssid, "")
                                }
                            }
                        }
                    }
                }
            }

            // ================= PAGE 2: BLUETOOTH DEVICES =================
            ColumnLayout {
                visible: ccPopup.activePage === "bluetooth"
                anchors.fill: parent
                spacing: 8

                RowLayout {
                    Layout.fillWidth: true
                    Rectangle {
                        implicitWidth: 64; implicitHeight: 28; radius: 8
                        color: btBackMa.containsMouse ? splashyTheme.panelHover : splashyTheme.withAlpha(splashyTheme.panelHover, 0.38)
                        Text { anchors.centerIn: parent; text: "‹ " + (splashyTheme.tr.common_back || "Back"); color: splashyTheme.accent; font.family: splashyTheme.monoFont; font.pixelSize: splashyTheme.baseFontSize }
                        MouseArea { id: btBackMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: ccPopup.activePage = "main" }
                    }
                    Text {
                        Layout.fillWidth: true
                        horizontalAlignment: Text.AlignHCenter
                        text: splashyTheme.tr.cc_bt_devices || "Bluetooth Devices"
                        color: splashyTheme.text
                        font.family: splashyTheme.monoFont
                        font.pixelSize: splashyTheme.baseFontSize + 1
                        font.bold: true
                    }
                    Rectangle {
                        implicitWidth: 56; implicitHeight: 28; radius: 8
                        color: btRefMa.containsMouse ? splashyTheme.panelHover : splashyTheme.withAlpha(splashyTheme.panelHover, 0.38)
                        Text { anchors.centerIn: parent; text: splashyTheme.tr.common_scan || "Scan"; color: splashyTheme.textSecondary; font.family: splashyTheme.monoFont; font.pixelSize: splashyTheme.baseFontSize }
                        MouseArea { id: btRefMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: ctrl.scanBluetooth() }
                    }
                    Rectangle {
                        implicitWidth: 28; implicitHeight: 28; radius: 8
                        color: btSetMa.containsMouse ? splashyTheme.panelHover : splashyTheme.withAlpha(splashyTheme.panelHover, 0.38)
                        Kirigami.Icon { anchors.centerIn: parent; width: 15; height: 15; source: "systemsettings" }
                        MouseArea { id: btSetMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: { ctrl.openKcm("kcm_bluetooth"); root.expanded = false } }
                    }
                }

                Text {
                    visible: ctrl.actionStatus.length > 0
                    text: ctrl.actionStatus
                    color: splashyTheme.accent
                    font.family: splashyTheme.monoFont
                    font.pixelSize: Math.max(9, splashyTheme.baseFontSize - 1)
                }

                ListView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    spacing: 5
                    model: ctrl.bluetoothDevices

                    delegate: Rectangle {
                        required property var modelData
                        width: ListView.view.width
                        height: 42
                        radius: 9
                        color: modelData.connected
                            ? splashyTheme.withAlpha(splashyTheme.panelActive, 0.72)
                            : (btDevMa.containsMouse ? splashyTheme.panelHover : splashyTheme.withAlpha(splashyTheme.panelHover, 0.32))

                        RowLayout {
                            anchors.fill: parent; anchors.leftMargin: 10; anchors.rightMargin: 10; spacing: 8
                            Kirigami.Icon { source: "bluetooth"; Layout.preferredWidth: 16; Layout.preferredHeight: 16 }
                            Text {
                                text: modelData.name
                                color: splashyTheme.text
                                font.family: splashyTheme.monoFont
                                font.pixelSize: splashyTheme.baseFontSize
                                font.bold: modelData.connected
                                Layout.fillWidth: true
                                elide: Text.ElideRight
                            }
                            Text {
                                text: modelData.connected ? (splashyTheme.tr.common_connected || "Connected") : (splashyTheme.tr.common_connect || "Connect")
                                color: modelData.connected ? splashyTheme.accent : splashyTheme.muted
                                font.family: splashyTheme.monoFont
                                font.pixelSize: Math.max(9, splashyTheme.baseFontSize - 1)
                            }
                        }

                        MouseArea {
                            id: btDevMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                            onClicked: ctrl.toggleBluetoothDevice(modelData.mac, modelData.connected)
                        }
                    }

                    Text {
                        anchors.centerIn: parent
                        visible: ctrl.bluetoothDevices.length === 0
                        text: splashyTheme.tr.cc_bt_empty || "No paired Bluetooth devices"
                        color: splashyTheme.muted
                        font.family: splashyTheme.monoFont
                        font.pixelSize: splashyTheme.baseFontSize
                    }
                }
            }

            // ================= PAGE 3: AUDIO OUTPUT SINKS =================
            ColumnLayout {
                visible: ccPopup.activePage === "audio"
                anchors.fill: parent
                spacing: 8

                RowLayout {
                    Layout.fillWidth: true
                    Rectangle {
                        implicitWidth: 64; implicitHeight: 28; radius: 8
                        color: auBackMa.containsMouse ? splashyTheme.panelHover : splashyTheme.withAlpha(splashyTheme.panelHover, 0.38)
                        Text { anchors.centerIn: parent; text: "‹ " + (splashyTheme.tr.common_back || "Back"); color: splashyTheme.accent; font.family: splashyTheme.monoFont; font.pixelSize: splashyTheme.baseFontSize }
                        MouseArea { id: auBackMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: ccPopup.activePage = "main" }
                    }
                    Text {
                        Layout.fillWidth: true
                        horizontalAlignment: Text.AlignHCenter
                        text: splashyTheme.tr.cc_audio_sinks || "Audio Output Devices"
                        color: splashyTheme.text
                        font.family: splashyTheme.monoFont
                        font.pixelSize: splashyTheme.baseFontSize + 1
                        font.bold: true
                    }
                    Rectangle {
                        implicitWidth: 28; implicitHeight: 28; radius: 8
                        color: auRefMa.containsMouse ? splashyTheme.panelHover : splashyTheme.withAlpha(splashyTheme.panelHover, 0.38)
                        Text { anchors.centerIn: parent; text: "↻"; color: splashyTheme.accent; font.pixelSize: 13 }
                        MouseArea { id: auRefMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: ctrl.refreshAudioSinks() }
                    }
                    Rectangle {
                        implicitWidth: 28; implicitHeight: 28; radius: 8
                        color: auSetMa.containsMouse ? splashyTheme.panelHover : splashyTheme.withAlpha(splashyTheme.panelHover, 0.38)
                        Kirigami.Icon { anchors.centerIn: parent; width: 15; height: 15; source: "systemsettings" }
                        MouseArea { id: auSetMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor; onClicked: { ctrl.openKcm("kcm_pulseaudio"); root.expanded = false } }
                    }
                }

                Flickable {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    contentWidth: width
                    contentHeight: audioFullCol.implicitHeight
                    boundsBehavior: Flickable.StopAtBounds

                    ColumnLayout {
                        id: audioFullCol
                        width: parent.width
                        spacing: 8

                        // 1. Per-Application Volume Streams (like KDE Plasma Audio)
                        Text {
                            text: splashyTheme.tr.cc_app_streams || "Application Volume"
                            color: splashyTheme.muted
                            font.family: splashyTheme.monoFont
                            font.pixelSize: Math.max(9, splashyTheme.baseFontSize - 1)
                            font.bold: true
                        }

                        Text {
                            visible: ctrl.appStreams.length === 0
                            text: splashyTheme.tr.cc_no_streams || "No active audio streams"
                            color: splashyTheme.withAlpha(splashyTheme.muted, 0.75)
                            font.family: splashyTheme.monoFont
                            font.pixelSize: Math.max(9, splashyTheme.baseFontSize - 1)
                        }

                        Repeater {
                            model: ctrl.appStreams
                            Rectangle {
                                required property var modelData
                                Layout.fillWidth: true
                                implicitHeight: appStCol.implicitHeight + 12
                                radius: 9
                                color: splashyTheme.withAlpha(splashyTheme.panelHover, 0.35)
                                ColumnLayout {
                                    id: appStCol
                                    anchors.fill: parent; anchors.margins: 6; spacing: 4
                                    Text {
                                        text: modelData.name
                                        color: splashyTheme.text
                                        font.family: splashyTheme.monoFont
                                        font.pixelSize: Math.max(9, splashyTheme.baseFontSize - 1)
                                        elide: Text.ElideRight
                                        Layout.fillWidth: true
                                    }
                                    SplashySlider {
                                        Layout.fillWidth: true
                                        theme: splashyTheme
                                        iconName: modelData.muted ? "audio-volume-muted" : "audio-volume-high"
                                        value: modelData.volume
                                        from: 0
                                        to: 120
                                        muted: modelData.muted
                                        onMoved: newValue => ctrl.setAppStreamVolume(modelData.id, Math.round(newValue))
                                        onIconClicked: ctrl.toggleAppStreamMute(modelData.id)
                                    }
                                }
                            }
                        }

                        // 2. Output Devices (Sinks)
                        Text {
                            text: splashyTheme.tr.cc_output_devices || "Output Devices"
                            color: splashyTheme.muted
                            font.family: splashyTheme.monoFont
                            font.pixelSize: Math.max(9, splashyTheme.baseFontSize - 1)
                            font.bold: true
                        }

                        Repeater {
                            model: ctrl.audioSinks
                            Rectangle {
                                required property var modelData
                                Layout.fillWidth: true
                                implicitHeight: 40
                                radius: 9
                                color: modelData.active
                                    ? splashyTheme.withAlpha(splashyTheme.panelActive, 0.72)
                                    : (auSinkMa.containsMouse ? splashyTheme.panelHover : splashyTheme.withAlpha(splashyTheme.panelHover, 0.32))
                                RowLayout {
                                    anchors.fill: parent; anchors.leftMargin: 10; anchors.rightMargin: 10; spacing: 8
                                    Kirigami.Icon { source: "audio-volume-high"; Layout.preferredWidth: 16; Layout.preferredHeight: 16 }
                                    Text {
                                        text: modelData.label
                                        color: splashyTheme.text
                                        font.family: splashyTheme.monoFont
                                        font.pixelSize: splashyTheme.baseFontSize
                                        font.bold: modelData.active
                                        Layout.fillWidth: true
                                        elide: Text.ElideRight
                                    }
                                    Text { visible: modelData.active; text: "●"; color: splashyTheme.accent; font.pixelSize: 12 }
                                }
                                MouseArea {
                                    id: auSinkMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                                    onClicked: ctrl.setDefaultSink(modelData.name)
                                }
                            }
                        }

                        // 3. Input Devices (Microphones)
                        Text {
                            visible: ctrl.audioSources.length > 0
                            text: splashyTheme.tr.cc_input_devices || "Input Devices (Mic)"
                            color: splashyTheme.muted
                            font.family: splashyTheme.monoFont
                            font.pixelSize: Math.max(9, splashyTheme.baseFontSize - 1)
                            font.bold: true
                        }

                        Repeater {
                            model: ctrl.audioSources
                            Rectangle {
                                required property var modelData
                                Layout.fillWidth: true
                                implicitHeight: 40
                                radius: 9
                                color: modelData.active
                                    ? splashyTheme.withAlpha(splashyTheme.panelActive, 0.72)
                                    : (auSrcMa.containsMouse ? splashyTheme.panelHover : splashyTheme.withAlpha(splashyTheme.panelHover, 0.32))
                                RowLayout {
                                    anchors.fill: parent; anchors.leftMargin: 10; anchors.rightMargin: 10; spacing: 8
                                    Kirigami.Icon { source: "audio-input-microphone"; Layout.preferredWidth: 16; Layout.preferredHeight: 16 }
                                    Text {
                                        text: modelData.label
                                        color: splashyTheme.text
                                        font.family: splashyTheme.monoFont
                                        font.pixelSize: splashyTheme.baseFontSize
                                        font.bold: modelData.active
                                        Layout.fillWidth: true
                                        elide: Text.ElideRight
                                    }
                                    Text { visible: modelData.active; text: "●"; color: splashyTheme.accent; font.pixelSize: 12 }
                                }
                                MouseArea {
                                    id: auSrcMa; anchors.fill: parent; hoverEnabled: true; cursorShape: Qt.PointingHandCursor
                                    onClicked: ctrl.setDefaultSource(modelData.name)
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
