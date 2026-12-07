#include "ThemeManagerWindow.h"

#include <QColorDialog>
#include <QCoreApplication>
#include <QDir>
#include <QDomDocument>
#include <QFile>
#include <QFileDialog>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMessageBox>
#include <QProcess>
#include <QRegularExpression>
#include <QSaveFile>
#include <QScrollArea>
#include <QSplitter>
#include <QStandardPaths>
#include <QVBoxLayout>

namespace {
const QStringList kAllWidgetIds = {
    QStringLiteral("Widget.Splashy.SystemInfo"),
    QStringLiteral("Widget.Splashy.ClockWeather"),
    QStringLiteral("Widget.Splashy.MediaPlayer"),
    QStringLiteral("Widget.Splashy.SoundVisualizer"),
    QStringLiteral("Widget.Splashy.Notes"),
    QStringLiteral("Widget.Splashy.QuickRun"),
    QStringLiteral("Widget.Splashy.Design")
};
} // namespace

ThemeManagerWindow::ThemeManagerWindow(QWidget *parent)
    : QMainWindow(parent) {
    resize(1060, 740);
    setMinimumSize(860, 600);
    loadCommands();
    buildUi();
    syncUiFromEngine();
    updatePreview();
}

QString ThemeManagerWindow::trKey(const QString &key, const QString &fallback) const {
    return m_engine.t(key, fallback);
}

void ThemeManagerWindow::rebuildLocalizedUi() {
    const int curPage = m_sidebar ? m_sidebar->currentRow() : 0;
    m_colorButtons.clear();
    m_panelColorButtons.clear();
    m_extraColorButtons.clear();
    buildUi();
    syncUiFromEngine();
    if (m_sidebar && curPage >= 0 && curPage < m_sidebar->count()) {
        m_sidebar->setCurrentRow(curPage);
    }
    updatePreview();
}

void ThemeManagerWindow::applyStudioStyle() {
    const QString bg = QStringLiteral("#110d1b");
    const QString card = QStringLiteral("#191326");
    const QString side = QStringLiteral("#140f20");
    const QString hov = QStringLiteral("#271f3b");
    const QString act = QStringLiteral("#4a3a6b");
    const QString bd = QStringLiteral("#33294a");
    const QString acc = QStringLiteral("#9f82d8");
    const QString fg = QStringLiteral("#ece6f8");
    const QString fg2 = QStringLiteral("#b4aac7");

    setStyleSheet(QStringLiteral(
        "QMainWindow, QWidget#centralRoot { background-color: %1; color: %8; }"
        "QWidget { color: %8; }"
        "QFrame#headerBar, QFrame#footerBar { background-color: %3; border: 1px solid %6; border-radius: 10px; }"
        "QListWidget#sidebarNav { background-color: %3; border: 1px solid %6; border-radius: 10px; padding: 6px; outline: none; }"
        "QListWidget#sidebarNav::item { padding: 0 10px; border-radius: 7px; color: %9; font-weight: 500; }"
        "QListWidget#sidebarNav::item:hover { background-color: %4; color: %8; }"
        "QListWidget#sidebarNav::item:selected { background-color: %5; color: #ffffff; border: 1px solid %7; }"
        "QScrollArea { background: transparent; border: none; }"
        "QScrollArea > QWidget > QWidget { background: transparent; }"
        "QGroupBox { background-color: %2; border: 1px solid %6; border-radius: 10px; margin-top: 14px; padding: 14px 12px 10px 12px; font-weight: 600; color: %8; }"
        "QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 6px; color: %7; }"
        "QLineEdit, QSpinBox, QDoubleSpinBox, QComboBox, QFontComboBox, QPlainTextEdit {"
        "  background-color: #130e1e; color: %8; border: 1px solid %6; border-radius: 6px; padding: 5px 8px; selection-background-color: %5;"
        "}"
        "QLineEdit:focus, QSpinBox:focus, QDoubleSpinBox:focus, QComboBox:focus, QPlainTextEdit:focus { border-color: %7; }"
        "QPushButton { background-color: %4; color: %8; border: 1px solid %6; border-radius: 7px; padding: 6px 12px; font-weight: 500; }"
        "QPushButton:hover { background-color: %5; border-color: %7; }"
        "QPushButton#primaryApplyBtn { background-color: %5; color: #ffffff; border: 1px solid %7; font-weight: 700; padding: 7px 18px; }"
        "QPushButton#primaryApplyBtn:hover { background-color: #5c4985; }"
        "QPushButton#dangerBtn:hover { background-color: #6b2434; border-color: #cf556c; color: #ffffff; }"
        "QCheckBox { spacing: 8px; color: %8; }"
        "QScrollBar:vertical { background: transparent; width: 8px; margin: 2px; }"
        "QScrollBar::handle:vertical { background: %6; border-radius: 4px; min-height: 24px; }"
        "QScrollBar::handle:vertical:hover { background: %7; }"
        "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0px; }"
    ).arg(bg, card, side, hov, act, bd, acc, fg, fg2));
}

