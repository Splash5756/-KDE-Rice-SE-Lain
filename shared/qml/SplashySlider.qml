import QtQuick
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import "."

// Sleek custom Control Center slider — explicitly references root.theme (zero self-shadowing!).
Item {
    id: root

    required property SplashyThemeEngine theme
    property string iconName: "audio-volume-high"
    property real value: 50
    property real from: 0
    property real to: 100
    property string suffix: "%"
    property bool muted: false

    signal moved(real newValue)
    signal iconClicked()

    implicitWidth: 260
    implicitHeight: 38

    readonly property real norm: Math.max(0, Math.min(1, (value - from) / Math.max(0.001, to - from)))

    RowLayout {
        anchors.fill: parent
        spacing: 10

        // Soft purple icon toggle button on the left
        Rectangle {
            Layout.preferredWidth: 34
            Layout.preferredHeight: 34
            radius: 10
            color: iconMa.containsMouse
                ? root.theme.panelHover
                : root.theme.withAlpha(root.theme.panelActive, 0.45)
            Behavior on color { ColorAnimation { duration: 120 } }

            Kirigami.Icon {
                anchors.centerIn: parent
                width: 18
                height: 18
                source: root.iconName
                opacity: root.muted ? 0.45 : 1.0
            }

            MouseArea {
                id: iconMa
                anchors.fill: parent
                hoverEnabled: true
                acceptedButtons: Qt.LeftButton | Qt.RightButton
                cursorShape: Qt.PointingHandCursor
                onClicked: mouse => { if (mouse.button === Qt.LeftButton) root.iconClicked(); mouse.accepted = true }
            }
        }

        // Translucent purple track + lavender fill + soft thumb
        Item {
            id: trackArea
            Layout.fillWidth: true
            Layout.preferredHeight: 34

            Rectangle {
                id: track
                anchors.verticalCenter: parent.verticalCenter
                width: parent.width
                height: 6
                radius: 3
                color: root.theme.withAlpha(root.theme.surface, 0.85)

                Rectangle {
                    anchors.left: parent.left
                    anchors.top: parent.top
                    anchors.bottom: parent.bottom
                    width: Math.max(6, parent.width * root.norm)
                    radius: 3
                    color: root.muted ? root.theme.muted : root.theme.barFill
                    Behavior on width { enabled: !dragMa.pressed; NumberAnimation { duration: 90 } }
                }
            }

            Rectangle {
                id: thumb
                width: dragMa.pressed || dragMa.containsMouse ? 16 : 13
                height: width
                radius: width / 2
                anchors.verticalCenter: track.verticalCenter
                x: Math.max(0, Math.min(track.width - width, track.width * root.norm - width / 2))
                color: root.muted ? root.theme.muted : root.theme.accent
                border.width: 2
                border.color: root.theme.panelBg
                Behavior on width { NumberAnimation { duration: 100 } }
            }

            MouseArea {
                id: dragMa
                anchors.fill: parent
                hoverEnabled: true
                acceptedButtons: Qt.LeftButton | Qt.RightButton
                cursorShape: Qt.PointingHandCursor

                function updateFromX(mx) {
                    const r = Math.max(0, Math.min(1, mx / Math.max(1, track.width)))
                    root.moved(Math.round(root.from + r * (root.to - root.from)))
                }

                onPressed: mouse => { if (mouse.button === Qt.LeftButton) updateFromX(mouse.x); mouse.accepted = true }
                onPositionChanged: mouse => { if (pressed && (mouse.buttons & Qt.LeftButton)) updateFromX(mouse.x) }
                onWheel: wheel => {
                    const delta = wheel.angleDelta.y > 0 ? 5 : -5
                    root.moved(Math.max(root.from, Math.min(root.to, Math.round(root.value + delta))))
                }
            }
        }

        // Crisp lavender value readout on the right
        Text {
            Layout.preferredWidth: 44
            horizontalAlignment: Text.AlignRight
            text: Math.round(root.value) + root.suffix
            color: root.muted ? root.theme.muted : root.theme.textSecondary
            font.family: root.theme.monoFont
            font.pixelSize: root.theme.baseFontSize
        }
    }
}
