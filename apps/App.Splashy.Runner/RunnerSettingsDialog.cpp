#include "RunnerSettingsDialog.h"

#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QPushButton>
#include <QTabWidget>
#include <QVBoxLayout>

RunnerSettingsDialog::RunnerSettingsDialog(SplashyThemeEngine &theme, SplashyQuickRun &quickRun, RunnerConfig &cfg, QWidget *parent)
    : QDialog(parent), m_theme(theme), m_quickRun(quickRun), m_cfg(cfg) {
    setWindowTitle(m_theme.t(QStringLiteral("runner_settings_title"), QStringLiteral("Splashy Runner — Settings")));
    resize(660, 480);

    auto *rootLay = new QVBoxLayout(this);
    rootLay->setContentsMargins(12, 12, 12, 12);
    rootLay->setSpacing(10);

    auto *tabs = new QTabWidget(this);

    // --- Tab 1: General & Shortcuts ---
    auto *genTab = new QWidget();
    auto *genForm = new QFormLayout(genTab);
    genForm->setSpacing(9);

    m_widthSpin = new QSpinBox();
    m_widthSpin->setRange(480, 960);
    m_widthSpin->setSingleStep(20);
    m_widthSpin->setValue(m_cfg.windowWidth);

    m_maxResSpin = new QSpinBox();
    m_maxResSpin->setRange(4, 14);
    m_maxResSpin->setValue(m_cfg.maxResults);

    m_vposSpin = new QSpinBox();
    m_vposSpin->setRange(5, 45);
    m_vposSpin->setValue(m_cfg.verticalPosPct);

    m_showFreqCheck = new QCheckBox(m_theme.t(QStringLiteral("runner_show_freq"), QStringLiteral("Show frequent apps when search is empty")));
    m_showFreqCheck->setChecked(m_cfg.showFrequentOnEmpty);

    m_preferWidgetCheck = new QCheckBox(m_theme.t(QStringLiteral("runner_prefer_widget"), QStringLiteral("Focus desktop QuickRun widget first when unobscured (--smart)")));
    m_preferWidgetCheck->setChecked(m_cfg.preferDesktopWidget);

    m_termEdit = new QLineEdit(m_cfg.terminalCommand);
    m_termEdit->setPlaceholderText(m_theme.t(QStringLiteral("cfg_qr_terminal_ph"), QStringLiteral("Empty = Auto (konsole/kitty/alacritty)")));

    auto *scRow = new QHBoxLayout();
    m_shortcutEdit = new QLineEdit(m_cfg.globalShortcut);
    m_shortcutEdit->setPlaceholderText(QStringLiteral("Meta+Space"));
    auto *scBtn = new QPushButton(m_theme.t(QStringLiteral("runner_shortcut_apply"), QStringLiteral("Apply Shortcut")));
    connect(scBtn, &QPushButton::clicked, this, [this]() {
        m_quickRun.bindGlobalShortcut(m_shortcutEdit->text().trimmed());
        m_statusLbl->setText(m_theme.t(QStringLiteral("cfg_qr_status_bound"), QStringLiteral("Shortcut bound!")));
    });
    scRow->addWidget(m_shortcutEdit, 1);
    scRow->addWidget(scBtn);

    m_disableKrunnerCheck = new QCheckBox(m_theme.t(QStringLiteral("cfg_qr_disable_krunner"), QStringLiteral("Disable KDE KRunner completely (frees Alt+Space / Meta+Space)")));
    m_disableKrunnerCheck->setChecked(m_quickRun.krunnerDisabled());
    connect(m_disableKrunnerCheck, &QCheckBox::toggled, this, [this](bool on) {
        m_quickRun.setKRunnerDisabled(on);
        m_statusLbl->setText(on
            ? m_theme.t(QStringLiteral("cfg_qr_status_disabled"), QStringLiteral("KRunner disabled!"))
            : m_theme.t(QStringLiteral("cfg_qr_status_enabled"), QStringLiteral("KRunner restored.")));
    });

    genForm->addRow(m_theme.t(QStringLiteral("runner_width"), QStringLiteral("Window Width (px):")), m_widthSpin);
    genForm->addRow(m_theme.t(QStringLiteral("runner_max_results"), QStringLiteral("Max Visible Results:")), m_maxResSpin);
    genForm->addRow(m_theme.t(QStringLiteral("runner_vpos"), QStringLiteral("Vertical Position (% from top):")), m_vposSpin);
    genForm->addRow(m_theme.t(QStringLiteral("cfg_qr_terminal"), QStringLiteral("Terminal Emulator:")), m_termEdit);
    genForm->addRow(m_theme.t(QStringLiteral("runner_shortcut_lbl"), QStringLiteral("Global Shortcut:")), scRow);
    genForm->addRow(QString(), m_showFreqCheck);
    genForm->addRow(QString(), m_preferWidgetCheck);
    genForm->addRow(QString(), m_disableKrunnerCheck);
    tabs->addTab(genTab, m_theme.t(QStringLiteral("runner_tab_general"), QStringLiteral("General & Shortcuts")));

    // --- Tab 2: Ulauncher Web Shortcuts ---
    auto *kwTab = new QWidget();
    auto *kwLay = new QVBoxLayout(kwTab);
    m_kwTable = new QTableWidget(0, 3, kwTab);
    m_kwTable->setHorizontalHeaderLabels({
        m_theme.t(QStringLiteral("runner_kw_col"), QStringLiteral("Keyword")),
        m_theme.t(QStringLiteral("runner_name_col"), QStringLiteral("Name")),
        m_theme.t(QStringLiteral("runner_url_col"), QStringLiteral("URL Template (%s = query)"))
    });
    m_kwTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    m_kwTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    m_kwTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    m_kwTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    populateShortcutTable(m_cfg.webShortcuts);
    kwLay->addWidget(m_kwTable, 1);

    auto *kwBtns = new QHBoxLayout();
    auto *addBtn = new QPushButton(m_theme.t(QStringLiteral("runner_kw_add"), QStringLiteral("Add Keyword")));
    auto *delBtn = new QPushButton(m_theme.t(QStringLiteral("runner_kw_del"), QStringLiteral("Remove Selected")));
    auto *rstBtn = new QPushButton(m_theme.t(QStringLiteral("runner_kw_reset"), QStringLiteral("Reset Defaults")));
    connect(addBtn, &QPushButton::clicked, this, &RunnerSettingsDialog::onAddShortcut);
    connect(delBtn, &QPushButton::clicked, this, &RunnerSettingsDialog::onDelShortcut);
    connect(rstBtn, &QPushButton::clicked, this, &RunnerSettingsDialog::onResetShortcuts);
    kwBtns->addWidget(addBtn);
    kwBtns->addWidget(delBtn);
    kwBtns->addStretch();
    kwBtns->addWidget(rstBtn);
    kwLay->addLayout(kwBtns);
    tabs->addTab(kwTab, m_theme.t(QStringLiteral("runner_tab_shortcuts"), QStringLiteral("Web Shortcuts (Keywords)")));

    // --- Tab 3: Ulauncher Features & History ---
    auto *featTab = new QWidget();
    auto *featLay = new QVBoxLayout(featTab);
    featLay->setSpacing(10);
    m_fuzzyCheck = new QCheckBox(m_theme.t(QStringLiteral("runner_feat_fuzzy"), QStringLiteral("Fuzzy subsequence matching (e.g. 'vsc' → Visual Studio Code)")));
    m_fuzzyCheck->setChecked(m_cfg.enableFuzzy);
    m_webCheck = new QCheckBox(m_theme.t(QStringLiteral("runner_feat_web"), QStringLiteral("Web search keyword shortcuts (g, ddg, yt, gh, wiki, aw...)")));
    m_webCheck->setChecked(m_cfg.enableWebShortcuts);
    m_filesCheck = new QCheckBox(m_theme.t(QStringLiteral("runner_feat_files"), QStringLiteral("File & folder browser ('~/' or '/' with Tab autocomplete)")));
    m_filesCheck->setChecked(m_cfg.enableFileBrowser);
    m_calcCheck = new QCheckBox(m_theme.t(QStringLiteral("runner_feat_calc"), QStringLiteral("Live math calculator (Enter copies result to clipboard)")));
    m_calcCheck->setChecked(m_cfg.enableCalculator);
    m_powerCheck = new QCheckBox(m_theme.t(QStringLiteral("runner_feat_power"), QStringLiteral("Quick system actions (lock, sleep, reboot, shutdown, edit mode, theme)")));
    m_powerCheck->setChecked(m_cfg.enableSystemActions);

    auto *clrHistBtn = new QPushButton(m_theme.t(QStringLiteral("runner_clear_hist"), QStringLiteral("Clear Launch Frequency History")));
    connect(clrHistBtn, &QPushButton::clicked, this, [this]() {
        RunnerConfig::saveHistory({});
        emit historyCleared();
        m_statusLbl->setText(m_theme.t(QStringLiteral("runner_hist_cleared"), QStringLiteral("Launch history cleared!")));
    });

    featLay->addWidget(m_fuzzyCheck);
    featLay->addWidget(m_webCheck);
    featLay->addWidget(m_filesCheck);
    featLay->addWidget(m_calcCheck);
    featLay->addWidget(m_powerCheck);
    featLay->addSpacing(12);
    featLay->addWidget(clrHistBtn);
    featLay->addStretch();
    tabs->addTab(featTab, m_theme.t(QStringLiteral("runner_tab_features"), QStringLiteral("Features & History")));

    rootLay->addWidget(tabs, 1);

    // Bottom buttons
    auto *botRow = new QHBoxLayout();
    m_statusLbl = new QLabel(this);
    auto *cancelBtn = new QPushButton(m_theme.t(QStringLiteral("runner_btn_cancel"), QStringLiteral("Cancel")), this);
    auto *saveBtn = new QPushButton(m_theme.t(QStringLiteral("runner_btn_save"), QStringLiteral("Save & Apply")), this);
    saveBtn->setDefault(true);
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
    connect(saveBtn, &QPushButton::clicked, this, &RunnerSettingsDialog::onSave);
    botRow->addWidget(m_statusLbl, 1);
    botRow->addWidget(cancelBtn);
    botRow->addWidget(saveBtn);
    rootLay->addLayout(botRow);

    connect(&m_theme, &SplashyThemeEngine::themeChanged, this, &RunnerSettingsDialog::applyThemeStyling);
    applyThemeStyling();
}