void ThemeManagerWindow::buildUi() {
    setWindowTitle(trKey(QStringLiteral("tm_window_title"), QStringLiteral("App.Splashy.ThemeManager — Splashy Theme Studio")));
    applyStudioStyle();

    auto *central = new QWidget(this);
    central->setObjectName(QStringLiteral("centralRoot"));
    auto *rootLay = new QVBoxLayout(central);
    rootLay->setContentsMargins(12, 12, 12, 12);
    rootLay->setSpacing(10);

    // ── Top Header Bar ───────────────────────────────────────────────────────
    auto *headerBar = new QFrame(this);
    headerBar->setObjectName(QStringLiteral("headerBar"));
    auto *topRow = new QHBoxLayout(headerBar);
    topRow->setContentsMargins(12, 8, 12, 8);
    topRow->setSpacing(8);

    auto *brandLbl = new QLabel(QStringLiteral("SPLASHY // THEME STUDIO"), this);
    brandLbl->setStyleSheet(QStringLiteral("font-family: 'DejaVu Sans Mono'; font-weight: 700; font-size: 12px; color: #b78ef0; letter-spacing: 1px;"));
    topRow->addWidget(brandLbl);

    auto *sepTop = new QFrame(this);
    sepTop->setFrameShape(QFrame::VLine);
    sepTop->setStyleSheet(QStringLiteral("color: #33294a;"));
    topRow->addWidget(sepTop);

    topRow->addWidget(new QLabel(trKey(QStringLiteral("tm_preset_label"), QStringLiteral("Preset:")), this));
    m_presetCombo = new QComboBox(this);
    m_presetCombo->setMinimumWidth(210);
    m_presetCombo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    m_presetCombo->setMinimumContentsLength(20);
    m_presetCombo->addItem(trKey(QStringLiteral("tm_preset_current"), QStringLiteral("Current (~/.config/splashy/theme.xml)")), QString());
    const QString themesDir = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + QStringLiteral("/splashy/themes");
    QDir td(themesDir);
    if (td.exists()) {
        for (const QString &f : td.entryList({QStringLiteral("*.xml"), QStringLiteral("*.html")}, QDir::Files, QDir::Name)) {
            m_presetCombo->addItem(f, td.filePath(f));
        }
    }
    connect(m_presetCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &ThemeManagerWindow::onPresetChanged);
    topRow->addWidget(m_presetCombo, 1);

    topRow->addWidget(new QLabel(trKey(QStringLiteral("tm_lang_label"), QStringLiteral("Language:")), this));
    m_langCombo = new QComboBox(this);
    for (const QString &code : SplashyThemeEngine::discoverLocaleCodes()) {
        m_langCombo->addItem(m_engine.languageDisplayName(code), code);
    }
    connect(m_langCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this]() {
        if (m_updatingUi) return;
        const QString xml = generateXmlFromVisuals();
        m_engine.loadXmlString(xml);
        rebuildLocalizedUi();
    });
    topRow->addWidget(m_langCombo);

    auto *importBtn = new QPushButton(trKey(QStringLiteral("tm_btn_import"), QStringLiteral("Import...")), this);
    connect(importBtn, &QPushButton::clicked, this, &ThemeManagerWindow::onImportXml);
    topRow->addWidget(importBtn);

    auto *exportBtn = new QPushButton(trKey(QStringLiteral("tm_btn_export"), QStringLiteral("Export...")), this);
    connect(exportBtn, &QPushButton::clicked, this, &ThemeManagerWindow::onExportXml);
    topRow->addWidget(exportBtn);
    rootLay->addWidget(headerBar);

    // ── Middle Body: Left Sidebar + Right Page Stack ─────────────────────────
    auto *bodyRow = new QHBoxLayout();
    bodyRow->setSpacing(12);

    m_sidebar = new QListWidget(this);
    m_sidebar->setObjectName(QStringLiteral("sidebarNav"));
    m_sidebar->setFixedWidth(218);
    m_sidebar->setSpacing(3);
    m_sidebar->setUniformItemSizes(true);

    auto *rightCol = new QVBoxLayout();
    rightCol->setSpacing(8);

    auto *pageHdr = new QVBoxLayout();
    pageHdr->setSpacing(2);
    m_pageTitle = new QLabel(this);
    m_pageTitle->setStyleSheet(QStringLiteral("font-size: 16px; font-weight: 700; color: #f2ecfc;"));
    m_pageSub = new QLabel(this);
    m_pageSub->setStyleSheet(QStringLiteral("font-size: 11px; color: #9c92b3;"));
    pageHdr->addWidget(m_pageTitle);
    pageHdr->addWidget(m_pageSub);
    rightCol->addLayout(pageHdr);

    m_pages = new QStackedWidget(this);
    rightCol->addWidget(m_pages, 1);

    m_pageTitles.clear();
    m_pageSubs.clear();

    auto addNavItem = [&](const QString &label) {
        auto *it = new QListWidgetItem(label);
        it->setSizeHint(QSize(0, 34));
        m_sidebar->addItem(it);
    };

    auto makeScrollPage = [&](const QString &navLabel, const QString &title, const QString &sub, QWidget *&innerOut) -> QVBoxLayout * {
        addNavItem(navLabel);
        m_pageTitles.append(title);
        m_pageSubs.append(sub);
        auto *sc = new QScrollArea(this);
        sc->setWidgetResizable(true);
        innerOut = new QWidget();
        auto *vb = new QVBoxLayout(innerOut);
        vb->setContentsMargins(2, 2, 10, 10);
        vb->setSpacing(10);
        sc->setWidget(innerOut);
        m_pages->addWidget(sc);
        return vb;
    };

    auto addColorGrid = [&](QGroupBox *grp,
                            QMap<QString, QPushButton *> &btnMap,
                            QMap<QString, QString> &valMap,
                            const QList<QPair<QString, QString>> &defs,
                            int cols,
                            const QString &fallback) {
        auto *grid = new QGridLayout(grp);
        grid->setHorizontalSpacing(10);
        grid->setVerticalSpacing(8);
        for (int i = 0; i < defs.size(); ++i) {
            const QString key = defs[i].first;
            const QString lbl = defs[i].second;
            int row = i / cols;
            int col = (i % cols) * 2;
            grid->addWidget(new QLabel(lbl + QStringLiteral(":")), row, col);
            auto *btn = new QPushButton();
            btn->setMinimumWidth(94);
            connect(btn, &QPushButton::clicked, this, [this, key, btn, &valMap, fallback]() {
                QColor cur(valMap.value(key, fallback));
                QColor picked = QColorDialog::getColor(cur, this, trKey(QStringLiteral("tm_pick_color"), QStringLiteral("Pick Color: ")) + key);
                if (picked.isValid()) {
                    valMap[key] = picked.name();
                    setColorButton(btn, picked.name());
                    onVisualChanged();
                }
            });
            btnMap.insert(key, btn);
            grid->addWidget(btn, row, col + 1);
        }
    };

    // ── PAGE 0: Palette & Typography ─────────────────────────────────────────
    {
        QWidget *w = nullptr;
        auto *vb = makeScrollPage(
            trKey(QStringLiteral("tm_nav_palette"), QStringLiteral("Palette & Fonts")),
            trKey(QStringLiteral("tm_tab_palette"), QStringLiteral("Palette & Typography")),
            trKey(QStringLiteral("tm_sub_palette"), QStringLiteral("Core semantic colors, palette ramp, and global monospace/serif fonts.")),
            w);

        auto *idGroup = new QGroupBox(trKey(QStringLiteral("tm_theme_name"), QStringLiteral("Theme Identity")));
        auto *idForm = new QFormLayout(idGroup);
        m_themeNameEdit = new QLineEdit();
        connect(m_themeNameEdit, &QLineEdit::textEdited, this, &ThemeManagerWindow::onVisualChanged);
        idForm->addRow(trKey(QStringLiteral("tm_theme_name"), QStringLiteral("Theme Name:")), m_themeNameEdit);
        m_rampEdit = new QLineEdit();
        connect(m_rampEdit, &QLineEdit::textEdited, this, &ThemeManagerWindow::onVisualChanged);
        idForm->addRow(trKey(QStringLiteral("tm_ramp_label"), QStringLiteral("Palette Ramp:")), m_rampEdit);
        vb->addWidget(idGroup);

        auto *colorGroup = new QGroupBox(trKey(QStringLiteral("tm_group_palette"), QStringLiteral("Color Palette")));
        addColorGrid(colorGroup, m_colorButtons, m_colorValues, {
            {QStringLiteral("background"),    trKey(QStringLiteral("col_background"), QStringLiteral("Background"))},
            {QStringLiteral("surface"),       trKey(QStringLiteral("col_surface"), QStringLiteral("Surface"))},
            {QStringLiteral("border"),        trKey(QStringLiteral("col_border"), QStringLiteral("Border"))},
            {QStringLiteral("borderStrong"),  trKey(QStringLiteral("col_borderStrong"), QStringLiteral("Strong Border"))},
            {QStringLiteral("text"),          trKey(QStringLiteral("col_text"), QStringLiteral("Primary Text"))},
            {QStringLiteral("textSecondary"), trKey(QStringLiteral("col_textSecondary"), QStringLiteral("Secondary Text"))},
            {QStringLiteral("muted"),         trKey(QStringLiteral("col_muted"), QStringLiteral("Muted / Label"))},
            {QStringLiteral("accent"),        trKey(QStringLiteral("col_accent"), QStringLiteral("Accent"))},
            {QStringLiteral("barFill"),       trKey(QStringLiteral("col_barFill"), QStringLiteral("Bar Fill"))},
            {QStringLiteral("barTrack"),      trKey(QStringLiteral("col_barTrack"), QStringLiteral("Bar Track"))},
            {QStringLiteral("chartLine"),     trKey(QStringLiteral("col_chartLine"), QStringLiteral("Chart Line"))},
            {QStringLiteral("chartFill"),     trKey(QStringLiteral("col_chartFill"), QStringLiteral("Chart Fill"))},
            {QStringLiteral("chartGrid"),     trKey(QStringLiteral("col_chartGrid"), QStringLiteral("Chart Grid"))},
            {QStringLiteral("warning"),       trKey(QStringLiteral("col_warning"), QStringLiteral("Warning"))},
            {QStringLiteral("critical"),      trKey(QStringLiteral("col_critical"), QStringLiteral("Critical"))}
        }, 3, QStringLiteral("#ffffff"));
        vb->addWidget(colorGroup);

        auto *typoGroup = new QGroupBox(trKey(QStringLiteral("tm_group_typo"), QStringLiteral("Typography")));
        auto *typoForm = new QFormLayout(typoGroup);
        m_monoFontCombo = new QFontComboBox();
        m_serifFontCombo = new QFontComboBox();
        m_baseFontSpin = new QSpinBox(); m_baseFontSpin->setRange(7, 32);
        m_titleFontSpin = new QSpinBox(); m_titleFontSpin->setRange(7, 32);
        m_clockFontSpin = new QSpinBox(); m_clockFontSpin->setRange(16, 140);
        connect(m_monoFontCombo, &QFontComboBox::currentFontChanged, this, &ThemeManagerWindow::onVisualChanged);
        connect(m_serifFontCombo, &QFontComboBox::currentFontChanged, this, &ThemeManagerWindow::onVisualChanged);
        connect(m_baseFontSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &ThemeManagerWindow::onVisualChanged);
        connect(m_titleFontSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &ThemeManagerWindow::onVisualChanged);
        connect(m_clockFontSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &ThemeManagerWindow::onVisualChanged);
        typoForm->addRow(trKey(QStringLiteral("tm_mono_font"), QStringLiteral("Monospace Font:")), m_monoFontCombo);
        typoForm->addRow(trKey(QStringLiteral("tm_serif_font"), QStringLiteral("Serif (Clock) Font:")), m_serifFontCombo);
        typoForm->addRow(trKey(QStringLiteral("tm_base_font"), QStringLiteral("Base Font Size:")), m_baseFontSpin);
        typoForm->addRow(trKey(QStringLiteral("tm_title_font"), QStringLiteral("Title Font Size:")), m_titleFontSpin);
        typoForm->addRow(trKey(QStringLiteral("tm_clock_font"), QStringLiteral("Clock Font Size:")), m_clockFontSpin);
        vb->addWidget(typoGroup);
        vb->addStretch();
    }

    // ── PAGE 1: Widgets, Frames & Charts ─────────────────────────────────────
    {
        QWidget *w = nullptr;
        auto *vb = makeScrollPage(
            trKey(QStringLiteral("tm_nav_widgets"), QStringLiteral("Widgets & Charts")),
            trKey(QStringLiteral("tm_tab_frame"), QStringLiteral("Desktop Widgets, Frames & Charts")),
            trKey(QStringLiteral("tm_sub_widgets"), QStringLiteral("Shared widget borders, corner accents, charts, and per-widget title/frame overrides.")),
            w);

        auto *frameGroup = new QGroupBox(trKey(QStringLiteral("tm_group_frame"), QStringLiteral("Shared Frame, Header & Background")));
        auto *frameForm = new QFormLayout(frameGroup);
        m_frameStyleCombo = new QComboBox();
        m_frameStyleCombo->addItems({QStringLiteral("box"), QStringLiteral("brackets"), QStringLiteral("none")});
        m_borderWidthSpin = new QSpinBox(); m_borderWidthSpin->setRange(0, 6);
        m_cornerAccentCheck = new QCheckBox(trKey(QStringLiteral("tm_corner_accent"), QStringLiteral("Highlight corners thicker and brighter")));
        m_cornerThicknessSpin = new QSpinBox(); m_cornerThicknessSpin->setRange(1, 8);
        m_cornerLengthSpin = new QSpinBox(); m_cornerLengthSpin->setRange(4, 48);
        m_overflowModeCombo = new QComboBox();
        m_overflowModeCombo->addItem(trKey(QStringLiteral("cfg_overflow_expand"), QStringLiteral("Expand Frame (expand)")), QStringLiteral("expand"));
        m_overflowModeCombo->addItem(trKey(QStringLiteral("cfg_overflow_wrap"), QStringLiteral("Wrap Inside (wrap)")), QStringLiteral("wrap"));
        m_overflowModeCombo->addItem(trKey(QStringLiteral("cfg_overflow_overflow"), QStringLiteral("Allow Overflow (overflow)")), QStringLiteral("overflow"));
        m_cornerRadiusSpin = new QSpinBox(); m_cornerRadiusSpin->setRange(0, 24);
        m_paddingSpin = new QSpinBox(); m_paddingSpin->setRange(0, 40);
        m_bgOpacitySpin = new QDoubleSpinBox(); m_bgOpacitySpin->setRange(0.0, 1.0); m_bgOpacitySpin->setSingleStep(0.05);
        m_showTitleCheck = new QCheckBox(trKey(QStringLiteral("tm_show_title"), QStringLiteral("Show top title")));
        m_showFooterCheck = new QCheckBox(trKey(QStringLiteral("tm_show_footer"), QStringLiteral("Show bottom footer")));
        m_titleTplEdit = new QLineEdit();
        m_footerTplEdit = new QLineEdit();
        connect(m_frameStyleCombo, &QComboBox::currentTextChanged, this, &ThemeManagerWindow::onVisualChanged);
        connect(m_borderWidthSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &ThemeManagerWindow::onVisualChanged);
        connect(m_cornerAccentCheck, &QCheckBox::toggled, this, &ThemeManagerWindow::onVisualChanged);
        connect(m_cornerThicknessSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &ThemeManagerWindow::onVisualChanged);
        connect(m_cornerLengthSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &ThemeManagerWindow::onVisualChanged);
        connect(m_overflowModeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &ThemeManagerWindow::onVisualChanged);
        connect(m_cornerRadiusSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &ThemeManagerWindow::onVisualChanged);
        connect(m_paddingSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &ThemeManagerWindow::onVisualChanged);
        connect(m_bgOpacitySpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &ThemeManagerWindow::onVisualChanged);
        connect(m_showTitleCheck, &QCheckBox::toggled, this, &ThemeManagerWindow::onVisualChanged);
        connect(m_showFooterCheck, &QCheckBox::toggled, this, &ThemeManagerWindow::onVisualChanged);
        connect(m_titleTplEdit, &QLineEdit::textEdited, this, &ThemeManagerWindow::onVisualChanged);
        connect(m_footerTplEdit, &QLineEdit::textEdited, this, &ThemeManagerWindow::onVisualChanged);
        frameForm->addRow(trKey(QStringLiteral("cfg_frame_style"), QStringLiteral("Frame Style:")), m_frameStyleCombo);
        frameForm->addRow(trKey(QStringLiteral("tm_border_width"), QStringLiteral("Border Width (px):")), m_borderWidthSpin);
        frameForm->addRow(QString(), m_cornerAccentCheck);
        frameForm->addRow(trKey(QStringLiteral("tm_corner_thick"), QStringLiteral("Corner Thickness (px):")), m_cornerThicknessSpin);
        frameForm->addRow(trKey(QStringLiteral("tm_corner_len"), QStringLiteral("Corner Length (px):")), m_cornerLengthSpin);
        frameForm->addRow(trKey(QStringLiteral("tm_overflow_mode"), QStringLiteral("Overflow Mode:")), m_overflowModeCombo);
        frameForm->addRow(trKey(QStringLiteral("tm_panel_radius"), QStringLiteral("Corner Radius (px):")), m_cornerRadiusSpin);
        frameForm->addRow(trKey(QStringLiteral("tm_padding"), QStringLiteral("Padding (px):")), m_paddingSpin);
        frameForm->addRow(trKey(QStringLiteral("tm_bg_opacity"), QStringLiteral("Background Opacity:")), m_bgOpacitySpin);
        frameForm->addRow(QString(), m_showTitleCheck);
        frameForm->addRow(QString(), m_showFooterCheck);
        frameForm->addRow(trKey(QStringLiteral("tm_title_tpl"), QStringLiteral("Title HTML Template:")), m_titleTplEdit);
        frameForm->addRow(trKey(QStringLiteral("tm_footer_tpl"), QStringLiteral("Footer HTML Template:")), m_footerTplEdit);
        vb->addWidget(frameGroup);

        auto *chartGroup = new QGroupBox(trKey(QStringLiteral("tm_group_charts"), QStringLiteral("Charts, Bars & Pies")));
        auto *chartForm = new QFormLayout(chartGroup);
        m_barStyleCombo = new QComboBox();
        m_barStyleCombo->addItems({QStringLiteral("line"), QStringLiteral("segmented"), QStringLiteral("ascii")});
        m_barHeightSpin = new QSpinBox(); m_barHeightSpin->setRange(2, 20);
        m_barSegmentsSpin = new QSpinBox(); m_barSegmentsSpin->setRange(4, 30);
        m_lineWidthSpin = new QDoubleSpinBox(); m_lineWidthSpin->setRange(0.5, 5.0); m_lineWidthSpin->setSingleStep(0.5);
        m_fillAreaCheck = new QCheckBox(trKey(QStringLiteral("tm_fill_area"), QStringLiteral("Fill area under line chart")));
        m_pieRatioSpin = new QDoubleSpinBox(); m_pieRatioSpin->setRange(0.0, 0.85); m_pieRatioSpin->setSingleStep(0.05);
        m_showGridCheck = new QCheckBox(trKey(QStringLiteral("tm_show_grid"), QStringLiteral("Show chart grid")));
        connect(m_barStyleCombo, &QComboBox::currentTextChanged, this, &ThemeManagerWindow::onVisualChanged);
        connect(m_barHeightSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &ThemeManagerWindow::onVisualChanged);
        connect(m_barSegmentsSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &ThemeManagerWindow::onVisualChanged);
        connect(m_lineWidthSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &ThemeManagerWindow::onVisualChanged);
        connect(m_fillAreaCheck, &QCheckBox::toggled, this, &ThemeManagerWindow::onVisualChanged);
        connect(m_pieRatioSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &ThemeManagerWindow::onVisualChanged);
        connect(m_showGridCheck, &QCheckBox::toggled, this, &ThemeManagerWindow::onVisualChanged);
        chartForm->addRow(trKey(QStringLiteral("tm_bar_style"), QStringLiteral("Bar Style:")), m_barStyleCombo);
        chartForm->addRow(trKey(QStringLiteral("tm_bar_height"), QStringLiteral("Bar Height:")), m_barHeightSpin);
        chartForm->addRow(trKey(QStringLiteral("tm_bar_segments"), QStringLiteral("Bar Segments:")), m_barSegmentsSpin);
        chartForm->addRow(trKey(QStringLiteral("tm_line_width"), QStringLiteral("Line Width:")), m_lineWidthSpin);
        chartForm->addRow(QString(), m_fillAreaCheck);
        chartForm->addRow(trKey(QStringLiteral("tm_pie_ratio"), QStringLiteral("Pie Inner Ratio (0=Solid):")), m_pieRatioSpin);
        chartForm->addRow(QString(), m_showGridCheck);
        vb->addWidget(chartGroup);

        auto *wOvGroup = new QGroupBox(trKey(QStringLiteral("tm_group_widget_overrides"), QStringLiteral("Per-Widget Overrides")));
        auto *wOvForm = new QFormLayout(wOvGroup);
        m_widgetIdCombo = new QComboBox();
        for (const QString &wid : kAllWidgetIds) m_widgetIdCombo->addItem(wid, wid);
        m_widgetTitleEdit = new QLineEdit();
        m_widgetFooterEdit = new QLineEdit();
        m_widgetFrameCombo = new QComboBox();
        m_widgetFrameCombo->addItem(trKey(QStringLiteral("tm_inherit_global"), QStringLiteral("(Inherit Global)")), QString());
        m_widgetFrameCombo->addItem(QStringLiteral("box"), QStringLiteral("box"));
        m_widgetFrameCombo->addItem(QStringLiteral("brackets"), QStringLiteral("brackets"));
        m_widgetFrameCombo->addItem(QStringLiteral("none"), QStringLiteral("none"));
        m_widgetPromptEdit = new QLineEdit();
        connect(m_widgetIdCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &ThemeManagerWindow::onWidgetOverrideSelected);
        connect(m_widgetTitleEdit, &QLineEdit::textEdited, this, &ThemeManagerWindow::onWidgetOverrideEdited);
        connect(m_widgetFooterEdit, &QLineEdit::textEdited, this, &ThemeManagerWindow::onWidgetOverrideEdited);
        connect(m_widgetFrameCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &ThemeManagerWindow::onWidgetOverrideEdited);
        connect(m_widgetPromptEdit, &QLineEdit::textEdited, this, &ThemeManagerWindow::onWidgetOverrideEdited);
        wOvForm->addRow(trKey(QStringLiteral("tm_widget_select"), QStringLiteral("Widget:")), m_widgetIdCombo);
        wOvForm->addRow(trKey(QStringLiteral("tm_widget_title"), QStringLiteral("Title:")), m_widgetTitleEdit);
        wOvForm->addRow(trKey(QStringLiteral("tm_widget_footer"), QStringLiteral("Footer:")), m_widgetFooterEdit);
        wOvForm->addRow(trKey(QStringLiteral("cfg_frame_style"), QStringLiteral("Frame Style:")), m_widgetFrameCombo);
        wOvForm->addRow(trKey(QStringLiteral("tm_runner_prompt"), QStringLiteral("Prompt Prefix (Notes/QuickRun):")), m_widgetPromptEdit);
        vb->addWidget(wOvGroup);
        vb->addStretch();
    }

    // ── PAGE 2: Panels & Workspaces ──────────────────────────────────────────
    {
        QWidget *w = nullptr;
        auto *vb = makeScrollPage(
            trKey(QStringLiteral("tm_nav_panels"), QStringLiteral("Panels & Workspaces")),
            trKey(QStringLiteral("tm_tab_panels"), QStringLiteral("Floating Panels & Workspaces")),
            trKey(QStringLiteral("tm_sub_panels"), QStringLiteral("Top floating island colors, Aero glass gloss, padding, and virtual desktop indicators.")),
            w);

        auto *panColorGroup = new QGroupBox(trKey(QStringLiteral("tm_group_panel_colors"), QStringLiteral("Floating Panel Island Colors")));
        addColorGrid(panColorGroup, m_panelColorButtons, m_panelColorValues, {
            {QStringLiteral("panelBg"),             trKey(QStringLiteral("col_panelBg"), QStringLiteral("Top Background"))},
            {QStringLiteral("panelBgBottom"),       trKey(QStringLiteral("col_panelBgBottom"), QStringLiteral("Bottom Background"))},
            {QStringLiteral("panelHover"),          trKey(QStringLiteral("col_panelHover"), QStringLiteral("Hover"))},
            {QStringLiteral("panelActive"),         trKey(QStringLiteral("col_panelActive"), QStringLiteral("Active Item"))},
            {QStringLiteral("panelBorderColor"),    trKey(QStringLiteral("col_panelBorderColor"), QStringLiteral("Panel Border"))},
            {QStringLiteral("panelSeparatorColor"), trKey(QStringLiteral("col_panelSeparatorColor"), QStringLiteral("Separator Line"))}
        }, 2, QStringLiteral("#2a1f3d"));
        vb->addWidget(panColorGroup);

        auto *panShapeGroup = new QGroupBox(trKey(QStringLiteral("tm_group_panel_shape"), QStringLiteral("Panel Shape & Aero Gloss")));
        auto *panForm = new QFormLayout(panShapeGroup);
        m_panelOpacitySpin = new QDoubleSpinBox(); m_panelOpacitySpin->setRange(0.0, 1.0); m_panelOpacitySpin->setSingleStep(0.05);
        m_panelBorderWidthSpin = new QSpinBox(); m_panelBorderWidthSpin->setRange(0, 4);
        m_panelRadiusSpin = new QSpinBox(); m_panelRadiusSpin->setRange(0, 24);
        m_panelGlossSpin = new QDoubleSpinBox(); m_panelGlossSpin->setRange(0.0, 0.8); m_panelGlossSpin->setSingleStep(0.05);
        m_panelPadXSpin = new QSpinBox(); m_panelPadXSpin->setRange(0, 28);
        m_panelPadYSpin = new QSpinBox(); m_panelPadYSpin->setRange(0, 16);
        connect(m_panelOpacitySpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &ThemeManagerWindow::onVisualChanged);
        connect(m_panelBorderWidthSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &ThemeManagerWindow::onVisualChanged);
        connect(m_panelRadiusSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &ThemeManagerWindow::onVisualChanged);
        connect(m_panelGlossSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &ThemeManagerWindow::onVisualChanged);
        connect(m_panelPadXSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &ThemeManagerWindow::onVisualChanged);
        connect(m_panelPadYSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &ThemeManagerWindow::onVisualChanged);
        panForm->addRow(trKey(QStringLiteral("tm_panel_opacity"), QStringLiteral("Panel Opacity:")), m_panelOpacitySpin);
        panForm->addRow(trKey(QStringLiteral("tm_panel_border_w"), QStringLiteral("Border Width (0 = Borderless):")), m_panelBorderWidthSpin);
        panForm->addRow(trKey(QStringLiteral("tm_panel_radius"), QStringLiteral("Corner Radius (px):")), m_panelRadiusSpin);
        panForm->addRow(trKey(QStringLiteral("tm_panel_gloss"), QStringLiteral("Aero Gloss (0 = Matte):")), m_panelGlossSpin);
        panForm->addRow(trKey(QStringLiteral("tm_panel_pad_x"), QStringLiteral("Horizontal Padding (px):")), m_panelPadXSpin);
        panForm->addRow(trKey(QStringLiteral("tm_panel_pad_y"), QStringLiteral("Vertical Padding (px):")), m_panelPadYSpin);
        vb->addWidget(panShapeGroup);

        auto *wsGroup = new QGroupBox(trKey(QStringLiteral("tm_group_workspaces"), QStringLiteral("Workspaces Applet (Panel.Splashy.Workspaces)")));
        auto *wsLay = new QVBoxLayout(wsGroup);
        auto *wsColBox = new QGroupBox(trKey(QStringLiteral("tm_group_colors"), QStringLiteral("Colors")));
        addColorGrid(wsColBox, m_extraColorButtons, m_extraColorValues, {
            {QStringLiteral("wsActiveColor"),    trKey(QStringLiteral("col_ws_active"), QStringLiteral("Active Desktop"))},
            {QStringLiteral("wsInactiveColor"),  trKey(QStringLiteral("col_ws_inactive"), QStringLiteral("Inactive Desktops"))},
            {QStringLiteral("wsUnderlineColor"), trKey(QStringLiteral("col_ws_underline"), QStringLiteral("Active Underline"))}
        }, 2, QStringLiteral("#ffffff"));
        wsLay->addWidget(wsColBox);
        auto *wsForm = new QFormLayout();
        m_wsShowBoxCheck = new QCheckBox(trKey(QStringLiteral("tm_ws_show_box"), QStringLiteral("Draw background box around active workspace")));
        m_wsUnderlineWSpin = new QSpinBox(); m_wsUnderlineWSpin->setRange(4, 28);
        connect(m_wsShowBoxCheck, &QCheckBox::toggled, this, &ThemeManagerWindow::onVisualChanged);
        connect(m_wsUnderlineWSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &ThemeManagerWindow::onVisualChanged);
        wsForm->addRow(QString(), m_wsShowBoxCheck);
        wsForm->addRow(trKey(QStringLiteral("tm_ws_underline_w"), QStringLiteral("Active Underline Width (px):")), m_wsUnderlineWSpin);
        wsLay->addLayout(wsForm);
        vb->addWidget(wsGroup);
        vb->addStretch();
    }

    // ── PAGE 3: Hover Popups & Stacked Previews ──────────────────────────────
    {
        QWidget *w = nullptr;
        auto *vb = makeScrollPage(
            trKey(QStringLiteral("tm_nav_hover"), QStringLiteral("Hover & Previews")),
            trKey(QStringLiteral("tm_title_hover"), QStringLiteral("Hover Cards & Stacked Window Previews")),
            trKey(QStringLiteral("tm_sub_hover"), QStringLiteral("Configure panel hover cards (Info, System, Workspaces) and the AppsIsland stepped preview deck.")),
            w);

        auto *hGroup = new QGroupBox(trKey(QStringLiteral("tm_group_hover_cards"), QStringLiteral("Panel Hover Cards")));
        auto *hForm = new QFormLayout(hGroup);
        m_hoverOpacitySpin = new QDoubleSpinBox(); m_hoverOpacitySpin->setRange(0.50, 1.0); m_hoverOpacitySpin->setSingleStep(0.02);
        m_hoverRadiusSpin = new QSpinBox(); m_hoverRadiusSpin->setRange(0, 24);
        m_hoverOpenDelaySpin = new QSpinBox(); m_hoverOpenDelaySpin->setRange(0, 600); m_hoverOpenDelaySpin->setSingleStep(20);
        m_hoverCloseDelaySpin = new QSpinBox(); m_hoverCloseDelaySpin->setRange(80, 800); m_hoverCloseDelaySpin->setSingleStep(20);
        connect(m_hoverOpacitySpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &ThemeManagerWindow::onVisualChanged);
        connect(m_hoverRadiusSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &ThemeManagerWindow::onVisualChanged);
        connect(m_hoverOpenDelaySpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &ThemeManagerWindow::onVisualChanged);
        connect(m_hoverCloseDelaySpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &ThemeManagerWindow::onVisualChanged);
        hForm->addRow(trKey(QStringLiteral("tm_hover_opacity"), QStringLiteral("Hover Card Opacity:")), m_hoverOpacitySpin);
        hForm->addRow(trKey(QStringLiteral("tm_panel_radius"), QStringLiteral("Corner Radius (px):")), m_hoverRadiusSpin);
        hForm->addRow(trKey(QStringLiteral("tm_hover_open_ms"), QStringLiteral("Open Delay (ms):")), m_hoverOpenDelaySpin);
        hForm->addRow(trKey(QStringLiteral("tm_hover_close_ms"), QStringLiteral("Close Grace Delay (ms):")), m_hoverCloseDelaySpin);
        vb->addWidget(hGroup);

        auto *pGroup = new QGroupBox(trKey(QStringLiteral("tm_group_deck"), QStringLiteral("AppsIsland Stepped Window Preview Deck")));
        auto *pForm = new QFormLayout(pGroup);
        m_previewWidthSpin = new QSpinBox(); m_previewWidthSpin->setRange(220, 380); m_previewWidthSpin->setSingleStep(8);
        m_previewStepPeekSpin = new QSpinBox(); m_previewStepPeekSpin->setRange(16, 36);
        m_previewMaxStepsSpin = new QSpinBox(); m_previewMaxStepsSpin->setRange(1, 6);
        connect(m_previewWidthSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &ThemeManagerWindow::onVisualChanged);
        connect(m_previewStepPeekSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &ThemeManagerWindow::onVisualChanged);
        connect(m_previewMaxStepsSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &ThemeManagerWindow::onVisualChanged);
        pForm->addRow(trKey(QStringLiteral("tm_preview_width"), QStringLiteral("Preview Card Width (px):")), m_previewWidthSpin);
        pForm->addRow(trKey(QStringLiteral("tm_preview_peek"), QStringLiteral("Stacked Step Peek Height (px):")), m_previewStepPeekSpin);
        pForm->addRow(trKey(QStringLiteral("tm_preview_max_steps"), QStringLiteral("Max Visible Background Steps:")), m_previewMaxStepsSpin);
        vb->addWidget(pGroup);
        vb->addStretch();
    }

    // ── PAGE 4: Window Frame (KWin Aero-Wired & GTK CSD) ─────────────────────
    {
        QWidget *w = nullptr;
        auto *vb = makeScrollPage(
            trKey(QStringLiteral("tm_nav_winframe"), QStringLiteral("Window Frame")),
            trKey(QStringLiteral("tm_title_winframe"), QStringLiteral("Aero-Wired Window Frame & Borders")),
            trKey(QStringLiteral("tm_sub_winframe"), QStringLiteral("Controls Splashy Aero-Wired KWin decoration & GTK 3/4 headerbars. App interiors stay 100% opaque.")),
            w);

        auto *dColGroup = new QGroupBox(trKey(QStringLiteral("tm_group_colors"), QStringLiteral("Frame Accent")));
        addColorGrid(dColGroup, m_extraColorButtons, m_extraColorValues, {
            {QStringLiteral("decoBorderColor"), trKey(QStringLiteral("col_deco_border"), QStringLiteral("Active Frame Rim Color"))}
        }, 1, QStringLiteral("#9e82d4"));
        vb->addWidget(dColGroup);

        auto *dGroup = new QGroupBox(trKey(QStringLiteral("tm_group_deco_geom"), QStringLiteral("Geometry & Glass Translucency")));
        auto *dForm = new QFormLayout(dGroup);
        m_decoRadiusSpin = new QSpinBox(); m_decoRadiusSpin->setRange(0, 24);
        m_decoTitleHSpin = new QSpinBox(); m_decoTitleHSpin->setRange(24, 46);
        m_decoActiveOpSpin = new QDoubleSpinBox(); m_decoActiveOpSpin->setRange(0.40, 1.0); m_decoActiveOpSpin->setSingleStep(0.02);
        m_decoInactiveOpSpin = new QDoubleSpinBox(); m_decoInactiveOpSpin->setRange(0.35, 1.0); m_decoInactiveOpSpin->setSingleStep(0.02);
        m_decoSideBorderSpin = new QSpinBox(); m_decoSideBorderSpin->setRange(0, 6);
        m_decoBottomBorderSpin = new QSpinBox(); m_decoBottomBorderSpin->setRange(0, 8);
        connect(m_decoRadiusSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &ThemeManagerWindow::onVisualChanged);
        connect(m_decoTitleHSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &ThemeManagerWindow::onVisualChanged);
        connect(m_decoActiveOpSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &ThemeManagerWindow::onVisualChanged);
        connect(m_decoInactiveOpSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &ThemeManagerWindow::onVisualChanged);
        connect(m_decoSideBorderSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &ThemeManagerWindow::onVisualChanged);
        connect(m_decoBottomBorderSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &ThemeManagerWindow::onVisualChanged);
        dForm->addRow(trKey(QStringLiteral("tm_panel_radius"), QStringLiteral("Corner Radius (px):")), m_decoRadiusSpin);
        dForm->addRow(trKey(QStringLiteral("tm_deco_title_h"), QStringLiteral("Titlebar Height (px):")), m_decoTitleHSpin);
        dForm->addRow(trKey(QStringLiteral("tm_deco_active_op"), QStringLiteral("Active Titlebar Opacity:")), m_decoActiveOpSpin);
        dForm->addRow(trKey(QStringLiteral("tm_deco_inactive_op"), QStringLiteral("Inactive Titlebar Opacity:")), m_decoInactiveOpSpin);
        dForm->addRow(trKey(QStringLiteral("tm_deco_side_b"), QStringLiteral("Side Rim Width (px):")), m_decoSideBorderSpin);
        dForm->addRow(trKey(QStringLiteral("tm_deco_bot_b"), QStringLiteral("Bottom Rim Height (px):")), m_decoBottomBorderSpin);
        vb->addWidget(dGroup);

        auto *dActRow = new QHBoxLayout();
        auto *applyKwinBtn = new QPushButton(trKey(QStringLiteral("tm_btn_apply_kwin"), QStringLiteral("Activate Splashy Aero-Wired Frame + GTK")));
        auto *restoreKwinBtn = new QPushButton(trKey(QStringLiteral("tm_btn_restore_kwin"), QStringLiteral("Restore Default Breeze")));
        restoreKwinBtn->setObjectName(QStringLiteral("dangerBtn"));
        connect(applyKwinBtn, &QPushButton::clicked, this, [this]() {
            onApplyClicked();
            runHelperScript(QStringLiteral("apply-kwin-polish.sh"), {}, trKey(QStringLiteral("tm_status_kwin_ok"), QStringLiteral("Activated Splashy Aero-Wired window frame & GTK 3/4!")));
        });
        connect(restoreKwinBtn, &QPushButton::clicked, this, [this]() {
            runHelperScript(QStringLiteral("apply-kwin-polish.sh"), {QStringLiteral("--restore")}, trKey(QStringLiteral("tm_status_kwin_restored"), QStringLiteral("Restored default Breeze window frame.")));
        });
        dActRow->addWidget(applyKwinBtn, 1);
        dActRow->addWidget(restoreKwinBtn);
        vb->addLayout(dActRow);
        vb->addStretch();
    }

    // ── PAGE 5: Splashy Runner ───────────────────────────────────────────────
    {
        QWidget *w = nullptr;
        auto *vb = makeScrollPage(
            trKey(QStringLiteral("tm_nav_runner"), QStringLiteral("Splashy Runner")),
            trKey(QStringLiteral("tm_group_runner"), QStringLiteral("Splashy Runner (Meta+Space)")),
            trKey(QStringLiteral("tm_sub_runner"), QStringLiteral("Spotlight / Ulauncher-style launcher colors, translucency, corner curve, and prompt prefix.")),
            w);

        auto *runCol = new QGroupBox(trKey(QStringLiteral("tm_group_colors"), QStringLiteral("Runner Colors")));
        addColorGrid(runCol, m_extraColorButtons, m_extraColorValues, {
            {QStringLiteral("runnerBg"),          trKey(QStringLiteral("col_panelBg"), QStringLiteral("Top Background"))},
            {QStringLiteral("runnerBgBottom"),    trKey(QStringLiteral("col_panelBgBottom"), QStringLiteral("Bottom Background"))},
            {QStringLiteral("runnerBorderColor"), trKey(QStringLiteral("col_border"), QStringLiteral("Border"))},
            {QStringLiteral("runnerAccent"),      trKey(QStringLiteral("col_accent"), QStringLiteral("Accent"))}
        }, 2, QStringLiteral("#231934"));
        vb->addWidget(runCol);

        auto *runShape = new QGroupBox(trKey(QStringLiteral("tm_group_panel_shape"), QStringLiteral("Shape & Prompt")));
        auto *runForm = new QFormLayout(runShape);
        m_runnerOpacitySpin = new QDoubleSpinBox(); m_runnerOpacitySpin->setRange(0.25, 1.0); m_runnerOpacitySpin->setSingleStep(0.05);
        m_runnerGlossSpin = new QDoubleSpinBox(); m_runnerGlossSpin->setRange(0.0, 0.60); m_runnerGlossSpin->setSingleStep(0.02);
        m_runnerRadiusSpin = new QSpinBox(); m_runnerRadiusSpin->setRange(0, 32);
        m_runnerBorderWSpin = new QSpinBox(); m_runnerBorderWSpin->setRange(0, 6);
        m_runnerPromptEdit = new QLineEdit();
        connect(m_runnerOpacitySpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &ThemeManagerWindow::onVisualChanged);
        connect(m_runnerGlossSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &ThemeManagerWindow::onVisualChanged);
        connect(m_runnerRadiusSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &ThemeManagerWindow::onVisualChanged);
        connect(m_runnerBorderWSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &ThemeManagerWindow::onVisualChanged);
        connect(m_runnerPromptEdit, &QLineEdit::textEdited, this, &ThemeManagerWindow::onVisualChanged);
        runForm->addRow(trKey(QStringLiteral("tm_runner_opacity"), QStringLiteral("Window Opacity:")), m_runnerOpacitySpin);
        runForm->addRow(trKey(QStringLiteral("tm_panel_gloss"), QStringLiteral("Glass / Aero Gloss:")), m_runnerGlossSpin);
        runForm->addRow(trKey(QStringLiteral("tm_panel_radius"), QStringLiteral("Corner Radius (px):")), m_runnerRadiusSpin);
        runForm->addRow(trKey(QStringLiteral("tm_border_width"), QStringLiteral("Border Width (px):")), m_runnerBorderWSpin);
        runForm->addRow(trKey(QStringLiteral("tm_runner_prompt"), QStringLiteral("Prompt Prefix:")), m_runnerPromptEdit);
        vb->addWidget(runShape);

        auto *openRunnerCfgBtn = new QPushButton(trKey(QStringLiteral("tm_open_runner_settings"), QStringLiteral("Open Splashy Runner Settings (Shortcuts & Web Keywords)...")));
        connect(openRunnerCfgBtn, &QPushButton::clicked, this, []() {
            const QString bin = QDir::homePath() + QStringLiteral("/.local/bin/splashy-runner");
            QProcess::startDetached(QFile::exists(bin) ? bin : QStringLiteral("splashy-runner"), {QStringLiteral("--settings")});
        });
        vb->addWidget(openRunnerCfgBtn);
        vb->addStretch();
    }

    // ── PAGE 6: Terminal & Wired CLI ─────────────────────────────────────────
    {
        QWidget *w = nullptr;
        auto *vb = makeScrollPage(
            trKey(QStringLiteral("tm_nav_terminal"), QStringLiteral("Terminal & Wired")),
            trKey(QStringLiteral("tm_title_terminal"), QStringLiteral("Terminal Themes, Shell Prompts & 'wired' CLI")),
            trKey(QStringLiteral("tm_sub_terminal"), QStringLiteral("Semantic colors for Alacritty, Konsole, Kitty, Fish/Bash prompts, and the 'wired' Fastfetch banner.")),
            w);

        auto *tOptGroup = new QGroupBox(trKey(QStringLiteral("tm_group_term_window"), QStringLiteral("Terminal Glass & Blur")));
        auto *tOptForm = new QFormLayout(tOptGroup);
        m_termOpacitySpin = new QDoubleSpinBox(); m_termOpacitySpin->setRange(0.40, 1.0); m_termOpacitySpin->setSingleStep(0.02);
        m_termBlurCheck = new QCheckBox(trKey(QStringLiteral("tm_term_blur"), QStringLiteral("Enable Frosted Background Blur")));
        connect(m_termOpacitySpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &ThemeManagerWindow::onVisualChanged);
        connect(m_termBlurCheck, &QCheckBox::toggled, this, &ThemeManagerWindow::onVisualChanged);
        tOptForm->addRow(trKey(QStringLiteral("tm_term_opacity"), QStringLiteral("Terminal Opacity:")), m_termOpacitySpin);
        tOptForm->addRow(QString(), m_termBlurCheck);
        vb->addWidget(tOptGroup);

        auto *tColGroup = new QGroupBox(trKey(QStringLiteral("tm_group_term_colors"), QStringLiteral("Semantic Terminal Palette")));
        addColorGrid(tColGroup, m_extraColorButtons, m_extraColorValues, {
            {QStringLiteral("termBg"),     trKey(QStringLiteral("col_background"), QStringLiteral("Background"))},
            {QStringLiteral("termFg"),     trKey(QStringLiteral("col_text"), QStringLiteral("Foreground"))},
            {QStringLiteral("termCursor"), trKey(QStringLiteral("col_term_cursor"), QStringLiteral("Cursor"))},
            {QStringLiteral("termBlue"),   trKey(QStringLiteral("col_term_blue"), QStringLiteral("Steel Blue (Paths/Funcs)"))},
            {QStringLiteral("termPurple"), trKey(QStringLiteral("col_term_purple"), QStringLiteral("Wired Purple (Keywords)"))},
            {QStringLiteral("termRed"),    trKey(QStringLiteral("col_term_red"), QStringLiteral("Sparse Crimson (Errors)"))}
        }, 2, QStringLiteral("#150f22"));
        vb->addWidget(tColGroup);

        auto *wiredGroup = new QGroupBox(trKey(QStringLiteral("tm_group_wired"), QStringLiteral("'wired' Terminal Fetch Colors")));
        addColorGrid(wiredGroup, m_extraColorButtons, m_extraColorValues, {
            {QStringLiteral("wiredGradTop"), trKey(QStringLiteral("col_wired_top"), QStringLiteral("Logo Gradient Top"))},
            {QStringLiteral("wiredGradMid"), trKey(QStringLiteral("col_wired_mid"), QStringLiteral("Logo Gradient Mid"))},
            {QStringLiteral("wiredGradBot"), trKey(QStringLiteral("col_wired_bot"), QStringLiteral("Logo Gradient Bottom"))},
            {QStringLiteral("wiredHaloHi"),  trKey(QStringLiteral("col_wired_halo_hi"), QStringLiteral("Aura Highlight"))},
            {QStringLiteral("wiredHaloLo"),  trKey(QStringLiteral("col_wired_halo_lo"), QStringLiteral("Aura Shadow"))},
            {QStringLiteral("wiredAccent"),  trKey(QStringLiteral("col_wired_accent"), QStringLiteral("Accent / Highlight"))}
        }, 2, QStringLiteral("#7f9ccf"));
        vb->addWidget(wiredGroup);

        auto *applyTermBtn = new QPushButton(trKey(QStringLiteral("tm_btn_apply_term"), QStringLiteral("Hook Terminal Themes + Fish/Bash Prompts")));
        connect(applyTermBtn, &QPushButton::clicked, this, [this]() {
            onApplyClicked();
            runHelperScript(QStringLiteral("apply-terminal-theme.sh"), {}, trKey(QStringLiteral("tm_status_term_ok"), QStringLiteral("Applied terminal themes and Fish/Bash prompts!")));
        });
        vb->addWidget(applyTermBtn);
        vb->addStretch();
    }

    // ── PAGE 7: App Themes & Live Sync Integrations ──────────────────────────
    {
        QWidget *w = nullptr;
        auto *vb = makeScrollPage(
            trKey(QStringLiteral("tm_nav_apps"), QStringLiteral("App Themes & Sync")),
            trKey(QStringLiteral("tm_title_apps"), QStringLiteral("External App Themes & Live Sync")),
            trKey(QStringLiteral("tm_sub_apps"), QStringLiteral("Choose which apps stay live-synced with Theme Studio and install/restore VS Code, Zen Browser, GTK & KWin themes.")),
            w);

        auto *syncGroup = new QGroupBox(trKey(QStringLiteral("tm_group_sync_toggles"), QStringLiteral("Auto-Sync on Apply & Save")));
        auto *syncLay = new QGridLayout(syncGroup);
        m_syncIconsCheck = new QCheckBox(trKey(QStringLiteral("tm_sync_icons"), QStringLiteral("Splashy-Icons SVG Recoloring")));
        m_syncWindowDecoCheck = new QCheckBox(trKey(QStringLiteral("tm_sync_deco"), QStringLiteral("KWin Aero-Wired Window Frame")));
        m_syncGtkCheck = new QCheckBox(trKey(QStringLiteral("tm_sync_gtk"), QStringLiteral("GTK 3 & GTK 4 Color Theme (Opaque Body)")));
        m_syncTerminalCheck = new QCheckBox(trKey(QStringLiteral("tm_sync_term"), QStringLiteral("Alacritty, Konsole, Kitty & Fish/Bash")));
        m_syncVscodeCheck = new QCheckBox(trKey(QStringLiteral("tm_sync_vscode"), QStringLiteral("Visual Studio Code ('Splashy Wired')")));
        m_syncZenCheck = new QCheckBox(trKey(QStringLiteral("tm_sync_zen"), QStringLiteral("Zen Browser (Aero-Wired Chrome CSS)")));
        for (QCheckBox *cb : {m_syncIconsCheck, m_syncWindowDecoCheck, m_syncGtkCheck, m_syncTerminalCheck, m_syncVscodeCheck, m_syncZenCheck}) {
            connect(cb, &QCheckBox::toggled, this, &ThemeManagerWindow::onVisualChanged);
        }
        syncLay->addWidget(m_syncIconsCheck, 0, 0);
        syncLay->addWidget(m_syncWindowDecoCheck, 0, 1);
        syncLay->addWidget(m_syncGtkCheck, 1, 0);
        syncLay->addWidget(m_syncTerminalCheck, 1, 1);
        syncLay->addWidget(m_syncVscodeCheck, 2, 0);
        syncLay->addWidget(m_syncZenCheck, 2, 1);
        vb->addWidget(syncGroup);

        auto *actGroup = new QGroupBox(trKey(QStringLiteral("tm_group_app_actions"), QStringLiteral("One-Click Install / Restore")));
        auto *actGrid = new QGridLayout(actGroup);

        auto *vscApply = new QPushButton(trKey(QStringLiteral("tm_btn_apply_vscode"), QStringLiteral("Install & Activate VS Code Theme")));
        auto *zenApply = new QPushButton(trKey(QStringLiteral("tm_btn_apply_zen"), QStringLiteral("Install & Activate Zen Browser Theme")));
        auto *appRestore = new QPushButton(trKey(QStringLiteral("tm_btn_restore_apps"), QStringLiteral("Restore VS Code & Zen Browser")));
        appRestore->setObjectName(QStringLiteral("dangerBtn"));
        auto *kwinApply = new QPushButton(trKey(QStringLiteral("tm_btn_apply_kwin"), QStringLiteral("Activate KWin Aero Frame + GTK 3/4")));
        auto *termApply = new QPushButton(trKey(QStringLiteral("tm_btn_apply_term"), QStringLiteral("Activate Terminals + Fish/Bash Prompts")));

        connect(vscApply, &QPushButton::clicked, this, [this]() {
            onApplyClicked();
            runHelperScript(QStringLiteral("apply-app-themes.sh"), {QStringLiteral("--vscode")}, trKey(QStringLiteral("tm_status_vscode_ok"), QStringLiteral("Installed & activated VS Code 'Splashy Wired' theme!")));
        });
        connect(zenApply, &QPushButton::clicked, this, [this]() {
            onApplyClicked();
            runHelperScript(QStringLiteral("apply-app-themes.sh"), {QStringLiteral("--zen")}, trKey(QStringLiteral("tm_status_zen_ok"), QStringLiteral("Installed Zen Browser Aero-Wired theme! Restart Zen to apply.")));
        });
        connect(appRestore, &QPushButton::clicked, this, [this]() {
            runHelperScript(QStringLiteral("apply-app-themes.sh"), {QStringLiteral("--restore")}, trKey(QStringLiteral("tm_status_apps_restored"), QStringLiteral("Restored VS Code & Zen Browser themes.")));
        });
        connect(kwinApply, &QPushButton::clicked, this, [this]() {
            onApplyClicked();
            runHelperScript(QStringLiteral("apply-kwin-polish.sh"), {}, trKey(QStringLiteral("tm_status_kwin_ok"), QStringLiteral("Activated Splashy Aero-Wired window frame & GTK 3/4!")));
        });
        connect(termApply, &QPushButton::clicked, this, [this]() {
            onApplyClicked();
            runHelperScript(QStringLiteral("apply-terminal-theme.sh"), {}, trKey(QStringLiteral("tm_status_term_ok"), QStringLiteral("Applied terminal themes and Fish/Bash prompts!")));
        });

        actGrid->addWidget(vscApply, 0, 0);
        actGrid->addWidget(zenApply, 0, 1);
        actGrid->addWidget(kwinApply, 1, 0);
        actGrid->addWidget(termApply, 1, 1);
        actGrid->addWidget(appRestore, 2, 0, 1, 2);
        vb->addWidget(actGroup);
        vb->addStretch();
    }

    // ── PAGE 8: Terminal Commands ────────────────────────────────────────────
    {
        addNavItem(trKey(QStringLiteral("tm_tab_commands"), QStringLiteral("Terminal Commands")));
        m_pageTitles.append(trKey(QStringLiteral("tm_tab_commands"), QStringLiteral("Custom Terminal Commands")));
        m_pageSubs.append(trKey(QStringLiteral("tm_cmd_hint"), QStringLiteral("Create custom CLI commands installed to ~/.local/bin/ (e.g. 'wired'). Safe marker prevents overwriting system binaries.")));

        auto *cmdTab = new QWidget();
        auto *cmdLay = new QVBoxLayout(cmdTab);
        cmdLay->setContentsMargins(2, 2, 2, 2);

        auto *cmdSplit = new QSplitter(Qt::Horizontal, cmdTab);
        auto *leftPanel = new QWidget();
        auto *leftLay = new QVBoxLayout(leftPanel);
        leftLay->setContentsMargins(0, 0, 4, 0);
        leftLay->addWidget(new QLabel(trKey(QStringLiteral("tm_cmd_list_lbl"), QStringLiteral("Commands"))));
        m_cmdList = new QListWidget();
        m_cmdList->setMinimumWidth(160);
        for (const auto &c : m_commands) m_cmdList->addItem(c.name);
        connect(m_cmdList, &QListWidget::currentRowChanged, this, &ThemeManagerWindow::onCommandSelected);
        leftLay->addWidget(m_cmdList, 1);

        auto *listBtns = new QHBoxLayout();
        auto *addCmdBtn = new QPushButton(trKey(QStringLiteral("tm_cmd_add"), QStringLiteral("New")));
        auto *delCmdBtn = new QPushButton(trKey(QStringLiteral("tm_cmd_del"), QStringLiteral("Delete")));
        delCmdBtn->setObjectName(QStringLiteral("dangerBtn"));
        connect(addCmdBtn, &QPushButton::clicked, this, &ThemeManagerWindow::onAddCommand);
        connect(delCmdBtn, &QPushButton::clicked, this, &ThemeManagerWindow::onDeleteCommand);
        listBtns->addWidget(addCmdBtn);
        listBtns->addWidget(delCmdBtn);
        leftLay->addLayout(listBtns);

        auto *wiredBtn = new QPushButton(trKey(QStringLiteral("tm_cmd_wired_preset"), QStringLiteral("Reset 'wired' Preset")));
        connect(wiredBtn, &QPushButton::clicked, this, &ThemeManagerWindow::onResetWiredPreset);
        leftLay->addWidget(wiredBtn);
        cmdSplit->addWidget(leftPanel);

        auto *rightPanel = new QWidget();
        auto *rightLay = new QVBoxLayout(rightPanel);
        rightLay->setContentsMargins(4, 0, 0, 0);
        auto *cmdForm = new QFormLayout();
        m_cmdNameEdit = new QLineEdit();
        m_cmdDescEdit = new QLineEdit();
        cmdForm->addRow(trKey(QStringLiteral("tm_cmd_name"), QStringLiteral("Command Name:")), m_cmdNameEdit);
        cmdForm->addRow(trKey(QStringLiteral("tm_cmd_desc"), QStringLiteral("Description:")), m_cmdDescEdit);
        rightLay->addLayout(cmdForm);

        rightLay->addWidget(new QLabel(trKey(QStringLiteral("tm_cmd_script"), QStringLiteral("Script Content (bash / python3):"))));
        m_cmdScriptEdit = new QPlainTextEdit();
        m_cmdScriptEdit->setFont(QFont(QStringLiteral("DejaVu Sans Mono"), 9));
        rightLay->addWidget(m_cmdScriptEdit, 1);

        auto *cmdActRow = new QHBoxLayout();
        auto *testCmdBtn = new QPushButton(trKey(QStringLiteral("tm_cmd_test"), QStringLiteral("Test in Terminal")));
        auto *saveCmdBtn = new QPushButton(trKey(QStringLiteral("tm_cmd_save"), QStringLiteral("Save & Install (~/.local/bin)")));
        connect(testCmdBtn, &QPushButton::clicked, this, &ThemeManagerWindow::onTestCommand);
        connect(saveCmdBtn, &QPushButton::clicked, this, &ThemeManagerWindow::onSaveCommands);
        cmdActRow->addWidget(testCmdBtn);
        cmdActRow->addWidget(saveCmdBtn, 1);
        rightLay->addLayout(cmdActRow);
        cmdSplit->addWidget(rightPanel);
        cmdSplit->setStretchFactor(1, 3);
        cmdLay->addWidget(cmdSplit, 1);
        m_pages->addWidget(cmdTab);
        if (!m_commands.isEmpty()) m_cmdList->setCurrentRow(0);
    }

    // ── PAGE 9: XML / HTML Source ────────────────────────────────────────────
    {
        addNavItem(trKey(QStringLiteral("tm_tab_xml"), QStringLiteral("XML / HTML Source")));
        m_pageTitles.append(trKey(QStringLiteral("tm_tab_xml"), QStringLiteral("Raw XML / HTML Source")));
        m_pageSubs.append(trKey(QStringLiteral("tm_xml_hint"), QStringLiteral("Inspect or edit the complete theme.xml directly and apply changes back to the visual editor.")));

        auto *xmlTab = new QWidget();
        auto *xmlLay = new QVBoxLayout(xmlTab);
        xmlLay->setContentsMargins(2, 2, 2, 2);
        m_xmlEditor = new QPlainTextEdit();
        m_xmlEditor->setFont(QFont(QStringLiteral("DejaVu Sans Mono"), 10));
        xmlLay->addWidget(m_xmlEditor, 1);
        auto *parseBtn = new QPushButton(trKey(QStringLiteral("tm_btn_parse_xml"), QStringLiteral("Parse XML/HTML into Visual Editor")));
        connect(parseBtn, &QPushButton::clicked, this, &ThemeManagerWindow::onXmlTextApply);
        xmlLay->addWidget(parseBtn);
        m_pages->addWidget(xmlTab);
    }

    connect(m_sidebar, &QListWidget::currentRowChanged, this, [this](int row) {
        if (row < 0 || row >= m_pages->count()) return;
        m_pages->setCurrentIndex(row);
        if (row < m_pageTitles.size()) m_pageTitle->setText(m_pageTitles[row]);
        if (row < m_pageSubs.size()) m_pageSub->setText(m_pageSubs[row]);
        updatePreview();
    });
    m_sidebar->setCurrentRow(0);

    // Compact context-aware live preview strip under right pane
    m_previewBox = new QFrame(this);
    m_previewBox->setObjectName(QStringLiteral("previewCard"));
    m_previewBox->setMinimumHeight(88);
    auto *pLay = new QVBoxLayout(m_previewBox);
    pLay->setContentsMargins(12, 9, 12, 9);
    pLay->setSpacing(4);
    m_previewTitle = new QLabel(); m_previewTitle->setTextFormat(Qt::RichText);
    m_previewBody = new QLabel(); m_previewBody->setTextFormat(Qt::RichText); m_previewBody->setWordWrap(true);
    m_previewFooter = new QLabel(); m_previewFooter->setTextFormat(Qt::RichText);
    m_previewFooter->setAlignment(Qt::AlignRight);
    pLay->addWidget(m_previewTitle);
    pLay->addWidget(m_previewBody);
    pLay->addWidget(m_previewFooter);
    rightCol->addWidget(m_previewBox);

    bodyRow->addWidget(m_sidebar);
    bodyRow->addLayout(rightCol, 1);
    rootLay->addLayout(bodyRow, 1);

    // ── Bottom Footer Bar ────────────────────────────────────────────────────
    auto *footerBar = new QFrame(this);
    footerBar->setObjectName(QStringLiteral("footerBar"));
    auto *botRow = new QHBoxLayout(footerBar);
    botRow->setContentsMargins(12, 8, 12, 8);
    m_statusLabel = new QLabel(trKey(QStringLiteral("tm_status_active"), QStringLiteral("Active file: ")) + SplashyThemeEngine::defaultThemePath());
    m_statusLabel->setStyleSheet(QStringLiteral("color: #a99fc0; font-size: 11px;"));
    botRow->addWidget(m_statusLabel, 1);

    auto *applyBtn = new QPushButton(trKey(QStringLiteral("tm_btn_apply"), QStringLiteral("Apply to All & Sync System")), this);
    applyBtn->setObjectName(QStringLiteral("primaryApplyBtn"));
    applyBtn->setMinimumHeight(34);
    connect(applyBtn, &QPushButton::clicked, this, &ThemeManagerWindow::onApplyClicked);
    botRow->addWidget(applyBtn);
    rootLay->addWidget(footerBar);

    setCentralWidget(central);
}

