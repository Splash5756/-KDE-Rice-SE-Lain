#include "SplashyThemeEngine.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDir>
#include <QDomDocument>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QStandardPaths>
#include <QTimer>

SplashyThemeEngine::SplashyThemeEngine(QObject *parent)
    : QObject(parent) {
    m_ramp = {
        QStringLiteral("#372f44"), QStringLiteral("#4c445b"),
        QStringLiteral("#685e77"), QStringLiteral("#857b96"),
        QStringLiteral("#a197b0"), QStringLiteral("#bcb4c9"),
        QStringLiteral("#dad2e7")
    };
    m_themeFilePath = defaultThemePath();
    ensureDefaultFileExists();
    reload();
    setupWatch();

    connect(&m_watcher, &QFileSystemWatcher::fileChanged, this, &SplashyThemeEngine::onWatchedChanged);
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged, this, &SplashyThemeEngine::onWatchedChanged);

    // Subscribe to live D-Bus updates from App.Splashy.ThemeManager
    QDBusConnection::sessionBus().connect(
        QString(),
        QStringLiteral("/SplashyTheme"),
        QStringLiteral("org.splashy.ThemeManager"),
        QStringLiteral("themeChanged"),
        this,
        SLOT(onDbusThemeChanged()));
}

QString SplashyThemeEngine::defaultThemePath() {
    const QString cfgDir = QStandardPaths::writableLocation(QStandardPaths::ConfigLocation);
    return cfgDir + QStringLiteral("/splashy/theme.xml");
}

QString SplashyThemeEngine::builtInDefaultXml() {
    return QStringLiteral(R"(<?xml version="1.0" encoding="UTF-8"?>
<splashy-theme name="Wired Lain" id="wired-lain" version="1">
  <palette>
    <color key="background">#07060a</color>
    <color key="surface">#372f44</color>
    <color key="border">#685e77</color>
    <color key="borderStrong">#a8a5ae</color>
    <color key="text">#e8e0f5</color>
    <color key="textSecondary">#bcb4c9</color>
    <color key="muted">#857b96</color>
    <color key="accent">#dad2e7</color>
    <color key="barFill">#bcb4c9</color>
    <color key="barTrack">#372f44</color>
    <color key="chartLine">#dad2e7</color>
    <color key="chartFill">#4c445b</color>
    <color key="chartGrid">#372f44</color>
    <color key="warning">#d4a5c2</color>
    <color key="critical">#e07a9a</color>
    <ramp>#372f44,#4c445b,#685e77,#857b96,#a197b0,#bcb4c9,#dad2e7</ramp>
  </palette>
  <typography>
    <monoFont>DejaVu Sans Mono</monoFont>
    <serifFont>Liberation Serif</serifFont>
    <baseFontSize>10</baseFontSize>
    <titleFontSize>10</titleFontSize>
    <clockFontSize>56</clockFontSize>
  </typography>
  <frame style="box" borderWidth="1" cornerAccent="true" cornerThickness="2" cornerLength="14" overflowMode="expand" cornerRadius="0" padding="12" backgroundOpacity="0.0" showTitle="true" showFooter="true">
    <titleTemplate><![CDATA[<span style="color:{{muted}};">{{title}}</span>]]></titleTemplate>
    <footerTemplate><![CDATA[<span style="color:{{muted}};">{{footer}}</span>]]></footerTemplate>
  </frame>
  <charts barStyle="line" barHeight="5" barSegments="10" lineWidth="1.5" fillArea="true" pieInnerRatio="0.52" showGrid="true"/>
  <panel background="#2a1f3d" backgroundBottom="#1c142b" backgroundOpacity="0.82" hoverColor="#3d2f57" activeColor="#574775" borderColor="#685e77" borderWidth="0" cornerRadius="14" glossOpacity="0.0" paddingX="12" paddingY="6" separatorColor="#4c445b"/>
  <widgets>
    <widget id="Widget.Splashy.SystemInfo" title="wired::sysinfo" footer="cpu / gpu / mem / net">
      <template mode="Text"><![CDATA[<span style="color:{{muted}};">{{label}}</span> <span style="color:{{text}};">{{value}}</span>]]></template>
      <headerHtml><![CDATA[<span style="color:{{muted}};">lain@wired:~$</span> <span style="color:{{textSecondary}};">sysinfo</span>]]></headerHtml>
      <promptHtml><![CDATA[<span style="color:{{muted}};">lain@wired:~$</span>]]></promptHtml>
    </widget>
    <widget id="Widget.Splashy.ClockWeather" title="wired::clock" footer="" frameStyle="none">
      <timeHtml><![CDATA[<span style="color:{{text}};">{{time}}</span>]]></timeHtml>
      <dateHtml><![CDATA[<span style="color:{{textSecondary}};">{{date}}</span>]]></dateHtml>
      <weatherHtml><![CDATA[<span style="color:{{muted}};">{{symbol}} {{temp}} · {{condition}} · {{wind}}</span>]]></weatherHtml>
    </widget>
    <widget id="Widget.Splashy.MediaPlayer" title="wired::media" footer="mpris2">
      <trackHtml><![CDATA[<span style="color:{{text}}; font-weight:bold;">{{title}}</span><br/><span style="color:{{muted}};">{{artist}}</span>]]></trackHtml>
    </widget>
    <widget id="Widget.Splashy.SoundVisualizer" title="wired::audio" footer="fft" visualizerStyle="bars" barCount="32"/>
    <widget id="Widget.Splashy.Notes" title="wired::notes" footer="todo">
      <promptPrefix>lain@wired:~$</promptPrefix>
    </widget>
    <widget id="Widget.Splashy.QuickRun" title="wired::exec" footer="super+space">
      <promptPrefix>lain@wired:~$</promptPrefix>
    </widget>
  </widgets>
</splashy-theme>
)");
}

