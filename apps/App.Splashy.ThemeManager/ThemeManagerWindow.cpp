#include "ThemeManagerWindow.h"

#include <QColorDialog>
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

ThemeManagerWindow::ThemeManagerWindow(QWidget *parent)
    : QMainWindow(parent) {
    resize(920, 700);
    loadCommands();
    buildUi();
    syncUiFromEngine();
    updatePreview();
}

QString ThemeManagerWindow::trKey(const QString &key, const QString &fallback) const {
    return m_engine.t(key, fallback);
}

void ThemeManagerWindow::rebuildLocalizedUi() {
    const int curTab = m_tabs ? m_tabs->currentIndex() : 0;
    m_colorButtons.clear();
    m_panelColorButtons.clear();
    m_extraColorButtons.clear();
    buildUi();
    syncUiFromEngine();
    if (m_tabs && curTab >= 0 && curTab < m_tabs->count()) {
        m_tabs->setCurrentIndex(curTab);
    }
    updatePreview();
}

void ThemeManagerWindow::buildUi() {
    setWindowTitle(trKey(QStringLiteral("tm_window_title"), QStringLiteral("App.Splashy.ThemeManager — Splashy Theme Manager")));

    auto *central = new QWidget(this);
    auto *rootLay = new QVBoxLayout(central);
    rootLay->setContentsMargins(12, 12, 12, 12);
    rootLay->setSpacing(10);

    // Top bar: presets + language selector + import/export
    auto *topRow = new QHBoxLayout();
    topRow->addWidget(new QLabel(trKey(QStringLiteral("tm_preset_label"), QStringLiteral("Preset Theme:")), this));
    m_presetCombo = new QComboBox(this);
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

    auto *importBtn = new QPushButton(trKey(QStringLiteral("tm_btn_import"), QStringLiteral("Import XML / HTML...")), this);
    connect(importBtn, &QPushButton::clicked, this, &ThemeManagerWindow::onImportXml);
    topRow->addWidget(importBtn);

    auto *exportBtn = new QPushButton(trKey(QStringLiteral("tm_btn_export"), QStringLiteral("Export XML / HTML...")), this);
    connect(exportBtn, &QPushButton::clicked, this, &ThemeManagerWindow::onExportXml);
    topRow->addWidget(exportBtn);
    rootLay->addLayout(topRow);

    // Main Tabs
    m_tabs = new QTabWidget(this);

    // --- Tab 1: Palette & Typography ---
    auto *palScroll = new QScrollArea(this);
    palScroll->setWidgetResizable(true);
    auto *palContainer = new QWidget();
    auto *palVBox = new QVBoxLayout(palContainer);

    auto *nameRow = new QHBoxLayout();
    nameRow->addWidget(new QLabel(trKey(QStringLiteral("tm_theme_name"), QStringLiteral("Theme Name:"))));
    m_themeNameEdit = new QLineEdit();
    connect(m_themeNameEdit, &QLineEdit::textEdited, this, &ThemeManagerWindow::onVisualChanged);
    nameRow->addWidget(m_themeNameEdit);
    palVBox->addLayout(nameRow);

    auto *colorGroup = new QGroupBox(trKey(QStringLiteral("tm_group_palette"), QStringLiteral("Color Palette")));
    auto *colorGrid = new QGridLayout(colorGroup);
    const QList<QPair<QString, QString>> colorDefs = {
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
    };

    for (int i = 0; i < colorDefs.size(); ++i) {
        const QString key = colorDefs[i].first;
        const QString lbl = colorDefs[i].second;
        int row = i / 3;
        int col = (i % 3) * 2;
        colorGrid->addWidget(new QLabel(lbl + QStringLiteral(":")), row, col);
        auto *btn = new QPushButton();
        btn->setMinimumWidth(100);
        connect(btn, &QPushButton::clicked, this, [this, key, btn]() {
            QColor cur(m_colorValues.value(key, QStringLiteral("#ffffff")));
            QColor picked = QColorDialog::getColor(cur, this, trKey(QStringLiteral("tm_pick_color"), QStringLiteral("Pick Color: ")) + key);
            if (picked.isValid()) {
                m_colorValues[key] = picked.name();
                setColorButton(btn, picked.name());
                onVisualChanged();
            }
        });
        m_colorButtons.insert(key, btn);
        colorGrid->addWidget(btn, row, col + 1);
    }
    palVBox->addWidget(colorGroup);

    auto *rampRow = new QHBoxLayout();
    rampRow->addWidget(new QLabel(trKey(QStringLiteral("tm_ramp_label"), QStringLiteral("Palette Ramp (comma-separated):"))));
    m_rampEdit = new QLineEdit();
    connect(m_rampEdit, &QLineEdit::textEdited, this, &ThemeManagerWindow::onVisualChanged);
    rampRow->addWidget(m_rampEdit);
    palVBox->addLayout(rampRow);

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
    palVBox->addWidget(typoGroup);
    palVBox->addStretch();
    palScroll->setWidget(palContainer);
    m_tabs->addTab(palScroll, trKey(QStringLiteral("tm_tab_palette"), QStringLiteral("Palette & Typography")));

    // --- Tab 2: Frame & Charts ---
    auto *fcScroll = new QScrollArea(this);
    fcScroll->setWidgetResizable(true);
    auto *fcContainer = new QWidget();
    auto *fcVBox = new QVBoxLayout(fcContainer);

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
    frameForm->addRow(trKey(QStringLiteral("tm_panel_border_w"), QStringLiteral("Border Width:")), m_borderWidthSpin);
    frameForm->addRow(QString(), m_cornerAccentCheck);
    frameForm->addRow(trKey(QStringLiteral("tm_corner_thick"), QStringLiteral("Corner Thickness (px):")), m_cornerThicknessSpin);
    frameForm->addRow(trKey(QStringLiteral("tm_corner_len"), QStringLiteral("Corner Length (px):")), m_cornerLengthSpin);
    frameForm->addRow(trKey(QStringLiteral("tm_overflow_mode"), QStringLiteral("Overflow / Sizing Mode:")), m_overflowModeCombo);
    frameForm->addRow(trKey(QStringLiteral("tm_panel_radius"), QStringLiteral("Corner Radius (px):")), m_cornerRadiusSpin);
    frameForm->addRow(trKey(QStringLiteral("tm_padding"), QStringLiteral("Padding (px):")), m_paddingSpin);
    frameForm->addRow(trKey(QStringLiteral("tm_bg_opacity"), QStringLiteral("Background Opacity:")), m_bgOpacitySpin);
    frameForm->addRow(QString(), m_showTitleCheck);
    frameForm->addRow(QString(), m_showFooterCheck);
    frameForm->addRow(trKey(QStringLiteral("tm_title_tpl"), QStringLiteral("Title HTML Template:")), m_titleTplEdit);
    frameForm->addRow(trKey(QStringLiteral("tm_footer_tpl"), QStringLiteral("Footer HTML Template:")), m_footerTplEdit);
    fcVBox->addWidget(frameGroup);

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
    fcVBox->addWidget(chartGroup);
    fcVBox->addStretch();
    fcScroll->setWidget(fcContainer);
    m_tabs->addTab(fcScroll, trKey(QStringLiteral("tm_tab_frame"), QStringLiteral("Frame & Charts")));

    // --- Tab 3: Panel / Island Styling (Lain / Aero ready) ---
    auto *panScroll = new QScrollArea(this);
    panScroll->setWidgetResizable(true);
    auto *panContainer = new QWidget();
    auto *panVBox = new QVBoxLayout(panContainer);

    auto *panColorGroup = new QGroupBox(trKey(QStringLiteral("tm_group_panel_colors"), QStringLiteral("Split Floating Panel Colors (Independent of Desktop Frames)")));
    auto *panColorGrid = new QGridLayout(panColorGroup);
    const QList<QPair<QString, QString>> panelColorDefs = {
        {QStringLiteral("panelBg"),             trKey(QStringLiteral("col_panelBg"), QStringLiteral("Top Background"))},
        {QStringLiteral("panelBgBottom"),       trKey(QStringLiteral("col_panelBgBottom"), QStringLiteral("Bottom Background (Gradient)"))},
        {QStringLiteral("panelHover"),          trKey(QStringLiteral("col_panelHover"), QStringLiteral("Hover"))},
        {QStringLiteral("panelActive"),         trKey(QStringLiteral("col_panelActive"), QStringLiteral("Active Item"))},
        {QStringLiteral("panelBorderColor"),    trKey(QStringLiteral("col_panelBorderColor"), QStringLiteral("Panel Border Color"))},
        {QStringLiteral("panelSeparatorColor"), trKey(QStringLiteral("col_panelSeparatorColor"), QStringLiteral("Separator Line"))}
    };
    for (int i = 0; i < panelColorDefs.size(); ++i) {
        const QString key = panelColorDefs[i].first;
        const QString lbl = panelColorDefs[i].second;
        int row = i / 2;
        int col = (i % 2) * 2;
        panColorGrid->addWidget(new QLabel(lbl + QStringLiteral(":")), row, col);
        auto *btn = new QPushButton();
        btn->setMinimumWidth(100);
        connect(btn, &QPushButton::clicked, this, [this, key, btn]() {
            QColor cur(m_panelColorValues.value(key, QStringLiteral("#171321")));
            QColor picked = QColorDialog::getColor(cur, this, trKey(QStringLiteral("tm_pick_panel_color"), QStringLiteral("Pick Panel Color: ")) + key);
            if (picked.isValid()) {
                m_panelColorValues[key] = picked.name();
                setColorButton(btn, picked.name());
                onVisualChanged();
            }
        });
        m_panelColorButtons.insert(key, btn);
        panColorGrid->addWidget(btn, row, col + 1);
    }
    panVBox->addWidget(panColorGroup);

    auto *panShapeGroup = new QGroupBox(trKey(QStringLiteral("tm_group_panel_shape"), QStringLiteral("Panel Shape & Glass / Aero Gloss")));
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
    panForm->addRow(trKey(QStringLiteral("tm_panel_gloss"), QStringLiteral("Glass / Aero Gloss (0 = Matte, 0.35 = Aero):")), m_panelGlossSpin);
    panForm->addRow(trKey(QStringLiteral("tm_panel_pad_x"), QStringLiteral("Horizontal Padding (px):")), m_panelPadXSpin);
    panForm->addRow(trKey(QStringLiteral("tm_panel_pad_y"), QStringLiteral("Vertical Padding (px):")), m_panelPadYSpin);
    panVBox->addWidget(panShapeGroup);
    panVBox->addStretch();
    panScroll->setWidget(panContainer);
    m_tabs->addTab(panScroll, trKey(QStringLiteral("tm_tab_panels"), QStringLiteral("Panels & Aero")));

    // --- Tab 4: Apps & Extras (Splashy Runner, Workspaces, 'wired' CLI) ---
    auto *extScroll = new QScrollArea(this);
    extScroll->setWidgetResizable(true);
    auto *extContainer = new QWidget();
    auto *extVBox = new QVBoxLayout(extContainer);

    auto addExtraColorGrid = [&](QGroupBox *grp, const QList<QPair<QString, QString>> &defs, const QString &fallback) {
        auto *grid = new QGridLayout(grp);
        for (int i = 0; i < defs.size(); ++i) {
            const QString key = defs[i].first;
            const QString lbl = defs[i].second;
            int row = i / 2;
            int col = (i % 2) * 2;
            grid->addWidget(new QLabel(lbl + QStringLiteral(":")), row, col);
            auto *btn = new QPushButton();
            btn->setMinimumWidth(100);
            connect(btn, &QPushButton::clicked, this, [this, key, btn, fallback]() {
                QColor cur(m_extraColorValues.value(key, fallback));
                QColor picked = QColorDialog::getColor(cur, this, trKey(QStringLiteral("tm_pick_color"), QStringLiteral("Pick Color: ")) + key);
                if (picked.isValid()) {
                    m_extraColorValues[key] = picked.name();
                    setColorButton(btn, picked.name());
                    onVisualChanged();
                }
            });
            m_extraColorButtons.insert(key, btn);
            grid->addWidget(btn, row, col + 1);
        }
        return grid;
    };

    // 4a. Splashy Runner theme
    auto *runGroup = new QGroupBox(trKey(QStringLiteral("tm_group_runner"), QStringLiteral("Splashy Runner (App.Splashy.Runner — Meta+Space)")));
    auto *runVBox = new QVBoxLayout(runGroup);
    auto *runColHolder = new QGroupBox(trKey(QStringLiteral("tm_group_colors"), QStringLiteral("Colors")));
    addExtraColorGrid(runColHolder, {
        {QStringLiteral("runnerBg"),          trKey(QStringLiteral("col_panelBg"), QStringLiteral("Top Background"))},
        {QStringLiteral("runnerBgBottom"),    trKey(QStringLiteral("col_panelBgBottom"), QStringLiteral("Bottom Background (Gradient)"))},
        {QStringLiteral("runnerBorderColor"), trKey(QStringLiteral("col_border"), QStringLiteral("Border"))},
        {QStringLiteral("runnerAccent"),      trKey(QStringLiteral("col_accent"), QStringLiteral("Accent"))}
    }, QStringLiteral("#231934"));
    runVBox->addWidget(runColHolder);

    auto *runForm = new QFormLayout();
    m_runnerOpacitySpin = new QDoubleSpinBox(); m_runnerOpacitySpin->setRange(0.25, 1.0); m_runnerOpacitySpin->setSingleStep(0.05);
    m_runnerRadiusSpin = new QSpinBox(); m_runnerRadiusSpin->setRange(0, 32);
    m_runnerBorderWSpin = new QSpinBox(); m_runnerBorderWSpin->setRange(0, 6);
    m_runnerPromptEdit = new QLineEdit();
    connect(m_runnerOpacitySpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &ThemeManagerWindow::onVisualChanged);
    connect(m_runnerRadiusSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &ThemeManagerWindow::onVisualChanged);
    connect(m_runnerBorderWSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &ThemeManagerWindow::onVisualChanged);
    connect(m_runnerPromptEdit, &QLineEdit::textEdited, this, &ThemeManagerWindow::onVisualChanged);
    runForm->addRow(trKey(QStringLiteral("tm_runner_opacity"), QStringLiteral("Window Opacity:")), m_runnerOpacitySpin);
    runForm->addRow(trKey(QStringLiteral("tm_panel_radius"), QStringLiteral("Corner Radius (px):")), m_runnerRadiusSpin);
    runForm->addRow(trKey(QStringLiteral("tm_border_width"), QStringLiteral("Border Width (px):")), m_runnerBorderWSpin);
    runForm->addRow(trKey(QStringLiteral("tm_runner_prompt"), QStringLiteral("Prompt Prefix:")), m_runnerPromptEdit);
    auto *openRunnerCfgBtn = new QPushButton(trKey(QStringLiteral("tm_open_runner_settings"), QStringLiteral("Open Splashy Runner Settings (Shortcuts & Keywords)...")));
    connect(openRunnerCfgBtn, &QPushButton::clicked, this, []() {
        const QString bin = QDir::homePath() + QStringLiteral("/.local/bin/splashy-runner");
        QProcess::startDetached(QFile::exists(bin) ? bin : QStringLiteral("splashy-runner"), {QStringLiteral("--settings")});
    });
    runForm->addRow(QString(), openRunnerCfgBtn);
    runVBox->addLayout(runForm);
    extVBox->addWidget(runGroup);

    // 4b. Workspaces applet theme
    auto *wsGroup = new QGroupBox(trKey(QStringLiteral("tm_group_workspaces"), QStringLiteral("Workspaces Applet (Panel.Splashy.Workspaces)")));
    auto *wsVBox = new QVBoxLayout(wsGroup);
    auto *wsColHolder = new QGroupBox(trKey(QStringLiteral("tm_group_colors"), QStringLiteral("Colors")));
    addExtraColorGrid(wsColHolder, {
        {QStringLiteral("wsActiveColor"),    trKey(QStringLiteral("col_ws_active"), QStringLiteral("Active Desktop"))},
        {QStringLiteral("wsInactiveColor"),  trKey(QStringLiteral("col_ws_inactive"), QStringLiteral("Inactive Desktops"))},
        {QStringLiteral("wsUnderlineColor"), trKey(QStringLiteral("col_ws_underline"), QStringLiteral("Active Underline"))}
    }, QStringLiteral("#ffffff"));
    wsVBox->addWidget(wsColHolder);

    auto *wsForm = new QFormLayout();
    m_wsShowBoxCheck = new QCheckBox(trKey(QStringLiteral("tm_ws_show_box"), QStringLiteral("Draw background box around active workspace")));
    m_wsUnderlineWSpin = new QSpinBox(); m_wsUnderlineWSpin->setRange(4, 28);
    connect(m_wsShowBoxCheck, &QCheckBox::toggled, this, &ThemeManagerWindow::onVisualChanged);
    connect(m_wsUnderlineWSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &ThemeManagerWindow::onVisualChanged);
    wsForm->addRow(QString(), m_wsShowBoxCheck);
    wsForm->addRow(trKey(QStringLiteral("tm_ws_underline_w"), QStringLiteral("Active Underline Width (px):")), m_wsUnderlineWSpin);
    wsVBox->addLayout(wsForm);
    extVBox->addWidget(wsGroup);

    // 4c. 'wired' terminal fetch colors
    auto *wiredGroup = new QGroupBox(trKey(QStringLiteral("tm_group_wired"), QStringLiteral("'wired' Terminal Fetch Colors (~/.local/bin/wired)")));
    addExtraColorGrid(wiredGroup, {
        {QStringLiteral("wiredGradTop"), trKey(QStringLiteral("col_wired_top"), QStringLiteral("Logo Gradient Top"))},
        {QStringLiteral("wiredGradMid"), trKey(QStringLiteral("col_wired_mid"), QStringLiteral("Logo Gradient Mid"))},
        {QStringLiteral("wiredGradBot"), trKey(QStringLiteral("col_wired_bot"), QStringLiteral("Logo Gradient Bottom"))},
        {QStringLiteral("wiredHaloHi"),  trKey(QStringLiteral("col_wired_halo_hi"), QStringLiteral("Aura Highlight"))},
        {QStringLiteral("wiredHaloLo"),  trKey(QStringLiteral("col_wired_halo_lo"), QStringLiteral("Aura Shadow"))},
        {QStringLiteral("wiredAccent"),  trKey(QStringLiteral("col_wired_accent"), QStringLiteral("Accent / URI Highlight"))}
    }, QStringLiteral("#f88eb2"));
    extVBox->addWidget(wiredGroup);

    extVBox->addStretch();
    extScroll->setWidget(extContainer);
    m_tabs->addTab(extScroll, trKey(QStringLiteral("tm_tab_extras"), QStringLiteral("Runner & Extras")));

    // --- Tab 4: XML / HTML Source Editor ---
    auto *xmlTab = new QWidget();
    auto *xmlLay = new QVBoxLayout(xmlTab);
    auto *xmlHint = new QLabel(trKey(QStringLiteral("tm_xml_hint"), QStringLiteral("Edit all frame, header, background, language, and per-widget HTML/XML templates directly here:")));
    xmlHint->setWordWrap(true);
    xmlLay->addWidget(xmlHint);
    m_xmlEditor = new QPlainTextEdit();
    m_xmlEditor->setFont(QFont(QStringLiteral("DejaVu Sans Mono"), 10));
    xmlLay->addWidget(m_xmlEditor, 1);
    auto *parseBtn = new QPushButton(trKey(QStringLiteral("tm_btn_parse_xml"), QStringLiteral("Apply XML/HTML to Preview")));
    connect(parseBtn, &QPushButton::clicked, this, &ThemeManagerWindow::onXmlTextApply);
    xmlLay->addWidget(parseBtn);
    m_tabs->addTab(xmlTab, trKey(QStringLiteral("tm_tab_xml"), QStringLiteral("XML / HTML Source")));

    // --- Tab 5: Custom Terminal Commands (e.g. "wired") ---
    auto *cmdTab = new QWidget();
    auto *cmdLay = new QVBoxLayout(cmdTab);
    auto *cmdHint = new QLabel(trKey(QStringLiteral("tm_cmd_hint"),
        QStringLiteral("Create custom CLI commands installed to ~/.local/bin/ (e.g. 'wired' — a theme-colored fastfetch-style system banner). Safe marker prevents overwriting system binaries.")));
    cmdHint->setWordWrap(true);
    cmdLay->addWidget(cmdHint);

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
    auto *addCmdBtn = new QPushButton(trKey(QStringLiteral("tm_cmd_add"), QStringLiteral("New Command")));
    auto *delCmdBtn = new QPushButton(trKey(QStringLiteral("tm_cmd_del"), QStringLiteral("Delete")));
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
    auto *saveCmdBtn = new QPushButton(trKey(QStringLiteral("tm_cmd_save"), QStringLiteral("Save & Install Commands (~/.local/bin)")));
    connect(testCmdBtn, &QPushButton::clicked, this, &ThemeManagerWindow::onTestCommand);
    connect(saveCmdBtn, &QPushButton::clicked, this, &ThemeManagerWindow::onSaveCommands);
    cmdActRow->addWidget(testCmdBtn);
    cmdActRow->addWidget(saveCmdBtn, 1);
    rightLay->addLayout(cmdActRow);
    cmdSplit->addWidget(rightPanel);
    cmdSplit->setStretchFactor(1, 3);

    cmdLay->addWidget(cmdSplit, 1);
    m_tabs->addTab(cmdTab, trKey(QStringLiteral("tm_tab_commands"), QStringLiteral("Terminal Commands")));

    if (!m_commands.isEmpty()) {
        m_cmdList->setCurrentRow(0);
    }

    rootLay->addWidget(m_tabs, 1);

    // Live preview strip
    m_previewBox = new QFrame(this);
    m_previewBox->setMinimumHeight(96);
    auto *pLay = new QVBoxLayout(m_previewBox);
    m_previewTitle = new QLabel();
    m_previewTitle->setTextFormat(Qt::RichText);
    m_previewBody = new QLabel();
    m_previewBody->setTextFormat(Qt::RichText);
    m_previewFooter = new QLabel();
    m_previewFooter->setTextFormat(Qt::RichText);
    m_previewFooter->setAlignment(Qt::AlignRight);
    pLay->addWidget(m_previewTitle);
    pLay->addWidget(m_previewBody);
    pLay->addWidget(m_previewFooter);
    rootLay->addWidget(m_previewBox);

    // Bottom action bar
    auto *botRow = new QHBoxLayout();
    m_statusLabel = new QLabel(trKey(QStringLiteral("tm_status_active"), QStringLiteral("Active file: ")) + SplashyThemeEngine::defaultThemePath());
    botRow->addWidget(m_statusLabel, 1);

    auto *applyBtn = new QPushButton(trKey(QStringLiteral("tm_btn_apply"), QStringLiteral("Apply to All Widgets & Save")), this);
    applyBtn->setMinimumHeight(34);
    connect(applyBtn, &QPushButton::clicked, this, &ThemeManagerWindow::onApplyClicked);
    botRow->addWidget(applyBtn);
    rootLay->addLayout(botRow);

    setCentralWidget(central);
}

