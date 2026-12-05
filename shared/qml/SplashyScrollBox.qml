import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami

// Self-contained clipped scrollable region with a dedicated vertical scrollbar.
// Prevents tall lists or grouped settings from ever overflowing sibling FormLayout rows.
Rectangle {
    id: box

    default property alias content: innerCol.data
    property int maxBoxHeight: 220
    property int minBoxHeight: 72
    property int contentPadding: 8
    property int spacing: 6

    Layout.fillWidth: true
    implicitWidth: 320
    implicitHeight: Math.min(maxBoxHeight, Math.max(minBoxHeight, innerCol.implicitHeight + contentPadding * 2 + 2))
    Layout.preferredHeight: implicitHeight
    Layout.maximumHeight: maxBoxHeight
    Layout.minimumHeight: Math.min(maxBoxHeight, minBoxHeight)

    radius: 6
    color: Qt.rgba(Kirigami.Theme.backgroundColor.r, Kirigami.Theme.backgroundColor.g, Kirigami.Theme.backgroundColor.b, 0.45)
    border.width: 1
    border.color: Qt.rgba(Kirigami.Theme.textColor.r, Kirigami.Theme.textColor.g, Kirigami.Theme.textColor.b, 0.16)
    clip: true

    Flickable {
        id: flick
        anchors.fill: parent
        anchors.margins: 1
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        flickableDirection: Flickable.VerticalFlick
        contentWidth: width
        contentHeight: innerCol.implicitHeight + box.contentPadding * 2

        readonly property bool needsScroll: contentHeight > height + 2

        ColumnLayout {
            id: innerCol
            x: box.contentPadding
            y: box.contentPadding
            width: Math.max(120, flick.width - box.contentPadding * 2 - 16)
            spacing: box.spacing
        }

        QQC2.ScrollBar.vertical: QQC2.ScrollBar {
            id: vbar
            policy: flick.needsScroll ? QQC2.ScrollBar.AlwaysOn : QQC2.ScrollBar.AsNeeded
            interactive: true
        }
    }
}
