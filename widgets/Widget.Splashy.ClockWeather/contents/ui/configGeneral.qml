import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import QtQuick.Dialogs
import org.kde.kirigami as Kirigami
import "splashy"

SplashyConfigPage {
    id: cfgScrollRoot

    SplashyThemeEngine { id: splashyTheme }
    readonly property var tr: splashyTheme.tr

    property alias cfg_use24Hour: h24Check.checked
    property alias cfg_showSeconds: secCheck.checked
    property alias cfg_dateFormat: dateFmtField.text
    property alias cfg_alignment: alignCombo.currentValue
    property alias cfg_showWeather: weatherCheck.checked
    property alias cfg_weatherPluginPath: soPathField.text
    property alias cfg_weatherLocation: locField.text
    property alias cfg_weatherUseCoords: coordsCheck.checked
    property alias cfg_weatherLat: latSpin.value
    property alias cfg_weatherLon: lonSpin.value
    property alias cfg_weatherFahrenheit: fahrCheck.checked
    property alias cfg_weatherLanguage: langCombo.currentValue
    property alias cfg_weatherExtraArg: extraField.text
    property alias cfg_weatherPollMinutes: wPollSpin.value

    QQC2.CheckBox { id: h24Check; Kirigami.FormData.label: tr.cfg_cw_clock || "Clock:"; text: tr.cfg_cw_24h || "24-hour format" }
        QQC2.CheckBox { id: secCheck; text: tr.cfg_cw_seconds || "Show seconds" }

        QQC2.TextField {
            id: dateFmtField
            Layout.fillWidth: true
            Kirigami.FormData.label: tr.cfg_cw_date_fmt || "Date Format:"
            placeholderText: "dd.MM.yyyy - ddd"
        }

        QQC2.ComboBox {
            id: alignCombo
            Layout.fillWidth: true
            Kirigami.FormData.label: tr.cfg_cw_align || "Alignment:"
            textRole: "text"
            valueRole: "value"
            model: [
                { text: tr.common_left || "Left", value: "left" },
                { text: tr.common_center || "Center", value: "center" },
                { text: tr.common_right || "Right", value: "right" }
            ]
        }

        Kirigami.Separator {
            Kirigami.FormData.isSection: true
            Kirigami.FormData.label: tr.cfg_cw_weather_sec || "Weather (Pluggable WeatherAPI.so)"
        }

        SplashyScrollBox {
            maxBoxHeight: 240
            spacing: 7

            QQC2.CheckBox { id: weatherCheck; Layout.fillWidth: true; text: tr.cfg_cw_show_weather || "Show weather" }

            RowLayout {
                Layout.fillWidth: true
                spacing: 6
                QQC2.Label { Layout.preferredWidth: 135; text: tr.cfg_cw_so_path || "WeatherAPI.so Path:"; elide: Text.ElideRight }
                QQC2.TextField {
                    id: soPathField
                    Layout.fillWidth: true
                    placeholderText: tr.cfg_cw_so_ph || "Empty = Default (~/.local/lib/splashy/WeatherAPI.so)"
                }
                QQC2.Button {
                    text: tr.common_select || "Select..."
                    onClicked: soDlg.open()
                }
                QQC2.ToolButton {
                    icon.name: "edit-clear"
                    onClicked: soPathField.text = ""
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 6
                QQC2.Label { Layout.preferredWidth: 135; text: tr.cfg_cw_city || "City:"; elide: Text.ElideRight }
                QQC2.TextField {
                    id: locField
                    Layout.fillWidth: true
                    enabled: !coordsCheck.checked
                }
            }

            QQC2.CheckBox { id: coordsCheck; Layout.fillWidth: true; text: tr.cfg_cw_use_coords || "Use manual latitude / longitude" }

            RowLayout {
                Layout.fillWidth: true
                spacing: 6
                enabled: coordsCheck.checked
                QQC2.Label { Layout.preferredWidth: 135; text: tr.cfg_cw_coords || "Coordinates:"; elide: Text.ElideRight }
                QQC2.SpinBox { id: latSpin; from: -90; to: 90; editable: true }
                QQC2.SpinBox { id: lonSpin; from: -180; to: 180; editable: true }
            }

            QQC2.CheckBox { id: fahrCheck; Layout.fillWidth: true; text: tr.cfg_cw_fahr || "Use Fahrenheit (°F / mph)" }

            RowLayout {
                Layout.fillWidth: true
                spacing: 6
                QQC2.Label { Layout.preferredWidth: 135; text: tr.cfg_cw_lang || "Weather Language:"; elide: Text.ElideRight }
                QQC2.ComboBox {
                    id: langCombo
                    Layout.fillWidth: true
                    textRole: "text"
                    valueRole: "value"
                    model: [
                        { text: tr.common_auto || "Auto (System)", value: "auto" },
                        { text: "English (en)", value: "en" },
                        { text: "Türkçe (tr)", value: "tr" }
                    ]
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 6
                QQC2.Label { Layout.preferredWidth: 135; text: tr.cfg_cw_extra || "Extra API Argument:"; elide: Text.ElideRight }
                QQC2.TextField {
                    id: extraField
                    Layout.fillWidth: true
                    placeholderText: tr.cfg_cw_extra_ph || "Optional API key / local station URL"
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 6
                QQC2.Label { Layout.preferredWidth: 135; text: tr.cfg_cw_poll || "Weather Refresh (min):"; elide: Text.ElideRight }
                QQC2.SpinBox { id: wPollSpin; from: 1; to: 360 }
            }
        }

        FileDialog {
            id: soDlg
            title: tr.cfg_cw_pick_so || "Select WeatherAPI.so Plugin"
            nameFilters: [tr.cfg_cw_so_filter || "Shared Library (*.so)", tr.common_all_files || "All Files (*)"]
            onAccepted: {
                const s = selectedFile.toString()
                soPathField.text = s.startsWith("file://") ? s.substring(7) : s
            }
        }
}
