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
#include <QMessageBox>
#include <QScrollArea>
#include <QStandardPaths>
#include <QVBoxLayout>

ThemeManagerWindow::ThemeManagerWindow(QWidget *parent)
    : QMainWindow(parent) {
    setWindowTitle(QStringLiteral("App.Splashy.ThemeManager — Splashy Tema Yöneticisi"));
    resize(880, 680);
    buildUi();
    syncUiFromEngine();
    updatePreview();
}

void ThemeManagerWindow::buildUi() {
    auto *central = new QWidget(this);
    auto *rootLay = new QVBoxLayout(central);
    rootLay->setContentsMargins(12, 12, 12, 12);
    rootLay->setSpacing(10);

    // Top bar: presets + import/export
    auto *topRow = new QHBoxLayout();
    topRow->addWidget(new QLabel(QStringLiteral("Hazır Tema:"), this));
    m_presetCombo = new QComboBox(this);
    m_presetCombo->addItem(QStringLiteral("Mevcut (~/.config/splashy/theme.xml)"), QString());
    const QString themesDir = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + QStringLiteral("/splashy/themes");
    QDir td(themesDir);
    if (td.exists()) {
        for (const QString &f : td.entryList({QStringLiteral("*.xml"), QStringLiteral("*.html")}, QDir::Files, QDir::Name)) {
            m_presetCombo->addItem(f, td.filePath(f));
        }
    }
    connect(m_presetCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &ThemeManagerWindow::onPresetChanged);
    topRow->addWidget(m_presetCombo, 1);

    auto *importBtn = new QPushButton(QStringLiteral("XML / HTML Yükle..."), this);
    connect(importBtn, &QPushButton::clicked, this, &ThemeManagerWindow::onImportXml);
    topRow->addWidget(importBtn);

    auto *exportBtn = new QPushButton(QStringLiteral("XML / HTML Dışa Aktar..."), this);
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
    nameRow->addWidget(new QLabel(QStringLiteral("Tema Adı:")));
    m_themeNameEdit = new QLineEdit();
    connect(m_themeNameEdit, &QLineEdit::textEdited, this, &ThemeManagerWindow::onVisualChanged);
    nameRow->addWidget(m_themeNameEdit);
    palVBox->addLayout(nameRow);

    auto *colorGroup = new QGroupBox(QStringLiteral("Renk Paleti"));
    auto *colorGrid = new QGridLayout(colorGroup);
    const QList<QPair<QString, QString>> colorDefs = {
        {QStringLiteral("background"), QStringLiteral("Arka Plan")},
        {QStringLiteral("surface"), QStringLiteral("Yüzey")},
        {QStringLiteral("border"), QStringLiteral("Çerçeve")},
        {QStringLiteral("borderStrong"), QStringLiteral("Güçlü Çerçeve")},
        {QStringLiteral("text"), QStringLiteral("Ana Metin")},
        {QStringLiteral("textSecondary"), QStringLiteral("İkincil Metin")},
        {QStringLiteral("muted"), QStringLiteral("Soluk / Başlık")},
        {QStringLiteral("accent"), QStringLiteral("Vurgu")},
        {QStringLiteral("barFill"), QStringLiteral("Bar Dolgu")},
        {QStringLiteral("barTrack"), QStringLiteral("Bar Zemin")},
        {QStringLiteral("chartLine"), QStringLiteral("Grafik Çizgi")},
        {QStringLiteral("chartFill"), QStringLiteral("Grafik Dolgu")},
        {QStringLiteral("chartGrid"), QStringLiteral("Grafik Izgara")},
        {QStringLiteral("warning"), QStringLiteral("Uyarı")},
        {QStringLiteral("critical"), QStringLiteral("Kritik")}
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
            QColor picked = QColorDialog::getColor(cur, this, QStringLiteral("Renk Seç: ") + key);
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
    rampRow->addWidget(new QLabel(QStringLiteral("Palet Şeridi (virgülle):")));
    m_rampEdit = new QLineEdit();
    connect(m_rampEdit, &QLineEdit::textEdited, this, &ThemeManagerWindow::onVisualChanged);
    rampRow->addWidget(m_rampEdit);
    palVBox->addLayout(rampRow);

    auto *typoGroup = new QGroupBox(QStringLiteral("Tipografi"));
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

    typoForm->addRow(QStringLiteral("Monospace Font:"), m_monoFontCombo);
    typoForm->addRow(QStringLiteral("Serif (Saat) Font:"), m_serifFontCombo);
    typoForm->addRow(QStringLiteral("Temel Font Boyutu:"), m_baseFontSpin);
    typoForm->addRow(QStringLiteral("Başlık Font Boyutu:"), m_titleFontSpin);
    typoForm->addRow(QStringLiteral("Saat Font Boyutu:"), m_clockFontSpin);
    palVBox->addWidget(typoGroup);
    palVBox->addStretch();
    palScroll->setWidget(palContainer);
    m_tabs->addTab(palScroll, QStringLiteral("Palet & Tipografi"));

    // --- Tab 2: Frame & Charts ---
    auto *fcScroll = new QScrollArea(this);
    fcScroll->setWidgetResizable(true);
    auto *fcContainer = new QWidget();
    auto *fcVBox = new QVBoxLayout(fcContainer);

    auto *frameGroup = new QGroupBox(QStringLiteral("Ortak Çerçeve, Başlık ve Arka Plan"));
    auto *frameForm = new QFormLayout(frameGroup);
    m_frameStyleCombo = new QComboBox();
    m_frameStyleCombo->addItems({QStringLiteral("box"), QStringLiteral("brackets"), QStringLiteral("none")});
    m_borderWidthSpin = new QSpinBox(); m_borderWidthSpin->setRange(0, 6);
    m_cornerAccentCheck = new QCheckBox(QStringLiteral("Köşeleri daha kalın ve açık vurgula"));
    m_cornerThicknessSpin = new QSpinBox(); m_cornerThicknessSpin->setRange(1, 8);
    m_cornerLengthSpin = new QSpinBox(); m_cornerLengthSpin->setRange(4, 48);
    m_overflowModeCombo = new QComboBox();
    m_overflowModeCombo->addItem(QStringLiteral("Çerçeveyi Genişlet (expand)"), QStringLiteral("expand"));
    m_overflowModeCombo->addItem(QStringLiteral("İçerde Tut / Aşağı Kaydır (wrap)"), QStringLiteral("wrap"));
    m_overflowModeCombo->addItem(QStringLiteral("Taşmaya İzin Ver (overflow)"), QStringLiteral("overflow"));
    m_cornerRadiusSpin = new QSpinBox(); m_cornerRadiusSpin->setRange(0, 24);
    m_paddingSpin = new QSpinBox(); m_paddingSpin->setRange(0, 40);
    m_bgOpacitySpin = new QDoubleSpinBox(); m_bgOpacitySpin->setRange(0.0, 1.0); m_bgOpacitySpin->setSingleStep(0.05);
    m_showTitleCheck = new QCheckBox(QStringLiteral("Üst başlığı göster"));
    m_showFooterCheck = new QCheckBox(QStringLiteral("Alt bilgiyi göster"));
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

    frameForm->addRow(QStringLiteral("Çerçeve Stili:"), m_frameStyleCombo);
    frameForm->addRow(QStringLiteral("Çerçeve Kalınlığı:"), m_borderWidthSpin);
    frameForm->addRow(QString(), m_cornerAccentCheck);
    frameForm->addRow(QStringLiteral("Köşe Kalınlığı (px):"), m_cornerThicknessSpin);
    frameForm->addRow(QStringLiteral("Köşe Uzunluğu (px):"), m_cornerLengthSpin);
    frameForm->addRow(QStringLiteral("Taşma / Boyut Modu:"), m_overflowModeCombo);
    frameForm->addRow(QStringLiteral("Köşe Yarıçapı:"), m_cornerRadiusSpin);
    frameForm->addRow(QStringLiteral("İç Boşluk (px):"), m_paddingSpin);
    frameForm->addRow(QStringLiteral("Arka Plan Opaklığı:"), m_bgOpacitySpin);
    frameForm->addRow(QString(), m_showTitleCheck);
    frameForm->addRow(QString(), m_showFooterCheck);
    frameForm->addRow(QStringLiteral("Başlık HTML Şablonu:"), m_titleTplEdit);
    frameForm->addRow(QStringLiteral("Alt Bilgi HTML Şablonu:"), m_footerTplEdit);
    fcVBox->addWidget(frameGroup);

    auto *chartGroup = new QGroupBox(QStringLiteral("Grafik, Bar ve Pasta Ayarları"));
    auto *chartForm = new QFormLayout(chartGroup);
    m_barStyleCombo = new QComboBox();
    m_barStyleCombo->addItems({QStringLiteral("line"), QStringLiteral("segmented"), QStringLiteral("ascii")});
    m_barHeightSpin = new QSpinBox(); m_barHeightSpin->setRange(2, 20);
    m_barSegmentsSpin = new QSpinBox(); m_barSegmentsSpin->setRange(4, 30);
    m_lineWidthSpin = new QDoubleSpinBox(); m_lineWidthSpin->setRange(0.5, 5.0); m_lineWidthSpin->setSingleStep(0.5);
    m_fillAreaCheck = new QCheckBox(QStringLiteral("Çizgi grafiğinde alt alanı doldur"));
    m_pieRatioSpin = new QDoubleSpinBox(); m_pieRatioSpin->setRange(0.0, 0.85); m_pieRatioSpin->setSingleStep(0.05);
    m_showGridCheck = new QCheckBox(QStringLiteral("Grafik ızgarasını göster"));

    connect(m_barStyleCombo, &QComboBox::currentTextChanged, this, &ThemeManagerWindow::onVisualChanged);
    connect(m_barHeightSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &ThemeManagerWindow::onVisualChanged);
    connect(m_barSegmentsSpin, QOverload<int>::of(&QSpinBox::valueChanged), this, &ThemeManagerWindow::onVisualChanged);
    connect(m_lineWidthSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &ThemeManagerWindow::onVisualChanged);
    connect(m_fillAreaCheck, &QCheckBox::toggled, this, &ThemeManagerWindow::onVisualChanged);
    connect(m_pieRatioSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &ThemeManagerWindow::onVisualChanged);
    connect(m_showGridCheck, &QCheckBox::toggled, this, &ThemeManagerWindow::onVisualChanged);

    chartForm->addRow(QStringLiteral("Bar Stili:"), m_barStyleCombo);
    chartForm->addRow(QStringLiteral("Bar Yüksekliği:"), m_barHeightSpin);
    chartForm->addRow(QStringLiteral("Bar Segment Sayısı:"), m_barSegmentsSpin);
    chartForm->addRow(QStringLiteral("Çizgi Kalınlığı:"), m_lineWidthSpin);
    chartForm->addRow(QString(), m_fillAreaCheck);
    chartForm->addRow(QStringLiteral("Pasta İç Oranı (0=Dolu):"), m_pieRatioSpin);
    chartForm->addRow(QString(), m_showGridCheck);
    fcVBox->addWidget(chartGroup);
    fcVBox->addStretch();
    fcScroll->setWidget(fcContainer);
    m_tabs->addTab(fcScroll, QStringLiteral("Çerçeve & Grafikler"));

    // --- Tab 2.5: Panel / Island Styling (Lain / Aero ready) ---
    auto *panScroll = new QScrollArea(this);
    panScroll->setWidgetResizable(true);
    auto *panContainer = new QWidget();
    auto *panVBox = new QVBoxLayout(panContainer);

    auto *panColorGroup = new QGroupBox(QStringLiteral("Parçalı Ada Panel Renkleri (Masaüstü Çerçevelerinden Bağımsız)"));
    auto *panColorGrid = new QGridLayout(panColorGroup);
    const QList<QPair<QString, QString>> panelColorDefs = {
        {QStringLiteral("panelBg"), QStringLiteral("Üst Arka Plan")},
        {QStringLiteral("panelBgBottom"), QStringLiteral("Alt Arka Plan (Gradyan)")},
        {QStringLiteral("panelHover"), QStringLiteral("Üzerine Gelme (Hover)")},
        {QStringLiteral("panelActive"), QStringLiteral("Aktif Öğe")},
        {QStringLiteral("panelBorderColor"), QStringLiteral("Panel Kenarlık Rengi")},
        {QStringLiteral("panelSeparatorColor"), QStringLiteral("Ayırıcı Çizgi")}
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
            QColor picked = QColorDialog::getColor(cur, this, QStringLiteral("Panel Rengi Seç: ") + key);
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

    auto *panShapeGroup = new QGroupBox(QStringLiteral("Panel Şekil & Cam/Aero Parlaklık"));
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

    panForm->addRow(QStringLiteral("Panel Opaklığı:"), m_panelOpacitySpin);
    panForm->addRow(QStringLiteral("Kenarlık Kalınlığı (0 = Kenarlıksız):"), m_panelBorderWidthSpin);
    panForm->addRow(QStringLiteral("Köşe Yumuşatma (px):"), m_panelRadiusSpin);
    panForm->addRow(QStringLiteral("Cam / Aero Parlaklık (0 = Mat, 0.35 = Aero):"), m_panelGlossSpin);
    panForm->addRow(QStringLiteral("Yatay İç Boşluk (px):"), m_panelPadXSpin);
    panForm->addRow(QStringLiteral("Dikey İç Boşluk (px):"), m_panelPadYSpin);
    panVBox->addWidget(panShapeGroup);
    panVBox->addStretch();
    panScroll->setWidget(panContainer);
    m_tabs->addTab(panScroll, QStringLiteral("Paneller & Aero"));

    // --- Tab 3: XML / HTML Source Editor ---
    auto *xmlTab = new QWidget();
    auto *xmlLay = new QVBoxLayout(xmlTab);
    auto *xmlHint = new QLabel(QStringLiteral("Tüm çerçeve, başlık, arka plan ve widget özel HTML/XML şablonlarını doğrudan buradan düzenleyebilirsin:"));
    xmlHint->setWordWrap(true);
    xmlLay->addWidget(xmlHint);
    m_xmlEditor = new QPlainTextEdit();
    m_xmlEditor->setFont(QFont(QStringLiteral("DejaVu Sans Mono"), 10));
    xmlLay->addWidget(m_xmlEditor, 1);
    auto *parseBtn = new QPushButton(QStringLiteral("XML/HTML'i Önizlemeye Yansıt"));
    connect(parseBtn, &QPushButton::clicked, this, &ThemeManagerWindow::onXmlTextApply);
    xmlLay->addWidget(parseBtn);
    m_tabs->addTab(xmlTab, QStringLiteral("XML / HTML Kaynağı"));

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
    m_statusLabel = new QLabel(QStringLiteral("Aktif dosya: ") + SplashyThemeEngine::defaultThemePath());
    botRow->addWidget(m_statusLabel, 1);

    auto *applyBtn = new QPushButton(QStringLiteral("Tüm Widget'lara Uygula ve Kaydet"), this);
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

    QString xml;
    QTextStream out(&xml);
    out << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
    out << "<splashy-theme name=\"" << m_themeNameEdit->text().toHtmlEscaped() << "\" id=\"custom\" version=\"1\">\n";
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
    if (!m_engine.loadXmlString(xml)) {
        QMessageBox::warning(this, QStringLiteral("XML/HTML Hatası"), QStringLiteral("XML/HTML sözdizimi geçersiz. Lütfen etiketleri kontrol et."));
        return;
    }
    syncUiFromEngine();
    updatePreview();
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
    const QString path = QFileDialog::getOpenFileName(this, QStringLiteral("XML/HTML Tema Yükle"), QDir::homePath(),
        QStringLiteral("Splashy Tema (*.xml *.html);;Tüm Dosyalar (*)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return;
    const QString xml = QString::fromUtf8(f.readAll());
    if (!m_engine.loadXmlString(xml)) {
        QMessageBox::warning(this, QStringLiteral("Geçersiz Dosya"), QStringLiteral("Seçilen XML/HTML dosyası ayrıştırılamadı."));
        return;
    }
    syncUiFromEngine();
    updatePreview();
}

void ThemeManagerWindow::onExportXml() {
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("XML/HTML Tema Dışa Aktar"),
        QDir::homePath() + QStringLiteral("/splashy-theme.xml"),
        QStringLiteral("Splashy XML (*.xml);;HTML Şablon (*.html)"));
    if (path.isEmpty()) return;
    QFile f(path);
    if (f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        f.write(m_xmlEditor->toPlainText().toUtf8());
        m_statusLabel->setText(QStringLiteral("Dışa aktarıldı: ") + path);
    }
}

void ThemeManagerWindow::onApplyClicked() {
    const QString xml = m_tabs->currentIndex() == 3 ? m_xmlEditor->toPlainText() : generateXmlFromVisuals();
    if (!m_engine.saveXmlToDefault(xml)) {
        QMessageBox::warning(this, QStringLiteral("Kayıt Hatası"), QStringLiteral("Tema XML/HTML geçersiz veya kaydedilemedi."));
        return;
    }
    m_engine.syncSystemTheme();
    syncUiFromEngine();
    updatePreview();
    m_statusLabel->setText(QStringLiteral("Kaydedildi, widget'lara yayınlandı ve sistem teması + ikonlar senkronize edildi!"));
}