void SplashyThemeEngine::ensureDefaultFileExists() {
    const QString path = defaultThemePath();
    if (QFileInfo::exists(path)) return;
    QDir().mkpath(QFileInfo(path).absolutePath());
    QSaveFile f(path);
    if (f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        f.write(builtInDefaultXml().toUtf8());
        f.commit();
    }
}

void SplashyThemeEngine::setupWatch() {
    if (!m_watcher.files().isEmpty()) m_watcher.removePaths(m_watcher.files());
    if (!m_watcher.directories().isEmpty()) m_watcher.removePaths(m_watcher.directories());

    const QFileInfo fi(m_themeFilePath);
    if (fi.dir().exists()) m_watcher.addPath(fi.dir().absolutePath());
    if (fi.exists()) m_watcher.addPath(fi.absoluteFilePath());
}

void SplashyThemeEngine::setThemeFilePath(const QString &path) {
    const QString resolved = path.trimmed().isEmpty() ? defaultThemePath() : path.trimmed();
    if (m_themeFilePath == resolved) return;
    m_themeFilePath = resolved;
    setupWatch();
    reload();
}

bool SplashyThemeEngine::reload() {
    QFile f(m_themeFilePath);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return loadXmlString(builtInDefaultXml());
    }
    const QString xml = QString::fromUtf8(f.readAll());
    if (xml.trimmed().isEmpty()) {
        return loadXmlString(builtInDefaultXml());
    }
    return loadXmlString(xml);
}

bool SplashyThemeEngine::loadXmlString(const QString &xml) {
    if (!parseXml(xml)) return false;
    m_rawXml = xml;
    emit themeChanged();
    return true;
}

bool SplashyThemeEngine::saveXmlToDefault(const QString &xml) {
    if (!parseXml(xml)) return false;
    const QString path = defaultThemePath();
    QDir().mkpath(QFileInfo(path).absolutePath());
    QSaveFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) return false;
    f.write(xml.toUtf8());
    if (!f.commit()) return false;
    m_themeFilePath = path;
    m_rawXml = xml;
    setupWatch();
    emit themeChanged();
    broadcastChange();
    return true;
}

