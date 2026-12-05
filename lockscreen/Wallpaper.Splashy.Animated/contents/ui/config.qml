import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import QtQuick.Dialogs
import org.kde.kirigami as Kirigami

Item {
    id: cfgScrollRoot
    implicitWidth: 520
    implicitHeight: Math.min(540, Math.max(220, wpForm.implicitHeight + 24))
    clip: true

    readonly property bool isTr: Qt.locale().name.startsWith("tr")

    property alias cfg_mediaPath: pathField.text
    property alias cfg_fillMode: fillCombo.currentValue
    property alias cfg_bgColor: bgField.text
    property alias cfg_playbackSpeed: speedSlider.value
    property alias cfg_dimOpacity: dimSlider.value

    Flickable {
        id: wpFlick
        anchors.fill: parent
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        flickableDirection: Flickable.VerticalFlick
        contentWidth: width
        contentHeight: wpForm.implicitHeight + 24

        Kirigami.FormLayout {
            id: wpForm
            x: 0
            y: 8
            width: Math.max(260, wpFlick.width - 18)
        RowLayout {
            Layout.fillWidth: true
            Kirigami.FormData.label: isTr ? "GIF / Görsel Dosyası:" : "GIF / Image File:"
            QQC2.TextField {
                id: pathField
                Layout.fillWidth: true
                placeholderText: isTr ? "Boş = Varsayılan Lain 4K Kilit Ekranı GIF'i" : "Empty = Default Lain 4K Lockscreen GIF"
            }
            QQC2.Button {
                text: isTr ? "Gözat..." : "Browse..."
                onClicked: fileDlg.open()
            }
            QQC2.ToolButton {
                icon.name: "edit-clear"
                onClicked: pathField.text = ""
            }
        }

        QQC2.ComboBox {
            id: fillCombo
            Layout.fillWidth: true
            Kirigami.FormData.label: isTr ? "Ölçekleme:" : "Scaling:"
            textRole: "text"
            valueRole: "value"
            model: [
                { text: isTr ? "Ekranı Doldur (Kırp)" : "Fill Screen (Crop)", value: "crop" },
                { text: isTr ? "Oranı Koru (Sığdır)" : "Keep Aspect (Fit)", value: "fit" },
                { text: isTr ? "Esneme (Stretch)" : "Stretch", value: "stretch" }
            ]
        }

        QQC2.Slider {
            id: speedSlider
            Layout.fillWidth: true
            Kirigami.FormData.label: (isTr ? "Oynatma Hızı (" : "Playback Speed (") + value.toFixed(1) + "x):"
            from: 0.2
            to: 2.5
            stepSize: 0.1
        }

        QQC2.Slider {
            id: dimSlider
            Layout.fillWidth: true
            Kirigami.FormData.label: (isTr ? "Karartma (" : "Dimming (") + Math.round(value * 100) + "%):"
            from: 0.0
            to: 0.7
            stepSize: 0.05
        }

        QQC2.TextField {
            id: bgField
            Layout.fillWidth: true
            Kirigami.FormData.label: isTr ? "Arka Plan Rengi:" : "Background Color:"
            placeholderText: "#050408"
        }

        FileDialog {
            id: fileDlg
            title: isTr ? "Hareketli Duvar Kağıdı (GIF/WebP) Seç" : "Select Animated Wallpaper (GIF/WebP)"
            nameFilters: [isTr ? "Animasyon & Görsel (*.gif *.webp *.png *.jpg)" : "Animation & Image (*.gif *.webp *.png *.jpg)", isTr ? "Tüm Dosyalar (*)" : "All Files (*)"]
            onAccepted: {
                const s = selectedFile.toString()
                pathField.text = s.startsWith("file://") ? s.substring(7) : s
            }
        }
        }

        QQC2.ScrollBar.vertical: QQC2.ScrollBar {
            policy: wpFlick.contentHeight > wpFlick.height + 2 ? QQC2.ScrollBar.AlwaysOn : QQC2.ScrollBar.AsNeeded
            interactive: true
        }
    }
}
