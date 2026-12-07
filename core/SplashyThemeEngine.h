#pragma once

#include <QColor>
#include <QFileSystemWatcher>
#include <QMap>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantMap>

class SplashyThemeEngine : public QObject {
    Q_OBJECT

    Q_PROPERTY(QString themeName READ themeName NOTIFY themeChanged)
    Q_PROPERTY(QString themeId READ themeId NOTIFY themeChanged)
    Q_PROPERTY(QString themeFilePath READ themeFilePath WRITE setThemeFilePath NOTIFY themeChanged)
    Q_PROPERTY(QString rawXml READ rawXml NOTIFY themeChanged)

    // Localization / i18n (reads shared/locales/<lang>.json; "auto" follows system locale)
    Q_PROPERTY(QString language READ language NOTIFY themeChanged)
    Q_PROPERTY(QString resolvedLanguage READ resolvedLanguage NOTIFY themeChanged)
    Q_PROPERTY(QVariantMap tr READ translations NOTIFY themeChanged)
    Q_PROPERTY(QStringList availableLanguages READ availableLanguages NOTIFY themeChanged)

    // Palette
    Q_PROPERTY(QColor background READ background NOTIFY themeChanged)
    Q_PROPERTY(QColor surface READ surface NOTIFY themeChanged)
    Q_PROPERTY(QColor border READ border NOTIFY themeChanged)
    Q_PROPERTY(QColor borderStrong READ borderStrong NOTIFY themeChanged)
    Q_PROPERTY(QColor text READ text NOTIFY themeChanged)
    Q_PROPERTY(QColor textSecondary READ textSecondary NOTIFY themeChanged)
    Q_PROPERTY(QColor muted READ muted NOTIFY themeChanged)
    Q_PROPERTY(QColor accent READ accent NOTIFY themeChanged)
    Q_PROPERTY(QColor barFill READ barFill NOTIFY themeChanged)
    Q_PROPERTY(QColor barTrack READ barTrack NOTIFY themeChanged)
    Q_PROPERTY(QColor chartLine READ chartLine NOTIFY themeChanged)
    Q_PROPERTY(QColor chartFill READ chartFill NOTIFY themeChanged)
    Q_PROPERTY(QColor chartGrid READ chartGrid NOTIFY themeChanged)
    Q_PROPERTY(QColor warning READ warning NOTIFY themeChanged)
    Q_PROPERTY(QColor critical READ critical NOTIFY themeChanged)
    Q_PROPERTY(QStringList paletteRamp READ paletteRamp NOTIFY themeChanged)

    // Typography
    Q_PROPERTY(QString monoFont READ monoFont NOTIFY themeChanged)
    Q_PROPERTY(QString serifFont READ serifFont NOTIFY themeChanged)
    Q_PROPERTY(int baseFontSize READ baseFontSize NOTIFY themeChanged)
    Q_PROPERTY(int titleFontSize READ titleFontSize NOTIFY themeChanged)
    Q_PROPERTY(int clockFontSize READ clockFontSize NOTIFY themeChanged)

    // Frame
    Q_PROPERTY(QString frameStyle READ frameStyle NOTIFY themeChanged)
    Q_PROPERTY(int borderWidth READ borderWidth NOTIFY themeChanged)
    Q_PROPERTY(bool cornerAccent READ cornerAccent NOTIFY themeChanged)
    Q_PROPERTY(int cornerThickness READ cornerThickness NOTIFY themeChanged)
    Q_PROPERTY(int cornerLength READ cornerLength NOTIFY themeChanged)
    Q_PROPERTY(QString overflowMode READ overflowMode NOTIFY themeChanged)
    Q_PROPERTY(int cornerRadius READ cornerRadius NOTIFY themeChanged)
    Q_PROPERTY(int padding READ padding NOTIFY themeChanged)
    Q_PROPERTY(double backgroundOpacity READ backgroundOpacity NOTIFY themeChanged)
    Q_PROPERTY(bool showTitle READ showTitle NOTIFY themeChanged)
    Q_PROPERTY(bool showFooter READ showFooter NOTIFY themeChanged)
    Q_PROPERTY(QString titleTemplate READ titleTemplate NOTIFY themeChanged)
    Q_PROPERTY(QString footerTemplate READ footerTemplate NOTIFY themeChanged)

