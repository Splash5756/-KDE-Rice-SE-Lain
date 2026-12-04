import QtQuick
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami

Kirigami.FormLayout {
    property alias cfg_notesFilePath: pathField.text
    property alias cfg_promptPrefix: prefixField.text
    property alias cfg_showCompleted: doneCheck.checked

    QQC2.TextField {
        id: pathField
        Kirigami.FormData.label: "Not Dosyası (JSON):"
        placeholderText: "Boş = ~/.config/splashy/notes.json"
    }

    QQC2.TextField {
        id: prefixField
        Kirigami.FormData.label: "Prompt Ön Eki:"
        placeholderText: "Boş = Tema XML'i (lain@wired:~$)"
    }

    QQC2.CheckBox { id: doneCheck; text: "Tamamlanan görevleri göster" }
}
