import QtQuick
import org.kde.plasma.core as PlasmaCore

PlasmaCore.Dialog {
    id: hoverDlg

    required property var theme
    default property alias contentData: contentSlot.data
    property int cardPadding: 11
    property int outerPad: 6
    property int contentWidth: 0
    property int contentHeight: 0
    property int maxCardWidth: 340
    property int minCardWidth: 160
    property bool interactive: true

    visible: false
    type: PlasmaCore.Dialog.Tooltip
    backgroundHints: PlasmaCore.Dialog.NoBackground
    outputOnly: !interactive
    hideOnWindowDeactivate: false
    floating: 1
    color: "transparent"

    property string activeTag: ""
    property Item targetItem: null
    property bool triggerHovered: false
    readonly property bool popupHovered: popupHover.hovered

    signal aboutToShow(string tag)

    function enter(tag, item) {
        closeTimer.stop()
        activeTag = tag
        targetItem = item
        triggerHovered = true
        if (visible) {
            openTimer.stop()
            aboutToShow(tag)
            visualParent = item
        } else {
            openTimer.restart()
        }
    }

    function leave(tag) {
        if (activeTag === tag) {
            triggerHovered = false
            openTimer.stop()
            if (visible) {
                closeTimer.restart()
            }
        }
    }

    function hideNow() {
        openTimer.stop()
        closeTimer.stop()
        triggerHovered = false
        visible = false
    }

    onPopupHoveredChanged: {
        if (popupHovered) {
            closeTimer.stop()
        } else if (!triggerHovered && visible) {
            closeTimer.restart()
        }
    }

    mainItem: Item {
        id: rootItem

        Timer {
            id: openTimer
            interval: hoverDlg.theme.hoverOpenDelayMs
            onTriggered: {
                if (hoverDlg.triggerHovered && hoverDlg.targetItem) {
                    hoverDlg.aboutToShow(hoverDlg.activeTag)
                    hoverDlg.visualParent = hoverDlg.targetItem
                    hoverDlg.visible = true
                }
            }
        }

        Timer {
            id: closeTimer
            interval: hoverDlg.theme.hoverCloseDelayMs
            onTriggered: {
                if (!hoverDlg.triggerHovered && !hoverDlg.popupHovered) {
                    hoverDlg.visible = false
                }
            }
        }

        readonly property real innerW: Math.max(hoverDlg.minCardWidth - hoverDlg.cardPadding * 2,
                                                Math.min(hoverDlg.maxCardWidth - hoverDlg.cardPadding * 2,
                                                         Math.ceil(hoverDlg.contentWidth > 0 ? hoverDlg.contentWidth : contentSlot.childrenRect.width)))
        readonly property real innerH: Math.max(24, Math.ceil(hoverDlg.contentHeight > 0 ? hoverDlg.contentHeight : contentSlot.childrenRect.height))

        implicitWidth: innerW + hoverDlg.cardPadding * 2 + hoverDlg.outerPad * 2
        implicitHeight: innerH + hoverDlg.cardPadding * 2 + hoverDlg.outerPad * 2
        width: implicitWidth
        height: implicitHeight

        HoverHandler {
            id: popupHover
        }

        Rectangle {
            id: cardBg
            anchors.fill: parent
            anchors.margins: hoverDlg.outerPad
            radius: Math.max(4, hoverDlg.theme.hoverRadius)
            border.width: 1
            border.color: hoverDlg.theme.withAlpha(hoverDlg.theme.runnerBorderColor, 0.72)

            gradient: Gradient {
                GradientStop {
                    position: 0.0
                    color: hoverDlg.theme.withAlpha(hoverDlg.theme.runnerBg, Math.max(0.55, hoverDlg.theme.hoverOpacity))
                }
                GradientStop {
                    position: 1.0
                    color: hoverDlg.theme.withAlpha(hoverDlg.theme.runnerBgBottom, Math.min(1.0, hoverDlg.theme.hoverOpacity + 0.04))
                }
            }

            // Aero-Wired top glass reflection
            Rectangle {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.margins: 1
                height: Math.min(34, parent.height * 0.45)
                radius: Math.max(0, parent.radius - 1)
                gradient: Gradient {
                    GradientStop { position: 0.0; color: Qt.rgba(1, 1, 1, 0.09) }
                    GradientStop { position: 1.0; color: Qt.rgba(1, 1, 1, 0.0) }
                }
            }

            // Crisp top specular hairline
            Rectangle {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.leftMargin: parent.radius
                anchors.rightMargin: parent.radius
                anchors.topMargin: 1
                height: 1
                color: Qt.rgba(1, 1, 1, 0.16)
            }

            Item {
                id: contentSlot
                anchors.left: parent.left
                anchors.top: parent.top
                anchors.leftMargin: hoverDlg.cardPadding
                anchors.topMargin: hoverDlg.cardPadding
                width: rootItem.innerW
                height: rootItem.innerH
            }
        }
    }
}