    // Charts
    Q_PROPERTY(QString barStyle READ barStyle NOTIFY themeChanged)
    Q_PROPERTY(int barHeight READ barHeight NOTIFY themeChanged)
    Q_PROPERTY(int barSegments READ barSegments NOTIFY themeChanged)
    Q_PROPERTY(double lineWidth READ lineWidth NOTIFY themeChanged)
    Q_PROPERTY(bool fillArea READ fillArea NOTIFY themeChanged)
    Q_PROPERTY(double pieInnerRatio READ pieInnerRatio NOTIFY themeChanged)
    Q_PROPERTY(bool showGrid READ showGrid NOTIFY themeChanged)

    // Panels / Split Islands (separate from desktop widget borders; ready for Lain or Aero themes!)
    Q_PROPERTY(QColor panelBg READ panelBg NOTIFY themeChanged)
    Q_PROPERTY(QColor panelBgBottom READ panelBgBottom NOTIFY themeChanged)
    Q_PROPERTY(double panelOpacity READ panelOpacity NOTIFY themeChanged)
    Q_PROPERTY(QColor panelHover READ panelHover NOTIFY themeChanged)
    Q_PROPERTY(QColor panelActive READ panelActive NOTIFY themeChanged)
    Q_PROPERTY(QColor panelBorderColor READ panelBorderColor NOTIFY themeChanged)
    Q_PROPERTY(int panelBorderWidth READ panelBorderWidth NOTIFY themeChanged)
    Q_PROPERTY(int panelCornerRadius READ panelCornerRadius NOTIFY themeChanged)
    Q_PROPERTY(double panelGlossOpacity READ panelGlossOpacity NOTIFY themeChanged)
    Q_PROPERTY(int panelPaddingX READ panelPaddingX NOTIFY themeChanged)
    Q_PROPERTY(int panelPaddingY READ panelPaddingY NOTIFY themeChanged)
    Q_PROPERTY(QColor panelSeparatorColor READ panelSeparatorColor NOTIFY themeChanged)

    // Splashy Runner (App.Splashy.Runner) theme overrides
    Q_PROPERTY(QColor runnerBg READ runnerBg NOTIFY themeChanged)
    Q_PROPERTY(QColor runnerBgBottom READ runnerBgBottom NOTIFY themeChanged)
    Q_PROPERTY(QColor runnerBorderColor READ runnerBorderColor NOTIFY themeChanged)
    Q_PROPERTY(QColor runnerAccent READ runnerAccent NOTIFY themeChanged)
    Q_PROPERTY(double runnerOpacity READ runnerOpacity NOTIFY themeChanged)
    Q_PROPERTY(double runnerGlossOpacity READ runnerGlossOpacity NOTIFY themeChanged)
    Q_PROPERTY(int runnerCornerRadius READ runnerCornerRadius NOTIFY themeChanged)
    Q_PROPERTY(int runnerBorderWidth READ runnerBorderWidth NOTIFY themeChanged)
    Q_PROPERTY(QString runnerPrompt READ runnerPrompt NOTIFY themeChanged)

    // Workspaces applet (Panel.Splashy.Workspaces) theme overrides
    Q_PROPERTY(QColor wsActiveColor READ wsActiveColor NOTIFY themeChanged)
    Q_PROPERTY(QColor wsInactiveColor READ wsInactiveColor NOTIFY themeChanged)
    Q_PROPERTY(QColor wsUnderlineColor READ wsUnderlineColor NOTIFY themeChanged)
    Q_PROPERTY(bool wsShowBox READ wsShowBox NOTIFY themeChanged)
    Q_PROPERTY(int wsUnderlineWidth READ wsUnderlineWidth NOTIFY themeChanged)