void RunnerSettingsDialog::applyThemeStyling() {
    const QColor bg = m_theme.runnerBgBottom();
    const QColor surf = m_theme.runnerBg();
    const QColor brd = m_theme.runnerBorderColor();
    const QColor txt = m_theme.text();
    const QColor acc = m_theme.runnerAccent();
    const QColor hov = m_theme.panelHover();
    const QColor act = m_theme.panelActive();
    setStyleSheet(QStringLiteral(
        "QDialog { background: %1; color: %4; }"
        "QTabWidget::pane { background: %2; border: 1px solid %3; border-radius: 6px; padding: 6px; }"
        "QTabBar::tab { background: %1; color: %4; padding: 6px 12px; border: 1px solid %3; border-bottom: none; border-top-left-radius: 5px; border-top-right-radius: 5px; margin-right: 2px; }"
        "QTabBar::tab:selected { background: %7; color: %5; font-weight: bold; }"
        "QLabel, QCheckBox { color: %4; }"
        "QLineEdit, QSpinBox, QTableWidget { background: %1; color: %4; border: 1px solid %3; border-radius: 5px; padding: 4px 6px; selection-background-color: %7; }"
        "QHeaderView::section { background: %2; color: %5; border: 1px solid %3; padding: 4px 6px; }"
        "QPushButton { background: %6; color: %4; border: 1px solid %3; border-radius: 6px; padding: 5px 12px; }"
        "QPushButton:hover { background: %7; color: %5; }")
        .arg(bg.name(), surf.name(), brd.name(), txt.name(), acc.name(), hov.name(), act.name()));
}

