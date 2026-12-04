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

    Q_PROPERTY(QString terminalCommand READ terminalCommand WRITE setTerminalCommand NOTIFY configChanged)
    Q_PROPERTY(QString lastOutput READ lastOutput NOTIFY lastOutputChanged)

public:
    explicit SplashyQuickRun(QObject *parent = nullptr);

    QString terminalCommand() const { return m_terminalCommand; }
    QString lastOutput() const { return m_lastOutput; }

    void setTerminalCommand(const QString &cmd);

    Q_INVOKABLE void reindexApps();
    Q_INVOKABLE QVariantList search(const QString &query, int maxResults = 6) const;
    Q_INVOKABLE bool execute(const QString &rawInput);
    Q_INVOKABLE bool executeEntry(const QVariantMap &entry);

signals:
    void configChanged();
    void lastOutputChanged();

private:
    QString detectTerminal() const;
    bool launchInTerminal(const QString &shellCmd) const;
    bool launchDetachedExec(const QString &execStr) const;
    bool tryEvalMath(const QString &expr, QString &resultOut) const;

    std::vector<SplashyDesktopApp> m_apps;
    QString m_terminalCommand;
    QString m_lastOutput;
};