    // 'wired' terminal fetch colors
    Q_PROPERTY(QColor wiredGradTop READ wiredGradTop NOTIFY themeChanged)
    Q_PROPERTY(QColor wiredGradMid READ wiredGradMid NOTIFY themeChanged)
    Q_PROPERTY(QColor wiredGradBot READ wiredGradBot NOTIFY themeChanged)
    Q_PROPERTY(QColor wiredHaloHi READ wiredHaloHi NOTIFY themeChanged)
    Q_PROPERTY(QColor wiredHaloLo READ wiredHaloLo NOTIFY themeChanged)
    Q_PROPERTY(QColor wiredAccent READ wiredAccent NOTIFY themeChanged)

    // Window Decoration (Splashy Aero-Wired KWin QML frame & GTK 3/4 CSD)
    Q_PROPERTY(int decoRadius READ decoRadius NOTIFY themeChanged)
    Q_PROPERTY(int decoTitleHeight READ decoTitleHeight NOTIFY themeChanged)
    Q_PROPERTY(double decoActiveOpacity READ decoActiveOpacity NOTIFY themeChanged)
    Q_PROPERTY(double decoInactiveOpacity READ decoInactiveOpacity NOTIFY themeChanged)
    Q_PROPERTY(int decoSideBorder READ decoSideBorder NOTIFY themeChanged)
    Q_PROPERTY(int decoBottomBorder READ decoBottomBorder NOTIFY themeChanged)
    Q_PROPERTY(QColor decoBorderColor READ decoBorderColor NOTIFY themeChanged)

    // Hover Popups & Stacked Window Previews
    Q_PROPERTY(double hoverOpacity READ hoverOpacity NOTIFY themeChanged)
    Q_PROPERTY(int hoverRadius READ hoverRadius NOTIFY themeChanged)
    Q_PROPERTY(int hoverOpenDelayMs READ hoverOpenDelayMs NOTIFY themeChanged)
    Q_PROPERTY(int hoverCloseDelayMs READ hoverCloseDelayMs NOTIFY themeChanged)
    Q_PROPERTY(int previewCardWidth READ previewCardWidth NOTIFY themeChanged)
    Q_PROPERTY(int previewStepPeek READ previewStepPeek NOTIFY themeChanged)
    Q_PROPERTY(int previewMaxSteps READ previewMaxSteps NOTIFY themeChanged)

    // Terminal & Shell Themes (Alacritty, Konsole, Kitty, Fish, Bash)
    Q_PROPERTY(double termOpacity READ termOpacity NOTIFY themeChanged)
    Q_PROPERTY(bool termBlur READ termBlur NOTIFY themeChanged)
    Q_PROPERTY(QColor termBg READ termBg NOTIFY themeChanged)
    Q_PROPERTY(QColor termFg READ termFg NOTIFY themeChanged)
    Q_PROPERTY(QColor termCursor READ termCursor NOTIFY themeChanged)
    Q_PROPERTY(QColor termBlue READ termBlue NOTIFY themeChanged)
    Q_PROPERTY(QColor termPurple READ termPurple NOTIFY themeChanged)
    Q_PROPERTY(QColor termRed READ termRed NOTIFY themeChanged)

    // App & System Live-Sync Toggles
    Q_PROPERTY(bool syncGtk READ syncGtk NOTIFY themeChanged)
    Q_PROPERTY(bool syncTerminal READ syncTerminal NOTIFY themeChanged)
    Q_PROPERTY(bool syncVscode READ syncVscode NOTIFY themeChanged)
    Q_PROPERTY(bool syncZen READ syncZen NOTIFY themeChanged)
    Q_PROPERTY(bool syncWindowDeco READ syncWindowDeco NOTIFY themeChanged)
    Q_PROPERTY(bool syncIcons READ syncIcons NOTIFY themeChanged)

public:
    explicit SplashyThemeEngine(QObject *parent = nullptr);
    static QString defaultThemePath();
    static QString builtInDefaultXml();
    static QString resolveLanguageCode(const QString &configured = QStringLiteral("auto"));
    static QString activeLanguageCode();
    static QStringList discoverLocaleCodes();
    static QVariantMap loadTranslationsFor(const QString &langCode);
    static QString translate(const QString &key, const QString &fallback = QString());

