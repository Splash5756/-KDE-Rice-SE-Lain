#include "SplashyThemeEngine.h"

#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QDir>
#include <QDomDocument>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QProcess>
#include <QSaveFile>
#include <QSet>
#include <QStandardPaths>
#include <QTimer>

namespace {

QStringList localeSearchDirs() {
    QStringList dirs;
    const QString dataHome = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
    if (!dataHome.isEmpty()) dirs << (dataHome + QStringLiteral("/splashy/locales"));
    dirs << QStringLiteral("/usr/share/splashy/locales");
    const QString appDir = QCoreApplication::applicationDirPath();
    if (!appDir.isEmpty()) {
        dirs << (appDir + QStringLiteral("/../shared/locales"));
        dirs << (appDir + QStringLiteral("/../../shared/locales"));
    }
    dirs << (QDir::currentPath() + QStringLiteral("/shared/locales"));
    return dirs;
}

QVariantMap readJsonLocaleFile(const QString &code) {
    if (code.isEmpty()) return {};
    for (const QString &dir : localeSearchDirs()) {
        const QString path = dir + QStringLiteral("/") + code + QStringLiteral(".json");
        QFile f(path);
        if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) continue;
        const QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
        if (doc.isObject()) return doc.object().toVariantMap();
    }
    return {};
}

QString &cachedActiveLang() {
    static QString s_lang;
    return s_lang;
}

QVariantMap &cachedActiveMap() {
    static QVariantMap s_map;
    return s_map;
}

} // namespace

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

QStringList SplashyThemeEngine::discoverLocaleCodes() {
    QSet<QString> found;
    found.insert(QStringLiteral("en"));
    found.insert(QStringLiteral("tr"));
    for (const QString &dirPath : localeSearchDirs()) {
        QDir d(dirPath);
        if (!d.exists()) continue;
        for (const QString &file : d.entryList({QStringLiteral("*.json")}, QDir::Files)) {
            const QString base = QFileInfo(file).completeBaseName().trimmed().toLower();
            if (!base.isEmpty()) found.insert(base);
        }
    }
    QStringList sorted = found.values();
    sorted.sort();
    sorted.prepend(QStringLiteral("auto"));
    return sorted;
}

QString SplashyThemeEngine::resolveLanguageCode(const QString &configured) {
    const QString cfg = configured.trimmed().toLower();
    if (!cfg.isEmpty() && cfg != QStringLiteral("auto")) {
        return cfg;
    }
    const QString sys = QLocale::system().name().toLower(); // e.g. "tr_tr", "en_us", "de_de"
    const QString base = sys.section('_', 0, 0);
    if (!base.isEmpty() && !readJsonLocaleFile(base).isEmpty()) {
        return base;
    }
    if (base == QStringLiteral("tr")) return QStringLiteral("tr");
    return QStringLiteral("en");
}

QVariantMap SplashyThemeEngine::loadTranslationsFor(const QString &langCode) {
    const QString resolved = resolveLanguageCode(langCode);
    QVariantMap merged = readJsonLocaleFile(QStringLiteral("en"));
    if (resolved != QStringLiteral("en")) {
        const QVariantMap overlay = readJsonLocaleFile(resolved);
        for (auto it = overlay.cbegin(); it != overlay.cend(); ++it) {
            if (!it.value().toString().isEmpty()) {
                merged.insert(it.key(), it.value());
            }
        }
    }
    return merged;
}

QString SplashyThemeEngine::activeLanguageCode() {
    if (!cachedActiveLang().isEmpty()) return cachedActiveLang();
    return resolveLanguageCode(QStringLiteral("auto"));
}

QString SplashyThemeEngine::translate(const QString &key, const QString &fallback) {
    const QString lang = activeLanguageCode();
    if (cachedActiveMap().isEmpty()) {
        cachedActiveMap() = loadTranslationsFor(lang);
    }
    const QString v = cachedActiveMap().value(key).toString();
    if (!v.isEmpty()) return v;
    return fallback.isEmpty() ? key : fallback;
}

QString SplashyThemeEngine::t(const QString &key, const QString &fallback) const {
    const QString v = m_translations.value(key).toString();
    if (!v.isEmpty()) return v;
    return fallback.isEmpty() ? key : fallback;
}

QString SplashyThemeEngine::languageDisplayName(const QString &code) const {
    const QString c = code.trimmed().toLower();
    if (c.isEmpty() || c == QStringLiteral("auto")) {
        return t(QStringLiteral("common_auto"), QStringLiteral("Auto (System)"));
    }
    const QVariantMap map = readJsonLocaleFile(c);
    const QString native = map.value(QStringLiteral("_language_name")).toString();
    if (!native.isEmpty()) return native + QStringLiteral(" (") + c + QStringLiteral(")");
    return c.toUpper();
}