void SplashyThemeEngine::broadcastChange() {
    QDBusMessage sig = QDBusMessage::createSignal(
        QStringLiteral("/SplashyTheme"),
        QStringLiteral("org.splashy.ThemeManager"),
        QStringLiteral("themeChanged"));
    QDBusConnection::sessionBus().send(sig);
}

void SplashyThemeEngine::onWatchedChanged(const QString &) {
    // Coalesce atomic-save rename events slightly
    QTimer::singleShot(40, this, [this]() {
        setupWatch();
        reload();
    });
}

void SplashyThemeEngine::onDbusThemeChanged() {
    reload();
}

QColor SplashyThemeEngine::colorFor(const QString &key, const QString &fallback) const {
    const QString v = m_colors.value(key, fallback);
    QColor c(v);
    return c.isValid() ? c : QColor(fallback);
}

bool SplashyThemeEngine::parseXml(const QString &xml) {
    QDomDocument doc;
    if (!doc.setContent(xml)) return false;

    QDomElement root = doc.documentElement();
    if (root.isNull()) return false;

    // Support both <splashy-theme> and HTML-wrapped <html ...><splashy-theme>
    if (root.tagName().compare(QStringLiteral("splashy-theme"), Qt::CaseInsensitive) != 0) {
        QDomElement nested = root.firstChildElement(QStringLiteral("splashy-theme"));
        if (!nested.isNull()) root = nested;
    }

    m_themeName = root.attribute(QStringLiteral("name"), QStringLiteral("Wired Lain"));
    m_themeId = root.attribute(QStringLiteral("id"), QStringLiteral("custom"));

    m_colors.clear();
    m_widgetAttrs.clear();
    m_widgetTemplates.clear();

    // Palette
    const QDomElement pal = root.firstChildElement(QStringLiteral("palette"));
    if (!pal.isNull()) {
        for (QDomElement c = pal.firstChildElement(QStringLiteral("color")); !c.isNull(); c = c.nextSiblingElement(QStringLiteral("color"))) {
            const QString key = c.attribute(QStringLiteral("key")).trimmed();
            const QString val = c.text().trimmed();
            if (!key.isEmpty() && !val.isEmpty()) m_colors.insert(key, val);
        }
        const QDomElement rampEl = pal.firstChildElement(QStringLiteral("ramp"));
        if (!rampEl.isNull()) {
            const QStringList parts = rampEl.text().split(',', Qt::SkipEmptyParts);
            QStringList cleaned;
            for (const QString &p : parts) cleaned.append(p.trimmed());
            if (!cleaned.isEmpty()) m_ramp = cleaned;
        }
    }

    // Typography
    const QDomElement typo = root.firstChildElement(QStringLiteral("typography"));
    if (!typo.isNull()) {
        auto readStr = [&](const QString &tag, QString &target) {
            const QDomElement el = typo.firstChildElement(tag);
            if (!el.isNull() && !el.text().trimmed().isEmpty()) target = el.text().trimmed();
        };
        auto readInt = [&](const QString &tag, int &target) {
            const QDomElement el = typo.firstChildElement(tag);
            bool ok = false;
            const int v = el.text().trimmed().toInt(&ok);
            if (!el.isNull() && ok && v > 0) target = v;
        };
        readStr(QStringLiteral("monoFont"), m_monoFont);
        readStr(QStringLiteral("serifFont"), m_serifFont);
        readInt(QStringLiteral("baseFontSize"), m_baseFontSize);
        readInt(QStringLiteral("titleFontSize"), m_titleFontSize);
        readInt(QStringLiteral("clockFontSize"), m_clockFontSize);
    }

    // Frame
    const QDomElement frame = root.firstChildElement(QStringLiteral("frame"));
    if (!frame.isNull()) {
        if (frame.hasAttribute(QStringLiteral("style"))) m_frameStyle = frame.attribute(QStringLiteral("style"));
        if (frame.hasAttribute(QStringLiteral("borderWidth"))) m_borderWidth = frame.attribute(QStringLiteral("borderWidth")).toInt();
        if (frame.hasAttribute(QStringLiteral("cornerAccent"))) m_cornerAccent = frame.attribute(QStringLiteral("cornerAccent")) != QStringLiteral("false");
        if (frame.hasAttribute(QStringLiteral("cornerThickness"))) m_cornerThickness = frame.attribute(QStringLiteral("cornerThickness")).toInt();
        if (frame.hasAttribute(QStringLiteral("cornerLength"))) m_cornerLength = frame.attribute(QStringLiteral("cornerLength")).toInt();
        if (frame.hasAttribute(QStringLiteral("overflowMode"))) m_overflowMode = frame.attribute(QStringLiteral("overflowMode"));
        if (frame.hasAttribute(QStringLiteral("cornerRadius"))) m_cornerRadius = frame.attribute(QStringLiteral("cornerRadius")).toInt();
        if (frame.hasAttribute(QStringLiteral("padding"))) m_padding = frame.attribute(QStringLiteral("padding")).toInt();
        if (frame.hasAttribute(QStringLiteral("backgroundOpacity"))) m_backgroundOpacity = frame.attribute(QStringLiteral("backgroundOpacity")).toDouble();
        if (frame.hasAttribute(QStringLiteral("showTitle"))) m_showTitle = frame.attribute(QStringLiteral("showTitle")) != QStringLiteral("false");
        if (frame.hasAttribute(QStringLiteral("showFooter"))) m_showFooter = frame.attribute(QStringLiteral("showFooter")) != QStringLiteral("false");

        const QDomElement tt = frame.firstChildElement(QStringLiteral("titleTemplate"));
        if (!tt.isNull()) m_titleTemplate = tt.text();
        const QDomElement ft = frame.firstChildElement(QStringLiteral("footerTemplate"));
        if (!ft.isNull()) m_footerTemplate = ft.text();
    }

    // Charts
    const QDomElement charts = root.firstChildElement(QStringLiteral("charts"));
    if (!charts.isNull()) {
        if (charts.hasAttribute(QStringLiteral("barStyle"))) m_barStyle = charts.attribute(QStringLiteral("barStyle"));
        if (charts.hasAttribute(QStringLiteral("barHeight"))) m_barHeight = charts.attribute(QStringLiteral("barHeight")).toInt();
        if (charts.hasAttribute(QStringLiteral("barSegments"))) m_barSegments = charts.attribute(QStringLiteral("barSegments")).toInt();
        if (charts.hasAttribute(QStringLiteral("lineWidth"))) m_lineWidth = charts.attribute(QStringLiteral("lineWidth")).toDouble();
        if (charts.hasAttribute(QStringLiteral("fillArea"))) m_fillArea = charts.attribute(QStringLiteral("fillArea")) != QStringLiteral("false");
        if (charts.hasAttribute(QStringLiteral("pieInnerRatio"))) m_pieInnerRatio = charts.attribute(QStringLiteral("pieInnerRatio")).toDouble();
        if (charts.hasAttribute(QStringLiteral("showGrid"))) m_showGrid = charts.attribute(QStringLiteral("showGrid")) != QStringLiteral("false");
    }

    // Panel / Island styling (independent from desktop widget borders!)
    const QDomElement panel = root.firstChildElement(QStringLiteral("panel"));
    if (!panel.isNull()) {
        if (panel.hasAttribute(QStringLiteral("background"))) m_panelBg = panel.attribute(QStringLiteral("background"));
        if (panel.hasAttribute(QStringLiteral("backgroundBottom"))) m_panelBgBottom = panel.attribute(QStringLiteral("backgroundBottom"));
        if (panel.hasAttribute(QStringLiteral("backgroundOpacity"))) m_panelOpacity = panel.attribute(QStringLiteral("backgroundOpacity")).toDouble();
        if (panel.hasAttribute(QStringLiteral("hoverColor"))) m_panelHover = panel.attribute(QStringLiteral("hoverColor"));
        if (panel.hasAttribute(QStringLiteral("activeColor"))) m_panelActive = panel.attribute(QStringLiteral("activeColor"));
        if (panel.hasAttribute(QStringLiteral("borderColor"))) m_panelBorderColor = panel.attribute(QStringLiteral("borderColor"));
        if (panel.hasAttribute(QStringLiteral("borderWidth"))) m_panelBorderWidth = panel.attribute(QStringLiteral("borderWidth")).toInt();
        if (panel.hasAttribute(QStringLiteral("cornerRadius"))) m_panelCornerRadius = panel.attribute(QStringLiteral("cornerRadius")).toInt();
        if (panel.hasAttribute(QStringLiteral("glossOpacity"))) m_panelGlossOpacity = panel.attribute(QStringLiteral("glossOpacity")).toDouble();
        if (panel.hasAttribute(QStringLiteral("paddingX"))) m_panelPaddingX = panel.attribute(QStringLiteral("paddingX")).toInt();
        if (panel.hasAttribute(QStringLiteral("paddingY"))) m_panelPaddingY = panel.attribute(QStringLiteral("paddingY")).toInt();
        if (panel.hasAttribute(QStringLiteral("separatorColor"))) m_panelSeparatorColor = panel.attribute(QStringLiteral("separatorColor"));
    }

    // Per-widget sections
    const QDomElement widgets = root.firstChildElement(QStringLiteral("widgets"));
    if (!widgets.isNull()) {
        for (QDomElement w = widgets.firstChildElement(QStringLiteral("widget")); !w.isNull(); w = w.nextSiblingElement(QStringLiteral("widget"))) {
            const QString id = w.attribute(QStringLiteral("id")).trimmed();
            if (id.isEmpty()) continue;

            const QDomNamedNodeMap attrs = w.attributes();
            for (int i = 0; i < attrs.count(); ++i) {
                const QDomAttr a = attrs.item(i).toAttr();
                m_widgetAttrs[id].insert(a.name(), a.value());
            }

            for (QDomElement child = w.firstChildElement(); !child.isNull(); child = child.nextSiblingElement()) {
                const QString tag = child.tagName();
                if (tag == QStringLiteral("template") && child.hasAttribute(QStringLiteral("mode"))) {
                    m_widgetTemplates[id].insert(QStringLiteral("mode:") + child.attribute(QStringLiteral("mode")), child.text());
                } else {
                    m_widgetTemplates[id].insert(tag, child.text());
                    m_widgetAttrs[id].insert(tag, child.text());
                }
            }
        }
    }

    return true;
}