    QString themeName() const { return m_themeName; }
    QString themeId() const { return m_themeId; }
    QString themeFilePath() const { return m_themeFilePath; }
    QString rawXml() const { return m_rawXml; }

    QString language() const { return m_language; }
    QString resolvedLanguage() const { return m_resolvedLanguage; }
    QVariantMap translations() const { return m_translations; }
    QStringList availableLanguages() const { return discoverLocaleCodes(); }

    QColor background() const { return colorFor("background", "#07060a"); }
    QColor surface() const { return colorFor("surface", "#372f44"); }
    QColor border() const { return colorFor("border", "#685e77"); }
    QColor borderStrong() const { return colorFor("borderStrong", "#a8a5ae"); }
    QColor text() const { return colorFor("text", "#e8e0f5"); }
    QColor textSecondary() const { return colorFor("textSecondary", "#bcb4c9"); }
    QColor muted() const { return colorFor("muted", "#857b96"); }
    QColor accent() const { return colorFor("accent", "#dad2e7"); }
    QColor barFill() const { return colorFor("barFill", "#bcb4c9"); }
    QColor barTrack() const { return colorFor("barTrack", "#372f44"); }
    QColor chartLine() const { return colorFor("chartLine", "#dad2e7"); }
    QColor chartFill() const { return colorFor("chartFill", "#4c445b"); }
    QColor chartGrid() const { return colorFor("chartGrid", "#372f44"); }
    QColor warning() const { return colorFor("warning", "#d4a5c2"); }
    QColor critical() const { return colorFor("critical", "#e07a9a"); }
    QStringList paletteRamp() const { return m_ramp; }

    QString monoFont() const { return m_monoFont; }
    QString serifFont() const { return m_serifFont; }
    int baseFontSize() const { return m_baseFontSize; }
    int titleFontSize() const { return m_titleFontSize; }
    int clockFontSize() const { return m_clockFontSize; }

    QString frameStyle() const { return m_frameStyle; }
    int borderWidth() const { return m_borderWidth; }
    bool cornerAccent() const { return m_cornerAccent; }
    int cornerThickness() const { return m_cornerThickness; }
    int cornerLength() const { return m_cornerLength; }
    QString overflowMode() const { return m_overflowMode; }
    int cornerRadius() const { return m_cornerRadius; }
    int padding() const { return m_padding; }
    double backgroundOpacity() const { return m_backgroundOpacity; }
    bool showTitle() const { return m_showTitle; }
    bool showFooter() const { return m_showFooter; }
    QString titleTemplate() const { return m_titleTemplate; }
    QString footerTemplate() const { return m_footerTemplate; }

    QString barStyle() const { return m_barStyle; }
    int barHeight() const { return m_barHeight; }
    int barSegments() const { return m_barSegments; }
    double lineWidth() const { return m_lineWidth; }
    bool fillArea() const { return m_fillArea; }
    double pieInnerRatio() const { return m_pieInnerRatio; }
    bool showGrid() const { return m_showGrid; }

    QColor panelBg() const { return colorFor("panelBg", m_panelBg); }
    QColor panelBgBottom() const { return colorFor("panelBgBottom", m_panelBgBottom); }
    double panelOpacity() const { return m_panelOpacity; }
    QColor panelHover() const { return colorFor("panelHover", m_panelHover); }
    QColor panelActive() const { return colorFor("panelActive", m_panelActive); }
    QColor panelBorderColor() const { return colorFor("panelBorderColor", m_panelBorderColor); }
    int panelBorderWidth() const { return m_panelBorderWidth; }
    int panelCornerRadius() const { return m_panelCornerRadius; }
    double panelGlossOpacity() const { return m_panelGlossOpacity; }
    int panelPaddingX() const { return m_panelPaddingX; }
    int panelPaddingY() const { return m_panelPaddingY; }
    QColor panelSeparatorColor() const { return colorFor("panelSeparatorColor", m_panelSeparatorColor); }

