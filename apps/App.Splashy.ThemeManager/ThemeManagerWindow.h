#pragma once

#include <QCheckBox>
#include <QComboBox>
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
#include <QStackedWidget>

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
    void onWidgetOverrideSelected(int idx);
    void onWidgetOverrideEdited();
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

    struct WidgetOverrideDef {
        QString title;
        QString footer;
        QString frameStyle; // "", "box", "brackets", "none"
        QString promptPrefix;
    };

    void buildUi();
    void applyStudioStyle();
    void runHelperScript(const QString &scriptName, const QStringList &args, const QString &okMsg);
    void loadCommands();
    void saveCommandsToDisk();
    void syncCommandEditorFromRow(int row);
    static QString defaultWiredScript();
    void syncUiFromEngine();
    void loadWidgetOverridesFromXml(const QString &xml);
    QString generateXmlFromVisuals() const;
    void updatePreview();
    void setColorButton(QPushButton *btn, const QString &hex);
    QString trKey(const QString &key, const QString &fallback = QString()) const;
    void rebuildLocalizedUi();

    SplashyThemeEngine m_engine;
    bool m_updatingUi = false;

    // Navigation
    QListWidget *m_sidebar = nullptr;
    QStackedWidget *m_pages = nullptr;
    QLabel *m_pageTitle = nullptr;
    QLabel *m_pageSub = nullptr;
    QStringList m_pageTitles;
    QStringList m_pageSubs;

    QComboBox *m_presetCombo = nullptr;
    QComboBox *m_langCombo = nullptr;
    QLineEdit *m_themeNameEdit = nullptr;

    // 1. Palette & Typography
    QMap<QString, QPushButton *> m_colorButtons;
    QMap<QString, QString> m_colorValues;
    QLineEdit *m_rampEdit = nullptr;
    QFontComboBox *m_monoFontCombo = nullptr;
    QFontComboBox *m_serifFontCombo = nullptr;
    QSpinBox *m_baseFontSpin = nullptr;
    QSpinBox *m_titleFontSpin = nullptr;
    QSpinBox *m_clockFontSpin = nullptr;

    // 2. Widgets, Frame, Charts & Per-Widget Overrides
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

    QComboBox *m_widgetIdCombo = nullptr;
    QLineEdit *m_widgetTitleEdit = nullptr;
    QLineEdit *m_widgetFooterEdit = nullptr;
    QComboBox *m_widgetFrameCombo = nullptr;
    QLineEdit *m_widgetPromptEdit = nullptr;
    QMap<QString, WidgetOverrideDef> m_widgetOverrides;

    // 3. Panels & Workspaces
    QMap<QString, QPushButton *> m_panelColorButtons;
    QMap<QString, QString> m_panelColorValues;
    QDoubleSpinBox *m_panelOpacitySpin = nullptr;
    QSpinBox *m_panelBorderWidthSpin = nullptr;
    QSpinBox *m_panelRadiusSpin = nullptr;
    QDoubleSpinBox *m_panelGlossSpin = nullptr;
    QSpinBox *m_panelPadXSpin = nullptr;
    QSpinBox *m_panelPadYSpin = nullptr;
    QCheckBox *m_wsShowBoxCheck = nullptr;
    QSpinBox *m_wsUnderlineWSpin = nullptr;

    // 4. Hover & Previews
    QDoubleSpinBox *m_hoverOpacitySpin = nullptr;
    QSpinBox *m_hoverRadiusSpin = nullptr;
    QSpinBox *m_hoverOpenDelaySpin = nullptr;
    QSpinBox *m_hoverCloseDelaySpin = nullptr;
    QSpinBox *m_previewWidthSpin = nullptr;
    QSpinBox *m_previewStepPeekSpin = nullptr;
    QSpinBox *m_previewMaxStepsSpin = nullptr;

    // 5. Window Frame (KWin Aero-Wired & GTK CSD)
    QSpinBox *m_decoRadiusSpin = nullptr;
    QSpinBox *m_decoTitleHSpin = nullptr;
    QDoubleSpinBox *m_decoActiveOpSpin = nullptr;
    QDoubleSpinBox *m_decoInactiveOpSpin = nullptr;
    QSpinBox *m_decoSideBorderSpin = nullptr;
    QSpinBox *m_decoBottomBorderSpin = nullptr;

    // 6. Runner + 7. Terminal & Wired colors (shared extra color map)
    QMap<QString, QPushButton *> m_extraColorButtons;
    QMap<QString, QString> m_extraColorValues;
    QDoubleSpinBox *m_runnerOpacitySpin = nullptr;
    QDoubleSpinBox *m_runnerGlossSpin = nullptr;
    QSpinBox *m_runnerRadiusSpin = nullptr;
    QSpinBox *m_runnerBorderWSpin = nullptr;
    QLineEdit *m_runnerPromptEdit = nullptr;

    QDoubleSpinBox *m_termOpacitySpin = nullptr;
    QCheckBox *m_termBlurCheck = nullptr;

    // 8. App & System Theme Live Sync toggles
    QCheckBox *m_syncGtkCheck = nullptr;
    QCheckBox *m_syncTerminalCheck = nullptr;
    QCheckBox *m_syncVscodeCheck = nullptr;
    QCheckBox *m_syncZenCheck = nullptr;
    QCheckBox *m_syncWindowDecoCheck = nullptr;
    QCheckBox *m_syncIconsCheck = nullptr;

    // 9. Terminal Commands
    QList<TerminalCommandDef> m_commands;
    int m_currentCmdRow = -1;
    QListWidget *m_cmdList = nullptr;
    QLineEdit *m_cmdNameEdit = nullptr;
    QLineEdit *m_cmdDescEdit = nullptr;
    QPlainTextEdit *m_cmdScriptEdit = nullptr;

    // 10. Raw XML Editor
    QPlainTextEdit *m_xmlEditor = nullptr;

    // Live Preview & Status
    QFrame *m_previewBox = nullptr;
    QLabel *m_previewTitle = nullptr;
    QLabel *m_previewBody = nullptr;
    QLabel *m_previewFooter = nullptr;
    QLabel *m_statusLabel = nullptr;
};
