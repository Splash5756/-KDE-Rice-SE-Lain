import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami

// Clipped, responsive outer Plasma 6 config page with an automatic vertical scrollbar.
Item {
    id: pageRoot

    default property alias formContent: formLayout.data

    implicitWidth: 520
    implicitHeight: Math.min(620, Math.max(200, formLayout.implicitHeight + 24))
    clip: true

    Flickable {
        id: pageFlick
        anchors.fill: parent
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        flickableDirection: Flickable.VerticalFlick
        contentWidth: width
        contentHeight: formLayout.implicitHeight + 24

        readonly property bool needsScroll: contentHeight > height + 2

        Kirigami.FormLayout {
            id: formLayout
            x: 0
            y: 8
            width: Math.max(260, pageFlick.width - 18)
        }

        QQC2.ScrollBar.vertical: QQC2.ScrollBar {
            id: pageVBar
            policy: pageFlick.needsScroll ? QQC2.ScrollBar.AlwaysOn : QQC2.ScrollBar.AsNeeded
            interactive: true
        }
    }
}
