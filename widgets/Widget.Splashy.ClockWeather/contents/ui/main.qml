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
    readonly property string widgetId: "Widget.Splashy.ClockWeather"

    property date now: new Date()

    SplashyLifecycle {
        id: lifecycle
        widgetId: root.widgetId
        customThemePath: cfg.customThemePath
        sleepOnLock: cfg.sleepOnLock
        sleepOnFullscreen: cfg.sleepOnFullscreen
        sleepOnMaximized: cfg.sleepOnMaximized
        widgetVisible: root.visible
    }

    Timer {
        interval: cfg.showSeconds ? Math.min(1000, Math.max(250, cfg.pollRateMs)) : Math.max(1000, cfg.pollRateMs)
        running: lifecycle.active
        repeat: true
        triggeredOnStart: true
        onTriggered: root.now = new Date()
    }

    SplashyWeatherLoader {
        id: weather
        active: cfg.showWeather && lifecycle.active
        pollRateMs: Math.max(1, cfg.weatherPollMinutes) * 60000
        pluginPath: cfg.weatherPluginPath
        location: cfg.weatherLocation
        useCoordinates: cfg.weatherUseCoords
        latitude: cfg.weatherLat
        longitude: cfg.weatherLon
        useFahrenheit: cfg.weatherFahrenheit
        language: cfg.weatherLanguage
        extraArg: cfg.weatherExtraArg
    }

    readonly property int hAlign: cfg.alignment === "left" ? Text.AlignLeft
                                : (cfg.alignment === "center" ? Text.AlignHCenter : Text.AlignRight)

    readonly property string timeString: {
        const fmt = (cfg.use24Hour ? "HH:mm" : "hh:mm") + (cfg.showSeconds ? ":ss" : "") + (cfg.use24Hour ? "" : " AP")
        return Qt.formatDateTime(root.now, fmt)
    }

    readonly property string dateString: Qt.formatDateTime(root.now, cfg.dateFormat || "dd.MM.yyyy - ddd")

    fullRepresentation: Item {
        implicitWidth: 280
        implicitHeight: 130

        SplashyFrame {
            id: frame
            anchors.fill: parent
            theme: lifecycle.theme
            widgetId: root.widgetId
            defaultTitle: "wired::clock"
            defaultFooter: ""
            titleOverride: cfg.titleOverride
            footerOverride: cfg.footerOverride
            frameStyleOverride: cfg.frameStyleOverride
            overflowModeOverride: cfg.overflowModeOverride
            cornerRadiusOverride: cfg.cornerRadiusOverride

            ColumnLayout {
                width: parent.width
                spacing: 4

                // Main Serif Clock (matching GIF font via ThemeManager)
                Text {
                    Layout.fillWidth: true
                    horizontalAlignment: root.hAlign
                    textFormat: Text.RichText
                    font.family: lifecycle.theme.serifFont
                    font.pixelSize: lifecycle.theme.clockFontSize
                    font.weight: Font.Bold
                    text: lifecycle.theme.renderHtml(
                        lifecycle.theme.widgetTemplate(root.widgetId, "timeHtml", "<span style='color:{{text}};'>{{time}}</span>"),
                        { time: root.timeString }
                    )
                }

                // Date
                Text {
                    Layout.fillWidth: true
                    horizontalAlignment: root.hAlign
                    textFormat: Text.RichText
                    font.family: lifecycle.theme.monoFont
                    font.pixelSize: lifecycle.theme.baseFontSize + 3
                    text: lifecycle.theme.renderHtml(
                        lifecycle.theme.widgetTemplate(root.widgetId, "dateHtml", "<span style='color:{{textSecondary}};'>{{date}}</span>"),
                        { date: root.dateString }
                    )
                }

                // Weather line (click to force refresh)
                Text {
                    visible: cfg.showWeather
                    Layout.fillWidth: true
                    horizontalAlignment: root.hAlign
                    wrapMode: frame.textWrapMode
                    textFormat: Text.RichText
                    font.family: lifecycle.theme.monoFont
                    font.pixelSize: lifecycle.theme.baseFontSize + 1
                    text: {
                        if (weather.loading && !weather.ok) {
                            return "<span style='color:" + lifecycle.theme.muted + ";'>hava durumu yükleniyor...</span>"
                        }
                        if (!weather.ok) {
                            return "<span style='color:" + lifecycle.theme.warning + ";'>" + (weather.errorMessage || "hava durumu yok") + "</span>"
                        }
                        const unit = cfg.weatherFahrenheit ? "°F" : "°C"
                        const wUnit = cfg.weatherFahrenheit ? "mph" : "km/s"
                        return lifecycle.theme.renderHtml(
                            lifecycle.theme.widgetTemplate(root.widgetId, "weatherHtml", "<span style='color:{{muted}};'>{{symbol}} {{temp}} · {{condition}} · {{wind}}</span>"),
                            {
                                symbol: weather.iconSymbol,
                                temp: Math.round(weather.temperature) + unit,
                                feels: Math.round(weather.feelsLike) + unit,
                                min: Math.round(weather.tempMin) + unit,
                                max: Math.round(weather.tempMax) + unit,
                                humidity: weather.humidity >= 0 ? (weather.humidity + "%") : "",
                                wind: Math.round(weather.windSpeed) + " " + wUnit,
                                condition: weather.condition,
                                location: weather.resolvedLocation,
                                provider: weather.providerName
                            }
                        )
                    }

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: weather.refresh()
                    }
                }
            }
        }
    }
}
