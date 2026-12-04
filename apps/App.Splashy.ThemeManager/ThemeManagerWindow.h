#pragma once

#include <QComboBox>
#include <QCheckBox>
#include <QDoubleSpinBox>
#include <QFontComboBox>
#include <QFrame>
#include <QLabel>
#include <QLineEdit>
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

private:
    void buildUi();
    void syncUiFromEngine();
    QString generateXmlFromVisuals() const;
    void updatePreview();
    void setColorButton(QPushButton *btn, const QString &hex);

    SplashyThemeEngine m_engine;
    bool m_updatingUi = false;

    QTabWidget *m_tabs = nullptr;
    QComboBox *m_presetCombo = nullptr;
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

    // Raw XML/HTML editor
    QPlainTextEdit *m_xmlEditor = nullptr;

    // Preview widget
    QFrame *m_previewBox = nullptr;
    QLabel *m_previewTitle = nullptr;
    QLabel *m_previewBody = nullptr;
    QLabel *m_previewFooter = nullptr;
    QLabel *m_statusLabel = nullptr;
};
