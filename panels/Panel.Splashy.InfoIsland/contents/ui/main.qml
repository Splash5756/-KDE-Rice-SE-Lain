import QtQuick
import QtQuick.Layouts
import org.kde.plasma.plasmoid
import org.kde.plasma.core as PlasmaCore
import org.kde.kirigami as Kirigami
import org.kde.notificationmanager as NotificationManager
import "splashy"

PlasmoidItem {
    id: root

    Plasmoid.backgroundHints: PlasmaCore.Types.NoBackground
    readonly property var cfg: plasmoid.configuration
    property date now: new Date()
    property int calYear: now.getFullYear()
    property int calMonth: now.getMonth()
    property int selectedDay: now.getDate()
    property bool weatherExpanded: false

    SplashyThemeEngine {
        id: splashyTheme
        themeFilePath: cfg.customThemePath
    }

    SplashyWeatherLoader {
        id: weather
        active: cfg.showWeather
        pollRateMs: 1800000
        pluginPath: cfg.weatherPluginPath
        location: cfg.weatherLocation
        language: (!cfg.weatherLanguage || cfg.weatherLanguage === "auto") ? splashyTheme.resolvedLanguage : cfg.weatherLanguage
    }

    SplashyNotesStore {
        id: notesStore
    }

    NotificationManager.Notifications {
        id: notifModel
        showExpired: false
        showDismissed: false
        limit: 25
    }

    Timer {
        interval: 15000
        running: true
        repeat: true
        onTriggered: root.now = new Date()
    }

    // Left Floating Panel content (Notifications + Clock/Date + Weather)
    compactRepresentation: Item {
        Layout.preferredWidth: barRow.implicitWidth + 20
        Layout.minimumWidth: barRow.implicitWidth + 20
        Layout.fillHeight: true

        Rectangle {
            anchors.fill: parent
            anchors.margins: 3
            radius: Math.max(6, splashyTheme.panelCornerRadius - 4)
            color: root.expanded
                ? splashyTheme.withAlpha(splashyTheme.panelActive, 0.7)
                : (pillMa.containsMouse ? splashyTheme.withAlpha(splashyTheme.panelHover, 0.7) : "transparent")
            Behavior on color { ColorAnimation { duration: 120 } }

            Row {
                id: barRow
                anchors.centerIn: parent
                spacing: 10

                // Notifications bell + badge
                Row {
                    visible: cfg.showNotifications
                    spacing: 5
                    anchors.verticalCenter: parent.verticalCenter

                    Item {
                        width: 18; height: 18
                        anchors.verticalCenter: parent.verticalCenter
                        Kirigami.Icon { anchors.fill: parent; source: "notifications" }
                        Rectangle {
                            visible: notifModel.count > 0
                            width: 7; height: 7; radius: 3.5
                            anchors.top: parent.top
                            anchors.right: parent.right
                            color: splashyTheme.accent
                        }
                    }

                    Text {
                        visible: notifModel.count > 0
                        text: String(notifModel.count)
                        color: splashyTheme.accent
                        font.family: splashyTheme.monoFont
                        font.pixelSize: splashyTheme.baseFontSize + 1
                        font.bold: true
                        anchors.verticalCenter: parent.verticalCenter
                    }
                }

                Rectangle {
                    visible: cfg.showNotifications && (cfg.showClock || cfg.showWeather)
                    width: 1; height: 16
                    anchors.verticalCenter: parent.verticalCenter
                    color: splashyTheme.withAlpha(splashyTheme.panelSeparatorColor, 0.85)
                }

                // Clock & Date
                Row {
                    visible: cfg.showClock
                    spacing: 6
                    anchors.verticalCenter: parent.verticalCenter
                    Text {
                        text: Qt.formatDateTime(root.now, "HH:mm")
                        color: splashyTheme.text
                        font.family: splashyTheme.monoFont
                        font.pixelSize: splashyTheme.baseFontSize + 2
                        font.bold: true
                        anchors.verticalCenter: parent.verticalCenter
                    }
                    Text {
                        text: Qt.formatDateTime(root.now, "dd.MM")
                        color: splashyTheme.textSecondary
                        font.family: splashyTheme.monoFont
                        font.pixelSize: splashyTheme.baseFontSize
                        anchors.verticalCenter: parent.verticalCenter
                    }
                }

                Rectangle {
                    visible: cfg.showClock && cfg.showWeather
                    width: 1; height: 16
                    anchors.verticalCenter: parent.verticalCenter
                    color: splashyTheme.withAlpha(splashyTheme.panelSeparatorColor, 0.85)
                }

                // Weather
                Row {
                    visible: cfg.showWeather
                    spacing: 5
                    anchors.verticalCenter: parent.verticalCenter
                    Kirigami.Icon { width: 17; height: 17; source: "weather-clouds"; anchors.verticalCenter: parent.verticalCenter }
                    Text {
                        text: weather.ok ? (Math.round(weather.temperature) + "°C") : "--°"
                        color: splashyTheme.text
                        font.family: splashyTheme.monoFont
                        font.pixelSize: splashyTheme.baseFontSize + 1
                        anchors.verticalCenter: parent.verticalCenter
                    }
                }
            }

            MouseArea {
                id: pillMa
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: root.expanded = !root.expanded
            }
        }
    }

    // Unified Translucent-Purple Info Center Popup (explicit minimumWidth so Notifications NEVER clip!)
    fullRepresentation: Item {
        id: infoPopup
        Layout.minimumWidth: 580
        Layout.preferredWidth: 580
        Layout.maximumWidth: 640
        Layout.minimumHeight: 390
        Layout.preferredHeight: 390
        implicitWidth: 580
        implicitHeight: 390

        function buildCalendarDays(y, m) {
            const first = new Date(y, m, 1)
            const startDow = (first.getDay() + 6) % 7
            const daysInMonth = new Date(y, m + 1, 0).getDate()
            const cells = []
            for (let i = 0; i < startDow; ++i) cells.push(0)
            for (let d = 1; d <= daysInMonth; ++d) cells.push(d)
            return cells
        }

        function selectedDateFormatted() {
            const d = new Date(root.calYear, root.calMonth, Math.max(1, root.selectedDay))
            return Qt.formatDate(d, "dd.MM.yyyy")
        }

        // Consume right-clicks inside popup so Plasma "Paneli Yapılandır" never pops up
        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.RightButton
            onClicked: mouse => { mouse.accepted = true }
        }

        SplashyPanelIsland {
            anchors.fill: parent
            theme: splashyTheme
            drawBackground: false
            extraPaddingX: 2
            extraPaddingY: 4

            RowLayout {
                anchors.fill: parent
                spacing: 10

                // Left Column: Interactive Calendar + Expandable Weather Card
                ColumnLayout {
                    Layout.preferredWidth: 265
                    Layout.minimumWidth: 265
                    Layout.maximumWidth: 270
                    Layout.fillHeight: true
                    spacing: 10

                    // Calendar Card (click day to select + add reminder to Splashy Notes + "Bugün" jump!)
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        radius: 12
                        color: splashyTheme.withAlpha(splashyTheme.panelHover, 0.38)

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 10
                            spacing: 7

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 4
                                Rectangle {
                                    width: 24; height: 24; radius: 6
                                    color: prevMa.containsMouse ? splashyTheme.panelHover : "transparent"
                                    Text { anchors.centerIn: parent; text: "‹"; color: splashyTheme.accent; font.pixelSize: 16 }
                                    MouseArea {
                                        id: prevMa; anchors.fill: parent; hoverEnabled: true; acceptedButtons: Qt.LeftButton | Qt.RightButton; cursorShape: Qt.PointingHandCursor
                                        onClicked: mouse => {
                                            if (mouse.button === Qt.LeftButton) {
                                                if (root.calMonth === 0) { root.calMonth = 11; root.calYear -= 1 } else root.calMonth -= 1
                                                root.selectedDay = 1
                                            }
                                            mouse.accepted = true
                                        }
                                    }
                                }
                                Text {
                                    Layout.fillWidth: true
                                    horizontalAlignment: Text.AlignHCenter
                                    text: Qt.locale(splashyTheme.resolvedLanguage === "tr" ? "tr_TR" : "en_US").toString(new Date(root.calYear, root.calMonth, 1), "MMMM yyyy")
                                    color: splashyTheme.text
                                    font.family: splashyTheme.monoFont
                                    font.pixelSize: splashyTheme.baseFontSize + 1
                                    font.bold: true
                                }
                                Rectangle {
                                    implicitWidth: tdLbl.implicitWidth + 10; implicitHeight: 22; radius: 6
                                    color: tdMa.containsMouse ? splashyTheme.panelActive : splashyTheme.withAlpha(splashyTheme.panelActive, 0.45)
                                    Text { id: tdLbl; anchors.centerIn: parent; text: splashyTheme.tr.common_today || "Today"; color: splashyTheme.accent; font.family: splashyTheme.monoFont; font.pixelSize: 9 }
                                    MouseArea {
                                        id: tdMa; anchors.fill: parent; hoverEnabled: true; acceptedButtons: Qt.LeftButton | Qt.RightButton; cursorShape: Qt.PointingHandCursor
                                        onClicked: mouse => {
                                            if (mouse.button === Qt.LeftButton) {
                                                root.calYear = root.now.getFullYear()
                                                root.calMonth = root.now.getMonth()
                                                root.selectedDay = root.now.getDate()
                                            }
                                            mouse.accepted = true
                                        }
                                    }
                                }
                                Rectangle {
                                    width: 24; height: 24; radius: 6
                                    color: nextMa.containsMouse ? splashyTheme.panelHover : "transparent"
                                    Text { anchors.centerIn: parent; text: "›"; color: splashyTheme.accent; font.pixelSize: 16 }
                                    MouseArea {
                                        id: nextMa; anchors.fill: parent; hoverEnabled: true; acceptedButtons: Qt.LeftButton | Qt.RightButton; cursorShape: Qt.PointingHandCursor
                                        onClicked: mouse => {
                                            if (mouse.button === Qt.LeftButton) {
                                                if (root.calMonth === 11) { root.calMonth = 0; root.calYear += 1 } else root.calMonth += 1
                                                root.selectedDay = 1
                                            }
                                            mouse.accepted = true
                                        }
                                    }
                                }
                            }

                            GridLayout {
                                Layout.fillWidth: true
                                columns: 7
                                columnSpacing: 2
                                rowSpacing: 3

                                Repeater {
                                    model: (splashyTheme.tr.info_weekdays || "Mo,Tu,We,Th,Fr,Sa,Su").split(",")
                                    Text {
                                        required property string modelData
                                        Layout.fillWidth: true
                                        horizontalAlignment: Text.AlignHCenter
                                        text: modelData
                                        color: splashyTheme.muted
                                        font.family: splashyTheme.monoFont
                                        font.pixelSize: Math.max(9, splashyTheme.baseFontSize - 1)
                                    }
                                }

                                Repeater {
                                    model: infoPopup.buildCalendarDays(root.calYear, root.calMonth)
                                    Rectangle {
                                        required property int modelData
                                        readonly property bool isToday: modelData > 0 &&
                                            root.calYear === root.now.getFullYear() &&
                                            root.calMonth === root.now.getMonth() &&
                                            modelData === root.now.getDate()
                                        readonly property bool isSelected: modelData > 0 && modelData === root.selectedDay
                                        Layout.fillWidth: true
                                        implicitHeight: 24
                                        radius: 7
                                        color: isToday
                                            ? splashyTheme.panelActive
                                            : (isSelected ? splashyTheme.panelHover : (dayMa.containsMouse && modelData > 0 ? splashyTheme.withAlpha(splashyTheme.panelHover, 0.5) : "transparent"))
                                        border.width: isSelected && !isToday ? 1 : 0
                                        border.color: splashyTheme.accent

                                        Text {
                                            anchors.centerIn: parent
                                            text: modelData > 0 ? String(modelData) : ""
                                            color: isToday ? splashyTheme.text : splashyTheme.textSecondary
                                            font.family: splashyTheme.monoFont
                                            font.pixelSize: splashyTheme.baseFontSize
                                            font.bold: isToday || isSelected
                                        }

                                        MouseArea {
                                            id: dayMa
                                            anchors.fill: parent
                                            hoverEnabled: true
                                            enabled: modelData > 0
                                            acceptedButtons: Qt.LeftButton | Qt.RightButton
                                            cursorShape: Qt.PointingHandCursor
                                            onClicked: mouse => {
                                                if (mouse.button === Qt.LeftButton) root.selectedDay = modelData
                                                mouse.accepted = true
                                            }
                                        }
                                    }
                                }
                            }

                            Item { Layout.fillHeight: true }

                            // Quick reminder bar for the selected calendar date (adds right into Splashy Notes!)
                            Rectangle {
                                Layout.fillWidth: true
                                implicitHeight: 28
                                radius: 7
                                color: splashyTheme.withAlpha(splashyTheme.panelBg, 0.55)
                                RowLayout {
                                    anchors.fill: parent; anchors.leftMargin: 8; anchors.rightMargin: 8; spacing: 6
                                    TextInput {
                                        id: calNoteInput
                                        Layout.fillWidth: true
                                        color: splashyTheme.text
                                        font.family: splashyTheme.monoFont
                                        font.pixelSize: Math.max(9, splashyTheme.baseFontSize - 1)
                                        clip: true
                                        onAccepted: {
                                            if (text.trim().length > 0) {
                                                notesStore.addNote("[" + infoPopup.selectedDateFormatted() + "] " + text.trim())
                                                text = ""
                                            }
                                        }
                                        Text {
                                            anchors.fill: parent
                                            visible: calNoteInput.text.length === 0
                                            text: (splashyTheme.tr.info_add_note_placeholder || "Add note for {date}...").replace("{date}", infoPopup.selectedDateFormatted())
                                            color: splashyTheme.muted
                                            font: calNoteInput.font
                                            elide: Text.ElideRight
                                        }
                                    }
                                    Text {
                                        text: "+"
                                        color: splashyTheme.accent
                                        font.pixelSize: 14
                                        MouseArea {
                                            anchors.fill: parent; cursorShape: Qt.PointingHandCursor
                                            onClicked: {
                                                if (calNoteInput.text.trim().length > 0) {
                                                    notesStore.addNote("[" + infoPopup.selectedDateFormatted() + "] " + calNoteInput.text.trim())
                                                    calNoteInput.text = ""
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }

                    // Expandable Interactive Weather Card (click for detailed forecast, button to refresh!)
                    Rectangle {
                        visible: cfg.showWeather
                        Layout.fillWidth: true
                        implicitHeight: root.weatherExpanded ? 112 : 70
                        radius: 12
                        color: splashyTheme.withAlpha(splashyTheme.panelHover, 0.38)
                        Behavior on implicitHeight { NumberAnimation { duration: 140 } }

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 10
                            spacing: 6

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 10

                                Text {
                                    text: weather.ok ? (Math.round(weather.temperature) + "°") : "--°"
                                    color: splashyTheme.text
                                    font.family: splashyTheme.serifFont
                                    font.pixelSize: 28
                                    font.bold: true
                                }

                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 1
                                    Text {
                                        text: weather.ok ? weather.condition : (splashyTheme.tr.info_no_weather || "Weather unavailable")
                                        color: splashyTheme.text
                                        font.family: splashyTheme.monoFont
                                        font.pixelSize: splashyTheme.baseFontSize + 1
                                        elide: Text.ElideRight
                                        Layout.fillWidth: true
                                        horizontalAlignment: Text.AlignLeft
                                    }
                                    Text {
                                        visible: weather.ok
                                        text: weather.resolvedLocation + " · " + Math.round(weather.windSpeed) + " " + (splashyTheme.tr.info_wind_kmh || "km/h") + " · " + weather.humidity + "%"
                                        color: splashyTheme.muted
                                        font.family: splashyTheme.monoFont
                                        font.pixelSize: Math.max(9, splashyTheme.baseFontSize - 1)
                                        elide: Text.ElideRight
                                        Layout.fillWidth: true
                                        horizontalAlignment: Text.AlignLeft
                                    }
                                }

                                Rectangle {
                                    width: 24; height: 24; radius: 6
                                    color: wRefMa.containsMouse ? splashyTheme.panelActive : "transparent"
                                    Text { anchors.centerIn: parent; text: "↻"; color: splashyTheme.accent; font.pixelSize: 13 }
                                    MouseArea {
                                        id: wRefMa; anchors.fill: parent; hoverEnabled: true; acceptedButtons: Qt.LeftButton | Qt.RightButton; cursorShape: Qt.PointingHandCursor
                                        onClicked: mouse => { if (mouse.button === Qt.LeftButton) weather.refresh(); mouse.accepted = true }
                                    }
                                }
                            }

                            // Extra details shown when weather card is clicked
                            RowLayout {
                                visible: root.weatherExpanded && weather.ok
                                Layout.fillWidth: true
                                spacing: 8
                                Text {
                                    text: (splashyTheme.tr.info_feels_like || "Feels like") + " " + Math.round(weather.feelsLike) + "°"
                                    color: splashyTheme.textSecondary
                                    font.family: splashyTheme.monoFont
                                    font.pixelSize: Math.max(9, splashyTheme.baseFontSize - 1)
                                }
                                Text {
                                    text: (splashyTheme.tr.info_min || "Min") + " " + Math.round(weather.tempMin) + "° / " + (splashyTheme.tr.info_max || "Max") + " " + Math.round(weather.tempMax) + "°"
                                    color: splashyTheme.accent
                                    font.family: splashyTheme.monoFont
                                    font.pixelSize: Math.max(9, splashyTheme.baseFontSize - 1)
                                }
                            }
                        }

                        MouseArea {
                            anchors.fill: parent
                            z: -1
                            acceptedButtons: Qt.LeftButton | Qt.RightButton
                            cursorShape: Qt.PointingHandCursor
                            onClicked: mouse => {
                                if (mouse.button === Qt.LeftButton) root.weatherExpanded = !root.weatherExpanded
                                else weather.refresh()
                                mouse.accepted = true
                            }
                        }
                    }
                }

                // Right Column: Full-width Notifications Center (NEVER clipped!)
                Rectangle {
                    Layout.fillWidth: true
                    Layout.minimumWidth: 280
                    Layout.fillHeight: true
                    radius: 12
                    color: splashyTheme.withAlpha(splashyTheme.panelHover, 0.38)

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 10
                        spacing: 8

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 6
                            Kirigami.Icon { source: "notifications"; Layout.preferredWidth: 16; Layout.preferredHeight: 16 }
                            Text {
                                text: splashyTheme.tr.info_notifications || "Notifications"
                                color: splashyTheme.text
                                font.family: splashyTheme.monoFont
                                font.pixelSize: splashyTheme.baseFontSize + 1
                                font.bold: true
                            }
                            Rectangle {
                                visible: notifModel.count > 0
                                implicitWidth: cntLbl.implicitWidth + 10
                                implicitHeight: 18
                                radius: 9
                                color: splashyTheme.panelActive
                                Text { id: cntLbl; anchors.centerIn: parent; text: String(notifModel.count); color: splashyTheme.text; font.family: splashyTheme.monoFont; font.pixelSize: 9 }
                            }
                            Item { Layout.fillWidth: true }
                            Rectangle {
                                visible: notifModel.count > 0
                                implicitWidth: clrLbl.implicitWidth + 12
                                implicitHeight: 22
                                radius: 6
                                color: clrMa.containsMouse ? splashyTheme.panelHover : "transparent"
                                Text { id: clrLbl; anchors.centerIn: parent; text: splashyTheme.tr.common_clear || "Clear"; color: splashyTheme.accent; font.family: splashyTheme.monoFont; font.pixelSize: Math.max(9, splashyTheme.baseFontSize - 1) }
                                MouseArea {
                                    id: clrMa; anchors.fill: parent; hoverEnabled: true; acceptedButtons: Qt.LeftButton | Qt.RightButton; cursorShape: Qt.PointingHandCursor
                                    onClicked: mouse => {
                                        if (mouse.button === Qt.LeftButton) notifModel.clear(NotificationManager.Notifications.ClearExpired)
                                        mouse.accepted = true
                                    }
                                }
                            }
                        }

                        ListView {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            clip: true
                            spacing: 6
                            model: notifModel

                            delegate: Rectangle {
                                width: ListView.view.width
                                implicitHeight: nCol.implicitHeight + 14
                                radius: 9
                                color: splashyTheme.withAlpha(splashyTheme.panelBg, 0.65)

                                ColumnLayout {
                                    id: nCol
                                    anchors.fill: parent
                                    anchors.margins: 7
                                    spacing: 2
                                    RowLayout {
                                        Layout.fillWidth: true
                                        Text {
                                            text: model.summary || model.applicationName || (splashyTheme.tr.info_notification_fallback || "Notification")
                                            color: splashyTheme.text
                                            font.family: splashyTheme.monoFont
                                            font.pixelSize: splashyTheme.baseFontSize
                                            font.bold: true
                                            Layout.fillWidth: true
                                            elide: Text.ElideRight
                                        }
                                        Text {
                                            text: "×"
                                            color: splashyTheme.muted
                                            font.pixelSize: 14
                                            MouseArea {
                                                anchors.fill: parent; acceptedButtons: Qt.LeftButton | Qt.RightButton; cursorShape: Qt.PointingHandCursor
                                                onClicked: mouse => {
                                                    if (mouse.button === Qt.LeftButton) notifModel.close(notifModel.index(index, 0))
                                                    mouse.accepted = true
                                                }
                                            }
                                        }
                                    }
                                    Text {
                                        visible: (model.body || "").length > 0
                                        text: model.body || ""
                                        color: splashyTheme.textSecondary
                                        font.family: splashyTheme.monoFont
                                        font.pixelSize: Math.max(9, splashyTheme.baseFontSize - 1)
                                        wrapMode: Text.Wrap
                                        maximumLineCount: 3
                                        elide: Text.ElideRight
                                        Layout.fillWidth: true
                                    }
                                }
                            }

                            Column {
                                anchors.centerIn: parent
                                visible: notifModel.count === 0
                                spacing: 6
                                Kirigami.Icon {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    width: 28; height: 28
                                    source: "notifications"
                                    opacity: 0.4
                                }
                                Text {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    text: splashyTheme.tr.info_no_notifications || "No notifications"
                                    color: splashyTheme.muted
                                    font.family: splashyTheme.monoFont
                                    font.pixelSize: splashyTheme.baseFontSize
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