QString SplashyThemeEngine::widgetAttr(const QString &widgetId, const QString &key, const QString &fallback) const {
    if (m_widgetAttrs.contains(widgetId) && m_widgetAttrs[widgetId].contains(key)) {
        return m_widgetAttrs[widgetId].value(key);
    }
    return fallback;
}

QString SplashyThemeEngine::widgetTemplate(const QString &widgetId, const QString &tagOrMode, const QString &fallback) const {
    if (m_widgetTemplates.contains(widgetId)) {
        if (m_widgetTemplates[widgetId].contains(tagOrMode))
            return m_widgetTemplates[widgetId].value(tagOrMode);
        const QString modeKey = QStringLiteral("mode:") + tagOrMode;
        if (m_widgetTemplates[widgetId].contains(modeKey))
            return m_widgetTemplates[widgetId].value(modeKey);
    }
    return fallback;
}

QString SplashyThemeEngine::renderHtml(const QString &tpl, const QVariantMap &vars) const {
    QString out = tpl;
    // Inject palette tokens first
    auto sub = [&](const QString &k, const QString &v) {
        out.replace(QStringLiteral("{{") + k + QStringLiteral("}}"), v);
    };
    sub(QStringLiteral("background"), background().name());
    sub(QStringLiteral("surface"), surface().name());
    sub(QStringLiteral("border"), border().name());
    sub(QStringLiteral("borderStrong"), borderStrong().name());
    sub(QStringLiteral("text"), text().name());
    sub(QStringLiteral("textSecondary"), textSecondary().name());
    sub(QStringLiteral("muted"), muted().name());
    sub(QStringLiteral("accent"), accent().name());
    sub(QStringLiteral("barFill"), barFill().name());
    sub(QStringLiteral("barTrack"), barTrack().name());
    sub(QStringLiteral("warning"), warning().name());
    sub(QStringLiteral("critical"), critical().name());
    sub(QStringLiteral("monoFont"), m_monoFont);
    sub(QStringLiteral("serifFont"), m_serifFont);
    sub(QStringLiteral("baseFontSize"), QString::number(m_baseFontSize));

    for (auto it = vars.cbegin(); it != vars.cend(); ++it) {
        sub(it.key(), it.value().toString());
    }
    return out;
}

