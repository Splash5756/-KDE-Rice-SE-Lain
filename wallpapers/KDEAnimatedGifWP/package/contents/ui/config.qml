/*
    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtCore
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Dialogs
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.kquickcontrols as KQuickControls

import "./backend" as GifBackend

Kirigami.FormLayout {
    id: root
    twinFormLayouts: parentLayout

    property string cfg_GifPath
    property alias cfg_FillMode: fillModeCombo.currentIndex
    property alias cfg_SmoothScaling: smoothScalingCheck.checked
    property alias cfg_BackgroundColor: bgColorButton.color
    property alias cfg_PlaybackSpeed: speedSlider.value
    property alias cfg_MaxFps: maxFpsSpin.value
    property alias cfg_PauseOnFullscreen: pauseFullscreenCheck.checked
    property alias cfg_PauseOnMaximized: pauseMaximizedCheck.checked
    property alias cfg_PauseOnAnyWindow: pauseAnyWindowCheck.checked
    property alias cfg_PauseOnBattery: pauseBatteryCheck.checked
    property alias cfg_ReleaseOnLock: releaseOnLockCheck.checked
    property alias cfg_ReleaseOnFullscreen: releaseOnFullscreenCheck.checked
    property alias cfg_FullscreenReleaseDelaySec: fullscreenDelaySpin.value
    property alias formLayout: root

    function formatBytes(bytes) {
        if (bytes <= 0) {
            return "0 KB";
        }
        if (bytes < 1024 * 1024) {
            return (bytes / 1024).toFixed(1) + " KB";
        }
        return (bytes / (1024 * 1024)).toFixed(2) + " MB";
    }

    // Live Preview + Real-Time Resource Telemetry
    Item {
        Kirigami.FormData.label: "Önizleme:"
        Layout.fillWidth: true
        implicitWidth: Kirigami.Units.gridUnit * 18
        implicitHeight: Kirigami.Units.gridUnit * 11

        Rectangle {
            anchors.fill: parent
            radius: Kirigami.Units.cornerRadius
            color: cfg_BackgroundColor
            border.color: Kirigami.Theme.disabledTextColor
            border.width: 1
            clip: true

            GifBackend.GifWallpaperItem {
                id: previewItem
                anchors.fill: parent
                anchors.margins: 1
                source: cfg_GifPath
                fillMode: cfg_FillMode
                smoothScaling: cfg_SmoothScaling
                backgroundColor: cfg_BackgroundColor
                playbackSpeed: cfg_PlaybackSpeed
                maxFps: cfg_MaxFps
                paused: !root.visible
                suspended: !root.visible
            }

            QQC2.Label {
                anchors.centerIn: parent
                visible: cfg_GifPath.length === 0
                text: "Henüz bir GIF seçilmedi"
                opacity: 0.7
            }

            QQC2.Label {
                anchors.centerIn: parent
                visible: previewItem.errorString.length > 0
                text: previewItem.errorString
                color: Kirigami.Theme.negativeTextColor
                wrapMode: Text.Wrap
                width: parent.width - Kirigami.Units.largeSpacing * 2
                horizontalAlignment: Text.AlignHCenter
            }

            Rectangle {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                height: statsLabel.implicitHeight + Kirigami.Units.smallSpacing * 2
                color: "#b0000000"
                visible: previewItem.loaded

                QQC2.Label {
                    id: statsLabel
                    anchors.centerIn: parent
                    color: "#ffffff"
                    font.pointSize: Kirigami.Theme.smallFont.pointSize
                    text: previewItem.gifWidth + "×" + previewItem.gifHeight
                        + "  |  RAM: " + root.formatBytes(previewItem.estimatedRamBytes)
                        + "  |  VRAM: " + root.formatBytes(previewItem.estimatedVramBytes)
                        + (previewItem.isStatic ? "  |  Statik" : "")
                }
            }
        }
    }

    RowLayout {
        Kirigami.FormData.label: "GIF Dosyası:"
        Layout.fillWidth: true

        QQC2.TextField {
            Layout.fillWidth: true
            text: cfg_GifPath
            placeholderText: "/yol/animasyon.gif"
            onTextEdited: cfg_GifPath = text
        }

        QQC2.Button {
            text: "Gözat…"
            icon.name: "document-open"
            onClicked: gifFileDialog.open()
        }

        QQC2.Button {
            icon.name: "edit-clear"
            QQC2.ToolTip.text: "Temizle"
            QQC2.ToolTip.visible: hovered
            enabled: cfg_GifPath.length > 0
            onClicked: cfg_GifPath = ""
        }
    }

    Kirigami.Separator {
        Kirigami.FormData.isSection: true
        Kirigami.FormData.label: "Görünüm ve Oynatma"
    }

    QQC2.ComboBox {
        id: fillModeCombo
        Kirigami.FormData.label: "Ölçekleme:"
        model: [
            "Ölçekle ve Kırp (Tam Doldur)",
            "Oranı Koru (Sığdır)",
            "Esnet (Ekrana Uzat)",
            "Ortala (Orijinal Boyut)",
            "Döşe (Tile)"
        ]
    }

    QQC2.CheckBox {
        id: smoothScalingCheck
        Kirigami.FormData.label: "Filtreleme:"
        text: "Yumuşak ölçekleme (Pixel-Art GIF'ler için kapatın)"
    }

    KQuickControls.ColorButton {
        id: bgColorButton
        Kirigami.FormData.label: "Arka Plan Rengi:"
        dialogTitle: "Arka Plan Rengini Seç"
    }

    RowLayout {
        Kirigami.FormData.label: "Oynatma Hızı:"
        Layout.fillWidth: true

        QQC2.Slider {
            id: speedSlider
            Layout.fillWidth: true
            from: 0.25
            to: 2.5
            stepSize: 0.05
            value: 1.0
        }

        QQC2.Label {
            Layout.minimumWidth: Kirigami.Units.gridUnit * 3
            text: speedSlider.value.toFixed(2) + "x"
        }
    }

    RowLayout {
        Kirigami.FormData.label: "Maksimum FPS:"

        QQC2.SpinBox {
            id: maxFpsSpin
            from: 0
            to: 60
            value: 30
            textFromValue: function(value) {
                return value === 0 ? "Orijinal" : value + " FPS";
            }
            valueFromText: function(text) {
                if (text.toLowerCase().indexOf("orijinal") !== -1) {
                    return 0;
                }
                return parseInt(text) || 0;
            }
        }

        QQC2.Label {
            text: "(0 = GIF hızı)"
            opacity: 0.7
        }
    }

    Kirigami.Separator {
        Kirigami.FormData.isSection: true
        Kirigami.FormData.label: "Performans, VRAM ve Güç Yönetimi"
    }

    QQC2.CheckBox {
        id: pauseFullscreenCheck
        Kirigami.FormData.label: "Durdurma:"
        text: "Tam ekran pencere varken durdur"
    }

    QQC2.CheckBox {
        id: pauseMaximizedCheck
        text: "Ekranı kaplayan (maximized) pencere varken durdur"
    }

    QQC2.CheckBox {
        id: pauseAnyWindowCheck
        text: "Herhangi bir pencere açıkken durdur"
    }

    QQC2.CheckBox {
        id: pauseBatteryCheck
        text: "Pil modundayken (UPower) durdur"
    }

    QQC2.CheckBox {
        id: releaseOnLockCheck
        Kirigami.FormData.label: "RAM / VRAM:"
        text: "Kilit ekranında ve uykuda RAM/VRAM'i tamamen boşalt"
    }

    QQC2.CheckBox {
        id: releaseOnFullscreenCheck
        text: "Tam ekranda (Oyun Modu) VRAM ve RAM'i de boşalt"
    }

    RowLayout {
        Kirigami.FormData.label: "Oyun Modu Gecikmesi:"
        enabled: releaseOnFullscreenCheck.checked

        QQC2.SpinBox {
            id: fullscreenDelaySpin
            from: 0
            to: 60
            value: 5
            textFromValue: function(value) { return value + " sn"; }
            valueFromText: function(text) { return parseInt(text) || 0; }
        }
    }

    QQC2.Label {
        Kirigami.FormData.label: "Render Motoru:"
        text: previewItem.rendererBackend
        opacity: 0.75
    }

    FileDialog {
        id: gifFileDialog
        title: "Hareketli GIF Seç"
        fileMode: FileDialog.OpenFile
        nameFilters: ["Animated GIF (*.gif *.GIF)", "Tüm Dosyalar (*)"]
        currentFolder: {
            let paths = StandardPaths.standardLocations(StandardPaths.PicturesLocation);
            if (!paths.length) {
                paths = StandardPaths.standardLocations(StandardPaths.HomeLocation);
            }
            return paths[0];
        }
        onAccepted: cfg_GifPath = selectedFile.toString()
    }
}