void ThemeManagerWindow::runHelperScript(const QString &scriptName, const QStringList &args, const QString &okMsg) {
    const QStringList candidates = {
        QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + QStringLiteral("/splashy/scripts/") + scriptName,
        QDir::currentPath() + QStringLiteral("/scripts/") + scriptName,
        QCoreApplication::applicationDirPath() + QStringLiteral("/../../scripts/") + scriptName
    };
    QString found;
    for (const QString &p : candidates) {
        if (QFile::exists(p)) { found = p; break; }
    }
    if (found.isEmpty()) {
        m_statusLabel->setText(QStringLiteral("Helper script not found: ") + scriptName);
        return;
    }
    QProcess p;
    QStringList fullArgs;
    fullArgs << found << args;
    p.start(QStringLiteral("bash"), fullArgs);
    p.waitForFinished(8000);
    if (p.exitCode() == 0) {
        m_statusLabel->setText(okMsg);
    } else {
        m_statusLabel->setText(QStringLiteral("Script error (") + scriptName + QStringLiteral("): ") + QString::fromUtf8(p.readAllStandardError()).trimmed());
    }
}

void ThemeManagerWindow::setColorButton(QPushButton *btn, const QString &hex) {
    QColor c(hex);
    const QString fg = c.lightness() > 135 ? QStringLiteral("#0c0a12") : QStringLiteral("#f5f1fc");
    btn->setText(hex);
    btn->setStyleSheet(QStringLiteral(
        "background-color: %1; color: %2; border: 1px solid #594b78; border-radius: 6px; padding: 4px 8px; font-family: 'DejaVu Sans Mono'; font-size: 11px;")
        .arg(hex, fg));
}