    QColor runnerBg() const { return QColor(m_runnerBg).isValid() ? QColor(m_runnerBg) : panelBg(); }
    QColor runnerBgBottom() const { return QColor(m_runnerBgBottom).isValid() ? QColor(m_runnerBgBottom) : panelBgBottom(); }
    QColor runnerBorderColor() const { return QColor(m_runnerBorderColor).isValid() ? QColor(m_runnerBorderColor) : borderStrong(); }
    QColor runnerAccent() const { return QColor(m_runnerAccent).isValid() ? QColor(m_runnerAccent) : accent(); }
    double runnerOpacity() const { return m_runnerOpacity; }
    double runnerGlossOpacity() const { return m_runnerGlossOpacity; }
    int runnerCornerRadius() const { return m_runnerCornerRadius; }
    int runnerBorderWidth() const { return m_runnerBorderWidth; }
    QString runnerPrompt() const { return m_runnerPrompt; }

    QColor wsActiveColor() const { return QColor(m_wsActiveColor).isValid() ? QColor(m_wsActiveColor) : QColor(QStringLiteral("#ffffff")); }
    QColor wsInactiveColor() const { return QColor(m_wsInactiveColor).isValid() ? QColor(m_wsInactiveColor) : muted(); }
    QColor wsUnderlineColor() const { return QColor(m_wsUnderlineColor).isValid() ? QColor(m_wsUnderlineColor) : wsActiveColor(); }
    bool wsShowBox() const { return m_wsShowBox; }
    int wsUnderlineWidth() const { return m_wsUnderlineWidth; }

    QColor wiredGradTop() const { return QColor(m_wiredGradTop).isValid() ? QColor(m_wiredGradTop) : QColor(QStringLiteral("#e6e2f0")); }
    QColor wiredGradMid() const { return QColor(m_wiredGradMid).isValid() ? QColor(m_wiredGradMid) : QColor(QStringLiteral("#9e92b5")); }
    QColor wiredGradBot() const { return QColor(m_wiredGradBot).isValid() ? QColor(m_wiredGradBot) : QColor(QStringLiteral("#6b588a")); }
    QColor wiredHaloHi() const { return QColor(m_wiredHaloHi).isValid() ? QColor(m_wiredHaloHi) : QColor(QStringLiteral("#6e6680")); }
    QColor wiredHaloLo() const { return QColor(m_wiredHaloLo).isValid() ? QColor(m_wiredHaloLo) : QColor(QStringLiteral("#3d374a")); }
    QColor wiredAccent() const { return QColor(m_wiredAccent).isValid() ? QColor(m_wiredAccent) : QColor(QStringLiteral("#7f9ccf")); }

    int decoRadius() const { return m_decoRadius; }
    int decoTitleHeight() const { return m_decoTitleHeight; }
    double decoActiveOpacity() const { return m_decoActiveOpacity; }
    double decoInactiveOpacity() const { return m_decoInactiveOpacity; }
    int decoSideBorder() const { return m_decoSideBorder; }
    int decoBottomBorder() const { return m_decoBottomBorder; }
    QColor decoBorderColor() const { return QColor(m_decoBorderColor).isValid() ? QColor(m_decoBorderColor) : runnerBorderColor(); }

    double hoverOpacity() const { return m_hoverOpacity; }
    int hoverRadius() const { return m_hoverRadius; }
    int hoverOpenDelayMs() const { return m_hoverOpenDelayMs; }
    int hoverCloseDelayMs() const { return m_hoverCloseDelayMs; }
    int previewCardWidth() const { return m_previewCardWidth; }
    int previewStepPeek() const { return m_previewStepPeek; }
    int previewMaxSteps() const { return m_previewMaxSteps; }