void ThemeManagerWindow::setColorButton(QPushButton *btn, const QString &hex) {
    QColor c(hex);
    const QString fg = c.lightness() > 130 ? QStringLiteral("#000000") : QStringLiteral("#ffffff");
    btn->setText(hex);
    btn->setStyleSheet(QStringLiteral("background-color: %1; color: %2; border: 1px solid #666; padding: 4px;").arg(hex, fg));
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

    m_xmlEditor->setPlainText(m_engine.rawXml());
    m_updatingUi = false;
}

QString ThemeManagerWindow::generateXmlFromVisuals() const {
    // Preserve existing <widgets> block from raw XML if present!
    QString widgetsSection;
    QDomDocument oldDoc;
    if (oldDoc.setContent(m_xmlEditor->toPlainText())) {
        QDomElement wEl = oldDoc.documentElement().firstChildElement(QStringLiteral("widgets"));
        if (!wEl.isNull()) {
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
    out << "  <panel background=\"" << m_panelColorValues.value(QStringLiteral("panelBg"), QStringLiteral("#171321"))
        << "\" backgroundBottom=\"" << m_panelColorValues.value(QStringLiteral("panelBgBottom"), QStringLiteral("#110d19"))
        << "\" backgroundOpacity=\"" << QString::number(m_panelOpacitySpin->value(), 'f', 2)
        << "\" hoverColor=\"" << m_panelColorValues.value(QStringLiteral("panelHover"), QStringLiteral("#2a2238"))
        << "\" activeColor=\"" << m_panelColorValues.value(QStringLiteral("panelActive"), QStringLiteral("#4c445b"))
        << "\" borderColor=\"" << m_panelColorValues.value(QStringLiteral("panelBorderColor"), QStringLiteral("#685e77"))
        << "\" borderWidth=\"" << m_panelBorderWidthSpin->value()
        << "\" cornerRadius=\"" << m_panelRadiusSpin->value()
        << "\" glossOpacity=\"" << QString::number(m_panelGlossSpin->value(), 'f', 2)
        << "\" paddingX=\"" << m_panelPadXSpin->value()
        << "\" paddingY=\"" << m_panelPadYSpin->value()
        << "\" separatorColor=\"" << m_panelColorValues.value(QStringLiteral("panelSeparatorColor"), QStringLiteral("#372f44")) << "\"/>\n";
    out << "  <runner background=\"" << m_extraColorValues.value(QStringLiteral("runnerBg"), QStringLiteral("#231934"))
        << "\" backgroundBottom=\"" << m_extraColorValues.value(QStringLiteral("runnerBgBottom"), QStringLiteral("#150f22"))
        << "\" borderColor=\"" << m_extraColorValues.value(QStringLiteral("runnerBorderColor"), QStringLiteral("#857b96"))
        << "\" accent=\"" << m_extraColorValues.value(QStringLiteral("runnerAccent"), QStringLiteral("#dad2e7"))
        << "\" backgroundOpacity=\"" << QString::number(m_runnerOpacitySpin->value(), 'f', 2)
        << "\" cornerRadius=\"" << m_runnerRadiusSpin->value()
        << "\" borderWidth=\"" << m_runnerBorderWSpin->value()
        << "\" prompt=\"" << m_runnerPromptEdit->text().toHtmlEscaped() << "\"/>\n";
    out << "  <workspaces activeColor=\"" << m_extraColorValues.value(QStringLiteral("wsActiveColor"), QStringLiteral("#ffffff"))
        << "\" inactiveColor=\"" << m_extraColorValues.value(QStringLiteral("wsInactiveColor"), QStringLiteral("#8a829c"))
        << "\" underlineColor=\"" << m_extraColorValues.value(QStringLiteral("wsUnderlineColor"), QStringLiteral("#ffffff"))
        << "\" showBox=\"" << (m_wsShowBoxCheck->isChecked() ? "true" : "false")
        << "\" underlineWidth=\"" << m_wsUnderlineWSpin->value() << "\"/>\n";
    out << "  <wired gradTop=\"" << m_extraColorValues.value(QStringLiteral("wiredGradTop"), QStringLiteral("#f88eb2"))
        << "\" gradMid=\"" << m_extraColorValues.value(QStringLiteral("wiredGradMid"), QStringLiteral("#dc6ca2"))
        << "\" gradBot=\"" << m_extraColorValues.value(QStringLiteral("wiredGradBot"), QStringLiteral("#a672ee"))
        << "\" haloHi=\"" << m_extraColorValues.value(QStringLiteral("wiredHaloHi"), QStringLiteral("#924e7c"))
        << "\" haloLo=\"" << m_extraColorValues.value(QStringLiteral("wiredHaloLo"), QStringLiteral("#56345c"))
        << "\" accent=\"" << m_extraColorValues.value(QStringLiteral("wiredAccent"), QStringLiteral("#7ee0f6")) << "\"/>\n";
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
    const QString bg = m_engine.background().name();
    const QString bd = m_engine.frameStyle() == QStringLiteral("none") ? QStringLiteral("transparent") : m_engine.border().name();
    m_previewBox->setStyleSheet(QStringLiteral(
        "QFrame { background-color: %1; border: %2px solid %3; border-radius: %4px; padding: %5px; }")
        .arg(bg).arg(m_engine.borderWidth()).arg(bd).arg(m_engine.cornerRadius()).arg(m_engine.padding()));

    QFont mf(m_engine.monoFont(), m_engine.baseFontSize());
    m_previewTitle->setFont(mf);
    m_previewBody->setFont(mf);
    m_previewFooter->setFont(mf);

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
    const QString xml = m_tabs->currentIndex() == 3 ? m_xmlEditor->toPlainText() : generateXmlFromVisuals();
    if (!m_engine.saveXmlToDefault(xml)) {
        QMessageBox::warning(this,
            trKey(QStringLiteral("tm_err_save_title"), QStringLiteral("Save Error")),
            trKey(QStringLiteral("tm_err_save_body"), QStringLiteral("Theme XML/HTML is invalid or could not be saved.")));
        return;
    }
    m_engine.syncSystemTheme();
    syncUiFromEngine();
    updatePreview();
    m_statusLabel->setText(trKey(QStringLiteral("tm_status_saved"), QStringLiteral("Saved, broadcast to widgets, and synced system theme + icons!")));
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

void ThemeManagerWindow::onCommandSelected(int row) {
    syncCommandEditorFromRow(row);
}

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
    // Remove ~/.local/bin/<name> ONLY if marked splashy-managed-cmd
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
        // Refuse to overwrite non-splashy binaries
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
