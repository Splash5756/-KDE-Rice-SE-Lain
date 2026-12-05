#pragma once

#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMap>
#include <QToolButton>
#include <QVariantList>
#include <QWidget>

#include "RunnerConfig.h"
#include "../../core/SplashyQuickRun.h"
#include "../../core/SplashyThemeEngine.h"

class RunnerWindow : public QWidget {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.splashy.Runner")

public:
    explicit RunnerWindow(QWidget *parent = nullptr);

    void showCentered();
    void openSettings();

public slots:
    Q_SCRIPTABLE void toggle();
    Q_SCRIPTABLE void showSettingsDialog();

protected:
    void paintEvent(QPaintEvent *event) override;
    bool eventFilter(QObject *obj, QEvent *event) override;
    void changeEvent(QEvent *event) override;

private slots:
    void onQueryChanged(const QString &text);
    void onThemeChanged();
    void activateCurrent(bool forceTerminal = false);

private:
    void applyThemeStyling();
    void rebuildResults(const QString &query);
    void appendFileBrowserResults(const QString &rawPath);
    void appendFrequentResults();
    void updateWindowHeight();
    void recordLaunch(const QString &key);
    static int fuzzyScore(const QString &query, const QString &text);

    SplashyThemeEngine m_theme;
    SplashyQuickRun m_quickRun;
    RunnerConfig m_cfg;
    QMap<QString, int> m_history;
    bool m_settingsOpen = false;

    QLabel *m_promptLabel = nullptr;
    QLineEdit *m_input = nullptr;
    QLabel *m_modeBadge = nullptr;
    QToolButton *m_settingsBtn = nullptr;
    QListWidget *m_list = nullptr;
    QLabel *m_footerLeft = nullptr;
    QLabel *m_footerRight = nullptr;

    QVariantList m_currentEntries;
};