    double termOpacity() const { return m_termOpacity; }
    bool termBlur() const { return m_termBlur; }
    QColor termBg() const { return QColor(m_termBg).isValid() ? QColor(m_termBg) : runnerBgBottom(); }
    QColor termFg() const { return QColor(m_termFg).isValid() ? QColor(m_termFg) : text(); }
    QColor termCursor() const { return QColor(m_termCursor).isValid() ? QColor(m_termCursor) : runnerAccent(); }
    QColor termBlue() const { return QColor(m_termBlue).isValid() ? QColor(m_termBlue) : wiredAccent(); }
    QColor termPurple() const { return QColor(m_termPurple).isValid() ? QColor(m_termPurple) : QColor(QStringLiteral("#9578b8")); }
    QColor termRed() const { return QColor(m_termRed).isValid() ? QColor(m_termRed) : QColor(QStringLiteral("#b84a5e")); }

    bool syncGtk() const { return m_syncGtk; }
    bool syncTerminal() const { return m_syncTerminal; }
    bool syncVscode() const { return m_syncVscode; }
    bool syncZen() const { return m_syncZen; }
    bool syncWindowDeco() const { return m_syncWindowDeco; }
    bool syncIcons() const { return m_syncIcons; }

    void setThemeFilePath(const QString &path);

    Q_INVOKABLE bool reload();
    Q_INVOKABLE bool loadXmlString(const QString &xml);
    Q_INVOKABLE bool saveXmlToDefault(const QString &xml);
    Q_INVOKABLE QString widgetAttr(const QString &widgetId, const QString &key, const QString &fallback = QString()) const;
    Q_INVOKABLE QString widgetTemplate(const QString &widgetId, const QString &tagOrMode, const QString &fallback = QString()) const;
    Q_INVOKABLE QString t(const QString &key, const QString &fallback = QString()) const;
    Q_INVOKABLE QString languageDisplayName(const QString &code) const;
    Q_INVOKABLE QString renderHtml(const QString &tpl, const QVariantMap &vars = QVariantMap()) const;
    Q_INVOKABLE QString readTextFile(const QString &path) const;
    Q_INVOKABLE QColor withAlpha(const QColor &c, double alpha) const;
    Q_INVOKABLE void broadcastChange();
    Q_INVOKABLE bool syncSystemTheme() const;

signals:
    void themeChanged();

private slots:
    void onWatchedChanged(const QString &path);
    void onDbusThemeChanged();

private:
    QColor colorFor(const QString &key, const QString &fallback) const;
    bool parseXml(const QString &xml);
    void ensureDefaultFileExists();
    void setupWatch();

    QFileSystemWatcher m_watcher;
    QString m_themeFilePath;
    QString m_rawXml;
    QString m_themeName = QStringLiteral("Wired Lain");
    QString m_themeId = QStringLiteral("wired-lain");
    QString m_language = QStringLiteral("auto");
    QString m_resolvedLanguage = QStringLiteral("en");
    QVariantMap m_translations;

    QMap<QString, QString> m_colors;
    QStringList m_ramp;

    QString m_monoFont = QStringLiteral("DejaVu Sans Mono");
    QString m_serifFont = QStringLiteral("Liberation Serif");
    int m_baseFontSize = 10;
    int m_titleFontSize = 10;
    int m_clockFontSize = 56;

    QString m_frameStyle = QStringLiteral("box");
    int m_borderWidth = 1;
    bool m_cornerAccent = true;
    int m_cornerThickness = 2;
    int m_cornerLength = 14;
    QString m_overflowMode = QStringLiteral("expand"); // "expand" | "wrap" | "overflow"
    int m_cornerRadius = 0;
    int m_padding = 12;
    double m_backgroundOpacity = 0.0;
    bool m_showTitle = true;
    bool m_showFooter = true;
    QString m_titleTemplate = QStringLiteral("<span style=\"color:{{muted}};\">{{title}}</span>");
    QString m_footerTemplate = QStringLiteral("<span style=\"color:{{muted}};\">{{footer}}</span>");

    QString m_barStyle = QStringLiteral("line");
    int m_barHeight = 5;
    int m_barSegments = 10;
    double m_lineWidth = 1.5;
    bool m_fillArea = true;
    double m_pieInnerRatio = 0.52;
    bool m_showGrid = true;