void ThemeManagerWindow::loadWidgetOverridesFromXml(const QString &xml) {
    m_widgetOverrides.clear();
    QDomDocument doc;
    if (!doc.setContent(xml)) return;
    QDomElement root = doc.documentElement();
    if (root.tagName().compare(QStringLiteral("splashy-theme"), Qt::CaseInsensitive) != 0) {
        QDomElement nested = root.firstChildElement(QStringLiteral("splashy-theme"));
        if (!nested.isNull()) root = nested;
    }
    QDomElement widgets = root.firstChildElement(QStringLiteral("widgets"));
    if (widgets.isNull()) return;
    for (QDomElement w = widgets.firstChildElement(QStringLiteral("widget")); !w.isNull(); w = w.nextSiblingElement(QStringLiteral("widget"))) {
        const QString id = w.attribute(QStringLiteral("id")).trimmed();
        if (id.isEmpty()) continue;
        WidgetOverrideDef def;
        def.title = w.attribute(QStringLiteral("title"));
        def.footer = w.attribute(QStringLiteral("footer"));
        def.frameStyle = w.attribute(QStringLiteral("frameStyle"));
        const QDomElement pr = w.firstChildElement(QStringLiteral("promptPrefix"));
        if (!pr.isNull()) def.promptPrefix = pr.text();
        m_widgetOverrides.insert(id, def);
    }
}

