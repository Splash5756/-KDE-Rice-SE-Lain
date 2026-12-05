import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import "splashy"

SplashyConfigPage {
    id: qrCfg
    SplashyThemeEngine { id: splashyTheme }
    SplashyQuickRun { id: qrHelper }
    readonly property var tr: splashyTheme.tr

    property alias cfg_promptPrefix: prefixField.text
    property alias cfg_terminalCommand: termField.text
    property alias cfg_maxSuggestions: maxSpin.value
    property alias cfg_showSuggestions: sugCheck.checked
    property alias cfg_showStatusHint: hintCheck.checked
    property string statusMsg: ""

    Kirigami.Separator {
            Kirigami.FormData.isSection: true
            Kirigami.FormData.label: tr.cfg_qr_krunner_sec || "KRunner & Global Shortcut (Splashy Runner)"
        }

        QQC2.CheckBox {
            id: krunnerCheck
            Layout.fillWidth: true
            checked: qrHelper.krunnerDisabled
            text: tr.cfg_qr_disable_krunner || "Disable KDE KRunner completely (frees Alt+Space / Meta+Space)"
            onToggled: {
                qrHelper.setKRunnerDisabled(checked)
                qrCfg.statusMsg = checked
                    ? (tr.cfg_qr_status_disabled || "KRunner disabled and Meta+Space bound to Splashy Runner!")
                    : (tr.cfg_qr_status_enabled || "KRunner restored to KDE default shortcuts.")
            }
        }

        Flow {
            Layout.fillWidth: true
            spacing: 8
            QQC2.Button {
                text: tr.cfg_qr_bind_btn || "Bind Meta+Space → Splashy Runner"
                icon.name: "configure-shortcuts"
                onClicked: {
                    qrHelper.bindGlobalShortcut("Meta+Space")
                    qrCfg.statusMsg = tr.cfg_qr_status_bound || "Meta+Space bound to smart Splashy Runner!"
                }
            }
            QQC2.Button {
                text: tr.cfg_qr_test_btn || "Launch Splashy Runner"
                icon.name: "system-run"
                onClicked: qrHelper.openRunnerApp(false)
            }
        }

        QQC2.Label {
            visible: qrCfg.statusMsg.length > 0
            Layout.fillWidth: true
            text: qrCfg.statusMsg
            color: Kirigami.Theme.positiveTextColor
            wrapMode: Text.WordWrap
        }

        Kirigami.Separator {
            Kirigami.FormData.isSection: true
            Kirigami.FormData.label: tr.cfg_notes_prefix || "Prompt & Terminal"
        }

        QQC2.TextField {
            id: prefixField
            Layout.fillWidth: true
            Kirigami.FormData.label: tr.cfg_notes_prefix || "Prompt Prefix:"
            placeholderText: tr.cfg_notes_prefix_ph || "Empty = Theme XML (lain@wired:~$)"
        }

        QQC2.TextField {
            id: termField
            Layout.fillWidth: true
            Kirigami.FormData.label: tr.cfg_qr_terminal || "Terminal Emulator:"
            placeholderText: tr.cfg_qr_terminal_ph || "Empty = Auto (konsole/kitty/alacritty)"
        }

        QQC2.SpinBox {
            id: maxSpin
            Kirigami.FormData.label: tr.cfg_qr_max_sug || "Max Suggestions:"
            from: 1
            to: 10
        }

        QQC2.CheckBox { id: sugCheck; Layout.fillWidth: true; text: tr.cfg_qr_show_sug || "Show live app/command suggestions while typing" }
        QQC2.CheckBox { id: hintCheck; Layout.fillWidth: true; text: tr.cfg_qr_show_toast || "Show brief status message after launching" }
}
