#pragma once

#include <QComboBox>
#include <QCheckBox>
#include <QDoubleSpinBox>
#include <QFontComboBox>
#include <QFrame>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMainWindow>
#include <QMap>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTabWidget>

#include "../../core/SplashyThemeEngine.h"

class ThemeManagerWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit ThemeManagerWindow(QWidget *parent = nullptr);

private slots:
    void onApplyClicked();
    void onImportXml();
    void onExportXml();
    void onPresetChanged(int idx);
    void onVisualChanged();
    void onXmlTextApply();
    void onCommandSelected(int row);
    void onAddCommand();
    void onDeleteCommand();
    void onResetWiredPreset();
    void onTestCommand();
    void onSaveCommands();

private:
    struct TerminalCommandDef {
        QString name;
        QString description;
        QString script;
    };

    void buildUi();
    void loadCommands();
    void saveCommandsToDisk();
    void syncCommandEditorFromRow(int row);
    static QString defaultWiredScript();
    void syncUiFromEngine();
    QString generateXmlFromVisuals() const;
    void updatePreview();
    void setColorButton(QPushButton *btn, const QString &hex);
    QString trKey(const QString &key, const QString &fallback = QString()) const;
    void rebuildLocalizedUi();

    SplashyThemeEngine m_engine;
    bool m_updatingUi = false;

    QTabWidget *m_tabs = nullptr;
    QComboBox *m_presetCombo = nullptr;
    QComboBox *m_langCombo = nullptr;
    QLineEdit *m_themeNameEdit = nullptr;

    // Color buttons keyed by palette key
    QMap<QString, QPushButton *> m_colorButtons;
    QMap<QString, QString> m_colorValues;
    QLineEdit *m_rampEdit = nullptr;

    // Typography
    QFontComboBox *m_monoFontCombo = nullptr;
    QFontComboBox *m_serifFontCombo = nullptr;
    QSpinBox *m_baseFontSpin = nullptr;
    QSpinBox *m_titleFontSpin = nullptr;
    QSpinBox *m_clockFontSpin = nullptr;

    // Frame & Charts
    QComboBox *m_frameStyleCombo = nullptr;
    QSpinBox *m_borderWidthSpin = nullptr;
    QCheckBox *m_cornerAccentCheck = nullptr;
    QSpinBox *m_cornerThicknessSpin = nullptr;
    QSpinBox *m_cornerLengthSpin = nullptr;
    QComboBox *m_overflowModeCombo = nullptr;
    QSpinBox *m_cornerRadiusSpin = nullptr;
    QSpinBox *m_paddingSpin = nullptr;
    QDoubleSpinBox *m_bgOpacitySpin = nullptr;
    QCheckBox *m_showTitleCheck = nullptr;
    QCheckBox *m_showFooterCheck = nullptr;
    QLineEdit *m_titleTplEdit = nullptr;
    QLineEdit *m_footerTplEdit = nullptr;

    QComboBox *m_barStyleCombo = nullptr;
    QSpinBox *m_barHeightSpin = nullptr;
    QSpinBox *m_barSegmentsSpin = nullptr;
    QDoubleSpinBox *m_lineWidthSpin = nullptr;
    QCheckBox *m_fillAreaCheck = nullptr;
    QDoubleSpinBox *m_pieRatioSpin = nullptr;
    QCheckBox *m_showGridCheck = nullptr;

    // Panel / Island styling (independent from desktop borders, Aero-ready!)
    QMap<QString, QPushButton *> m_panelColorButtons;
    QMap<QString, QString> m_panelColorValues;
    QDoubleSpinBox *m_panelOpacitySpin = nullptr;
    QSpinBox *m_panelBorderWidthSpin = nullptr;
    QSpinBox *m_panelRadiusSpin = nullptr;
    QDoubleSpinBox *m_panelGlossSpin = nullptr;
    QSpinBox *m_panelPadXSpin = nullptr;
    QSpinBox *m_panelPadYSpin = nullptr;

    // Apps & Extras styling (Runner, Workspaces, 'wired' CLI)
    QMap<QString, QPushButton *> m_extraColorButtons;
    QMap<QString, QString> m_extraColorValues;
    QDoubleSpinBox *m_runnerOpacitySpin = nullptr;
    QSpinBox *m_runnerRadiusSpin = nullptr;
    QSpinBox *m_runnerBorderWSpin = nullptr;
    QLineEdit *m_runnerPromptEdit = nullptr;
    QCheckBox *m_wsShowBoxCheck = nullptr;
    QSpinBox *m_wsUnderlineWSpin = nullptr;

    // Raw XML/HTML editor
    QPlainTextEdit *m_xmlEditor = nullptr;

    // Terminal Commands tab (e.g. "wired")
    QList<TerminalCommandDef> m_commands;
    int m_currentCmdRow = -1;
    QListWidget *m_cmdList = nullptr;
    QLineEdit *m_cmdNameEdit = nullptr;
    QLineEdit *m_cmdDescEdit = nullptr;
    QPlainTextEdit *m_cmdScriptEdit = nullptr;

    // Preview widget
    QFrame *m_previewBox = nullptr;
    QLabel *m_previewTitle = nullptr;
    QLabel *m_previewBody = nullptr;
    QLabel *m_previewFooter = nullptr;
    QLabel *m_statusLabel = nullptr;
};