void ThemeManagerWindow::onWidgetOverrideSelected(int idx) {
    if (!m_widgetIdCombo || idx < 0) return;
    const QString wid = m_widgetIdCombo->itemData(idx).toString();
    const WidgetOverrideDef def = m_widgetOverrides.value(wid);
    const bool prev = m_updatingUi;
    m_updatingUi = true;
    m_widgetTitleEdit->setText(def.title);
    m_widgetFooterEdit->setText(def.footer);
    const int fi = m_widgetFrameCombo->findData(def.frameStyle);
    m_widgetFrameCombo->setCurrentIndex(fi >= 0 ? fi : 0);
    m_widgetPromptEdit->setText(def.promptPrefix);
    m_updatingUi = prev;
}

void ThemeManagerWindow::onWidgetOverrideEdited() {
    if (m_updatingUi || !m_widgetIdCombo) return;
    const QString wid = m_widgetIdCombo->currentData().toString();
    if (wid.isEmpty()) return;
    WidgetOverrideDef def = m_widgetOverrides.value(wid);
    def.title = m_widgetTitleEdit->text();
    def.footer = m_widgetFooterEdit->text();
    def.frameStyle = m_widgetFrameCombo->currentData().toString();
    def.promptPrefix = m_widgetPromptEdit->text();
    m_widgetOverrides.insert(wid, def);
    onVisualChanged();
}

