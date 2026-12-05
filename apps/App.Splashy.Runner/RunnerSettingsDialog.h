#pragma once

#include <QCheckBox>
#include <QDialog>
#include <QLabel>
#include <QLineEdit>
#include <QSpinBox>
#include <QTableWidget>

#include "RunnerConfig.h"
#include "../../core/SplashyQuickRun.h"
#include "../../core/SplashyThemeEngine.h"

class RunnerSettingsDialog : public QDialog {
    Q_OBJECT

public:
    explicit RunnerSettingsDialog(SplashyThemeEngine &theme, SplashyQuickRun &quickRun, RunnerConfig &cfg, QWidget *parent = nullptr);

signals:
    void configSaved();
    void historyCleared();

private slots:
    void onSave();
    void onAddShortcut();
    void onDelShortcut();
    void onResetShortcuts();

private:
    void populateShortcutTable(const QList<RunnerWebShortcut> &list);
    void applyThemeStyling();

    SplashyThemeEngine &m_theme;
    SplashyQuickRun &m_quickRun;
    RunnerConfig &m_cfg;

    QSpinBox *m_widthSpin = nullptr;
    QSpinBox *m_maxResSpin = nullptr;
    QSpinBox *m_vposSpin = nullptr;
    QCheckBox *m_showFreqCheck = nullptr;
    QCheckBox *m_preferWidgetCheck = nullptr;
    QLineEdit *m_termEdit = nullptr;
    QLineEdit *m_shortcutEdit = nullptr;
    QCheckBox *m_disableKrunnerCheck = nullptr;
    QLabel *m_statusLbl = nullptr;

    QTableWidget *m_kwTable = nullptr;

    QCheckBox *m_fuzzyCheck = nullptr;
    QCheckBox *m_webCheck = nullptr;
    QCheckBox *m_filesCheck = nullptr;
    QCheckBox *m_calcCheck = nullptr;
    QCheckBox *m_powerCheck = nullptr;
};
