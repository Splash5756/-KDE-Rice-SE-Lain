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
    toolTipMainText: ""
    toolTipSubText: ""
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
        showExpired: true
        showDismissed: false
        limit: 50
    }

    Timer {
        interval: 15000
        running: true
        repeat: true
        onTriggered: root.now = new Date()
    }

    // Left Floating Panel content (Notifications + Clock/Date + Weather)
    compactRepresentation: Item {
        id: infoCompact
        Layout.preferredWidth: barRow.implicitWidth + 20
        Layout.minimumWidth: barRow.implicitWidth + 20
        Layout.fillHeight: true

        property var topNotifApps: []
        property var todayNotes: []

        function rebuildTopNotifApps() {
            const byApp = {}
            const order = []
            for (let i = 0; i < notifModel.count; ++i) {
                const idx = notifModel.index(i, 0)
                const rawName = String(notifModel.data(idx, NotificationManager.Notifications.ApplicationNameRole) || "").trim()
                const fallbackName = String(notifModel.data(idx, NotificationManager.Notifications.SummaryRole) || "").trim()
                const appName = rawName.length > 0 ? rawName : (fallbackName.length > 0 ? fallbackName : (splashyTheme.tr.info_notification_fallback || "Notification"))
                const appIcon = String(notifModel.data(idx, NotificationManager.Notifications.ApplicationIconNameRole) || "")
                const grpCount = Number(notifModel.data(idx, NotificationManager.Notifications.GroupChildrenCountRole) || 0)
                const addCount = grpCount > 0 ? grpCount : 1
                if (!byApp[appName]) {
                    byApp[appName] = { name: appName, icon: appIcon.length > 0 ? appIcon : "notifications", count: 0 }
                    order.push(appName)
                }
                byApp[appName].count += addCount
            }
            const res = []
            for (let k = 0; k < Math.min(5, order.length); ++k) {
                res.push(byApp[order[k]])
            }
            topNotifApps = res
        }

        function rebuildTodayNotes() {
            const d = root.now
            const todayTag = "[" + Qt.formatDate(d, "dd.MM.yyyy") + "]"
            const dateTagRe = /^\[\d{2}\.\d{2}\.\d{4}\]\s*/
            const y = d.getFullYear(), m = d.getMonth(), day = d.getDate()
            const notes = notesStore.notes || []
            const out = []
            for (let i = 0; i < notes.length; ++i) {
                const n = notes[i]
                const txt = String(n.text || "").trim()
                if (txt.length === 0) continue
                let match = false
                let clean = txt
                if (txt.startsWith(todayTag)) {
                    match = true
                    clean = txt.substring(todayTag.length).trim()
                } else if (!dateTagRe.test(txt) && n.created) {
                    const cd = new Date(Number(n.created) * 1000)
                    if (cd.getFullYear() === y && cd.getMonth() === m && cd.getDate() === day) {
                        match = true
                    }
                }
                if (match && clean.length > 0) {
                    out.push({ text: clean, done: Boolean(n.done) })
                }
            }
            todayNotes = out
        }

        function longDateString() {
            const loc = Qt.locale(splashyTheme.resolvedLanguage === "tr" ? "tr_TR" : "en_US")
            return loc.toString(root.now, splashyTheme.resolvedLanguage === "tr" ? "d MMMM yyyy, dddd" : "dddd, MMMM d, yyyy")
        }

        Connections {
            target: root
            function onExpandedChanged() {
                if (root.expanded) infoHover.hideNow()
            }
        }

        SplashyHoverPopup {
            id: infoHover
            theme: splashyTheme
            location: Plasmoid.location
            minCardWidth: 220
            maxCardWidth: 320
            contentWidth: activeTag === "notifications"
                ? 230
                : (activeTag === "clock" ? 255 : 265)
            contentHeight: activeTag === "notifications"
                ? notifHoverCol.implicitHeight
                : (activeTag === "clock" ? clockHoverCol.implicitHeight : weatherHoverCol.implicitHeight)

            onAboutToShow: tag => {
                if (tag === "notifications") infoCompact.rebuildTopNotifApps()
                else if (tag === "clock") {
                    root.now = new Date()
                    infoCompact.rebuildTodayNotes()
                }
            }

            // 1. Notifications Hover: Last 5 apps + counts
            ColumnLayout {
                id: notifHoverCol
                visible: infoHover.activeTag === "notifications"
                width: parent.width
                spacing: 7

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 6
                    Kirigami.Icon { Layout.preferredWidth: 15; Layout.preferredHeight: 15; source: "notifications" }
                    Text {
                        text: splashyTheme.tr.info_notifications || "Notifications"
                        color: splashyTheme.text
                        font.family: splashyTheme.monoFont
                        font.pixelSize: splashyTheme.baseFontSize + 1
                        font.bold: true
                    }
                    Item { Layout.fillWidth: true }
                    Rectangle {
                        visible: notifModel.count > 0
                        Layout.preferredWidth: totBadge.implicitWidth + 10
                        Layout.preferredHeight: 18
                        radius: 6
                        color: splashyTheme.withAlpha(splashyTheme.panelActive, 0.7)
                        Text {
                            id: totBadge
                            anchors.centerIn: parent
                            text: String(notifModel.count)
                            color: splashyTheme.text
                            font.family: splashyTheme.monoFont
                            font.pixelSize: 9
                            font.bold: true
                        }
                    }
                }

                Rectangle { Layout.fillWidth: true; height: 1; color: splashyTheme.withAlpha(splashyTheme.panelSeparatorColor, 0.55) }

                Repeater {
                    model: infoCompact.topNotifApps
                    RowLayout {
                        required property var modelData
                        Layout.fillWidth: true
                        spacing: 7
                        Kirigami.Icon { Layout.preferredWidth: 15; Layout.preferredHeight: 15; source: modelData.icon }
                        Text {
                            Layout.fillWidth: true
                            text: modelData.name
                            color: splashyTheme.textSecondary
                            font.family: splashyTheme.monoFont
                            font.pixelSize: splashyTheme.baseFontSize
                            elide: Text.ElideRight
                        }
                        Rectangle {
                            Layout.preferredWidth: appCnt.implicitWidth + 10
                            Layout.preferredHeight: 17
                            radius: 5
                            color: splashyTheme.withAlpha(splashyTheme.runnerAccent, 0.25)
                            border.width: 1
                            border.color: splashyTheme.withAlpha(splashyTheme.runnerAccent, 0.5)
                            Text {
                                id: appCnt
                                anchors.centerIn: parent
                                text: String(modelData.count)
                                color: splashyTheme.text
                                font.family: splashyTheme.monoFont
                                font.pixelSize: 9
                                font.bold: true
                            }
                        }
                    }
                }

                Text {
                    visible: infoCompact.topNotifApps.length === 0
                    text: splashyTheme.tr.info_no_notifications || "No notifications"
                    color: splashyTheme.muted
                    font.family: splashyTheme.monoFont
                    font.pixelSize: Math.max(9, splashyTheme.baseFontSize - 1)
                }
            }

            // 2. Clock & Calendar Hover: Long date + today's notes
            ColumnLayout {
                id: clockHoverCol
                visible: infoHover.activeTag === "clock"
                width: parent.width
                spacing: 7

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 1
                        Text {
                            Layout.fillWidth: true
                            text: infoCompact.longDateString()
                            color: splashyTheme.text
                            font.family: splashyTheme.monoFont
                            font.pixelSize: splashyTheme.baseFontSize + 1
                            font.bold: true
                            elide: Text.ElideRight
                        }
                        Text {
                            text: Qt.formatDateTime(root.now, "HH:mm") + " · " + (splashyTheme.tr.hover_today_notes || "Today's Notes")
                            color: splashyTheme.muted
                            font.family: splashyTheme.monoFont
                            font.pixelSize: Math.max(9, splashyTheme.baseFontSize - 1)
                        }
                    }
                }

                Rectangle { Layout.fillWidth: true; height: 1; color: splashyTheme.withAlpha(splashyTheme.panelSeparatorColor, 0.55) }

                Repeater {
                    model: infoCompact.todayNotes.slice(0, 6)
                    RowLayout {
                        required property var modelData
                        Layout.fillWidth: true
                        spacing: 6
                        Rectangle {
                            Layout.preferredWidth: 6
                            Layout.preferredHeight: 6
                            radius: 3
                            color: modelData.done ? splashyTheme.muted : splashyTheme.runnerAccent
                        }
                        Text {
                            Layout.fillWidth: true
                            text: modelData.text
                            color: modelData.done ? splashyTheme.muted : splashyTheme.textSecondary
                            font.family: splashyTheme.monoFont
                            font.pixelSize: splashyTheme.baseFontSize
                            font.strikeout: modelData.done
                            elide: Text.ElideRight
                        }
                    }
                }

                Text {
                    visible: infoCompact.todayNotes.length === 0
                    text: splashyTheme.tr.hover_no_today_notes || "No notes for today"
                    color: splashyTheme.muted
                    font.family: splashyTheme.monoFont
                    font.pixelSize: Math.max(9, splashyTheme.baseFontSize - 1)
                }
            }

            // 3. Detailed Weather Hover
            ColumnLayout {
                id: weatherHoverCol
                visible: infoHover.activeTag === "weather"
                width: parent.width
                spacing: 8

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10
                    Kirigami.Icon {
                        Layout.preferredWidth: 32
                        Layout.preferredHeight: 32
                        source: weather.ok ? weather.iconName : "weather-clouds"
                    }
                    Text {
                        text: weather.ok ? (Math.round(weather.temperature) + "°C") : "--°"
                        color: splashyTheme.text
                        font.family: splashyTheme.serifFont
                        font.pixelSize: 26
                        font.bold: true
                    }
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 1
                        Text {
                            Layout.fillWidth: true
                            text: weather.ok ? weather.condition : (splashyTheme.tr.info_no_weather || "Weather unavailable")
                            color: splashyTheme.text
                            font.family: splashyTheme.monoFont
                            font.pixelSize: splashyTheme.baseFontSize + 1
                            font.bold: true
                            elide: Text.ElideRight
                        }
                        Text {
                            visible: weather.ok && weather.resolvedLocation.length > 0
                            Layout.fillWidth: true
                            text: weather.resolvedLocation
                            color: splashyTheme.muted
                            font.family: splashyTheme.monoFont
                            font.pixelSize: Math.max(9, splashyTheme.baseFontSize - 1)
                            elide: Text.ElideRight
                        }
                    }
                }

                Rectangle { visible: weather.ok; Layout.fillWidth: true; height: 1; color: splashyTheme.withAlpha(splashyTheme.panelSeparatorColor, 0.55) }

                GridLayout {
                    visible: weather.ok
                    Layout.fillWidth: true
                    columns: 2
                    columnSpacing: 12
                    rowSpacing: 4

                    Text {
                        text: (splashyTheme.tr.info_feels_like || "Feels like") + ": " + Math.round(weather.feelsLike) + "°C"
                        color: splashyTheme.textSecondary
                        font.family: splashyTheme.monoFont
                        font.pixelSize: Math.max(9, splashyTheme.baseFontSize - 1)
                    }
                    Text {
                        text: (splashyTheme.tr.info_min || "Min") + "/" + (splashyTheme.tr.info_max || "Max") + ": " + Math.round(weather.tempMin) + "° / " + Math.round(weather.tempMax) + "°"
                        color: splashyTheme.runnerAccent
                        font.family: splashyTheme.monoFont
                        font.pixelSize: Math.max(9, splashyTheme.baseFontSize - 1)
                    }
                    Text {
                        text: (splashyTheme.tr.hover_humidity || "Humidity") + ": " + weather.humidity + "%"
                        color: splashyTheme.textSecondary
                        font.family: splashyTheme.monoFont
                        font.pixelSize: Math.max(9, splashyTheme.baseFontSize - 1)
                    }
                    Text {
                        text: (splashyTheme.tr.hover_wind || "Wind") + ": " + Math.round(weather.windSpeed) + " " + (splashyTheme.tr.info_wind_kmh || "km/h")
                        color: splashyTheme.textSecondary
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
                : ((notifZoneMa.containsMouse || clockZoneMa.containsMouse || weatherZoneMa.containsMouse)
                    ? splashyTheme.withAlpha(splashyTheme.panelHover, 0.55)
                    : "transparent")
            Behavior on color { ColorAnimation { duration: 120 } }

            Row {
                id: barRow
                anchors.centerIn: parent
                spacing: 6

                // Notifications bell + badge zone
                Rectangle {
                    id: notifZone
                    visible: cfg.showNotifications
                    width: notifInnerRow.implicitWidth + 8
                    height: 28
                    radius: Math.max(5, splashyTheme.panelCornerRadius - 5)
                    anchors.verticalCenter: parent.verticalCenter
                    color: notifZoneMa.containsMouse ? splashyTheme.withAlpha(splashyTheme.panelHover, 0.75) : "transparent"
                    Behavior on color { ColorAnimation { duration: 100 } }

                    Row {
                        id: notifInnerRow
                        anchors.centerIn: parent
                        spacing: 5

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

                    MouseArea {
                        id: notifZoneMa
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onEntered: if (!root.expanded) infoHover.enter("notifications", notifZone)
                        onExited: infoHover.leave("notifications")
                        onClicked: { infoHover.hideNow(); root.expanded = !root.expanded }
                    }
                }

                Rectangle {
                    visible: cfg.showNotifications && (cfg.showClock || cfg.showWeather)
                    width: 1; height: 16
                    anchors.verticalCenter: parent.verticalCenter
                    color: splashyTheme.withAlpha(splashyTheme.panelSeparatorColor, 0.85)
                }

                // Clock & Date zone
                Rectangle {
                    id: clockZone
                    visible: cfg.showClock
                    width: clockInnerRow.implicitWidth + 8
                    height: 28
                    radius: Math.max(5, splashyTheme.panelCornerRadius - 5)
                    anchors.verticalCenter: parent.verticalCenter
                    color: clockZoneMa.containsMouse ? splashyTheme.withAlpha(splashyTheme.panelHover, 0.75) : "transparent"
                    Behavior on color { ColorAnimation { duration: 100 } }

                    Row {
                        id: clockInnerRow
                        anchors.centerIn: parent
                        spacing: 6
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

                    MouseArea {
                        id: clockZoneMa
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onEntered: if (!root.expanded) infoHover.enter("clock", clockZone)
                        onExited: infoHover.leave("clock")
                        onClicked: { infoHover.hideNow(); root.expanded = !root.expanded }
                    }
                }

                Rectangle {
                    visible: cfg.showClock && cfg.showWeather
                    width: 1; height: 16
                    anchors.verticalCenter: parent.verticalCenter
                    color: splashyTheme.withAlpha(splashyTheme.panelSeparatorColor, 0.85)
                }

                // Weather zone
                Rectangle {
                    id: weatherZone
                    visible: cfg.showWeather
                    width: weatherInnerRow.implicitWidth + 8
                    height: 28
                    radius: Math.max(5, splashyTheme.panelCornerRadius - 5)
                    anchors.verticalCenter: parent.verticalCenter
                    color: weatherZoneMa.containsMouse ? splashyTheme.withAlpha(splashyTheme.panelHover, 0.75) : "transparent"
                    Behavior on color { ColorAnimation { duration: 100 } }

                    Row {
                        id: weatherInnerRow
                        anchors.centerIn: parent
                        spacing: 5
                        Kirigami.Icon { width: 17; height: 17; source: weather.ok ? weather.iconName : "weather-clouds"; anchors.verticalCenter: parent.verticalCenter }
                        Text {
                            text: weather.ok ? (Math.round(weather.temperature) + "°C") : "--°"
                            color: splashyTheme.text
                            font.family: splashyTheme.monoFont
                            font.pixelSize: splashyTheme.baseFontSize + 1
                            anchors.verticalCenter: parent.verticalCenter
                        }
                    }

                    MouseArea {
                        id: weatherZoneMa
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onEntered: if (!root.expanded) infoHover.enter("weather", weatherZone)
                        onExited: infoHover.leave("weather")
                        onClicked: { infoHover.hideNow(); root.expanded = !root.expanded }
                    }
                }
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

                                Kirigami.Icon {
                                    Layout.preferredWidth: 28
                                    Layout.preferredHeight: 28
                                    source: weather.ok ? weather.iconName : "weather-clouds"
                                }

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
                                        if (mouse.button === Qt.LeftButton) {
                                            notifModel.clear(NotificationManager.Notifications.ClearExpired)
                                            for (let i = notifModel.count - 1; i >= 0; --i) {
                                                notifModel.close(notifModel.index(i, 0))
                                            }
                                        }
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
