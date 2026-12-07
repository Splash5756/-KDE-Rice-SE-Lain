import QtQuick
import org.kde.kwin.decoration

Decoration {
    id: root

    // True alpha compositing for rounded corners + translucent Aero-Wired frame/titlebar
    // (Client application interior remains 100% opaque!)
    alpha: true

    ColorHelper {
        id: colorHelper
    }

    DecorationOptions {
        id: options
        deco: decoration
    }

    readonly property bool isMax: decoration.client.maximized
    readonly property bool isActive: decoration.client.active
    property int cfgRadius: 13
    property int cfgTitleHeight: 34
    property real cfgActiveOpacity: 0.84
    property real cfgInactiveOpacity: 0.74
    property int cfgSideBorder: 2
    property int cfgBottomBorder: 3
    property string cfgBorderColor: ""

    readonly property int frameRadius: isMax ? 0 : cfgRadius
    readonly property int titleHeight: isMax ? Math.max(26, cfgTitleHeight - 4) : cfgTitleHeight
    readonly property int sideBorder: isMax ? 0 : cfgSideBorder
    readonly property int bottomBorder: isMax ? 0 : cfgBottomBorder
    readonly property int buttonSize: Math.min(22, Math.max(18, titleHeight - 10))

    readonly property color baseTitleColor: options.titleBarColor
    readonly property color accentColor: cfgBorderColor.length > 0 ? cfgBorderColor : colorHelper.background(true, ColorHelper.ActiveBackground)
    readonly property color frameTopColor: colorHelper.multiplyAlpha(baseTitleColor, isActive ? cfgActiveOpacity : cfgInactiveOpacity)
    readonly property color frameBotColor: colorHelper.multiplyAlpha(
        colorHelper.shade(baseTitleColor, ColorHelper.DarkShade, 0.22),
        Math.min(1.0, (isActive ? cfgActiveOpacity : cfgInactiveOpacity) + 0.04)
    )
    readonly property color rimColor: isActive
        ? colorHelper.multiplyAlpha(accentColor, 0.65)
        : Qt.rgba(0.75, 0.72, 0.86, 0.18)

    function readConfig() {
        cfgRadius = Number(decoration.readConfig("frameRadius", 13))
        cfgTitleHeight = Number(decoration.readConfig("titleHeight", 34))
        cfgActiveOpacity = Number(decoration.readConfig("activeOpacity", 0.84))
        cfgInactiveOpacity = Number(decoration.readConfig("inactiveOpacity", 0.74))
        cfgSideBorder = Number(decoration.readConfig("sideBorder", 2))
        cfgBottomBorder = Number(decoration.readConfig("bottomBorder", 3))
        cfgBorderColor = String(decoration.readConfig("borderColor", ""))
        updateBorders()
    }

    function updateBorders() {
        borders.left = cfgSideBorder
        borders.right = cfgSideBorder
        borders.top = cfgTitleHeight
        borders.bottom = cfgBottomBorder
        maximizedBorders.left = 0
        maximizedBorders.right = 0
        maximizedBorders.top = Math.max(26, cfgTitleHeight - 4)
        maximizedBorders.bottom = 0
        extendedBorders.left = 5
        extendedBorders.right = 5
        extendedBorders.top = 5
        extendedBorders.bottom = 5
        padding.left = 0
        padding.right = 0
        padding.top = 0
        padding.bottom = 0
    }

    Component.onCompleted: readConfig()

    Connections {
        target: decoration
        function onConfigChanged() { root.readConfig() }
    }

    Connections {
        target: decorationSettings
        function onBorderSizeChanged() { root.updateBorders() }
    }

    // Main Translucent Rounded Aero-Wired Glass Frame (hollow interior — zero double-tint on translucent terminals, 100% opaque normal apps!)
    Item {
        id: frameRect
        anchors.fill: parent

        // 1. Top Titlebar Translucent Glass Cap (rounded top corners, cleanly clipped at y = titleHeight)
        Item {
            id: titleBarClip
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            height: root.titleHeight
            clip: true

            Rectangle {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                height: parent.height + root.frameRadius
                radius: root.frameRadius

                gradient: Gradient {
                    GradientStop { position: 0.0; color: root.frameTopColor }
                    GradientStop { position: 1.0; color: root.frameBotColor }
                }

                // Subtle Aero glass top reflection sheen
                Rectangle {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: root.isMax ? 0 : 1
                    height: Math.round(root.titleHeight * 0.56)
                    radius: Math.max(0, root.frameRadius - 1)
                    gradient: Gradient {
                        GradientStop { position: 0.0; color: Qt.rgba(1, 1, 1, root.isActive ? 0.12 : 0.05) }
                        GradientStop { position: 1.0; color: Qt.rgba(1, 1, 1, 0.0) }
                    }
                }
            }
        }

        // 2. Thin Translucent Side Rims (ONLY 2px left/right — client area stays completely untouched!)
        Rectangle {
            visible: !root.isMax && root.sideBorder > 0
            anchors.left: parent.left
            anchors.top: titleBarClip.bottom
            anchors.bottom: bottomCapClip.top
            width: root.sideBorder
            color: root.frameBotColor
        }
        Rectangle {
            visible: !root.isMax && root.sideBorder > 0
            anchors.right: parent.right
            anchors.top: titleBarClip.bottom
            anchors.bottom: bottomCapClip.top
            width: root.sideBorder
            color: root.frameBotColor
        }

        // 3. Thin Bottom Translucent Glass Rim with matching 13px rounded bottom corners
        Item {
            id: bottomCapClip
            visible: !root.isMax && root.bottomBorder > 0
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            height: root.bottomBorder
            clip: true

            Rectangle {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                height: parent.height + root.frameRadius
                radius: root.frameRadius
                color: root.frameBotColor
            }
        }

        // 4. Crisp Outer Glowing Rounded Border (matches App.Splashy.Runner!)
        Rectangle {
            visible: !root.isMax
            anchors.fill: parent
            radius: root.frameRadius
            color: "transparent"
            border.width: 1
            border.color: root.rimColor
        }

        // Crisp 1px top inner specular highlight (matches App.Splashy.Runner)
        Rectangle {
            visible: !root.isMax
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.leftMargin: root.frameRadius
            anchors.rightMargin: root.frameRadius
            anchors.topMargin: 1
            height: 1
            color: Qt.rgba(1, 1, 1, root.isActive ? 0.22 : 0.10)
        }

        // Subtle hairline divider between titlebar and client area
        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.leftMargin: root.sideBorder
            anchors.rightMargin: root.sideBorder
            y: root.titleHeight - 1
            height: 1
            color: Qt.rgba(1, 1, 1, root.isActive ? 0.08 : 0.04)
        }

        // Titlebar row (registered with KWin for drag/double-click/shade!)
        Item {
            id: titleRow
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            anchors.leftMargin: root.isMax ? 8 : 10
            anchors.rightMargin: root.isMax ? 8 : 10
            height: root.titleHeight

            ButtonGroup {
                id: leftButtonGroup
                spacing: 5
                height: root.buttonSize
                explicitSpacer: root.buttonSize
                menuButton: menuButtonComponent
                appMenuButton: appMenuButtonComponent
                minimizeButton: minimizeButtonComponent
                maximizeButton: maximizeButtonComponent
                keepBelowButton: keepBelowButtonComponent
                keepAboveButton: keepAboveButtonComponent
                helpButton: helpButtonComponent
                shadeButton: shadeButtonComponent
                allDesktopsButton: stickyButtonComponent
                closeButton: closeButtonComponent
                buttons: options.titleButtonsLeft
                anchors.verticalCenter: parent.verticalCenter
                anchors.left: parent.left
            }

            Text {
                id: caption
                textFormat: Text.PlainText
                anchors.verticalCenter: parent.verticalCenter
                anchors.left: leftButtonGroup.right
                anchors.right: rightButtonGroup.left
                anchors.leftMargin: 8
                anchors.rightMargin: 8
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                text: decoration.client.caption
                font: options.titleFont
                color: root.isActive
                    ? options.fontColor
                    : colorHelper.multiplyAlpha(options.fontColor, 0.58)
                elide: Text.ElideMiddle
                renderType: Text.NativeRendering
            }

            ButtonGroup {
                id: rightButtonGroup
                spacing: 5
                height: root.buttonSize
                explicitSpacer: root.buttonSize
                menuButton: menuButtonComponent
                appMenuButton: appMenuButtonComponent
                minimizeButton: minimizeButtonComponent
                maximizeButton: maximizeButtonComponent
                keepBelowButton: keepBelowButtonComponent
                keepAboveButton: keepAboveButtonComponent
                helpButton: helpButtonComponent
                shadeButton: shadeButtonComponent
                allDesktopsButton: stickyButtonComponent
                closeButton: closeButtonComponent
                buttons: options.titleButtonsRight
                anchors.verticalCenter: parent.verticalCenter
                anchors.right: parent.right
            }

            Component.onCompleted: {
                decoration.installTitleItem(titleRow)
            }
        }
    }

    // Reusable minimalist Aero-Wired glass control button
    component AeroControlButton : DecorationButton {
        id: ctrlBtn
        property string glyph: ""
        property bool isClose: false
        width: root.buttonSize
        height: root.buttonSize

        Rectangle {
            anchors.fill: parent
            radius: 7
            color: {
                if (ctrlBtn.pressed) {
                    return ctrlBtn.isClose
                        ? Qt.rgba(0.84, 0.22, 0.34, 0.78)
                        : colorHelper.multiplyAlpha(root.accentColor, 0.48)
                }
                if (ctrlBtn.hovered) {
                    return ctrlBtn.isClose
                        ? Qt.rgba(0.78, 0.24, 0.34, 0.58)
                        : colorHelper.multiplyAlpha(root.accentColor, 0.30)
                }
                if (ctrlBtn.toggled) {
                    return colorHelper.multiplyAlpha(root.accentColor, 0.25)
                }
                return "transparent"
            }
            border.width: (ctrlBtn.hovered || ctrlBtn.toggled) ? 1 : 0
            border.color: ctrlBtn.isClose
                ? Qt.rgba(0.92, 0.35, 0.45, 0.75)
                : colorHelper.multiplyAlpha(root.accentColor, 0.55)

            Behavior on color { ColorAnimation { duration: 100 } }

            Text {
                anchors.centerIn: parent
                text: ctrlBtn.glyph
                color: {
                    if (ctrlBtn.hovered && ctrlBtn.isClose) return "#ffffff"
                    if (ctrlBtn.hovered || ctrlBtn.toggled) return options.fontColor
                    return colorHelper.multiplyAlpha(options.fontColor, root.isActive ? 0.78 : 0.48)
                }
                font.pixelSize: ctrlBtn.isClose ? 13 : 11
                font.bold: ctrlBtn.isClose
                renderType: Text.NativeRendering
            }
        }
    }

    Component {
        id: closeButtonComponent
        AeroControlButton {
            buttonType: DecorationOptions.DecorationButtonClose
            glyph: "×"
            isClose: true
        }
    }
    Component {
        id: maximizeButtonComponent
        AeroControlButton {
            buttonType: DecorationOptions.DecorationButtonMaximizeRestore
            glyph: decoration.client.maximized ? "❐" : "□"
        }
    }
    Component {
        id: minimizeButtonComponent
        AeroControlButton {
            buttonType: DecorationOptions.DecorationButtonMinimize
            glyph: "─"
        }
    }
    Component {
        id: keepAboveButtonComponent
        AeroControlButton {
            buttonType: DecorationOptions.DecorationButtonKeepAbove
            glyph: "▲"
        }
    }
    Component {
        id: keepBelowButtonComponent
        AeroControlButton {
            buttonType: DecorationOptions.DecorationButtonKeepBelow
            glyph: "▼"
        }
    }
    Component {
        id: stickyButtonComponent
        AeroControlButton {
            buttonType: DecorationOptions.DecorationButtonOnAllDesktops
            glyph: "●"
        }
    }
    Component {
        id: shadeButtonComponent
        AeroControlButton {
            buttonType: DecorationOptions.DecorationButtonShade
            glyph: "▴"
        }
    }
    Component {
        id: helpButtonComponent
        AeroControlButton {
            buttonType: DecorationOptions.DecorationButtonQuickHelp
            glyph: "?"
        }
    }
    Component {
        id: appMenuButtonComponent
        AeroControlButton {
            buttonType: DecorationOptions.DecorationButtonApplicationMenu
            glyph: "≡"
        }
    }
    Component {
        id: menuButtonComponent
        MenuButton {
            width: root.buttonSize
            height: root.buttonSize
        }
    }
}
