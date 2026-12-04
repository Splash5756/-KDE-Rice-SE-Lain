import QtQuick
import "."

// Common Splashy frame driven by SplashyThemeEngine XML/HTML + per-widget overrides.
// Strictly acyclic layout (ZERO binding loops!):
//   frame.width/height -> contentHost -> contentImplicit -> visualWidth/visualHeight -> Canvas
// Features:
//  - Always-available border title & footer (defaultTitle fallback + XML + override)
//  - Smooth rounded corners (cornerRadius) on BOTH base border AND thicker brighter L-corners
//  - 3 overflow modes: "expand" | "wrap" | "overflow"
Item {
    id: frame

    required property SplashyThemeEngine theme
    property string widgetId: ""
    property string defaultTitle: ""
    property string defaultFooter: ""
    property string titleOverride: ""
    property string footerOverride: ""
    property string frameStyleOverride: ""    // "" = inherit XML, or "box" | "brackets" | "none"
    property string overflowModeOverride: ""  // "" = inherit XML, or "expand" | "wrap" | "overflow"
    property int cornerRadiusOverride: -1     // -1 = inherit ThemeManager cornerRadius
    property bool focusedHighlight: false

    default property alias contentData: contentContainer.data

    readonly property string effectiveStyle: {
        if (frameStyleOverride.length > 0) return frameStyleOverride
        const wStyle = widgetId.length > 0 ? theme.widgetAttr(widgetId, "frameStyle", "") : ""
        return wStyle.length > 0 ? wStyle : theme.frameStyle
    }
    readonly property string effectiveOverflow: {
        if (overflowModeOverride.length > 0) return overflowModeOverride
        const wOver = widgetId.length > 0 ? theme.widgetAttr(widgetId, "overflowMode", "") : ""
        return wOver.length > 0 ? wOver : theme.overflowMode
    }
    readonly property string effectiveTitle: {
        if (titleOverride.length > 0) return titleOverride
        const wTitle = widgetId.length > 0 ? theme.widgetAttr(widgetId, "title", "") : ""
        return wTitle.length > 0 ? wTitle : defaultTitle
    }
    readonly property string effectiveFooter: {
        if (footerOverride.length > 0) return footerOverride
        const wFooter = widgetId.length > 0 ? theme.widgetAttr(widgetId, "footer", "") : ""
        return wFooter.length > 0 ? wFooter : defaultFooter
    }
    readonly property int effectiveRadius: cornerRadiusOverride >= 0 ? cornerRadiusOverride : Math.max(0, theme.cornerRadius)

    readonly property bool showFrame: effectiveStyle !== "none"
    readonly property bool showTitle: theme.showTitle && effectiveTitle.length > 0 && showFrame
    readonly property bool showFooter: theme.showFooter && effectiveFooter.length > 0 && showFrame
    readonly property int pad: Math.max(4, theme.padding)

    // Helper for child Text elements
    readonly property int textWrapMode: effectiveOverflow === "wrap" ? Text.Wrap : Text.NoWrap

    readonly property int _topMargin: showTitle ? Math.max(8, Math.ceil(titleText.implicitHeight / 2)) : 0
    readonly property int _bottomMargin: showFooter ? Math.max(8, Math.ceil(footerText.implicitHeight / 2)) : 0

    // Measure ONLY visible children's natural size (ignores hidden sibling modes, zero binding loops!)
    readonly property real measuredContentWidth: {
        let w = 0
        const kids = contentContainer.children
        for (let i = 0; i < kids.length; ++i) {
            const c = kids[i]
            if (c && c.visible) {
                w = Math.max(w, c.implicitWidth > 0 ? c.implicitWidth : c.width)
            }
        }
        return Math.ceil(w)
    }
    readonly property real measuredContentHeight: {
        let h = 0
        const kids = contentContainer.children
        for (let i = 0; i < kids.length; ++i) {
            const c = kids[i]
            if (c && c.visible) {
                h = Math.max(h, c.implicitHeight > 0 ? c.implicitHeight : c.height)
            }
        }
        return Math.ceil(h)
    }

    // Visual frame dimensions (strictly one-way from frame.width/height + measured content)
    readonly property real visualWidth: effectiveOverflow === "expand"
        ? Math.max(frame.width, measuredContentWidth + pad * 2)
        : frame.width
    readonly property real visualHeight: effectiveOverflow === "expand"
        ? Math.max(frame.height, measuredContentHeight + pad * 2 + _topMargin + _bottomMargin)
        : frame.height

    // Optional tinted translucent background
    Rectangle {
        x: 0
        y: frame._topMargin
        width: Math.max(0, frame.visualWidth)
        height: Math.max(0, frame.visualHeight - frame._topMargin - frame._bottomMargin)
        radius: frame.effectiveRadius
        color: frame.theme.withAlpha(frame.theme.background, frame.theme.backgroundOpacity)
        visible: frame.theme.backgroundOpacity > 0.001
    }

    // Crisp border + thicker, brighter L-shaped corners with smooth cornerRadius support
    Canvas {
        id: borderCanvas
        x: 0
        y: 0
        width: Math.max(0, frame.visualWidth)
        height: Math.max(0, frame.visualHeight)
        visible: frame.showFrame
        antialiasing: true

        property color strokeColor: frame.focusedHighlight ? frame.theme.accent : frame.theme.border
        property color cornerColor: frame.focusedHighlight ? frame.theme.accent : frame.theme.borderStrong
        property int lineWidth: frame.theme.borderWidth
        property bool cornerAccent: frame.theme.cornerAccent
        property int cornerThickness: frame.theme.cornerThickness
        property int cornerLength: frame.theme.cornerLength
        property int radius: frame.effectiveRadius
        property string style: frame.effectiveStyle
        property real titleGapWidth: titleText.visible ? (titleText.implicitWidth + 14) : 0
        property real footerGapWidth: footerText.visible ? (footerText.implicitWidth + 14) : 0

        onStrokeColorChanged: requestPaint()
        onCornerColorChanged: requestPaint()
        onLineWidthChanged: requestPaint()
        onCornerAccentChanged: requestPaint()
        onCornerThicknessChanged: requestPaint()
        onCornerLengthChanged: requestPaint()
        onRadiusChanged: requestPaint()
        onStyleChanged: requestPaint()
        onTitleGapWidthChanged: requestPaint()
        onFooterGapWidthChanged: requestPaint()
        onWidthChanged: requestPaint()
        onHeightChanged: requestPaint()

        onPaint: {
            const ctx = getContext("2d")
            ctx.reset()

            const bw = Math.max(1, lineWidth)
            const cw = Math.max(bw, cornerThickness)
            const inset = cw / 2
            const left = inset
            const right = width - inset
            const top = frame._topMargin + inset
            const bottom = height - frame._bottomMargin - inset
            const w = right - left
            const h = bottom - top
            if (w <= 4 || h <= 4) return

            const r = Math.min(Math.max(0, radius), w / 2 - 1, h / 2 - 1)
            const cLen = Math.min(Math.max(6, cornerLength), w / 3, h / 3)
            const arm = Math.max(cLen, r + 4)

            // 1. Base thin rounded border ("box" style)
            if (style !== "brackets") {
                ctx.strokeStyle = strokeColor
                ctx.lineWidth = bw
                ctx.lineCap = "round"
                ctx.beginPath()

                const titleStart = left + Math.max(14, r + 8)
                const titleEnd = titleStart + titleGapWidth
                const footerEnd = right - Math.max(14, r + 8)
                const footerStart = footerEnd - footerGapWidth

                // Top edge (with optional gap for title)
                if (titleGapWidth > 0 && titleEnd < right - r - 4) {
                    ctx.moveTo(left + r, top)
                    if (titleStart > left + r) ctx.lineTo(titleStart, top)
                    ctx.moveTo(titleEnd, top)
                    ctx.lineTo(right - r, top)
                } else {
                    ctx.moveTo(left + r, top)
                    ctx.lineTo(right - r, top)
                }

                // Top-right corner + Right edge + Bottom-right corner
                if (r > 0) ctx.arcTo(right, top, right, top + r, r)
                ctx.lineTo(right, bottom - r)
                if (r > 0) ctx.arcTo(right, bottom, right - r, bottom, r)

                // Bottom edge (with optional gap for footer)
                if (footerGapWidth > 0 && footerStart > left + r + 4) {
                    if (footerEnd < right - r) ctx.lineTo(footerEnd, bottom)
                    ctx.moveTo(footerStart, bottom)
                    ctx.lineTo(left + r, bottom)
                } else {
                    ctx.lineTo(left + r, bottom)
                }

                // Bottom-left corner + Left edge + Top-left corner
                if (r > 0) ctx.arcTo(left, bottom, left, bottom - r, r)
                ctx.lineTo(left, top + r)
                if (r > 0) ctx.arcTo(left, top, left + r, top, r)

                ctx.stroke()
            }

            // 2. Thicker, brighter rounded L-corners ("brackets" or "box" + cornerAccent)
            if (style === "brackets" || cornerAccent) {
                ctx.strokeStyle = cornerColor
                ctx.lineWidth = cw
                ctx.lineCap = r > 0 ? "round" : "square"
                ctx.beginPath()

                // Top-left corner
                ctx.moveTo(left, top + arm)
                ctx.lineTo(left, top + r)
                if (r > 0) ctx.arcTo(left, top, left + r, top, r)
                ctx.lineTo(left + Math.min(arm, titleGapWidth > 0 ? Math.max(r + 6, 12) : arm), top)

                // Top-right corner
                ctx.moveTo(right - arm, top)
                ctx.lineTo(right - r, top)
                if (r > 0) ctx.arcTo(right, top, right, top + r, r)
                ctx.lineTo(right, top + arm)

                // Bottom-left corner
                ctx.moveTo(left, bottom - arm)
                ctx.lineTo(left, bottom - r)
                if (r > 0) ctx.arcTo(left, bottom, left + r, bottom, r)
                ctx.lineTo(left + arm, bottom)

                // Bottom-right corner
                ctx.moveTo(right - Math.min(arm, footerGapWidth > 0 ? Math.max(r + 6, 12) : arm), bottom)
                ctx.lineTo(right - r, bottom)
                if (r > 0) ctx.arcTo(right, bottom, right, bottom - r, r)
                ctx.lineTo(right, bottom - arm)

                ctx.stroke()
            }
        }
    }

    // Header title sitting cleanly in the top border gap
    Text {
        id: titleText
        z: 5
        visible: frame.showTitle
        textFormat: Text.RichText
        text: frame.theme.renderHtml(frame.theme.titleTemplate, { title: frame.effectiveTitle })
        color: frame.theme.muted
        font.family: frame.theme.monoFont
        font.pixelSize: Math.max(9, frame.theme.titleFontSize)
        x: Math.max(19, frame.effectiveRadius + 13)
        y: 0
    }

    // Footer text sitting cleanly in the bottom border gap
    Text {
        id: footerText
        z: 5
        visible: frame.showFooter
        textFormat: Text.RichText
        text: frame.theme.renderHtml(frame.theme.footerTemplate, { footer: frame.effectiveFooter })
        color: frame.theme.muted
        font.family: frame.theme.monoFont
        font.pixelSize: Math.max(9, frame.theme.titleFontSize - 1)
        x: Math.max(12, frame.visualWidth - implicitWidth - Math.max(19, frame.effectiveRadius + 13))
        y: frame.visualHeight - implicitHeight
    }

    // Inner viewport: strictly sized from frame.width/height (NO cycle back to visualWidth!)
    Flickable {
        id: viewport
        x: frame.pad
        y: frame._topMargin + frame.pad
        width: Math.max(0, frame.width - frame.pad * 2)
        height: Math.max(0, frame.height - frame._topMargin - frame._bottomMargin - frame.pad * 2)

        clip: frame.effectiveOverflow === "wrap"
        interactive: frame.effectiveOverflow === "wrap" && frame.measuredContentHeight > height + 1
        boundsBehavior: Flickable.StopAtBounds
        contentWidth: width
        contentHeight: frame.effectiveOverflow === "wrap"
            ? Math.max(height, frame.measuredContentHeight)
            : height

        Item {
            id: contentContainer
            width: viewport.width
            height: viewport.height
        }
    }
}