QString SplashyThemeEngine::readTextFile(const QString &path) const {
    QString p = path.trimmed();
    if (p.startsWith(QStringLiteral("file://"))) p = p.mid(7);
    if (p.startsWith(QStringLiteral("~/"))) p = QDir::homePath() + p.mid(1);
    if (p.isEmpty()) return {};
    QFile f(p);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return {};
    return QString::fromUtf8(f.readAll());
}

QColor SplashyThemeEngine::withAlpha(const QColor &c, double alpha) const {
    QColor out = c;
    out.setAlphaF(qBound(0.0, alpha, 1.0));
    return out;
}

bool SplashyThemeEngine::syncSystemTheme() const {
    auto rgb = [](const QColor &c) {
        return QStringLiteral("%1,%2,%3").arg(c.red()).arg(c.green()).arg(c.blue());
    };

    // 1. Update KDE Color Scheme (~/.local/share/color-schemes/Splashy.colors)
    const QString csDir = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + QStringLiteral("/color-schemes");
    QDir().mkpath(csDir);
    QSaveFile cs(csDir + QStringLiteral("/Splashy.colors"));
    if (cs.open(QIODevice::WriteOnly | QIODevice::Text)) {
        const QString bg = rgb(background());
        const QString surf = rgb(panelBg());
        const QString alt = rgb(surface());
        const QString fg = rgb(text());
        const QString fg2 = rgb(textSecondary());
        const QString mut = rgb(muted());
        const QString acc = rgb(accent());
        const QString hov = rgb(panelHover());
        const QString act = rgb(panelActive());
        const QString warn = rgb(warning());
        const QString crit = rgb(critical());

        QString content = QStringLiteral(
            "[ColorEffects:Disabled]\nColor=%1\nColorAmount=0\nColorEffect=0\nContrastAmount=0.65\nContrastEffect=1\nIntensityAmount=0.1\nIntensityEffect=2\n\n"
            "[Colors:Button]\nBackgroundAlternate=%2\nBackgroundNormal=%3\nDecorationFocus=%4\nDecorationHover=%5\nForegroundActive=%4\nForegroundInactive=%6\nForegroundLink=%4\nForegroundNegative=%7\nForegroundNeutral=%8\nForegroundNormal=%9\nForegroundPositive=%4\n\n"
            "[Colors:Selection]\nBackgroundAlternate=%5\nBackgroundNormal=%5\nDecorationFocus=%4\nDecorationHover=%4\nForegroundActive=%9\nForegroundInactive=%10\nForegroundLink=%4\nForegroundNegative=%7\nForegroundNeutral=%8\nForegroundNormal=%9\nForegroundPositive=%4\n\n"
            "[Colors:Tooltip]\nBackgroundAlternate=%2\nBackgroundNormal=%3\nDecorationFocus=%4\nDecorationHover=%5\nForegroundActive=%4\nForegroundInactive=%6\nForegroundLink=%4\nForegroundNegative=%7\nForegroundNeutral=%8\nForegroundNormal=%9\nForegroundPositive=%4\n\n"
            "[Colors:View]\nBackgroundAlternate=%3\nBackgroundNormal=%1\nDecorationFocus=%4\nDecorationHover=%5\nForegroundActive=%4\nForegroundInactive=%6\nForegroundLink=%4\nForegroundNegative=%7\nForegroundNeutral=%8\nForegroundNormal=%9\nForegroundPositive=%4\n\n"
            "[Colors:Window]\nBackgroundAlternate=%2\nBackgroundNormal=%3\nDecorationFocus=%4\nDecorationHover=%5\nForegroundActive=%4\nForegroundInactive=%6\nForegroundLink=%4\nForegroundNegative=%7\nForegroundNeutral=%8\nForegroundNormal=%9\nForegroundPositive=%4\n\n"
            "[General]\nColorScheme=Splashy\nName=Splashy (%11)\nshadeSortColumn=true\n\n"
            "[WM]\nactiveBackground=%3\nactiveBlend=%4\nactiveForeground=%9\ninactiveBackground=%1\ninactiveBlend=%6\ninactiveForeground=%6\n"
        ).arg(bg, alt, surf, acc, act, mut, crit, warn, fg, fg2, m_themeName);
        Q_UNUSED(hov);
        cs.write(content.toUtf8());
        cs.commit();
    }

    // 2. Sync colors + translucent panel/dialog SVGs inside installed Splashy-Wired Plasma DesktopTheme
    const QString dtDir = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + QStringLiteral("/plasma/desktoptheme/Splashy-Wired");
    if (QDir(dtDir).exists()) {
        QFile::remove(dtDir + QStringLiteral("/colors"));
        QFile::copy(csDir + QStringLiteral("/Splashy.colors"), dtDir + QStringLiteral("/colors"));

        auto writePanelSvg = [&](const QString &relPath, const QString &fillHex, double op) {
            const QString fullPath = dtDir + QStringLiteral("/") + relPath;
            QDir().mkpath(QFileInfo(fullPath).absolutePath());
            const int r = qBound(1, m_panelCornerRadius, 14);
            QString svg = QStringLiteral(
                "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"180\" height=\"80\" viewBox=\"0 0 180 80\">\n"
                "  <g id=\"center\"><rect x=\"16\" y=\"16\" width=\"48\" height=\"48\" fill=\"%1\" fill-opacity=\"%2\"/></g>\n"
                "  <g id=\"top\"><rect x=\"16\" y=\"2\" width=\"48\" height=\"14\" fill=\"%1\" fill-opacity=\"%2\"/></g>\n"
                "  <g id=\"bottom\"><rect x=\"16\" y=\"64\" width=\"48\" height=\"14\" fill=\"%1\" fill-opacity=\"%2\"/></g>\n"
                "  <g id=\"left\"><rect x=\"2\" y=\"16\" width=\"14\" height=\"48\" fill=\"%1\" fill-opacity=\"%2\"/></g>\n"
                "  <g id=\"right\"><rect x=\"64\" y=\"16\" width=\"14\" height=\"48\" fill=\"%1\" fill-opacity=\"%2\"/></g>\n"
                "  <g id=\"topleft\"><path d=\"M16 2A%3 %3 0 0 0 2 16h14z\" fill=\"%1\" fill-opacity=\"%2\"/></g>\n"
                "  <g id=\"topright\"><path d=\"M64 2a%3 %3 0 0 1 14 14H64z\" fill=\"%1\" fill-opacity=\"%2\"/></g>\n"
                "  <g id=\"bottomleft\"><path d=\"M2 64a%3 %3 0 0 0 14 14V64z\" fill=\"%1\" fill-opacity=\"%2\"/></g>\n"
                "  <g id=\"bottomright\"><path d=\"M78 64a%3 %3 0 0 1-14 14V64z\" fill=\"%1\" fill-opacity=\"%2\"/></g>\n"
                "  <g id=\"mask-center\"><rect x=\"116\" y=\"16\" width=\"48\" height=\"48\" fill=\"#000000\"/></g>\n"
                "  <g id=\"mask-top\"><rect x=\"116\" y=\"2\" width=\"48\" height=\"14\" fill=\"#000000\"/></g>\n"
                "  <g id=\"mask-bottom\"><rect x=\"116\" y=\"64\" width=\"48\" height=\"14\" fill=\"#000000\"/></g>\n"
                "  <g id=\"mask-left\"><rect x=\"102\" y=\"16\" width=\"14\" height=\"48\" fill=\"#000000\"/></g>\n"
                "  <g id=\"mask-right\"><rect x=\"164\" y=\"16\" width=\"14\" height=\"48\" fill=\"#000000\"/></g>\n"
                "  <g id=\"mask-topleft\"><path d=\"M116 2A%3 %3 0 0 0 102 16h14z\" fill=\"#000000\"/></g>\n"
                "  <g id=\"mask-topright\"><path d=\"M164 2a%3 %3 0 0 1 14 14h-14z\" fill=\"#000000\"/></g>\n"
                "  <g id=\"mask-bottomleft\"><path d=\"M102 64a%3 %3 0 0 0 14 14V64z\" fill=\"#000000\"/></g>\n"
                "  <g id=\"mask-bottomright\"><path d=\"M178 64a%3 %3 0 0 1-14 14V64z\" fill=\"#000000\"/></g>\n"
                "  <rect id=\"hint-top-margin\" x=\"38\" y=\"2\" width=\"4\" height=\"6\" fill=\"#ff00ff\" opacity=\"0\"/>\n"
                "  <rect id=\"hint-bottom-margin\" x=\"38\" y=\"72\" width=\"4\" height=\"6\" fill=\"#ff00ff\" opacity=\"0\"/>\n"
                "  <rect id=\"hint-left-margin\" x=\"2\" y=\"38\" width=\"8\" height=\"4\" fill=\"#ff00ff\" opacity=\"0\"/>\n"
                "  <rect id=\"hint-right-margin\" x=\"70\" y=\"38\" width=\"8\" height=\"4\" fill=\"#ff00ff\" opacity=\"0\"/>\n"
                "</svg>\n"
            ).arg(fillHex, QString::number(qBound(0.15, op, 0.96), 'f', 2)).arg(r);
            QSaveFile sf(fullPath);
            if (sf.open(QIODevice::WriteOnly | QIODevice::Text)) {
                sf.write(svg.toUtf8());
                sf.commit();
            }
        };
        writePanelSvg(QStringLiteral("widgets/panel-background.svg"), panelBg().name(), qMin(0.70, m_panelOpacity));
        writePanelSvg(QStringLiteral("dialogs/background.svg"), panelBgBottom().name(), qMin(0.84, m_panelOpacity + 0.06));
    }

    // 3. Recolor installed Splashy-Icons SVGs from their template color marker (#bcb4c9 -> accent/textSecondary)
    const QString iconTplDir = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + QStringLiteral("/splashy/icon-templates");
    const QString iconDstDir = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + QStringLiteral("/icons/Splashy-Icons/scalable");
    if (QDir(iconTplDir).exists() && QDir(iconDstDir).exists()) {
        const QStringList subdirs = {QStringLiteral("apps"), QStringLiteral("status")};
        const QString fgHex = textSecondary().name();
        const QString accHex = accent().name();
        const QString mutHex = muted().name();
        for (const QString &sd : subdirs) {
            QDir src(iconTplDir + QStringLiteral("/") + sd);
            QDir dst(iconDstDir + QStringLiteral("/") + sd);
            QDir().mkpath(dst.absolutePath());
            for (const QString &f : src.entryList({QStringLiteral("*.svg")}, QDir::Files)) {
                QFile in(src.filePath(f));
                if (!in.open(QIODevice::ReadOnly | QIODevice::Text)) continue;
                QString svg = QString::fromUtf8(in.readAll());
                svg.replace(QStringLiteral("{{iconPrimary}}"), fgHex);
                svg.replace(QStringLiteral("{{iconAccent}}"), accHex);
                svg.replace(QStringLiteral("{{iconMuted}}"), mutHex);
                QSaveFile out(dst.filePath(f));
                if (out.open(QIODevice::WriteOnly | QIODevice::Text)) {
                    out.write(svg.toUtf8());
                    out.commit();
                }
            }
        }
    }
    return true;
}
