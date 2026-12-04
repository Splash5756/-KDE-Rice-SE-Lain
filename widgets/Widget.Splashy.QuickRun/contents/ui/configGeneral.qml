import QtQuick
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami

Kirigami.FormLayout {
    property alias cfg_promptPrefix: prefixField.text
    property alias cfg_terminalCommand: termField.text
    property alias cfg_maxSuggestions: maxSpin.value
    property alias cfg_showSuggestions: sugCheck.checked
    property alias cfg_showStatusHint: hintCheck.checked

    QQC2.Label {
        Kirigami.FormData.label: "Kısayol İpucu:"
        text: "KRunner'ın (KÇalıştır) açılmaması için: Sistem Ayarları → Kısayollar → KRunner kısayolunu kaldırıp, bu pencerenin 'Klavye Kısayolları' sekmesinden Meta+Space atayabilirsin."
        wrapMode: Text.WordWrap
    }

    QQC2.TextField {
        id: prefixField
        Kirigami.FormData.label: "Prompt Ön Eki:"
        placeholderText: "Boş = Tema XML'i (lain@wired:~$)"
    }

    QQC2.TextField {
        id: termField
        Kirigami.FormData.label: "Terminal Emülatörü:"
        placeholderText: "Boş = Otomatik (konsole/kitty/alacritty)"
    }

    QQC2.SpinBox {
        id: maxSpin
        Kirigami.FormData.label: "Maks. Öneri Sayısı:"
        from: 1
        to: 10
    }

    QQC2.CheckBox { id: sugCheck; text: "Yazarken uygulama/komut önerilerini göster" }
    QQC2.CheckBox { id: hintCheck; text: "Çalıştırma sonrası kısa durum bilgisi göster" }
}
