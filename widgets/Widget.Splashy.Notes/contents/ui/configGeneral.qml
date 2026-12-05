import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import "splashy"

SplashyConfigPage {
    id: cfgScrollRoot

    SplashyThemeEngine { id: splashyTheme }
    readonly property var tr: splashyTheme.tr

    property alias cfg_notesFilePath: pathField.text
    property alias cfg_promptPrefix: prefixField.text
    property alias cfg_showCompleted: doneCheck.checked

    QQC2.TextField {
            id: pathField
            Layout.fillWidth: true
            Kirigami.FormData.label: tr.cfg_notes_file || "Notes File (JSON):"
            placeholderText: tr.cfg_notes_file_ph || "Empty = ~/.config/splashy/notes.json"
        }

        QQC2.TextField {
            id: prefixField
            Layout.fillWidth: true
            Kirigami.FormData.label: tr.cfg_notes_prefix || "Prompt Prefix:"
            placeholderText: tr.cfg_notes_prefix_ph || "Empty = Theme XML (lain@wired:~$)"
        }

        QQC2.CheckBox { id: doneCheck; Layout.fillWidth: true; text: tr.cfg_notes_show_done || "Show completed tasks" }
}