void ThemeManagerWindow::syncUiFromEngine() {
    m_updatingUi = true;
    m_themeNameEdit->setText(m_engine.themeName());

    if (m_langCombo) {
        const int langIdx = m_langCombo->findData(m_engine.language());
        m_langCombo->setCurrentIndex(langIdx >= 0 ? langIdx : 0);
    }

    auto setC = [&](const QString &k, const QColor &c) {
        m_colorValues[k] = c.name();
        if (m_colorButtons.contains(k)) setColorButton(m_colorButtons[k], c.name());
    };
    setC(QStringLiteral("background"), m_engine.background());
    setC(QStringLiteral("surface"), m_engine.surface());
    setC(QStringLiteral("border"), m_engine.border());
    setC(QStringLiteral("borderStrong"), m_engine.borderStrong());
    setC(QStringLiteral("text"), m_engine.text());
    setC(QStringLiteral("textSecondary"), m_engine.textSecondary());
    setC(QStringLiteral("muted"), m_engine.muted());
    setC(QStringLiteral("accent"), m_engine.accent());
    setC(QStringLiteral("barFill"), m_engine.barFill());
    setC(QStringLiteral("barTrack"), m_engine.barTrack());
    setC(QStringLiteral("chartLine"), m_engine.chartLine());
    setC(QStringLiteral("chartFill"), m_engine.chartFill());
    setC(QStringLiteral("chartGrid"), m_engine.chartGrid());
    setC(QStringLiteral("warning"), m_engine.warning());
    setC(QStringLiteral("critical"), m_engine.critical());
    m_rampEdit->setText(m_engine.paletteRamp().join(','));

    m_monoFontCombo->setCurrentFont(QFont(m_engine.monoFont()));
    m_serifFontCombo->setCurrentFont(QFont(m_engine.serifFont()));
    m_baseFontSpin->setValue(m_engine.baseFontSize());
    m_titleFontSpin->setValue(m_engine.titleFontSize());
    m_clockFontSpin->setValue(m_engine.clockFontSize());

    m_frameStyleCombo->setCurrentText(m_engine.frameStyle());
    m_borderWidthSpin->setValue(m_engine.borderWidth());
    m_cornerAccentCheck->setChecked(m_engine.cornerAccent());
    m_cornerThicknessSpin->setValue(m_engine.cornerThickness());
    m_cornerLengthSpin->setValue(m_engine.cornerLength());
    const int omIdx = m_overflowModeCombo->findData(m_engine.overflowMode());
    m_overflowModeCombo->setCurrentIndex(omIdx >= 0 ? omIdx : 0);
    m_cornerRadiusSpin->setValue(m_engine.cornerRadius());
    m_paddingSpin->setValue(m_engine.padding());
    m_bgOpacitySpin->setValue(m_engine.backgroundOpacity());
    m_showTitleCheck->setChecked(m_engine.showTitle());
    m_showFooterCheck->setChecked(m_engine.showFooter());
    m_titleTplEdit->setText(m_engine.titleTemplate());
    m_footerTplEdit->setText(m_engine.footerTemplate());

    m_barStyleCombo->setCurrentText(m_engine.barStyle());
    m_barHeightSpin->setValue(m_engine.barHeight());
    m_barSegmentsSpin->setValue(m_engine.barSegments());
    m_lineWidthSpin->setValue(m_engine.lineWidth());
    m_fillAreaCheck->setChecked(m_engine.fillArea());
    m_pieRatioSpin->setValue(m_engine.pieInnerRatio());
    m_showGridCheck->setChecked(m_engine.showGrid());

    auto setPC = [&](const QString &k, const QColor &c) {
        m_panelColorValues[k] = c.name();
        if (m_panelColorButtons.contains(k)) setColorButton(m_panelColorButtons[k], c.name());
    };
    setPC(QStringLiteral("panelBg"), m_engine.panelBg());
    setPC(QStringLiteral("panelBgBottom"), m_engine.panelBgBottom());
    setPC(QStringLiteral("panelHover"), m_engine.panelHover());
    setPC(QStringLiteral("panelActive"), m_engine.panelActive());
    setPC(QStringLiteral("panelBorderColor"), m_engine.panelBorderColor());
    setPC(QStringLiteral("panelSeparatorColor"), m_engine.panelSeparatorColor());
    m_panelOpacitySpin->setValue(m_engine.panelOpacity());
    m_panelBorderWidthSpin->setValue(m_engine.panelBorderWidth());
    m_panelRadiusSpin->setValue(m_engine.panelCornerRadius());
    m_panelGlossSpin->setValue(m_engine.panelGlossOpacity());
    m_panelPadXSpin->setValue(m_engine.panelPaddingX());
    m_panelPadYSpin->setValue(m_engine.panelPaddingY());

    auto setEC = [&](const QString &k, const QColor &c) {
        m_extraColorValues[k] = c.name();
        if (m_extraColorButtons.contains(k)) setColorButton(m_extraColorButtons[k], c.name());
    };
    setEC(QStringLiteral("runnerBg"), m_engine.runnerBg());
    setEC(QStringLiteral("runnerBgBottom"), m_engine.runnerBgBottom());
    setEC(QStringLiteral("runnerBorderColor"), m_engine.runnerBorderColor());
    setEC(QStringLiteral("runnerAccent"), m_engine.runnerAccent());
    m_runnerOpacitySpin->setValue(m_engine.runnerOpacity());
    m_runnerGlossSpin->setValue(m_engine.runnerGlossOpacity());
    m_runnerRadiusSpin->setValue(m_engine.runnerCornerRadius());
    m_runnerBorderWSpin->setValue(m_engine.runnerBorderWidth());
    m_runnerPromptEdit->setText(m_engine.runnerPrompt());

    setEC(QStringLiteral("wsActiveColor"), m_engine.wsActiveColor());
    setEC(QStringLiteral("wsInactiveColor"), m_engine.wsInactiveColor());
    setEC(QStringLiteral("wsUnderlineColor"), m_engine.wsUnderlineColor());
    m_wsShowBoxCheck->setChecked(m_engine.wsShowBox());
    m_wsUnderlineWSpin->setValue(m_engine.wsUnderlineWidth());

    setEC(QStringLiteral("wiredGradTop"), m_engine.wiredGradTop());
    setEC(QStringLiteral("wiredGradMid"), m_engine.wiredGradMid());
    setEC(QStringLiteral("wiredGradBot"), m_engine.wiredGradBot());
    setEC(QStringLiteral("wiredHaloHi"), m_engine.wiredHaloHi());
    setEC(QStringLiteral("wiredHaloLo"), m_engine.wiredHaloLo());
    setEC(QStringLiteral("wiredAccent"), m_engine.wiredAccent());

    // Hover & Previews
    m_hoverOpacitySpin->setValue(m_engine.hoverOpacity());
    m_hoverRadiusSpin->setValue(m_engine.hoverRadius());
    m_hoverOpenDelaySpin->setValue(m_engine.hoverOpenDelayMs());
    m_hoverCloseDelaySpin->setValue(m_engine.hoverCloseDelayMs());
    m_previewWidthSpin->setValue(m_engine.previewCardWidth());
    m_previewStepPeekSpin->setValue(m_engine.previewStepPeek());
    m_previewMaxStepsSpin->setValue(m_engine.previewMaxSteps());

    // Window Frame
    setEC(QStringLiteral("decoBorderColor"), m_engine.decoBorderColor());
    m_decoRadiusSpin->setValue(m_engine.decoRadius());
    m_decoTitleHSpin->setValue(m_engine.decoTitleHeight());
    m_decoActiveOpSpin->setValue(m_engine.decoActiveOpacity());
    m_decoInactiveOpSpin->setValue(m_engine.decoInactiveOpacity());
    m_decoSideBorderSpin->setValue(m_engine.decoSideBorder());
    m_decoBottomBorderSpin->setValue(m_engine.decoBottomBorder());

    // Terminal
    m_termOpacitySpin->setValue(m_engine.termOpacity());
    m_termBlurCheck->setChecked(m_engine.termBlur());
    setEC(QStringLiteral("termBg"), m_engine.termBg());
    setEC(QStringLiteral("termFg"), m_engine.termFg());
    setEC(QStringLiteral("termCursor"), m_engine.termCursor());
    setEC(QStringLiteral("termBlue"), m_engine.termBlue());
    setEC(QStringLiteral("termPurple"), m_engine.termPurple());
    setEC(QStringLiteral("termRed"), m_engine.termRed());

    // Integrations
    m_syncGtkCheck->setChecked(m_engine.syncGtk());
    m_syncTerminalCheck->setChecked(m_engine.syncTerminal());
    m_syncVscodeCheck->setChecked(m_engine.syncVscode());
    m_syncZenCheck->setChecked(m_engine.syncZen());
    m_syncWindowDecoCheck->setChecked(m_engine.syncWindowDeco());
    m_syncIconsCheck->setChecked(m_engine.syncIcons());

    m_xmlEditor->setPlainText(m_engine.rawXml());
    loadWidgetOverridesFromXml(m_engine.rawXml());
    onWidgetOverrideSelected(m_widgetIdCombo ? m_widgetIdCombo->currentIndex() : 0);

    m_updatingUi = false;
}

QString ThemeManagerWindow::generateXmlFromVisuals() const {
    // Preserve existing <widgets> child templates while applying visual overrides!
    QString widgetsSection;
    QDomDocument oldDoc;
    if (oldDoc.setContent(m_xmlEditor->toPlainText())) {
        QDomElement oldRoot = oldDoc.documentElement();
        if (oldRoot.tagName().compare(QStringLiteral("splashy-theme"), Qt::CaseInsensitive) != 0) {
            QDomElement nested = oldRoot.firstChildElement(QStringLiteral("splashy-theme"));
            if (!nested.isNull()) oldRoot = nested;
        }
        QDomElement wEl = oldRoot.firstChildElement(QStringLiteral("widgets"));
        if (wEl.isNull()) {
            wEl = oldDoc.createElement(QStringLiteral("widgets"));
            oldRoot.appendChild(wEl);
        }
        // Apply edited overrides into existing or newly created <widget> tags
        for (auto it = m_widgetOverrides.cbegin(); it != m_widgetOverrides.cend(); ++it) {
            const QString wid = it.key();
            const WidgetOverrideDef &def = it.value();
            QDomElement target;
            for (QDomElement c = wEl.firstChildElement(QStringLiteral("widget")); !c.isNull(); c = c.nextSiblingElement(QStringLiteral("widget"))) {
                if (c.attribute(QStringLiteral("id")) == wid) { target = c; break; }
            }
            if (target.isNull()) {
                if (def.title.isEmpty() && def.footer.isEmpty() && def.frameStyle.isEmpty() && def.promptPrefix.isEmpty()) continue;
                target = oldDoc.createElement(QStringLiteral("widget"));
                target.setAttribute(QStringLiteral("id"), wid);
                wEl.appendChild(target);
            }
            target.setAttribute(QStringLiteral("title"), def.title);
            target.setAttribute(QStringLiteral("footer"), def.footer);
            if (!def.frameStyle.isEmpty()) target.setAttribute(QStringLiteral("frameStyle"), def.frameStyle);
            else target.removeAttribute(QStringLiteral("frameStyle"));

            QDomElement prEl = target.firstChildElement(QStringLiteral("promptPrefix"));
            if (!def.promptPrefix.isEmpty()) {
                if (prEl.isNull()) {
                    prEl = oldDoc.createElement(QStringLiteral("promptPrefix"));
                    target.appendChild(prEl);
                }
                while (prEl.hasChildNodes()) prEl.removeChild(prEl.firstChild());
                prEl.appendChild(oldDoc.createTextNode(def.promptPrefix));
            } else if (!prEl.isNull()) {
                target.removeChild(prEl);
            }
        }
        if (!wEl.firstChildElement(QStringLiteral("widget")).isNull()) {
            QTextStream ts(&widgetsSection);
            wEl.save(ts, 2);
        }
    }

    const QString langCode = (m_langCombo && !m_langCombo->currentData().toString().isEmpty())
        ? m_langCombo->currentData().toString()
        : QStringLiteral("auto");

    QString xml;
    QTextStream out(&xml);
    out << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
    out << "<splashy-theme name=\"" << m_themeNameEdit->text().toHtmlEscaped()
        << "\" id=\"custom\" version=\"1\" language=\"" << langCode.toHtmlEscaped() << "\">\n";
    out << "  <palette>\n";
    for (auto it = m_colorValues.cbegin(); it != m_colorValues.cend(); ++it) {
        out << "    <color key=\"" << it.key() << "\">" << it.value() << "</color>\n";
    }
    out << "    <ramp>" << m_rampEdit->text().trimmed() << "</ramp>\n";
    out << "  </palette>\n";
    out << "  <typography>\n";
    out << "    <monoFont>" << m_monoFontCombo->currentFont().family().toHtmlEscaped() << "</monoFont>\n";
    out << "    <serifFont>" << m_serifFontCombo->currentFont().family().toHtmlEscaped() << "</serifFont>\n";
    out << "    <baseFontSize>" << m_baseFontSpin->value() << "</baseFontSize>\n";
    out << "    <titleFontSize>" << m_titleFontSpin->value() << "</titleFontSize>\n";
    out << "    <clockFontSize>" << m_clockFontSpin->value() << "</clockFontSize>\n";
    out << "  </typography>\n";
    out << "  <frame style=\"" << m_frameStyleCombo->currentText()
        << "\" borderWidth=\"" << m_borderWidthSpin->value()
        << "\" cornerAccent=\"" << (m_cornerAccentCheck->isChecked() ? "true" : "false")
        << "\" cornerThickness=\"" << m_cornerThicknessSpin->value()
        << "\" cornerLength=\"" << m_cornerLengthSpin->value()
        << "\" overflowMode=\"" << m_overflowModeCombo->currentData().toString()
        << "\" cornerRadius=\"" << m_cornerRadiusSpin->value()
        << "\" padding=\"" << m_paddingSpin->value()
        << "\" backgroundOpacity=\"" << QString::number(m_bgOpacitySpin->value(), 'f', 2)
        << "\" showTitle=\"" << (m_showTitleCheck->isChecked() ? "true" : "false")
        << "\" showFooter=\"" << (m_showFooterCheck->isChecked() ? "true" : "false") << "\">\n";
    out << "    <titleTemplate><![CDATA[" << m_titleTplEdit->text() << "]]></titleTemplate>\n";
    out << "    <footerTemplate><![CDATA[" << m_footerTplEdit->text() << "]]></footerTemplate>\n";
    out << "  </frame>\n";
    out << "  <charts barStyle=\"" << m_barStyleCombo->currentText()
        << "\" barHeight=\"" << m_barHeightSpin->value()
        << "\" barSegments=\"" << m_barSegmentsSpin->value()
        << "\" lineWidth=\"" << QString::number(m_lineWidthSpin->value(), 'f', 1)
        << "\" fillArea=\"" << (m_fillAreaCheck->isChecked() ? "true" : "false")
        << "\" pieInnerRatio=\"" << QString::number(m_pieRatioSpin->value(), 'f', 2)
        << "\" showGrid=\"" << (m_showGridCheck->isChecked() ? "true" : "false") << "\"/>\n";
    out << "  <panel background=\"" << m_panelColorValues.value(QStringLiteral("panelBg"), QStringLiteral("#2a1f3d"))
        << "\" backgroundBottom=\"" << m_panelColorValues.value(QStringLiteral("panelBgBottom"), QStringLiteral("#1c142b"))
        << "\" backgroundOpacity=\"" << QString::number(m_panelOpacitySpin->value(), 'f', 2)
        << "\" hoverColor=\"" << m_panelColorValues.value(QStringLiteral("panelHover"), QStringLiteral("#3d2f57"))
        << "\" activeColor=\"" << m_panelColorValues.value(QStringLiteral("panelActive"), QStringLiteral("#574775"))
        << "\" borderColor=\"" << m_panelColorValues.value(QStringLiteral("panelBorderColor"), QStringLiteral("#685e77"))
        << "\" borderWidth=\"" << m_panelBorderWidthSpin->value()
        << "\" cornerRadius=\"" << m_panelRadiusSpin->value()
        << "\" glossOpacity=\"" << QString::number(m_panelGlossSpin->value(), 'f', 2)
        << "\" paddingX=\"" << m_panelPadXSpin->value()
        << "\" paddingY=\"" << m_panelPadYSpin->value()
        << "\" separatorColor=\"" << m_panelColorValues.value(QStringLiteral("panelSeparatorColor"), QStringLiteral("#4c445b")) << "\"/>\n";
    out << "  <runner background=\"" << m_extraColorValues.value(QStringLiteral("runnerBg"), QStringLiteral("#231934"))
        << "\" backgroundBottom=\"" << m_extraColorValues.value(QStringLiteral("runnerBgBottom"), QStringLiteral("#150f22"))
        << "\" borderColor=\"" << m_extraColorValues.value(QStringLiteral("runnerBorderColor"), QStringLiteral("#857b96"))
        << "\" accent=\"" << m_extraColorValues.value(QStringLiteral("runnerAccent"), QStringLiteral("#dad2e7"))
        << "\" backgroundOpacity=\"" << QString::number(m_runnerOpacitySpin->value(), 'f', 2)
        << "\" glossOpacity=\"" << QString::number(m_runnerGlossSpin->value(), 'f', 2)
        << "\" cornerRadius=\"" << m_runnerRadiusSpin->value()
        << "\" borderWidth=\"" << m_runnerBorderWSpin->value()
        << "\" prompt=\"" << m_runnerPromptEdit->text().toHtmlEscaped() << "\"/>\n";
    out << "  <workspaces activeColor=\"" << m_extraColorValues.value(QStringLiteral("wsActiveColor"), QStringLiteral("#ffffff"))
        << "\" inactiveColor=\"" << m_extraColorValues.value(QStringLiteral("wsInactiveColor"), QStringLiteral("#8a829c"))
        << "\" underlineColor=\"" << m_extraColorValues.value(QStringLiteral("wsUnderlineColor"), QStringLiteral("#ffffff"))
        << "\" showBox=\"" << (m_wsShowBoxCheck->isChecked() ? "true" : "false")
        << "\" underlineWidth=\"" << m_wsUnderlineWSpin->value() << "\"/>\n";
    out << "  <wired gradTop=\"" << m_extraColorValues.value(QStringLiteral("wiredGradTop"), QStringLiteral("#e6e2f0"))
        << "\" gradMid=\"" << m_extraColorValues.value(QStringLiteral("wiredGradMid"), QStringLiteral("#9e92b5"))
        << "\" gradBot=\"" << m_extraColorValues.value(QStringLiteral("wiredGradBot"), QStringLiteral("#6b588a"))
        << "\" haloHi=\"" << m_extraColorValues.value(QStringLiteral("wiredHaloHi"), QStringLiteral("#6e6680"))
        << "\" haloLo=\"" << m_extraColorValues.value(QStringLiteral("wiredHaloLo"), QStringLiteral("#3d374a"))
        << "\" accent=\"" << m_extraColorValues.value(QStringLiteral("wiredAccent"), QStringLiteral("#7f9ccf")) << "\"/>\n";
    out << "  <windowDecoration radius=\"" << m_decoRadiusSpin->value()
        << "\" titleHeight=\"" << m_decoTitleHSpin->value()
        << "\" activeOpacity=\"" << QString::number(m_decoActiveOpSpin->value(), 'f', 2)
        << "\" inactiveOpacity=\"" << QString::number(m_decoInactiveOpSpin->value(), 'f', 2)
        << "\" sideBorder=\"" << m_decoSideBorderSpin->value()
        << "\" bottomBorder=\"" << m_decoBottomBorderSpin->value()
        << "\" borderColor=\"" << m_extraColorValues.value(QStringLiteral("decoBorderColor"), QStringLiteral("#9e82d4")) << "\"/>\n";
    out << "  <hover opacity=\"" << QString::number(m_hoverOpacitySpin->value(), 'f', 2)
        << "\" radius=\"" << m_hoverRadiusSpin->value()
        << "\" openDelayMs=\"" << m_hoverOpenDelaySpin->value()
        << "\" closeDelayMs=\"" << m_hoverCloseDelaySpin->value()
        << "\" previewCardWidth=\"" << m_previewWidthSpin->value()
        << "\" previewStepPeek=\"" << m_previewStepPeekSpin->value()
        << "\" previewMaxSteps=\"" << m_previewMaxStepsSpin->value() << "\"/>\n";
    out << "  <terminal opacity=\"" << QString::number(m_termOpacitySpin->value(), 'f', 2)
        << "\" blur=\"" << (m_termBlurCheck->isChecked() ? "true" : "false")
        << "\" background=\"" << m_extraColorValues.value(QStringLiteral("termBg"), QStringLiteral("#150f22"))
        << "\" foreground=\"" << m_extraColorValues.value(QStringLiteral("termFg"), QStringLiteral("#e8e0f5"))
        << "\" cursor=\"" << m_extraColorValues.value(QStringLiteral("termCursor"), QStringLiteral("#dad2e7"))
        << "\" blue=\"" << m_extraColorValues.value(QStringLiteral("termBlue"), QStringLiteral("#7f9ccf"))
        << "\" purple=\"" << m_extraColorValues.value(QStringLiteral("termPurple"), QStringLiteral("#9578b8"))
        << "\" red=\"" << m_extraColorValues.value(QStringLiteral("termRed"), QStringLiteral("#b84a5e")) << "\"/>\n";
    out << "  <integrations syncGtk=\"" << (m_syncGtkCheck->isChecked() ? "true" : "false")
        << "\" syncTerminal=\"" << (m_syncTerminalCheck->isChecked() ? "true" : "false")
        << "\" syncVscode=\"" << (m_syncVscodeCheck->isChecked() ? "true" : "false")
        << "\" syncZen=\"" << (m_syncZenCheck->isChecked() ? "true" : "false")
        << "\" syncWindowDeco=\"" << (m_syncWindowDecoCheck->isChecked() ? "true" : "false")
        << "\" syncIcons=\"" << (m_syncIconsCheck->isChecked() ? "true" : "false") << "\"/>\n";
    if (!widgetsSection.trimmed().isEmpty()) {
        out << "  " << widgetsSection.trimmed() << "\n";
    }
    out << "</splashy-theme>\n";
    return xml;
}

