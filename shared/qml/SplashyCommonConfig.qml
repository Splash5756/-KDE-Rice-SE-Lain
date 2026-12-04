import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import QtQuick.Dialogs
import org.kde.kirigami as Kirigami

// Reusable Plasma 6 config page for theme override, poll rate, overflow, and sleep behavior.
Kirigami.FormLayout {
    id: root

    property alias cfg_customThemePath: themePathField.text
    property alias cfg_pollRateMs: pollRateSpin.value
    property alias cfg_sleepOnLock: sleepLockCheck.checked
    property alias cfg_sleepOnFullscreen: sleepFsCheck.checked
    property alias cfg_sleepOnMaximized: sleepMaxCheck.checked
    property alias cfg_titleOverride: titleField.text
    property alias cfg_footerOverride: footerField.text
    property alias cfg_frameStyleOverride: frameStyleCombo.currentValue
    property alias cfg_overflowModeOverride: overflowCombo.currentValue
    property alias cfg_cornerRadiusOverride: radiusSpin.value

    property int minPollMs: 250
    property int maxPollMs: 60000
    property int pollStepMs: 250
    property bool showPollRate: true

    RowLayout {
        Kirigami.FormData.label: "Özel XML/HTML Tema:"
        QQC2.TextField {
            id: themePathField
            Layout.preferredWidth: 220
            placeholderText: "Boş = Global ThemeManager"
        }
        QQC2.Button {
            text: "Gözat..."
            onClicked: fileDlg.open()
        }
        QQC2.ToolButton {
            icon.name: "edit-clear"
            onClicked: themePathField.text = ""
        }
    }

    QQC2.SpinBox {
        id: pollRateSpin
        visible: root.showPollRate
        Kirigami.FormData.label: "Güncelleme Süresi (ms):"
        from: root.minPollMs
        to: root.maxPollMs
        stepSize: root.pollStepMs
        editable: true
    }

    QQC2.CheckBox {
        id: sleepLockCheck
        Kirigami.FormData.label: "Güç / Uyku:"
        text: "Kilit ekranında uykuya geç"
    }

    QQC2.CheckBox {
        id: sleepFsCheck
        text: "Tam ekran pencere açıkken uykuya geç (belleği temizle)"
    }

    QQC2.CheckBox {
        id: sleepMaxCheck
        text: "Ekranı kaplayan pencere açıkken uykuya geç (belleği temizle)"
    }

    Kirigami.Separator {
        Kirigami.FormData.isSection: true
        Kirigami.FormData.label: "Çerçeve & Taşma Geçersiz Kılma"
    }

    QQC2.ComboBox {
        id: frameStyleCombo
        Kirigami.FormData.label: "Çerçeve Stili:"
        textRole: "text"
        valueRole: "value"
        model: [
            { text: "Tema Varsayılanı", value: "" },
            { text: "Kutu (box)", value: "box" },
            { text: "Köşe Parantezi (brackets)", value: "brackets" },
            { text: "Çerçevesiz (none)", value: "none" }
        ]
    }

    QQC2.ComboBox {
        id: overflowCombo
        Kirigami.FormData.label: "Yazı / Çerçeve Taşma:"
        textRole: "text"
        valueRole: "value"
        model: [
            { text: "Tema Varsayılanı", value: "" },
            { text: "Çerçeveyi Genişlet (expand)", value: "expand" },
            { text: "İçerde Tut / Aşağı Kaydır (wrap)", value: "wrap" },
            { text: "Taşmaya İzin Ver (overflow)", value: "overflow" }
        ]
    }

    QQC2.SpinBox {
        id: radiusSpin
        Kirigami.FormData.label: "Köşe Yumuşatma (-1 = Tema):"
        from: -1
        to: 32
    }

    QQC2.TextField {
        id: titleField
        Kirigami.FormData.label: "Başlık (override):"
        placeholderText: "Boş = Tema XML'i"
    }

    QQC2.TextField {
        id: footerField
        Kirigami.FormData.label: "Alt Bilgi (override):"
        placeholderText: "Boş = Tema XML'i"
    }

    FileDialog {
        id: fileDlg
        title: "Splashy XML/HTML Tema Dosyası Seç"
        nameFilters: ["Splashy Tema (*.xml *.html)", "Tüm Dosyalar (*)"]
        onAccepted: {
            const urlStr = selectedFile.toString()
            themePathField.text = urlStr.startsWith("file://") ? urlStr.substring(7) : urlStr
        }
    }
}
