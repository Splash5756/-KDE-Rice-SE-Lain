#pragma once

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QList>
#include <QMap>
#include <QSaveFile>
#include <QStandardPaths>
#include <QString>

struct RunnerWebShortcut {
    QString keyword;
    QString name;
    QString urlTemplate; // uses %s
};

struct RunnerConfig {
    int windowWidth = 660;
    int maxResults = 8;
    int verticalPosPct = 20;
    bool showFrequentOnEmpty = true;
    bool preferDesktopWidget = true;
    bool enableFuzzy = true;
    bool enableWebShortcuts = true;
    bool enableFileBrowser = true;
    bool enableCalculator = true;
    bool enableSystemActions = true;
    QString terminalCommand;
    QString globalShortcut = QStringLiteral("Meta+Space");
    QList<RunnerWebShortcut> webShortcuts;

    static QString configPath() {
        return QStandardPaths::writableLocation(QStandardPaths::ConfigLocation) + QStringLiteral("/splashy/runner.json");
    }

    static QString historyPath() {
        return QStandardPaths::writableLocation(QStandardPaths::ConfigLocation) + QStringLiteral("/splashy/runner_history.json");
    }

    static QList<RunnerWebShortcut> defaultWebShortcuts() {
        return {
            {QStringLiteral("g"),    QStringLiteral("Google"),           QStringLiteral("https://www.google.com/search?q=%s")},
            {QStringLiteral("ddg"),  QStringLiteral("DuckDuckGo"),       QStringLiteral("https://duckduckgo.com/?q=%s")},
            {QStringLiteral("yt"),   QStringLiteral("YouTube"),          QStringLiteral("https://www.youtube.com/results?search_query=%s")},
            {QStringLiteral("gh"),   QStringLiteral("GitHub"),           QStringLiteral("https://github.com/search?q=%s")},
            {QStringLiteral("wiki"), QStringLiteral("Wikipedia"),        QStringLiteral("https://en.wikipedia.org/wiki/Special:Search?search=%s")},
            {QStringLiteral("aw"),   QStringLiteral("Arch Wiki"),        QStringLiteral("https://wiki.archlinux.org/index.php?search=%s")},
            {QStringLiteral("tr"),   QStringLiteral("Google Translate"), QStringLiteral("https://translate.google.com/?sl=auto&tl=tr&text=%s")}
        };
    }

    void load() {
        webShortcuts = defaultWebShortcuts();
        QFile f(configPath());
        if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return;
        const QJsonObject o = QJsonDocument::fromJson(f.readAll()).object();
        if (o.isEmpty()) return;

        windowWidth = qBound(480, o.value(QStringLiteral("windowWidth")).toInt(660), 960);
        maxResults = qBound(4, o.value(QStringLiteral("maxResults")).toInt(8), 14);
        verticalPosPct = qBound(5, o.value(QStringLiteral("verticalPosPct")).toInt(20), 45);
        showFrequentOnEmpty = o.value(QStringLiteral("showFrequentOnEmpty")).toBool(true);
        preferDesktopWidget = o.value(QStringLiteral("preferDesktopWidget")).toBool(true);
        enableFuzzy = o.value(QStringLiteral("enableFuzzy")).toBool(true);
        enableWebShortcuts = o.value(QStringLiteral("enableWebShortcuts")).toBool(true);
        enableFileBrowser = o.value(QStringLiteral("enableFileBrowser")).toBool(true);
        enableCalculator = o.value(QStringLiteral("enableCalculator")).toBool(true);
        enableSystemActions = o.value(QStringLiteral("enableSystemActions")).toBool(true);
        terminalCommand = o.value(QStringLiteral("terminalCommand")).toString();
        const QString sc = o.value(QStringLiteral("globalShortcut")).toString().trimmed();
        if (!sc.isEmpty()) globalShortcut = sc;

        if (o.contains(QStringLiteral("webShortcuts")) && o.value(QStringLiteral("webShortcuts")).isArray()) {
            QList<RunnerWebShortcut> loaded;
            for (const QJsonValue &v : o.value(QStringLiteral("webShortcuts")).toArray()) {
                const QJsonObject so = v.toObject();
                RunnerWebShortcut s;
                s.keyword = so.value(QStringLiteral("keyword")).toString().trimmed();
                s.name = so.value(QStringLiteral("name")).toString().trimmed();
                s.urlTemplate = so.value(QStringLiteral("url")).toString().trimmed();
                if (!s.keyword.isEmpty() && !s.urlTemplate.isEmpty()) loaded.append(s);
            }
            if (!loaded.isEmpty()) webShortcuts = loaded;
        }
    }

    bool save() const {
        QDir().mkpath(QFileInfo(configPath()).absolutePath());
        QJsonObject o;
        o[QStringLiteral("windowWidth")] = windowWidth;
        o[QStringLiteral("maxResults")] = maxResults;
        o[QStringLiteral("verticalPosPct")] = verticalPosPct;
        o[QStringLiteral("showFrequentOnEmpty")] = showFrequentOnEmpty;
        o[QStringLiteral("preferDesktopWidget")] = preferDesktopWidget;
        o[QStringLiteral("enableFuzzy")] = enableFuzzy;
        o[QStringLiteral("enableWebShortcuts")] = enableWebShortcuts;
        o[QStringLiteral("enableFileBrowser")] = enableFileBrowser;
        o[QStringLiteral("enableCalculator")] = enableCalculator;
        o[QStringLiteral("enableSystemActions")] = enableSystemActions;
        o[QStringLiteral("terminalCommand")] = terminalCommand;
        o[QStringLiteral("globalShortcut")] = globalShortcut;

        QJsonArray arr;
        for (const auto &s : webShortcuts) {
            QJsonObject so;
            so[QStringLiteral("keyword")] = s.keyword;
            so[QStringLiteral("name")] = s.name;
            so[QStringLiteral("url")] = s.urlTemplate;
            arr.append(so);
        }
        o[QStringLiteral("webShortcuts")] = arr;

        QSaveFile sf(configPath());
        if (!sf.open(QIODevice::WriteOnly | QIODevice::Text)) return false;
        sf.write(QJsonDocument(o).toJson(QJsonDocument::Indented));
        return sf.commit();
    }

    static QMap<QString, int> loadHistory() {
        QMap<QString, int> m;
        QFile f(historyPath());
        if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return m;
        const QJsonObject o = QJsonDocument::fromJson(f.readAll()).object();
        for (auto it = o.constBegin(); it != o.constEnd(); ++it) {
            m.insert(it.key(), it.value().toInt());
        }
        return m;
    }

    static void saveHistory(const QMap<QString, int> &m) {
        QDir().mkpath(QFileInfo(historyPath()).absolutePath());
        QJsonObject o;
        for (auto it = m.constBegin(); it != m.constEnd(); ++it) {
            o.insert(it.key(), it.value());
        }
        QSaveFile sf(historyPath());
        if (sf.open(QIODevice::WriteOnly | QIODevice::Text)) {
            sf.write(QJsonDocument(o).toJson(QJsonDocument::Indented));
            sf.commit();
        }
    }
};