void ThemeManagerWindow::onVisualChanged() {
    if (m_updatingUi) return;
    const QString xml = generateXmlFromVisuals();
    m_xmlEditor->setPlainText(xml);
    m_engine.loadXmlString(xml);
    updatePreview();
}

void ThemeManagerWindow::onXmlTextApply() {
    const QString xml = m_xmlEditor->toPlainText();
    const QString prevLang = m_engine.resolvedLanguage();
    if (!m_engine.loadXmlString(xml)) {
        QMessageBox::warning(this,
            trKey(QStringLiteral("tm_err_xml_title"), QStringLiteral("XML/HTML Error")),
            trKey(QStringLiteral("tm_err_xml_body"), QStringLiteral("Invalid XML/HTML syntax. Please check your tags.")));
        return;
    }
    if (m_engine.resolvedLanguage() != prevLang) {
        rebuildLocalizedUi();
    } else {
        syncUiFromEngine();
        updatePreview();
    }
}

void ThemeManagerWindow::updatePreview() {
    if (!m_previewBox) return;
    const int page = m_pages ? m_pages->currentIndex() : 0;
    QFont mf(m_engine.monoFont(), qBound(8, m_engine.baseFontSize(), 13));
    m_previewTitle->setFont(mf);
    m_previewBody->setFont(mf);
    m_previewFooter->setFont(mf);
    m_previewTitle->setVisible(true);
    m_previewFooter->setVisible(true);

    auto styleCard = [&](const QString &bgCss, int bw, const QString &bd, int rad) {
        m_previewBox->setStyleSheet(QStringLiteral(
            "QFrame#previewCard { %1 border: %2px solid %3; border-radius: %4px; }"
            "QFrame#previewCard QLabel { border: none; background: transparent; padding: 0px; }")
            .arg(bgCss).arg(bw).arg(bd).arg(rad));
    };

    if (page == 2) {
        // Panels & Workspaces preview
        styleCard(QStringLiteral("background: qlineargradient(y1:0, y2:1, stop:0 %1, stop:1 %2);")
                      .arg(m_engine.panelBg().name(), m_engine.panelBgBottom().name()),
                  qMax(1, m_engine.panelBorderWidth()), m_engine.panelBorderColor().name(), m_engine.panelCornerRadius());
        m_previewTitle->setText(QStringLiteral("<span style='color:%1;'>PANEL &amp; WORKSPACES PREVIEW</span>")
                                    .arg(m_engine.muted().name()));
        const QString ws1 = QStringLiteral("<span style='color:%1; font-weight:bold; text-decoration:underline;'> 1 </span>").arg(m_engine.wsActiveColor().name());
        const QString ws23 = QStringLiteral("<span style='color:%1;'>  2   3 </span>").arg(m_engine.wsInactiveColor().name());
        m_previewBody->setText(QStringLiteral("<span style='color:%1;'>04:07 · 07.12</span>  <span style='color:%2;'>|</span>  %3%4  <span style='color:%2;'>|</span>  <span style='color:%5;'>Alacritty · Zen</span>  <span style='color:%2;'>|</span>  <span style='color:%1;'>96% · Wi-Fi · 100%</span>")
                                   .arg(m_engine.text().name(), m_engine.panelSeparatorColor().name(), ws1, ws23, m_engine.accent().name()));
        m_previewFooter->setText(QStringLiteral("<span style='color:%1;'>Opacity %2 · Radius %3px · Gloss %4</span>")
                                     .arg(m_engine.muted().name(), QString::number(m_engine.panelOpacity(), 'f', 2))
                                     .arg(m_engine.panelCornerRadius()).arg(QString::number(m_engine.panelGlossOpacity(), 'f', 2)));
        return;
    }

    if (page == 3) {
        // Hover & Stacked Preview Deck
        styleCard(QStringLiteral("background: qlineargradient(y1:0, y2:1, stop:0 %1, stop:1 %2);")
                      .arg(m_engine.runnerBg().name(), m_engine.runnerBgBottom().name()),
                  1, m_engine.runnerBorderColor().name(), m_engine.hoverRadius());
        m_previewTitle->setText(QStringLiteral("<span style='color:%1; font-weight:bold;'>Alacritty</span> <span style='color:%2;'>[1/3 ↕]</span> <span style='color:%3;'>· ~/KDEWApps — fish</span>")
                                    .arg(m_engine.text().name(), m_engine.runnerAccent().name(), m_engine.textSecondary().name()));
        m_previewBody->setText(QStringLiteral("<span style='color:%1;'>╭─ Front Live Preview (%2px) ─────────────────────╮</span><br/>"
                                              "<span style='color:%3;'>  └─ • Step 1 (+%4px): ~/Documents — fish</span><br/>"
                                              "<span style='color:%5;'>    └─ • Step 2 (+%4px): htop (max %6 steps)</span>")
                                   .arg(m_engine.accent().name()).arg(m_engine.previewCardWidth())
                                   .arg(m_engine.textSecondary().name()).arg(m_engine.previewStepPeek())
                                   .arg(m_engine.muted().name()).arg(m_engine.previewMaxSteps()));
        m_previewFooter->setText(QStringLiteral("<span style='color:%1;'>Hover Delay %2ms / %3ms · Opacity %4</span>")
                                     .arg(m_engine.muted().name()).arg(m_engine.hoverOpenDelayMs()).arg(m_engine.hoverCloseDelayMs())
                                     .arg(QString::number(m_engine.hoverOpacity(), 'f', 2)));
        return;
    }

    if (page == 4) {
        // Window Frame preview
        styleCard(QStringLiteral("background: qlineargradient(y1:0, y2:1, stop:0 %1, stop:0.42 %2, stop:0.43 %3, stop:1 %3);")
                      .arg(m_engine.runnerBg().name(), m_engine.runnerBgBottom().name(), m_engine.background().lighter(120).name()),
                  1, m_engine.decoBorderColor().name(), m_engine.decoRadius());
        m_previewTitle->setText(QStringLiteral("<span style='color:%1;'>●</span>  <span style='color:%2; font-weight:bold;'>Splashy Aero-Wired Window</span>"
                                               " &nbsp;&nbsp;&nbsp;&nbsp; <span style='color:%3;'>─ &nbsp; □ &nbsp;</span><span style='color:%4;'>×</span>")
                                    .arg(m_engine.decoBorderColor().name(), m_engine.text().name(), m_engine.textSecondary().name(), m_engine.termRed().name()));
        m_previewBody->setText(QStringLiteral("<span style='color:%1;'>App interior stays 100% opaque — translucent Aero glass applies to titlebar &amp; rim only.</span>")
                                   .arg(m_engine.textSecondary().name()));
        m_previewFooter->setText(QStringLiteral("<span style='color:%1;'>Radius %2px · Title %3px · Active %4 / Inactive %5</span>")
                                     .arg(m_engine.muted().name()).arg(m_engine.decoRadius()).arg(m_engine.decoTitleHeight())
                                     .arg(QString::number(m_engine.decoActiveOpacity(), 'f', 2), QString::number(m_engine.decoInactiveOpacity(), 'f', 2)));
        return;
    }

    if (page == 5) {
        // Splashy Runner preview (with live Aero glass sheen!)
        const QColor rTop = m_engine.runnerBg().lighter(100 + int(m_engine.runnerGlossOpacity() * 140));
        styleCard(QStringLiteral("background: qlineargradient(y1:0, y2:1, stop:0 %1, stop:0.42 %2, stop:1 %3);")
                      .arg(rTop.name(), m_engine.runnerBg().name(), m_engine.runnerBgBottom().name()),
                  qMax(1, m_engine.runnerBorderWidth()), m_engine.runnerBorderColor().name(), m_engine.runnerCornerRadius());
        m_previewTitle->setText(QStringLiteral("<span style='color:%1; font-weight:bold;'>%2</span> <span style='color:%3;'>zen</span><span style='color:%1;'>▌</span>")
                                    .arg(m_engine.runnerAccent().name(), m_engine.runnerPrompt().toHtmlEscaped(), m_engine.text().name()));
        m_previewBody->setText(QStringLiteral("<span style='color:%1; font-weight:bold;'>▸ Zen Browser</span> <span style='color:%2;'>— Launch Application · Meta+Space</span>")
                                   .arg(m_engine.text().name(), m_engine.muted().name()));
        m_previewFooter->setText(QStringLiteral("<span style='color:%1;'>Opacity %2 · Gloss %3 · Radius %4px · Border %5px</span>")
                                     .arg(m_engine.muted().name(), QString::number(m_engine.runnerOpacity(), 'f', 2),
                                          QString::number(m_engine.runnerGlossOpacity(), 'f', 2))
                                     .arg(m_engine.runnerCornerRadius()).arg(m_engine.runnerBorderWidth()));
        return;
    }

    if (page == 6) {
        // Terminal & Wired CLI preview
        styleCard(QStringLiteral("background-color: %1;").arg(m_engine.termBg().name()),
                  1, m_engine.runnerBorderColor().name(), 10);
        m_previewTitle->setText(QStringLiteral("<span style='color:%1;'>╭─</span> <span style='color:%2; font-weight:bold;'>selim@wired</span> <span style='color:%3;'>~/KDEWApps</span> <span style='color:%4;'>(main*)</span>")
                                    .arg(m_engine.muted().name(), m_engine.termFg().name(), m_engine.termBlue().name(), m_engine.termPurple().name()));
        m_previewBody->setText(QStringLiteral("<span style='color:%1;'>╰─▸</span> <span style='color:%2;'>wired</span> <span style='color:%3;'>█</span> &nbsp; "
                                              "<span style='color:%4;'>■</span><span style='color:%5;'>■</span><span style='color:%6;'>■</span> "
                                              "<span style='color:%7;'>[ERR]</span>")
                                   .arg(m_engine.muted().name(), m_engine.termFg().name(), m_engine.termCursor().name(),
                                        m_engine.wiredGradTop().name(), m_engine.wiredGradMid().name(), m_engine.wiredGradBot().name(),
                                        m_engine.termRed().name()));
        m_previewFooter->setText(QStringLiteral("<span style='color:%1;'>Terminal Opacity %2 · Blur: %3</span>")
                                     .arg(m_engine.muted().name(), QString::number(m_engine.termOpacity(), 'f', 2),
                                          m_engine.termBlur() ? QStringLiteral("ON") : QStringLiteral("OFF")));
        return;
    }

    if (page == 7) {
        // App Themes & Sync summary
        styleCard(QStringLiteral("background: qlineargradient(y1:0, y2:1, stop:0 %1, stop:1 %2);")
                      .arg(m_engine.runnerBg().name(), m_engine.runnerBgBottom().name()),
                  1, m_engine.runnerBorderColor().name(), 10);
        auto pill = [&](const QString &name, bool on) {
            return QStringLiteral("<span style='color:%1; font-weight:%2;'>[%3 %4]</span>")
                .arg(on ? m_engine.termBlue().name() : m_engine.muted().name(),
                     on ? QStringLiteral("bold") : QStringLiteral("normal"),
                     on ? QStringLiteral("✓") : QStringLiteral("·"), name);
        };
        m_previewTitle->setText(QStringLiteral("<span style='color:%1; font-weight:bold;'>Live Sync Targets</span>").arg(m_engine.text().name()));
        m_previewBody->setText(
            pill(QStringLiteral("KWin Frame"), m_engine.syncWindowDeco()) + QStringLiteral("  ") +
            pill(QStringLiteral("GTK 3/4"), m_engine.syncGtk()) + QStringLiteral("  ") +
            pill(QStringLiteral("Terminals"), m_engine.syncTerminal()) + QStringLiteral("  ") +
            pill(QStringLiteral("VS Code"), m_engine.syncVscode()) + QStringLiteral("  ") +
            pill(QStringLiteral("Zen Browser"), m_engine.syncZen()) + QStringLiteral("  ") +
            pill(QStringLiteral("Icons"), m_engine.syncIcons()));
        m_previewFooter->setText(QStringLiteral("<span style='color:%1;'>All checked targets sync automatically on Apply &amp; Save</span>").arg(m_engine.muted().name()));
        return;
    }

    // Default (Pages 0, 1, 8, 9): Desktop Widget Preview
    const QString bg = m_engine.background().name();
    const QString bd = m_engine.frameStyle() == QStringLiteral("none") ? QStringLiteral("transparent") : m_engine.border().name();
    styleCard(QStringLiteral("background-color: %1;").arg(bg), m_engine.borderWidth(), bd, m_engine.cornerRadius());
    m_previewTitle->setVisible(m_engine.showTitle());
    m_previewFooter->setVisible(m_engine.showFooter());
    m_previewTitle->setText(m_engine.renderHtml(m_engine.titleTemplate(), {{QStringLiteral("title"), QStringLiteral("wired::preview")}}));
    m_previewBody->setText(QStringLiteral("<span style='color:%1;'>CPU</span> <span style='color:%2;'>[██████░░░░] 62% · 54°C</span>  |  <span style='color:%3;'>RAM</span> <span style='color:%4;'>4.8 / 15.4 GiB</span>")
                               .arg(m_engine.muted().name(), m_engine.text().name(), m_engine.muted().name(), m_engine.accent().name()));
    m_previewFooter->setText(m_engine.renderHtml(m_engine.footerTemplate(), {{QStringLiteral("footer"), m_engine.themeName()}}));
}