    // Panel island defaults (translucent theme-purple, soft corners, zero border by default!)
    QString m_panelBg = QStringLiteral("#2a1f3d");
    QString m_panelBgBottom = QStringLiteral("#1c142b");
    double m_panelOpacity = 0.82;
    QString m_panelHover = QStringLiteral("#3d2f57");
    QString m_panelActive = QStringLiteral("#574775");
    QString m_panelBorderColor = QStringLiteral("#685e77");
    int m_panelBorderWidth = 0;
    int m_panelCornerRadius = 14;
    double m_panelGlossOpacity = 0.0;
    int m_panelPaddingX = 12;
    int m_panelPaddingY = 6;
    QString m_panelSeparatorColor = QStringLiteral("#4c445b");

    // Runner theme defaults
    QString m_runnerBg = QStringLiteral("#231934");
    QString m_runnerBgBottom = QStringLiteral("#150f22");
    QString m_runnerBorderColor = QStringLiteral("#857b96");
    QString m_runnerAccent = QStringLiteral("#dad2e7");
    double m_runnerOpacity = 0.78;
    double m_runnerGlossOpacity = 0.20;
    int m_runnerCornerRadius = 16;
    int m_runnerBorderWidth = 1;
    QString m_runnerPrompt = QStringLiteral("lain@wired:~$");

    // Workspaces applet defaults (clean borderless white active, dimmer inactive, thin underline)
    QString m_wsActiveColor = QStringLiteral("#ffffff");
    QString m_wsInactiveColor = QStringLiteral("#8a829c");
    QString m_wsUnderlineColor = QStringLiteral("#ffffff");
    bool m_wsShowBox = false;
    int m_wsUnderlineWidth = 12;

    // 'wired' terminal fetch defaults (monochrome silver-white -> lavender-gray -> deep purple + steel-blue accent)
    QString m_wiredGradTop = QStringLiteral("#e6e2f0");
    QString m_wiredGradMid = QStringLiteral("#9e92b5");
    QString m_wiredGradBot = QStringLiteral("#6b588a");
    QString m_wiredHaloHi = QStringLiteral("#6e6680");
    QString m_wiredHaloLo = QStringLiteral("#3d374a");
    QString m_wiredAccent = QStringLiteral("#7f9ccf");

    // Window Decoration defaults (Splashy Aero-Wired)
    int m_decoRadius = 13;
    int m_decoTitleHeight = 34;
    double m_decoActiveOpacity = 0.84;
    double m_decoInactiveOpacity = 0.74;
    int m_decoSideBorder = 2;
    int m_decoBottomBorder = 3;
    QString m_decoBorderColor = QStringLiteral("#9e82d4");

    // Hover & Stacked Window Preview defaults
    double m_hoverOpacity = 0.92;
    int m_hoverRadius = 12;
    int m_hoverOpenDelayMs = 140;
    int m_hoverCloseDelayMs = 240;
    int m_previewCardWidth = 288;
    int m_previewStepPeek = 24;
    int m_previewMaxSteps = 4;

    // Terminal theme defaults
    double m_termOpacity = 0.88;
    bool m_termBlur = true;
    QString m_termBg;
    QString m_termFg;
    QString m_termCursor;
    QString m_termBlue = QStringLiteral("#7f9ccf");
    QString m_termPurple = QStringLiteral("#9578b8");
    QString m_termRed = QStringLiteral("#b84a5e");

    // Live-sync integration toggles
    bool m_syncGtk = true;
    bool m_syncTerminal = true;
    bool m_syncVscode = true;
    bool m_syncZen = true;
    bool m_syncWindowDeco = true;
    bool m_syncIcons = true;

    // widgetId -> (key -> value)
    QMap<QString, QMap<QString, QString>> m_widgetAttrs;
    // widgetId -> (tagOrMode -> html/xml template)
    QMap<QString, QMap<QString, QString>> m_widgetTemplates;
};