void RunnerSettingsDialog::populateShortcutTable(const QList<RunnerWebShortcut> &list) {
    m_kwTable->setRowCount(0);
    for (const auto &s : list) {
        const int r = m_kwTable->rowCount();
        m_kwTable->insertRow(r);
        m_kwTable->setItem(r, 0, new QTableWidgetItem(s.keyword));
        m_kwTable->setItem(r, 1, new QTableWidgetItem(s.name));
        m_kwTable->setItem(r, 2, new QTableWidgetItem(s.urlTemplate));
    }
}

void RunnerSettingsDialog::onAddShortcut() {
    const int r = m_kwTable->rowCount();
    m_kwTable->insertRow(r);
    m_kwTable->setItem(r, 0, new QTableWidgetItem(QStringLiteral("kw")));
    m_kwTable->setItem(r, 1, new QTableWidgetItem(QStringLiteral("Custom Search")));
    m_kwTable->setItem(r, 2, new QTableWidgetItem(QStringLiteral("https://example.com/search?q=%s")));
    m_kwTable->setCurrentCell(r, 0);
}

void RunnerSettingsDialog::onDelShortcut() {
    const int r = m_kwTable->currentRow();
    if (r >= 0) m_kwTable->removeRow(r);
}

void RunnerSettingsDialog::onResetShortcuts() {
    populateShortcutTable(RunnerConfig::defaultWebShortcuts());
}

void RunnerSettingsDialog::onSave() {
    m_cfg.windowWidth = m_widthSpin->value();
    m_cfg.maxResults = m_maxResSpin->value();
    m_cfg.verticalPosPct = m_vposSpin->value();
    m_cfg.showFrequentOnEmpty = m_showFreqCheck->isChecked();
    m_cfg.preferDesktopWidget = m_preferWidgetCheck->isChecked();
    m_cfg.terminalCommand = m_termEdit->text().trimmed();
    m_cfg.globalShortcut = m_shortcutEdit->text().trimmed().isEmpty() ? QStringLiteral("Meta+Space") : m_shortcutEdit->text().trimmed();

    m_cfg.enableFuzzy = m_fuzzyCheck->isChecked();
    m_cfg.enableWebShortcuts = m_webCheck->isChecked();
    m_cfg.enableFileBrowser = m_filesCheck->isChecked();
    m_cfg.enableCalculator = m_calcCheck->isChecked();
    m_cfg.enableSystemActions = m_powerCheck->isChecked();

    QList<RunnerWebShortcut> kws;
    for (int r = 0; r < m_kwTable->rowCount(); ++r) {
        const QString kw = m_kwTable->item(r, 0) ? m_kwTable->item(r, 0)->text().trimmed() : QString();
        const QString nm = m_kwTable->item(r, 1) ? m_kwTable->item(r, 1)->text().trimmed() : kw;
        const QString ur = m_kwTable->item(r, 2) ? m_kwTable->item(r, 2)->text().trimmed() : QString();
        if (!kw.isEmpty() && !ur.isEmpty()) kws.append({kw, nm, ur});
    }
    m_cfg.webShortcuts = kws;
    m_cfg.save();
    m_quickRun.setTerminalCommand(m_cfg.terminalCommand);

    emit configSaved();
    accept();
}
