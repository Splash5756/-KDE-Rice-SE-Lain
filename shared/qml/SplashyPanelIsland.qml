import QtQuick
import "."

// Shared Split Panel / Popup Island container (translucent theme-purple, soft corners, Aero-ready).
Item {
    id: island

    required property SplashyThemeEngine theme
    property bool drawBackground: true
    property int extraPaddingX: 0
    property int extraPaddingY: 0

    default property alias contentData: contentHost.data

    readonly property int padX: Math.max(4, theme.panelPaddingX + extraPaddingX)
    readonly property int padY: Math.max(2, theme.panelPaddingY + extraPaddingY)

    // Accurately measure visible child width/height so pills NEVER clip text!
    readonly property real _innerW: {
        let w = 0
        for (let i = 0; i < contentHost.children.length; ++i) {
            const c = contentHost.children[i]
            if (c && c.visible) w = Math.max(w, c.implicitWidth > 0 ? c.implicitWidth : c.width)
        }
        return Math.ceil(w)
    }
    readonly property real _innerH: {
        let h = 0
        for (let i = 0; i < contentHost.children.length; ++i) {
            const c = contentHost.children[i]
            if (c && c.visible) h = Math.max(h, c.implicitHeight > 0 ? c.implicitHeight : c.height)
        }
        return Math.ceil(h)
    }

    implicitWidth: Math.max(32, _innerW + padX * 2)
    implicitHeight: Math.max(32, _innerH + padY * 2)

    Rectangle {
        id: bgRect
        visible: island.drawBackground
        anchors.fill: parent
        radius: island.theme.panelCornerRadius
        border.width: Math.max(0, island.theme.panelBorderWidth)
        border.color: island.theme.panelBorderColor
        clip: true

        gradient: Gradient {
            GradientStop {
                position: 0.0
                color: island.theme.withAlpha(island.theme.panelBg, island.theme.panelOpacity)
            }
            GradientStop {
                position: 1.0
                color: island.theme.withAlpha(island.theme.panelBgBottom, island.theme.panelOpacity)
            }
        }

        // Subtle inner top edge sheen for tactile glass depth
        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.leftMargin: radius * 0.6
            anchors.rightMargin: radius * 0.6
            height: 1
            color: Qt.rgba(1, 1, 1, island.theme.panelGlossOpacity > 0.01 ? 0.35 : 0.08)
        }

        // Optional Frutiger Aero top glossy glass highlight (panelGlossOpacity > 0 in XML)
        Rectangle {
            visible: island.theme.panelGlossOpacity > 0.005
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.margins: Math.max(1, island.theme.panelBorderWidth)
            height: parent.height * 0.48
            radius: Math.max(0, island.theme.panelCornerRadius - 1)
            gradient: Gradient {
                GradientStop { position: 0.0; color: Qt.rgba(1, 1, 1, island.theme.panelGlossOpacity) }
                GradientStop { position: 1.0; color: Qt.rgba(1, 1, 1, island.theme.panelGlossOpacity * 0.12) }
            }
        }
    }

    Item {
        id: contentHost
        anchors.fill: parent
        anchors.leftMargin: island.padX
        anchors.rightMargin: island.padX
        anchors.topMargin: island.padY
        anchors.bottomMargin: island.padY
    }
}