QString SplashyThemeEngine::builtInDefaultXml() {
    return QStringLiteral(R"(<?xml version="1.0" encoding="UTF-8"?>
<splashy-theme name="Wired Lain" id="wired-lain" version="1" language="auto">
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
  <runner background="#231934" backgroundBottom="#150f22" borderColor="#857b96" accent="#dad2e7" backgroundOpacity="0.78" glossOpacity="0.20" cornerRadius="16" borderWidth="1" prompt="lain@wired:~$"/>
  <workspaces activeColor="#ffffff" inactiveColor="#8a829c" underlineColor="#ffffff" showBox="false" underlineWidth="12"/>
  <wired gradTop="#e6e2f0" gradMid="#9e92b5" gradBot="#6b588a" haloHi="#6e6680" haloLo="#3d374a" accent="#7f9ccf"/>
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
    m_language = root.attribute(QStringLiteral("language"), QStringLiteral("auto")).trimmed().toLower();
    if (m_language.isEmpty()) m_language = QStringLiteral("auto");
    m_resolvedLanguage = resolveLanguageCode(m_language);
    m_translations = loadTranslationsFor(m_resolvedLanguage);
    cachedActiveLang() = m_resolvedLanguage;
    cachedActiveMap() = m_translations;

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

    // Runner theme (defaults track panel/palette unless overridden by <runner>)
    m_runnerBg = m_panelBg;
    m_runnerBgBottom = m_panelBgBottom;
    m_runnerBorderColor = m_colors.value(QStringLiteral("borderStrong"), m_panelBorderColor);
    m_runnerAccent = m_colors.value(QStringLiteral("accent"), QStringLiteral("#dad2e7"));
    m_runnerOpacity = 0.78;
    m_runnerGlossOpacity = 0.20;
    m_runnerCornerRadius = qMax(6, m_panelCornerRadius + 2);
    m_runnerBorderWidth = qMax(1, m_panelBorderWidth);
    m_runnerPrompt = QStringLiteral("lain@wired:~$");
    const QDomElement runnerEl = root.firstChildElement(QStringLiteral("runner"));
    if (!runnerEl.isNull()) {
        if (runnerEl.hasAttribute(QStringLiteral("background"))) m_runnerBg = runnerEl.attribute(QStringLiteral("background"));
        if (runnerEl.hasAttribute(QStringLiteral("backgroundBottom"))) m_runnerBgBottom = runnerEl.attribute(QStringLiteral("backgroundBottom"));
        if (runnerEl.hasAttribute(QStringLiteral("borderColor"))) m_runnerBorderColor = runnerEl.attribute(QStringLiteral("borderColor"));
        if (runnerEl.hasAttribute(QStringLiteral("accent"))) m_runnerAccent = runnerEl.attribute(QStringLiteral("accent"));
        if (runnerEl.hasAttribute(QStringLiteral("backgroundOpacity"))) m_runnerOpacity = qBound(0.2, runnerEl.attribute(QStringLiteral("backgroundOpacity")).toDouble(), 1.0);
        if (runnerEl.hasAttribute(QStringLiteral("glossOpacity"))) m_runnerGlossOpacity = qBound(0.0, runnerEl.attribute(QStringLiteral("glossOpacity")).toDouble(), 0.6);
        if (runnerEl.hasAttribute(QStringLiteral("cornerRadius"))) m_runnerCornerRadius = qBound(0, runnerEl.attribute(QStringLiteral("cornerRadius")).toInt(), 32);
        if (runnerEl.hasAttribute(QStringLiteral("borderWidth"))) m_runnerBorderWidth = qBound(0, runnerEl.attribute(QStringLiteral("borderWidth")).toInt(), 6);
        if (runnerEl.hasAttribute(QStringLiteral("prompt"))) m_runnerPrompt = runnerEl.attribute(QStringLiteral("prompt"));
    }

    // Workspaces applet theme (clean bright white active + dimmer inactive + thin underline, no box by default)
    m_wsActiveColor = QStringLiteral("#ffffff");
    m_wsInactiveColor = m_colors.value(QStringLiteral("muted"), QStringLiteral("#8a829c"));
    m_wsUnderlineColor = QStringLiteral("#ffffff");
    m_wsShowBox = false;
    m_wsUnderlineWidth = 12;
    const QDomElement wsEl = root.firstChildElement(QStringLiteral("workspaces"));
    if (!wsEl.isNull()) {
        if (wsEl.hasAttribute(QStringLiteral("activeColor"))) m_wsActiveColor = wsEl.attribute(QStringLiteral("activeColor"));
        if (wsEl.hasAttribute(QStringLiteral("inactiveColor"))) m_wsInactiveColor = wsEl.attribute(QStringLiteral("inactiveColor"));
        if (wsEl.hasAttribute(QStringLiteral("underlineColor"))) m_wsUnderlineColor = wsEl.attribute(QStringLiteral("underlineColor"));
        if (wsEl.hasAttribute(QStringLiteral("showBox"))) m_wsShowBox = wsEl.attribute(QStringLiteral("showBox")) == QStringLiteral("true");
        if (wsEl.hasAttribute(QStringLiteral("underlineWidth"))) m_wsUnderlineWidth = qBound(4, wsEl.attribute(QStringLiteral("underlineWidth")).toInt(), 28);
    }

    // 'wired' terminal fetch theme colors (silver-white -> lavender-gray -> deep purple + steel-blue)
    m_wiredGradTop = QStringLiteral("#e6e2f0");
    m_wiredGradMid = QStringLiteral("#9e92b5");
    m_wiredGradBot = QStringLiteral("#6b588a");
    m_wiredHaloHi = QStringLiteral("#6e6680");
    m_wiredHaloLo = QStringLiteral("#3d374a");
    m_wiredAccent = QStringLiteral("#7f9ccf");
    const QDomElement wiredEl = root.firstChildElement(QStringLiteral("wired"));
    if (!wiredEl.isNull()) {
        if (wiredEl.hasAttribute(QStringLiteral("gradTop"))) m_wiredGradTop = wiredEl.attribute(QStringLiteral("gradTop"));
        if (wiredEl.hasAttribute(QStringLiteral("gradMid"))) m_wiredGradMid = wiredEl.attribute(QStringLiteral("gradMid"));
        if (wiredEl.hasAttribute(QStringLiteral("gradBot"))) m_wiredGradBot = wiredEl.attribute(QStringLiteral("gradBot"));
        if (wiredEl.hasAttribute(QStringLiteral("haloHi"))) m_wiredHaloHi = wiredEl.attribute(QStringLiteral("haloHi"));
        if (wiredEl.hasAttribute(QStringLiteral("haloLo"))) m_wiredHaloLo = wiredEl.attribute(QStringLiteral("haloLo"));
        if (wiredEl.hasAttribute(QStringLiteral("accent"))) m_wiredAccent = wiredEl.attribute(QStringLiteral("accent"));
    }

    // Window Decoration settings
    m_decoRadius = 13;
    m_decoTitleHeight = 34;
    m_decoActiveOpacity = 0.84;
    m_decoInactiveOpacity = 0.74;
    m_decoSideBorder = 2;
    m_decoBottomBorder = 3;
    m_decoBorderColor = QStringLiteral("#9e82d4");
    const QDomElement decoEl = root.firstChildElement(QStringLiteral("windowDecoration"));
    if (!decoEl.isNull()) {
        if (decoEl.hasAttribute(QStringLiteral("radius"))) m_decoRadius = qBound(0, decoEl.attribute(QStringLiteral("radius")).toInt(), 24);
        if (decoEl.hasAttribute(QStringLiteral("titleHeight"))) m_decoTitleHeight = qBound(24, decoEl.attribute(QStringLiteral("titleHeight")).toInt(), 46);
        if (decoEl.hasAttribute(QStringLiteral("activeOpacity"))) m_decoActiveOpacity = qBound(0.40, decoEl.attribute(QStringLiteral("activeOpacity")).toDouble(), 1.0);
        if (decoEl.hasAttribute(QStringLiteral("inactiveOpacity"))) m_decoInactiveOpacity = qBound(0.35, decoEl.attribute(QStringLiteral("inactiveOpacity")).toDouble(), 1.0);
        if (decoEl.hasAttribute(QStringLiteral("sideBorder"))) m_decoSideBorder = qBound(0, decoEl.attribute(QStringLiteral("sideBorder")).toInt(), 6);
        if (decoEl.hasAttribute(QStringLiteral("bottomBorder"))) m_decoBottomBorder = qBound(0, decoEl.attribute(QStringLiteral("bottomBorder")).toInt(), 8);
        if (decoEl.hasAttribute(QStringLiteral("borderColor"))) m_decoBorderColor = decoEl.attribute(QStringLiteral("borderColor"));
    }

    // Hover & Stacked Window Preview settings
    m_hoverOpacity = 0.92;
    m_hoverRadius = 12;
    m_hoverOpenDelayMs = 140;
    m_hoverCloseDelayMs = 240;
    m_previewCardWidth = 288;
    m_previewStepPeek = 24;
    m_previewMaxSteps = 4;
    const QDomElement hoverEl = root.firstChildElement(QStringLiteral("hover"));
    if (!hoverEl.isNull()) {
        if (hoverEl.hasAttribute(QStringLiteral("opacity"))) m_hoverOpacity = qBound(0.50, hoverEl.attribute(QStringLiteral("opacity")).toDouble(), 1.0);
        if (hoverEl.hasAttribute(QStringLiteral("radius"))) m_hoverRadius = qBound(0, hoverEl.attribute(QStringLiteral("radius")).toInt(), 24);
        if (hoverEl.hasAttribute(QStringLiteral("openDelayMs"))) m_hoverOpenDelayMs = qBound(0, hoverEl.attribute(QStringLiteral("openDelayMs")).toInt(), 600);
        if (hoverEl.hasAttribute(QStringLiteral("closeDelayMs"))) m_hoverCloseDelayMs = qBound(80, hoverEl.attribute(QStringLiteral("closeDelayMs")).toInt(), 800);
        if (hoverEl.hasAttribute(QStringLiteral("previewCardWidth"))) m_previewCardWidth = qBound(220, hoverEl.attribute(QStringLiteral("previewCardWidth")).toInt(), 380);
        if (hoverEl.hasAttribute(QStringLiteral("previewStepPeek"))) m_previewStepPeek = qBound(16, hoverEl.attribute(QStringLiteral("previewStepPeek")).toInt(), 36);
        if (hoverEl.hasAttribute(QStringLiteral("previewMaxSteps"))) m_previewMaxSteps = qBound(1, hoverEl.attribute(QStringLiteral("previewMaxSteps")).toInt(), 6);
    }

    // Terminal theme overrides
    m_termOpacity = qBound(0.74, m_runnerOpacity - 0.04, 0.94);
    m_termBlur = true;
    m_termBg.clear();
    m_termFg.clear();
    m_termCursor.clear();
    m_termBlue = m_wiredAccent;
    m_termPurple = QStringLiteral("#9578b8");
    m_termRed = QStringLiteral("#b84a5e");
    const QDomElement termEl = root.firstChildElement(QStringLiteral("terminal"));
    if (!termEl.isNull()) {
        if (termEl.hasAttribute(QStringLiteral("opacity"))) m_termOpacity = qBound(0.40, termEl.attribute(QStringLiteral("opacity")).toDouble(), 1.0);
        if (termEl.hasAttribute(QStringLiteral("blur"))) m_termBlur = termEl.attribute(QStringLiteral("blur")) != QStringLiteral("false");
        if (termEl.hasAttribute(QStringLiteral("background"))) m_termBg = termEl.attribute(QStringLiteral("background"));
        if (termEl.hasAttribute(QStringLiteral("foreground"))) m_termFg = termEl.attribute(QStringLiteral("foreground"));
        if (termEl.hasAttribute(QStringLiteral("cursor"))) m_termCursor = termEl.attribute(QStringLiteral("cursor"));
        if (termEl.hasAttribute(QStringLiteral("blue"))) m_termBlue = termEl.attribute(QStringLiteral("blue"));
        if (termEl.hasAttribute(QStringLiteral("purple"))) m_termPurple = termEl.attribute(QStringLiteral("purple"));
        if (termEl.hasAttribute(QStringLiteral("red"))) m_termRed = termEl.attribute(QStringLiteral("red"));
    }

    // App & system theme sync toggles
    m_syncGtk = true;
    m_syncTerminal = true;
    m_syncVscode = true;
    m_syncZen = true;
    m_syncWindowDeco = true;
    m_syncIcons = true;
    const QDomElement intEl = root.firstChildElement(QStringLiteral("integrations"));
    if (!intEl.isNull()) {
        if (intEl.hasAttribute(QStringLiteral("syncGtk"))) m_syncGtk = intEl.attribute(QStringLiteral("syncGtk")) != QStringLiteral("false");
        if (intEl.hasAttribute(QStringLiteral("syncTerminal"))) m_syncTerminal = intEl.attribute(QStringLiteral("syncTerminal")) != QStringLiteral("false");
        if (intEl.hasAttribute(QStringLiteral("syncVscode"))) m_syncVscode = intEl.attribute(QStringLiteral("syncVscode")) != QStringLiteral("false");
        if (intEl.hasAttribute(QStringLiteral("syncZen"))) m_syncZen = intEl.attribute(QStringLiteral("syncZen")) != QStringLiteral("false");
        if (intEl.hasAttribute(QStringLiteral("syncWindowDeco"))) m_syncWindowDeco = intEl.attribute(QStringLiteral("syncWindowDeco")) != QStringLiteral("false");
        if (intEl.hasAttribute(QStringLiteral("syncIcons"))) m_syncIcons = intEl.attribute(QStringLiteral("syncIcons")) != QStringLiteral("false");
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
            "[WM]\nactiveBackground=%12\nactiveBlend=%4\nactiveForeground=%9\ninactiveBackground=%1\ninactiveBlend=%6\ninactiveForeground=%6\n"
        ).arg(bg, alt, surf, acc, act, mut, crit, warn, fg, fg2, m_themeName, rgb(runnerBg()));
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
    if (m_syncIcons && QDir(iconTplDir).exists() && QDir(iconDstDir).exists()) {
        const QStringList subdirs = {QStringLiteral("apps"), QStringLiteral("status"), QStringLiteral("actions"), QStringLiteral("places")};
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

    // 4. Sync Terminal Themes (Alacritty, Konsole & Kitty) live — matched to App.Splashy.Runner Aero-Wired purple glass!
    // Semantic 16-color palette: obsidian/ash/white base + wired purple + steel blue + sparse crimson ONLY for errors/deletions.
    const QColor tBg = termBg();
    const QColor tFg = termFg();
    const QColor tFg2 = textSecondary();
    const QColor tCur = termCursor();
    const QColor tSel = panelActive();
    const QColor tBlk = surface();
    const QColor tBBlk = muted();
    const QColor tRed = termRed();
    const QColor tBRed = tRed.lighter(120);
    const bool isGreen = m_themeName.contains(QStringLiteral("CRT"), Qt::CaseInsensitive) || m_themeName.contains(QStringLiteral("Green"), Qt::CaseInsensitive);
    const QColor tGrn = isGreen ? wiredGradMid() : QColor(QStringLiteral("#7f9e96"));
    const QColor tBGrn = isGreen ? wiredGradTop() : QColor(QStringLiteral("#9fbdb5"));
    const QColor tYel = QColor(QStringLiteral("#b8a6c4"));
    const QColor tBYel = QColor(QStringLiteral("#d6c8e0"));
    const QColor tBlu = termBlue();
    const QColor tBBlu = tBlu.lighter(120);
    const QColor tMag = termPurple();
    const QColor tBMag = tMag.lighter(122);
    const QColor tCyn = QColor(QStringLiteral("#7aa0ba"));
    const QColor tBCyn = QColor(QStringLiteral("#9ec2db"));
    const double tOp = m_termOpacity;

    const QString cfgHome = QStandardPaths::writableLocation(QStandardPaths::ConfigLocation);
    const QString dataHome = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);

    // 4a. Alacritty (~/.config/alacritty/themes/splashy.toml — auto-reloaded live by Alacritty!)
    if (m_syncTerminal) {
        const QString alDir = cfgHome + QStringLiteral("/alacritty/themes");
        QDir().mkpath(alDir);
        QSaveFile af(alDir + QStringLiteral("/splashy.toml"));
        if (af.open(QIODevice::WriteOnly | QIODevice::Text)) {
            QString toml = QStringLiteral(
                "# Auto-generated by SplashyThemeEngine (%1)\n"
                "[window]\n"
                "opacity = %2\n"
                "blur = %23\n"
                "padding = { x = 12, y = 10 }\n\n"
                "[font]\n"
                "normal = { family = \"%3\", style = \"Regular\" }\n"
                "bold = { family = \"%3\", style = \"Bold\" }\n\n"
                "[colors]\n"
                "draw_bold_text_with_bright_colors = true\n\n"
                "[colors.primary]\n"
                "background = \"%4\"\n"
                "foreground = \"%5\"\n"
                "dim_foreground = \"%6\"\n\n"
                "[colors.cursor]\n"
                "text = \"%4\"\n"
                "cursor = \"%7\"\n\n"
                "[colors.selection]\n"
                "text = \"%5\"\n"
                "background = \"%8\"\n\n"
                "[colors.normal]\n"
                "black = \"%9\"\nred = \"%10\"\ngreen = \"%11\"\nyellow = \"%12\"\n"
                "blue = \"%13\"\nmagenta = \"%14\"\ncyan = \"%15\"\nwhite = \"%6\"\n\n"
                "[colors.bright]\n"
                "black = \"%16\"\nred = \"%17\"\ngreen = \"%18\"\nyellow = \"%19\"\n"
                "blue = \"%20\"\nmagenta = \"%21\"\ncyan = \"%22\"\nwhite = \"%5\"\n"
            ).arg(m_themeName, QString::number(tOp, 'f', 2), m_monoFont, tBg.name(), tFg.name(), tFg2.name(), tCur.name(), tSel.name(), tBlk.name())
             .arg(tRed.name(), tGrn.name(), tYel.name(), tBlu.name(), tMag.name(), tCyn.name(), tBBlk.name(), tBRed.name(), tBGrn.name())
             .arg(tBYel.name(), tBBlu.name(), tBMag.name(), tBCyn.name(), m_termBlur ? QStringLiteral("true") : QStringLiteral("false"));
            af.write(toml.toUtf8());
            af.commit();
        }
    }

    // 4b. KDE Konsole (~/.local/share/konsole/Splashy.colorscheme)
    if (m_syncTerminal) {
        const QString kDir = dataHome + QStringLiteral("/konsole");
        QDir().mkpath(kDir);
        QSaveFile kf(kDir + QStringLiteral("/Splashy.colorscheme"));
        if (kf.open(QIODevice::WriteOnly | QIODevice::Text)) {
            QString kcs = QStringLiteral(
                "[Background]\nColor=%1\n[BackgroundFaint]\nColor=%1\n[BackgroundIntense]\nColor=%2\n\n"
                "[Foreground]\nColor=%3\n[ForegroundFaint]\nColor=%4\n[ForegroundIntense]\nColor=%3\n\n"
                "[Color0]\nColor=%2\n[Color0Intense]\nColor=%5\n"
                "[Color1]\nColor=%6\n[Color1Intense]\nColor=%7\n"
                "[Color2]\nColor=%8\n[Color2Intense]\nColor=%9\n"
                "[Color3]\nColor=%10\n[Color3Intense]\nColor=%11\n"
                "[Color4]\nColor=%12\n[Color4Intense]\nColor=%13\n"
                "[Color5]\nColor=%14\n[Color5Intense]\nColor=%15\n"
                "[Color6]\nColor=%16\n[Color6Intense]\nColor=%17\n"
                "[Color7]\nColor=%4\n[Color7Intense]\nColor=%3\n\n"
                "[General]\nBlur=%20\nColorRandomization=false\nDescription=Splashy (%18)\nOpacity=%19\n"
            ).arg(rgb(tBg), rgb(tBlk), rgb(tFg), rgb(tFg2), rgb(tBBlk), rgb(tRed), rgb(tBRed), rgb(tGrn), rgb(tBGrn))
             .arg(rgb(tYel), rgb(tBYel), rgb(tBlu), rgb(tBBlu), rgb(tMag), rgb(tBMag), rgb(tCyn), rgb(tBCyn), m_themeName)
             .arg(QString::number(tOp, 'f', 2), m_termBlur ? QStringLiteral("true") : QStringLiteral("false"));
            kf.write(kcs.toUtf8());
            kf.commit();
        }
    }

    // 4c. Kitty (~/.config/kitty/splashy-theme.conf)
    if (m_syncTerminal) {
        const QString ktDir = cfgHome + QStringLiteral("/kitty");
        QDir().mkpath(ktDir);
        QSaveFile ktf(ktDir + QStringLiteral("/splashy-theme.conf"));
        if (ktf.open(QIODevice::WriteOnly | QIODevice::Text)) {
            QString ktc = QStringLiteral(
                "# Auto-generated by SplashyThemeEngine (%1)\n"
                "background %2\nforeground %3\ncursor %4\ncursor_text_color %2\n"
                "selection_background %5\nselection_foreground %3\n"
                "background_opacity %6\nbackground_blur 1\n"
                "color0 %7\ncolor8 %8\ncolor1 %9\ncolor9 %10\n"
                "color2 %11\ncolor10 %12\ncolor3 %13\ncolor11 %14\n"
                "color4 %15\ncolor12 %16\ncolor5 %17\ncolor13 %18\n"
                "color6 %19\ncolor14 %20\ncolor7 %21\ncolor15 %3\n"
            ).arg(m_themeName, tBg.name(), tFg.name(), tCur.name(), tSel.name(), QString::number(tOp, 'f', 2), tBlk.name(), tBBlk.name(), tRed.name())
             .arg(tBRed.name(), tGrn.name(), tBGrn.name(), tYel.name(), tBYel.name(), tBlu.name(), tBBlu.name(), tMag.name(), tBMag.name())
             .arg(tCyn.name(), tBCyn.name(), tFg2.name());
            ktf.write(ktc.toUtf8());
            ktf.commit();
        }
    }

    // 5. Sync Fish & Bash Shell Prompt palette (~/.config/splashy/shell-colors.{fish,env})
    {
        const QString spCfg = cfgHome + QStringLiteral("/splashy");
        QDir().mkpath(spCfg);

        QSaveFile sf(spCfg + QStringLiteral("/shell-colors.fish"));
        if (sf.open(QIODevice::WriteOnly | QIODevice::Text)) {
            QString fishCols = QStringLiteral(
                "# Auto-generated by SplashyThemeEngine (%1)\n"
                "set -g SPLASHY_FG %2\n"
                "set -g SPLASHY_MUTED %3\n"
                "set -g SPLASHY_BLUE %4\n"
                "set -g SPLASHY_PURPLE %5\n"
                "set -g SPLASHY_RED %6\n"
                "set -g SPLASHY_LILAC %7\n"
                "set -g SPLASHY_SEL %8\n"
                "set -g fish_color_normal %2\n"
                "set -g fish_color_command %9\n"
                "set -g fish_color_keyword %5\n"
                "set -g fish_color_param %4\n"
                "set -g fish_color_option %10\n"
                "set -g fish_color_quote %7\n"
                "set -g fish_color_redirection %5\n"
                "set -g fish_color_operator %4\n"
                "set -g fish_color_comment %3\n"
                "set -g fish_color_autosuggestion %3\n"
                "set -g fish_color_error %6\n"
                "set -g fish_color_selection --background=%8\n"
                "set -g fish_color_search_match --background=%8\n"
            ).arg(m_themeName,
                  tFg.name().mid(1), tBBlk.name().mid(1), tBBlu.name().mid(1), tBMag.name().mid(1),
                  tBRed.name().mid(1), tBYel.name().mid(1), tSel.name().mid(1), QStringLiteral("f2eff8"))
             .arg(tBCyn.name().mid(1));
            sf.write(fishCols.toUtf8());
            sf.commit();
        }

        QSaveFile bf(spCfg + QStringLiteral("/shell-colors.env"));
        if (bf.open(QIODevice::WriteOnly | QIODevice::Text)) {
            QString envCols = QStringLiteral(
                "# Auto-generated by SplashyThemeEngine (%1)\n"
                "SPLASHY_FG_RGB=\"%2;%3;%4\"\n"
                "SPLASHY_MUTED_RGB=\"%5;%6;%7\"\n"
                "SPLASHY_BLUE_RGB=\"%8;%9;%10\"\n"
                "SPLASHY_PURPLE_RGB=\"%11;%12;%13\"\n"
                "SPLASHY_RED_RGB=\"%14;%15;%16\"\n"
            ).arg(m_themeName)
             .arg(tFg.red()).arg(tFg.green()).arg(tFg.blue())
             .arg(tBBlk.red()).arg(tBBlk.green()).arg(tBBlk.blue())
             .arg(tBBlu.red()).arg(tBBlu.green()).arg(tBBlu.blue())
             .arg(tBMag.red()).arg(tBMag.green()).arg(tBMag.blue())
             .arg(tBRed.red()).arg(tBRed.green()).arg(tBRed.blue());
            bf.write(envCols.toUtf8());
            bf.commit();
        }
    }

    // 6. Sync GTK 3 & GTK 4 Themes (Opaque app content + Aero-Wired glass headerbar & window frame!)
    if (m_syncGtk) {
        const QColor gWinBg = background().lighter(135);    // 100% opaque dark app surface
        const QColor gViewBg = background().lighter(115);   // 100% opaque view/editor surface
        const QColor gCardBg = surface();                   // 100% opaque card surface
        const QColor gHdrTop = runnerBg();                  // Runner-matched purple-glass headerbar
        const QColor gHdrBot = runnerBgBottom();
        const QColor gBorder = decoBorderColor();
        const QColor gAccBg = panelActive();
        const QColor gFg = text();
        const QColor gFg2 = textSecondary();
        const QColor gCrit = tRed;

        QString gtkCss = QStringLiteral(
            "/* Auto-generated by SplashyThemeEngine (%1) */\n"
            "/* Opaque app bodies (pure color theme) + Aero-Wired window frame & headerbar sheen */\n"
            "@define-color window_bg_color %2;\n"
            "@define-color window_fg_color %9;\n"
            "@define-color view_bg_color %3;\n"
            "@define-color view_fg_color %9;\n"
            "@define-color card_bg_color %4;\n"
            "@define-color card_fg_color %9;\n"
            "@define-color dialog_bg_color %2;\n"
            "@define-color dialog_fg_color %9;\n"
            "@define-color popover_bg_color %5;\n"
            "@define-color popover_fg_color %9;\n"
            "@define-color headerbar_bg_color %5;\n"
            "@define-color headerbar_fg_color %9;\n"
            "@define-color headerbar_border_color %7;\n"
            "@define-color headerbar_backdrop_color %6;\n"
            "@define-color accent_bg_color %8;\n"
            "@define-color accent_fg_color %9;\n"
            "@define-color accent_color %10;\n"
            "@define-color destructive_bg_color %11;\n"
            "@define-color destructive_color %11;\n"
            "@define-color theme_bg_color %2;\n"
            "@define-color theme_fg_color %9;\n"
            "@define-color theme_base_color %3;\n"
            "@define-color theme_text_color %9;\n"
            "@define-color theme_selected_bg_color %8;\n"
            "@define-color theme_selected_fg_color %9;\n"
            "@define-color borders %7;\n\n"
            "/* Aero-Wired translucent rounded window frame & titlebar (app interior remains 100%% opaque) */\n"
            "window.csd, window.csd decoration {\n"
            "  border-radius: %12px;\n"
            "}\n"
            "window.csd decoration {\n"
            "  border: 1px solid alpha(%7, 0.78);\n"
            "  box-shadow: 0 8px 24px alpha(black, 0.42), inset 0 1px 0 alpha(white, 0.16);\n"
            "}\n"
            "headerbar, .titlebar {\n"
            "  border-top-left-radius: %12px;\n"
            "  border-top-right-radius: %12px;\n"
            "  background-color: alpha(%5, %13);\n"
            "  background-image: linear-gradient(to bottom, alpha(white, 0.10) 0%%, alpha(%5, %13) 46%%, alpha(%6, 0.90) 100%%);\n"
            "  border-bottom: 1px solid alpha(%7, 0.52);\n"
            "  box-shadow: inset 0 1px 0 alpha(white, 0.18);\n"
            "  color: %9;\n"
            "}\n"
            "headerbar:backdrop, .titlebar:backdrop {\n"
            "  background-color: alpha(%6, %14);\n"
            "  background-image: linear-gradient(to bottom, alpha(%6, %14), alpha(%2, 0.86));\n"
            "  color: %10;\n"
            "}\n"
        ).arg(m_themeName, gWinBg.name(), gViewBg.name(), gCardBg.name(), gHdrTop.name(), gHdrBot.name(), gBorder.name(), gAccBg.name(), gFg.name())
         .arg(gFg2.name(), gCrit.name(), QString::number(m_decoRadius), QString::number(m_decoActiveOpacity, 'f', 2), QString::number(m_decoInactiveOpacity, 'f', 2));

        for (const QString &gtkVer : {QStringLiteral("/gtk-3.0"), QStringLiteral("/gtk-4.0")}) {
            const QString gDir = cfgHome + gtkVer;
            QDir().mkpath(gDir);
            QSaveFile gf(gDir + QStringLiteral("/splashy.css"));
            if (gf.open(QIODevice::WriteOnly | QIODevice::Text)) {
                gf.write(gtkCss.toUtf8());
                gf.commit();
            }
        }
    }

    // 7. Sync Splashy Aero-Wired Window Decoration settings (~/.config/auroraerc) + KWin live reload
    if (m_syncWindowDeco) {
        const QString kw = QStandardPaths::findExecutable(QStringLiteral("kwriteconfig6"));
        if (!kw.isEmpty()) {
            const QString grp = QStringLiteral("kwin4_decoration_qml_splashy_aero");
            auto writeKey = [&](const QString &k, const QString &v) {
                QProcess::execute(kw, {QStringLiteral("--file"), QStringLiteral("auroraerc"),
                                       QStringLiteral("--group"), grp,
                                       QStringLiteral("--key"), k, v});
            };
            writeKey(QStringLiteral("frameRadius"), QString::number(m_decoRadius));
            writeKey(QStringLiteral("titleHeight"), QString::number(m_decoTitleHeight));
            writeKey(QStringLiteral("activeOpacity"), QString::number(m_decoActiveOpacity, 'f', 2));
            writeKey(QStringLiteral("inactiveOpacity"), QString::number(m_decoInactiveOpacity, 'f', 2));
            writeKey(QStringLiteral("sideBorder"), QString::number(m_decoSideBorder));
            writeKey(QStringLiteral("bottomBorder"), QString::number(m_decoBottomBorder));
            writeKey(QStringLiteral("borderColor"), decoBorderColor().name());
            QDBusInterface kwin(QStringLiteral("org.kde.KWin"), QStringLiteral("/KWin"), QStringLiteral("org.kde.KWin"), QDBusConnection::sessionBus());
            if (kwin.isValid()) kwin.asyncCall(QStringLiteral("reconfigure"));
        }
    }

    // 8. Sync Visual Studio Code "Splashy Wired" theme (if extension is installed)
    if (m_syncVscode) {
        const QStringList extRoots = {
            QDir::homePath() + QStringLiteral("/.vscode/extensions/splashy.splashy-wired-theme/themes/splashy-wired-color-theme.json"),
            QDir::homePath() + QStringLiteral("/.vscode-oss/extensions/splashy.splashy-wired-theme/themes/splashy-wired-color-theme.json"),
            QDir::homePath() + QStringLiteral("/.vscode-insiders/extensions/splashy.splashy-wired-theme/themes/splashy-wired-color-theme.json")
        };
        const QColor edBg = background().lighter(120);
        const QColor sbBg = background().lighter(140);
        const QColor tbBg = runnerBg();
        const QColor tbInact = runnerBgBottom();
        const QColor selBg = panelActive();
        const QColor hovBg = panelHover();
        const QColor bdCol = border();
        const QColor accCol = tBMag;

        const QString vscJson = QStringLiteral(
            "{\n"
            "  \"name\": \"Splashy Wired\",\n"
            "  \"type\": \"dark\",\n"
            "  \"semanticHighlighting\": true,\n"
            "  \"colors\": {\n"
            "    \"focusBorder\": \"%1\",\n"
            "    \"foreground\": \"%2\",\n"
            "    \"descriptionForeground\": \"%3\",\n"
            "    \"errorForeground\": \"%4\",\n"
            "    \"textLink.foreground\": \"%5\",\n"
            "    \"textLink.activeForeground\": \"%1\",\n"
            "    \"window.activeBorder\": \"%16\",\n"
            "    \"window.inactiveBorder\": \"%11\",\n"
            "    \"titleBar.activeBackground\": \"%6\",\n"
            "    \"titleBar.activeForeground\": \"%2\",\n"
            "    \"titleBar.inactiveBackground\": \"%7\",\n"
            "    \"titleBar.inactiveForeground\": \"%8\",\n"
            "    \"titleBar.border\": \"%11\",\n"
            "    \"activityBar.background\": \"%9\",\n"
            "    \"activityBar.foreground\": \"%2\",\n"
            "    \"activityBar.activeBorder\": \"%1\",\n"
            "    \"activityBarBadge.background\": \"%10\",\n"
            "    \"activityBarBadge.foreground\": \"%2\",\n"
            "    \"sideBar.background\": \"%9\",\n"
            "    \"sideBar.foreground\": \"%3\",\n"
            "    \"sideBar.border\": \"%11\",\n"
            "    \"list.activeSelectionBackground\": \"%10\",\n"
            "    \"list.activeSelectionForeground\": \"#ffffff\",\n"
            "    \"list.hoverBackground\": \"%12\",\n"
            "    \"editorGroupHeader.tabsBackground\": \"%9\",\n"
            "    \"tab.activeBackground\": \"%13\",\n"
            "    \"tab.activeForeground\": \"%2\",\n"
            "    \"tab.activeBorderTop\": \"%1\",\n"
            "    \"tab.inactiveBackground\": \"%9\",\n"
            "    \"tab.inactiveForeground\": \"%8\",\n"
            "    \"editor.background\": \"%13\",\n"
            "    \"editor.foreground\": \"%2\",\n"
            "    \"editorCursor.foreground\": \"%14\",\n"
            "    \"editor.lineHighlightBackground\": \"%7\",\n"
            "    \"editor.selectionBackground\": \"%1088\",\n"
            "    \"editorLineNumber.foreground\": \"%8\",\n"
            "    \"editorLineNumber.activeForeground\": \"%3\",\n"
            "    \"editorWidget.background\": \"%7\",\n"
            "    \"editorWidget.border\": \"%11\",\n"
            "    \"panel.background\": \"%9\",\n"
            "    \"panel.border\": \"%11\",\n"
            "    \"panelTitle.activeBorder\": \"%1\",\n"
            "    \"statusBar.background\": \"%7\",\n"
            "    \"statusBar.foreground\": \"%3\",\n"
            "    \"statusBar.border\": \"%11\",\n"
            "    \"input.background\": \"%7\",\n"
            "    \"input.foreground\": \"%2\",\n"
            "    \"input.border\": \"%11\",\n"
            "    \"button.background\": \"%10\",\n"
            "    \"button.foreground\": \"%2\",\n"
            "    \"terminal.background\": \"%9\",\n"
            "    \"terminal.foreground\": \"%2\",\n"
            "    \"terminalCursor.foreground\": \"%14\",\n"
            "    \"terminal.ansiRed\": \"%4\",\n"
            "    \"terminal.ansiBlue\": \"%5\",\n"
            "    \"terminal.ansiMagenta\": \"%1\",\n"
            "    \"gitDecoration.modifiedResourceForeground\": \"%1\",\n"
            "    \"gitDecoration.untrackedResourceForeground\": \"%5\",\n"
            "    \"gitDecoration.deletedResourceForeground\": \"%4\"\n"
            "  },\n"
            "  \"tokenColors\": [\n"
            "    { \"scope\": [\"comment\", \"punctuation.definition.comment\"], \"settings\": { \"foreground\": \"%8\", \"fontStyle\": \"italic\" } },\n"
            "    { \"scope\": [\"keyword\", \"storage.type\", \"storage.modifier\", \"keyword.control\"], \"settings\": { \"foreground\": \"%1\" } },\n"
            "    { \"scope\": [\"entity.name.function\", \"support.function\", \"meta.function-call\"], \"settings\": { \"foreground\": \"%5\" } },\n"
            "    { \"scope\": [\"entity.name.type\", \"entity.name.class\", \"support.type\", \"support.class\"], \"settings\": { \"foreground\": \"%15\" } },\n"
            "    { \"scope\": [\"string\", \"punctuation.definition.string\"], \"settings\": { \"foreground\": \"%3\" } },\n"
            "    { \"scope\": [\"constant.numeric\", \"constant.language\"], \"settings\": { \"foreground\": \"%1\" } },\n"
            "    { \"scope\": [\"variable\", \"variable.other\"], \"settings\": { \"foreground\": \"%2\" } },\n"
            "    { \"scope\": [\"invalid\", \"invalid.illegal\", \"markup.deleted\"], \"settings\": { \"foreground\": \"%4\" } }\n"
            "  ]\n"
            "}\n"
        ).arg(accCol.name(), tFg.name(), tFg2.name(), tBRed.name(), tBBlu.name(), tbBg.name(), tbInact.name(), tBBlk.name(), sbBg.name())
         .arg(selBg.name(), bdCol.name(), hovBg.name(), edBg.name(), tCur.name(), tBBlu.lighter(115).name(), decoBorderColor().name());

        for (const QString &vscPath : extRoots) {
            if (QFile::exists(vscPath)) {
                QSaveFile vf(vscPath);
                if (vf.open(QIODevice::WriteOnly | QIODevice::Text)) {
                    vf.write(vscJson.toUtf8());
                    vf.commit();
                }
            }
        }
    }

    // 9. Sync Zen Browser Aero-Wired Chrome CSS (for any detected Zen profile)
    if (m_syncZen) {
        const QString zenCss = QStringLiteral(
            "/* Auto-generated by SplashyThemeEngine (%1) */\n"
            ":root {\n"
            "  --splashy-bg-top: %2;\n"
            "  --splashy-bg-bot: %3;\n"
            "  --splashy-surface: %4;\n"
            "  --splashy-hover: %5;\n"
            "  --splashy-active: %6;\n"
            "  --splashy-border: %7;\n"
            "  --splashy-accent: %8;\n"
            "  --splashy-blue: %9;\n"
            "  --splashy-text: %10;\n"
            "  --splashy-text-dim: %11;\n"
            "  --splashy-crit: %12;\n"
            "  --zen-primary-color: var(--splashy-accent) !important;\n"
            "  --zen-colors-primary: var(--splashy-bg-top) !important;\n"
            "  --zen-colors-secondary: var(--splashy-surface) !important;\n"
            "  --zen-colors-tertiary: var(--splashy-bg-bot) !important;\n"
            "  --zen-colors-border: color-mix(in srgb, var(--splashy-border) 50%%, transparent) !important;\n"
            "  --zen-main-browser-background: linear-gradient(180deg, var(--splashy-bg-top) 0%%, var(--splashy-bg-bot) 100%%) !important;\n"
            "  --zen-main-browser-background-toolbar: linear-gradient(180deg, var(--splashy-bg-top) 0%%, var(--splashy-surface) 100%%) !important;\n"
            "  --zen-themed-toolbar-bg: var(--zen-main-browser-background-toolbar) !important;\n"
            "  --zen-themed-toolbar-bg-transparent: var(--splashy-bg-top) !important;\n"
            "  --toolbar-bgcolor: var(--splashy-bg-top) !important;\n"
            "  --toolbar-color: var(--splashy-text) !important;\n"
            "  --lwt-text-color: var(--splashy-text) !important;\n"
            "  --toolbarbutton-icon-fill: var(--splashy-text) !important;\n"
            "  --toolbar-field-background-color: var(--splashy-bg-bot) !important;\n"
            "  --toolbar-field-color: var(--splashy-text) !important;\n"
            "  --toolbar-field-focus-border-color: var(--splashy-accent) !important;\n"
            "  --arrowpanel-background: var(--splashy-bg-bot) !important;\n"
            "  --arrowpanel-color: var(--splashy-text) !important;\n"
            "  --arrowpanel-border-color: color-mix(in srgb, var(--splashy-border) 72%%, transparent) !important;\n"
            "  --panel-background: var(--splashy-bg-bot) !important;\n"
            "  --panel-color: var(--splashy-text) !important;\n"
            "  --menu-background-color: var(--splashy-bg-bot) !important;\n"
            "  --menu-color: var(--splashy-text) !important;\n"
            "}\n"
            "#main-window, #zen-main-app-wrapper, #navigator-toolbox { background: linear-gradient(180deg, var(--splashy-bg-top) 0%%, var(--splashy-bg-bot) 100%%) !important; color: var(--splashy-text) !important; }\n"
            "#main-window:not([sizemode=\"maximized\"]):not([sizemode=\"fullscreen\"]) #zen-main-app-wrapper {\n"
            "  border-radius: %13px !important;\n"
            "  outline: 1px solid color-mix(in srgb, var(--splashy-border) 62%%, transparent) !important;\n"
            "  outline-offset: -1px !important;\n"
            "  box-shadow: inset 0 1px 0 rgba(255, 255, 255, 0.16) !important;\n"
            "}\n"
            "panel::part(content), menupopup::part(content), .panel-subview-body, #appMenu-popup panelview, #unified-extensions-view, #protections-popup, #identity-popup { background-color: var(--splashy-bg-bot) !important; color: var(--splashy-text) !important; }\n"
            "panel::part(content), menupopup::part(content) { border: 1px solid color-mix(in srgb, var(--splashy-border) 70%%, transparent) !important; border-radius: 11px !important; box-shadow: 0 10px 28px rgba(0,0,0,0.62) !important; }\n"
            ".titlebar-buttonbox-container, .titlebar-buttonbox, .titlebar-button { color: var(--splashy-text) !important; fill: currentColor !important; stroke: currentColor !important; border-radius: 6px !important; }\n"
            ".titlebar-button:hover { background-color: var(--splashy-hover) !important; }\n"
            ".titlebar-close:hover { background-color: var(--splashy-crit) !important; color: #ffffff !important; }\n"
            ".tabbrowser-tab .tab-background { border-radius: 9px !important; }\n"
            ".tabbrowser-tab:hover .tab-background:not([selected]) { background-color: color-mix(in srgb, var(--splashy-hover) 62%%, transparent) !important; }\n"
            ".tabbrowser-tab[selected=\"true\"] .tab-background {\n"
            "  background: linear-gradient(180deg, color-mix(in srgb, var(--splashy-active) 76%%, transparent) 0%%, color-mix(in srgb, var(--splashy-hover) 82%%, transparent) 100%%) !important;\n"
            "  border: 1px solid color-mix(in srgb, var(--splashy-accent) 55%%, transparent) !important;\n"
            "  box-shadow: inset 0 1px 0 rgba(255, 255, 255, 0.14) !important;\n"
            "}\n"
            ".tab-close-button:hover { background-color: color-mix(in srgb, var(--splashy-crit) 60%%, transparent) !important; color: #ffffff !important; border-radius: 5px !important; }\n"
            "#urlbar-background {\n"
            "  border-radius: 11px !important;\n"
            "  background: linear-gradient(180deg, color-mix(in srgb, var(--splashy-bg-top) 90%%, transparent) 0%%, color-mix(in srgb, var(--splashy-bg-bot) 95%%, transparent) 100%%) !important;\n"
            "  border: 1px solid color-mix(in srgb, var(--splashy-border) 58%%, transparent) !important;\n"
            "}\n"
            "#urlbar[open] #urlbar-background, #urlbar[focused=\"true\"] #urlbar-background {\n"
            "  border-color: color-mix(in srgb, var(--splashy-accent) 85%%, transparent) !important;\n"
            "}\n"
        ).arg(m_themeName, runnerBg().name(), runnerBgBottom().name(), surface().name(), panelHover().name(), panelActive().name(), decoBorderColor().name(), tBMag.name(), tBBlu.name())
         .arg(tFg.name(), tFg2.name(), tBRed.name(), QString::number(m_decoRadius));

        const QStringList zenRoots = {
            QDir::homePath() + QStringLiteral("/.config/zen"),
            QDir::homePath() + QStringLiteral("/.config/zen/Profiles"),
            QDir::homePath() + QStringLiteral("/.zen"),
            QDir::homePath() + QStringLiteral("/.zen/Profiles"),
            QDir::homePath() + QStringLiteral("/.mozilla/zen"),
            QDir::homePath() + QStringLiteral("/.var/app/app.zen_browser.zen/.zen"),
            QDir::homePath() + QStringLiteral("/.var/app/app.zen_browser.zen/.config/zen"),
            QDir::homePath() + QStringLiteral("/.var/app/io.github.zen_browser.zen/.zen"),
            QDir::homePath() + QStringLiteral("/.var/app/io.github.zen_browser.zen/.config/zen")
        };
        for (const QString &zr : zenRoots) {
            QDir d(zr);
            if (!d.exists()) continue;
            for (const QString &sub : d.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
                const QString cssPath = d.filePath(sub + QStringLiteral("/chrome/splashy-zen.css"));
                if (QFile::exists(cssPath)) {
                    QSaveFile zf(cssPath);
                    if (zf.open(QIODevice::WriteOnly | QIODevice::Text)) {
                        zf.write(zenCss.toUtf8());
                        zf.commit();
                    }
                }
            }
        }
    }

    return true;
}
