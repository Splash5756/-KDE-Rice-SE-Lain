#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <vector>

struct SplashyDesktopApp {
    QString name;
    QString genericName;
    QString exec;
    QString icon;
    QString keywords;
    bool terminal = false;
};

class SplashyQuickRun : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.splashy.QuickRun")

    Q_PROPERTY(QString terminalCommand READ terminalCommand WRITE setTerminalCommand NOTIFY configChanged)
    Q_PROPERTY(QString lastOutput READ lastOutput NOTIFY lastOutputChanged)
    Q_PROPERTY(bool widgetFocusable READ widgetFocusable WRITE setWidgetFocusable NOTIFY focusBridgeChanged)
    Q_PROPERTY(bool krunnerDisabled READ krunnerDisabled NOTIFY shortcutStateChanged)

public:
    explicit SplashyQuickRun(QObject *parent = nullptr);
    ~SplashyQuickRun() override;

    QString terminalCommand() const { return m_terminalCommand; }
    QString lastOutput() const { return m_lastOutput; }
    bool widgetFocusable() const { return m_widgetFocusable; }
    bool krunnerDisabled() const;

    void setTerminalCommand(const QString &cmd);
    void setWidgetFocusable(bool v);

    Q_INVOKABLE void reindexApps();
    Q_INVOKABLE QVariantList search(const QString &query, int maxResults = 6) const;
    Q_INVOKABLE bool execute(const QString &rawInput);
    Q_INVOKABLE bool executeEntry(const QVariantMap &entry);
    Q_INVOKABLE bool executeInTerminal(const QString &rawInput);

    // KRunner management & global shortcut setup (Meta+Space -> splashy-runner --smart)
    Q_INVOKABLE bool setKRunnerDisabled(bool disable);
    Q_INVOKABLE bool bindGlobalShortcut(const QString &shortcut = QStringLiteral("Meta+Space"));
    Q_INVOKABLE void openRunnerApp(bool smart = false);

public slots:
    // Called over session D-Bus by splashy-runner --smart
    Q_SCRIPTABLE bool tryFocusWidget();

signals:
    void configChanged();
    void lastOutputChanged();
    void focusBridgeChanged();
    void shortcutStateChanged();
    void focusRequested();

private:
    void registerDbusBridge();
    QString detectTerminal() const;
    bool launchInTerminal(const QString &shellCmd) const;
    bool launchDetachedExec(const QString &execStr) const;
    bool tryEvalMath(const QString &expr, QString &resultOut) const;

    std::vector<SplashyDesktopApp> m_apps;
    QString m_terminalCommand;
    QString m_lastOutput;
    bool m_widgetFocusable = false;
    bool m_dbusRegistered = false;
};