void ThemeManagerWindow::onPresetChanged(int idx) {
    const QString path = m_presetCombo->itemData(idx).toString();
    if (path.isEmpty()) return;
    QFile f(path);
    if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        const QString xml = QString::fromUtf8(f.readAll());
        if (m_engine.loadXmlString(xml)) {
            syncUiFromEngine();
            updatePreview();
        }
    }
}

void ThemeManagerWindow::onImportXml() {
    const QString path = QFileDialog::getOpenFileName(this,
        trKey(QStringLiteral("tm_dlg_import"), QStringLiteral("Import XML/HTML Theme")),
        QDir::homePath(),
        trKey(QStringLiteral("cfg_theme_filter"), QStringLiteral("Splashy Theme (*.xml *.html)")) + QStringLiteral(";;") +
        trKey(QStringLiteral("common_all_files"), QStringLiteral("All Files (*)")));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return;
    const QString xml = QString::fromUtf8(f.readAll());
    if (!m_engine.loadXmlString(xml)) {
        QMessageBox::warning(this,
            trKey(QStringLiteral("tm_err_invalid_title"), QStringLiteral("Invalid File")),
            trKey(QStringLiteral("tm_err_invalid_body"), QStringLiteral("Could not parse the selected XML/HTML file.")));
        return;
    }
    rebuildLocalizedUi();
}

void ThemeManagerWindow::onExportXml() {
    const QString path = QFileDialog::getSaveFileName(this,
        trKey(QStringLiteral("tm_dlg_export"), QStringLiteral("Export XML/HTML Theme")),
        QDir::homePath() + QStringLiteral("/splashy-theme.xml"),
        QStringLiteral("Splashy XML (*.xml);;HTML Template (*.html)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        f.write(m_xmlEditor->toPlainText().toUtf8());
        m_statusLabel->setText(trKey(QStringLiteral("tm_status_exported"), QStringLiteral("Exported: ")) + path);
    }
}

void ThemeManagerWindow::onApplyClicked() {
    // Page 9 is the Raw XML editor
    const QString xml = (m_pages && m_pages->currentIndex() == 9) ? m_xmlEditor->toPlainText() : generateXmlFromVisuals();
    if (!m_engine.saveXmlToDefault(xml)) {
        QMessageBox::warning(this,
            trKey(QStringLiteral("tm_err_save_title"), QStringLiteral("Save Error")),
            trKey(QStringLiteral("tm_err_save_body"), QStringLiteral("Theme XML/HTML is invalid or could not be saved.")));
        return;
    }
    m_engine.syncSystemTheme();
    syncUiFromEngine();
    updatePreview();
    m_statusLabel->setText(trKey(QStringLiteral("tm_status_saved"), QStringLiteral("Saved, broadcast to widgets/panels, and synced system + app themes!")));
}

QString ThemeManagerWindow::defaultWiredScript() {
    const QStringList candidates = {
        QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + QStringLiteral("/splashy/scripts/wired"),
        QDir::currentPath() + QStringLiteral("/shared/scripts/wired")
    };
    for (const QString &p : candidates) {
        QFile f(p);
        if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
            return QString::fromUtf8(f.readAll());
        }
    }
    return QStringLiteral(
        "#!/usr/bin/env bash\n"
        "# splashy-managed-cmd\n"
        "echo \"wired :: $(whoami)@$(hostname) :: $(uname -r)\"\n"
    );
}

void ThemeManagerWindow::loadCommands() {
    m_commands.clear();
    const QString cfgPath = QStandardPaths::writableLocation(QStandardPaths::ConfigLocation) + QStringLiteral("/splashy/commands.json");
    QFile f(cfgPath);
    if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        const QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
        for (const QJsonValue &v : doc.array()) {
            const QJsonObject o = v.toObject();
            TerminalCommandDef d;
            d.name = o.value(QStringLiteral("name")).toString().trimmed();
            d.description = o.value(QStringLiteral("description")).toString();
            d.script = o.value(QStringLiteral("script")).toString();
            if (!d.name.isEmpty()) m_commands.append(d);
        }
    }
    if (m_commands.isEmpty()) {
        m_commands.append({
            QStringLiteral("wired"),
            QStringLiteral("Serial Experiments Lain / Splashy theme-colored fastfetch banner"),
            defaultWiredScript()
        });
    }
}

void ThemeManagerWindow::syncCommandEditorFromRow(int row) {
    if (m_currentCmdRow >= 0 && m_currentCmdRow < m_commands.size() && m_cmdNameEdit && m_cmdScriptEdit) {
        m_commands[m_currentCmdRow].name = m_cmdNameEdit->text().trimmed();
        m_commands[m_currentCmdRow].description = m_cmdDescEdit->text().trimmed();
        m_commands[m_currentCmdRow].script = m_cmdScriptEdit->toPlainText();
        if (m_cmdList && m_cmdList->item(m_currentCmdRow)) {
            m_cmdList->item(m_currentCmdRow)->setText(m_commands[m_currentCmdRow].name);
        }
    }
    m_currentCmdRow = row;
    if (row >= 0 && row < m_commands.size() && m_cmdNameEdit) {
        m_cmdNameEdit->setText(m_commands[row].name);
        m_cmdDescEdit->setText(m_commands[row].description);
        m_cmdScriptEdit->setPlainText(m_commands[row].script);
    }
}

void ThemeManagerWindow::onCommandSelected(int row) { syncCommandEditorFromRow(row); }

void ThemeManagerWindow::onAddCommand() {
    syncCommandEditorFromRow(m_currentCmdRow);
    TerminalCommandDef d;
    d.name = QStringLiteral("mycmd") + QString::number(m_commands.size() + 1);
    d.description = QStringLiteral("Custom Splashy terminal command");
    d.script = QStringLiteral("#!/usr/bin/env bash\n# splashy-managed-cmd\necho \"Hello from Wired!\"\n");
    m_commands.append(d);
    m_cmdList->addItem(d.name);
    m_cmdList->setCurrentRow(m_commands.size() - 1);
}

void ThemeManagerWindow::onDeleteCommand() {
    const int row = m_cmdList->currentRow();
    if (row < 0 || row >= m_commands.size()) return;
    const QString name = m_commands[row].name;
    const QString binPath = QDir::homePath() + QStringLiteral("/.local/bin/") + name;
    QFile f(binPath);
    if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
        const QString head = QString::fromUtf8(f.read(512));
        f.close();
        if (head.contains(QStringLiteral("splashy-managed-cmd"))) {
            QFile::remove(binPath);
        }
    }
    m_commands.removeAt(row);
    m_currentCmdRow = -1;
    delete m_cmdList->takeItem(row);
    if (!m_commands.isEmpty()) m_cmdList->setCurrentRow(qMin(row, m_commands.size() - 1));
    saveCommandsToDisk();
}

void ThemeManagerWindow::onResetWiredPreset() {
    syncCommandEditorFromRow(m_currentCmdRow);
    int idx = -1;
    for (int i = 0; i < m_commands.size(); ++i) {
        if (m_commands[i].name == QStringLiteral("wired")) { idx = i; break; }
    }
    TerminalCommandDef wired{
        QStringLiteral("wired"),
        QStringLiteral("Serial Experiments Lain / Splashy theme-colored fastfetch banner"),
        defaultWiredScript()
    };
    if (idx >= 0) {
        m_commands[idx] = wired;
        m_currentCmdRow = -1;
        m_cmdList->setCurrentRow(idx);
    } else {
        m_commands.prepend(wired);
        m_currentCmdRow = -1;
        m_cmdList->insertItem(0, wired.name);
        m_cmdList->setCurrentRow(0);
    }
}

void ThemeManagerWindow::saveCommandsToDisk() {
    syncCommandEditorFromRow(m_currentCmdRow);
    const QString cfgDir = QStandardPaths::writableLocation(QStandardPaths::ConfigLocation) + QStringLiteral("/splashy");
    const QString binDir = QDir::homePath() + QStringLiteral("/.local/bin");
    QDir().mkpath(cfgDir);
    QDir().mkpath(binDir);

    static const QRegularExpression safeName(QStringLiteral("^[a-zA-Z0-9._-]+$"));
    QJsonArray arr;
    for (const auto &c : m_commands) {
        if (!safeName.match(c.name).hasMatch()) continue;
        QJsonObject o;
        o[QStringLiteral("name")] = c.name;
        o[QStringLiteral("description")] = c.description;
        o[QStringLiteral("script")] = c.script;
        arr.append(o);

        const QString target = binDir + QStringLiteral("/") + c.name;
        if (QFile::exists(target)) {
            QFile chk(target);
            if (chk.open(QIODevice::ReadOnly | QIODevice::Text)) {
                const QString head = QString::fromUtf8(chk.read(512));
                if (!head.contains(QStringLiteral("splashy-managed-cmd"))) continue;
            }
        }
        QString script = c.script;
        if (!script.contains(QStringLiteral("splashy-managed-cmd"))) {
            const int nl = script.indexOf('\n');
            if (script.startsWith(QStringLiteral("#!")) && nl > 0) {
                script.insert(nl + 1, QStringLiteral("# splashy-managed-cmd\n"));
            } else {
                script.prepend(QStringLiteral("#!/usr/bin/env bash\n# splashy-managed-cmd\n"));
            }
        }
        QSaveFile sf(target);
        if (sf.open(QIODevice::WriteOnly | QIODevice::Text)) {
            sf.write(script.toUtf8());
            sf.commit();
            QFile::setPermissions(target,
                QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner |
                QFileDevice::ReadGroup | QFileDevice::ExeGroup |
                QFileDevice::ReadOther | QFileDevice::ExeOther);
        }
    }

    QSaveFile cf(cfgDir + QStringLiteral("/commands.json"));
    if (cf.open(QIODevice::WriteOnly | QIODevice::Text)) {
        cf.write(QJsonDocument(arr).toJson(QJsonDocument::Indented));
        cf.commit();
    }
}

void ThemeManagerWindow::onSaveCommands() {
    saveCommandsToDisk();
    m_statusLabel->setText(trKey(QStringLiteral("tm_cmd_saved_status"), QStringLiteral("Custom terminal commands installed to ~/.local/bin/!")));
}

void ThemeManagerWindow::onTestCommand() {
    saveCommandsToDisk();
    if (m_currentCmdRow < 0 || m_currentCmdRow >= m_commands.size()) return;
    const QString target = QDir::homePath() + QStringLiteral("/.local/bin/") + m_commands[m_currentCmdRow].name;
    QString term = QStringLiteral("alacritty");
    for (const QString &cand : {QStringLiteral("alacritty"), QStringLiteral("konsole"), QStringLiteral("kitty"), QStringLiteral("xterm")}) {
        if (!QStandardPaths::findExecutable(cand).isEmpty()) { term = cand; break; }
    }
    QProcess::startDetached(term, {QStringLiteral("-e"), QStringLiteral("bash"), QStringLiteral("-ic"),
                                   QStringLiteral("'") + target + QStringLiteral("'; echo ''; read -n 1 -s -r -p 'Press any key...'")});
}
