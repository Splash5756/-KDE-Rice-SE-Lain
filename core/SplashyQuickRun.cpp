#include "SplashyQuickRun.h"
#include "SplashyThemeEngine.h"

#include <QDBusConnection>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QTextStream>
#include <algorithm>
#include <cmath>

SplashyQuickRun::SplashyQuickRun(QObject *parent)
    : QObject(parent) {
    m_terminalCommand = detectTerminal();
    reindexApps();
}

SplashyQuickRun::~SplashyQuickRun() {
    if (m_dbusRegistered) {
        QDBusConnection bus = QDBusConnection::sessionBus();
        bus.unregisterObject(QStringLiteral("/QuickRun"));
        bus.unregisterService(QStringLiteral("org.splashy.QuickRun"));
    }
}

void SplashyQuickRun::registerDbusBridge() {
    if (m_dbusRegistered) return;
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected()) return;
    bus.registerService(QStringLiteral("org.splashy.QuickRun"));
    if (bus.registerObject(QStringLiteral("/QuickRun"), this, QDBusConnection::ExportScriptableSlots)) {
        m_dbusRegistered = true;
    }
}

void SplashyQuickRun::setWidgetFocusable(bool v) {
    if (v) registerDbusBridge();
    if (m_widgetFocusable == v) return;
    m_widgetFocusable = v;
    emit focusBridgeChanged();
}

bool SplashyQuickRun::tryFocusWidget() {
    if (!m_widgetFocusable) return false;
    emit focusRequested();
    return true;
}

bool SplashyQuickRun::krunnerDisabled() const {
    const QString cfgPath = QStandardPaths::writableLocation(QStandardPaths::ConfigLocation) + QStringLiteral("/kglobalshortcutsrc");
    QFile f(cfgPath);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return false;
    const QString content = QString::fromUtf8(f.readAll());
    const int idx = content.indexOf(QStringLiteral("[services][org.kde.krunner.desktop]"));
    if (idx < 0) return false;
    const QString sec = content.mid(idx, 320);
    return sec.contains(QStringLiteral("_launch=none"));
}

bool SplashyQuickRun::setKRunnerDisabled(bool disable) {
    QString kw = QStandardPaths::findExecutable(QStringLiteral("kwriteconfig6"));
    if (kw.isEmpty()) kw = QStandardPaths::findExecutable(QStringLiteral("kwriteconfig5"));
    if (kw.isEmpty()) return false;

    const QString val = disable
        ? QStringLiteral("none,Alt+Space\tAlt+F2\tSearch,KRunner")
        : QStringLiteral("Alt+Space\tAlt+F2\tSearch,Alt+Space\tAlt+F2\tSearch,KRunner");

    QProcess::execute(kw, {QStringLiteral("--file"), QStringLiteral("kglobalshortcutsrc"),
                           QStringLiteral("--group"), QStringLiteral("services"),
                           QStringLiteral("--group"), QStringLiteral("org.kde.krunner.desktop"),
                           QStringLiteral("--key"), QStringLiteral("_launch"), val});
    QProcess::execute(kw, {QStringLiteral("--file"), QStringLiteral("krunnerrc"),
                           QStringLiteral("--group"), QStringLiteral("General"),
                           QStringLiteral("--key"), QStringLiteral("Enabled"),
                           disable ? QStringLiteral("false") : QStringLiteral("true")});

    if (disable) {
        bindGlobalShortcut(QStringLiteral("Meta+Space\tAlt+Space"));
    } else {
        QProcess::startDetached(QStringLiteral("systemctl"), {QStringLiteral("--user"), QStringLiteral("restart"), QStringLiteral("plasma-kglobalaccel")});
    }
    emit shortcutStateChanged();
    return true;
}

bool SplashyQuickRun::bindGlobalShortcut(const QString &shortcut) {
    QString kw = QStandardPaths::findExecutable(QStringLiteral("kwriteconfig6"));
    if (kw.isEmpty()) kw = QStandardPaths::findExecutable(QStringLiteral("kwriteconfig5"));
    if (kw.isEmpty()) return false;

    const QString sc = shortcut.trimmed().isEmpty() ? QStringLiteral("Meta+Space") : shortcut.trimmed();
    QProcess::execute(kw, {QStringLiteral("--file"), QStringLiteral("kglobalshortcutsrc"),
                           QStringLiteral("--group"), QStringLiteral("services"),
                           QStringLiteral("--group"), QStringLiteral("App.Splashy.Runner.desktop"),
                           QStringLiteral("--key"), QStringLiteral("_launch"),
                           sc + QStringLiteral(",Meta+Space,Splashy Runner")});
    QProcess::startDetached(QStringLiteral("systemctl"), {QStringLiteral("--user"), QStringLiteral("restart"), QStringLiteral("plasma-kglobalaccel")});
    emit shortcutStateChanged();
    return true;
}

void SplashyQuickRun::openRunnerApp(bool smart) {
    const QString bin = QDir::homePath() + QStringLiteral("/.local/bin/splashy-runner");
    const QStringList args = smart ? QStringList{QStringLiteral("--smart")} : QStringList{};
    if (QFile::exists(bin)) {
        QProcess::startDetached(bin, args);
    } else {
        QProcess::startDetached(QStringLiteral("splashy-runner"), args);
    }
}

bool SplashyQuickRun::executeInTerminal(const QString &rawInput) {
    QString cmd = rawInput.trimmed();
    if (cmd.startsWith('!')) cmd = cmd.mid(1).trimmed();
    if (cmd.isEmpty()) return false;
    const bool ok = launchInTerminal(cmd);
    m_lastOutput = ok
        ? (QStringLiteral("terminal: ") + cmd)
        : SplashyThemeEngine::translate(QStringLiteral("qr_terminal_failed"), QStringLiteral("failed to open terminal"));
    emit lastOutputChanged();
    return ok;
}

void SplashyQuickRun::setTerminalCommand(const QString &cmd) {
    const QString v = cmd.trimmed().isEmpty() ? detectTerminal() : cmd.trimmed();
    if (m_terminalCommand == v) return;
    m_terminalCommand = v;
    emit configChanged();
}

QString SplashyQuickRun::detectTerminal() const {
    const QStringList candidates = {
        QStringLiteral("konsole"),
        QStringLiteral("kitty"),
        QStringLiteral("alacritty"),
        QStringLiteral("ghostty"),
        QStringLiteral("wezterm"),
        QStringLiteral("foot"),
        QStringLiteral("xterm")
    };
    for (const QString &c : candidates) {
        if (!QStandardPaths::findExecutable(c).isEmpty()) return c;
    }
    return QStringLiteral("konsole");
}

void SplashyQuickRun::reindexApps() {
    m_apps.clear();
    const QStringList dirs = {
        QStringLiteral("/usr/share/applications"),
        QDir::homePath() + QStringLiteral("/.local/share/applications")
    };

    for (const QString &dirPath : dirs) {
        QDir dir(dirPath);
        if (!dir.exists()) continue;
        for (const QString &file : dir.entryList({QStringLiteral("*.desktop")}, QDir::Files)) {
            QFile f(dir.filePath(file));
            if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) continue;
            QTextStream in(&f);
            bool inEntry = false;
            bool noDisplay = false;
            bool hidden = false;
            SplashyDesktopApp app;

            while (!in.atEnd()) {
                const QString line = in.readLine().trimmed();
                if (line.startsWith('[')) {
                    inEntry = (line == QStringLiteral("[Desktop Entry]"));
                    continue;
                }
                if (!inEntry || line.isEmpty() || line.startsWith('#')) continue;
                const int eq = line.indexOf('=');
                if (eq <= 0) continue;
                const QString k = line.left(eq).trimmed();
                const QString v = line.mid(eq + 1).trimmed();

                if (k == QStringLiteral("Name") && app.name.isEmpty()) app.name = v;
                else if (k == QStringLiteral("GenericName") && app.genericName.isEmpty()) app.genericName = v;
                else if (k == QStringLiteral("Exec") && app.exec.isEmpty()) app.exec = v;
                else if (k == QStringLiteral("Icon") && app.icon.isEmpty()) app.icon = v;
                else if (k == QStringLiteral("Keywords")) app.keywords = v;
                else if (k == QStringLiteral("Terminal")) app.terminal = (v == QStringLiteral("true"));
                else if (k == QStringLiteral("NoDisplay")) noDisplay = (v == QStringLiteral("true"));
                else if (k == QStringLiteral("Hidden")) hidden = (v == QStringLiteral("true"));
            }

            if (!noDisplay && !hidden && !app.name.isEmpty() && !app.exec.isEmpty()) {
                m_apps.push_back(std::move(app));
            }
        }
    }

    // Also index Splashy-managed custom terminal commands (~/.local/bin/* marked with "# splashy-managed-cmd")
    QDir localBin(QDir::homePath() + QStringLiteral("/.local/bin"));
    if (localBin.exists()) {
        for (const QString &file : localBin.entryList(QDir::Files | QDir::Executable)) {
            QFile f(localBin.filePath(file));
            if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) continue;
            const QString head = QString::fromUtf8(f.read(512));
            if (!head.contains(QStringLiteral("splashy-managed-cmd"))) continue;
            SplashyDesktopApp cmdApp;
            cmdApp.name = file;
            cmdApp.genericName = QStringLiteral("Splashy Terminal Command");
            cmdApp.exec = localBin.filePath(file) + QStringLiteral("; read -n 1 -s -r -p ''");
            cmdApp.icon = QStringLiteral("utilities-terminal");
            cmdApp.keywords = QStringLiteral("terminal command splashy wired ") + file;
            cmdApp.terminal = true;
            m_apps.push_back(std::move(cmdApp));
        }
    }
}

bool SplashyQuickRun::tryEvalMath(const QString &expr, QString &resultOut) const {
    QString s = expr.trimmed();
    if (s.startsWith('=')) s = s.mid(1).trimmed();
    if (s.isEmpty()) return false;
    static const QRegularExpression validRe(QStringLiteral("^[0-9+\\-*/().\\s]+$"));
    if (!validRe.match(s).hasMatch()) return false;
    // Must contain at least one operator so plain numbers don't trigger math
    if (!s.contains('+') && !s.contains('-') && !s.contains('*') && !s.contains('/')) return false;

    // Tiny recursive-descent arithmetic evaluator (zero external processes)
    struct Parser {
        const QString &str;
        int pos = 0;
        bool ok = true;
        void skipWs() { while (pos < str.size() && str[pos].isSpace()) pos++; }
        double parseExpr() {
            double v = parseTerm();
            while (ok) {
                skipWs();
                if (pos < str.size() && str[pos] == '+') { pos++; v += parseTerm(); }
                else if (pos < str.size() && str[pos] == '-') { pos++; v -= parseTerm(); }
                else break;
            }
            return v;
        }
        double parseTerm() {
            double v = parseFactor();
            while (ok) {
                skipWs();
                if (pos < str.size() && str[pos] == '*') { pos++; v *= parseFactor(); }
                else if (pos < str.size() && str[pos] == '/') {
                    pos++;
                    double d = parseFactor();
                    if (d == 0.0) { ok = false; return 0.0; }
                    v /= d;
                } else break;
            }
            return v;
        }
        double parseFactor() {
            skipWs();
            if (pos < str.size() && str[pos] == '-') { pos++; return -parseFactor(); }
            if (pos < str.size() && str[pos] == '(') {
                pos++;
                double v = parseExpr();
                skipWs();
                if (pos < str.size() && str[pos] == ')') pos++; else ok = false;
                return v;
            }
            int start = pos;
            while (pos < str.size() && (str[pos].isDigit() || str[pos] == '.')) pos++;
            if (start == pos) { ok = false; return 0.0; }
            return str.mid(start, pos - start).toDouble(&ok);
        }
    } p{s};

    double val = p.parseExpr();
    p.skipWs();
    if (!p.ok || p.pos != s.size() || !std::isfinite(val)) return false;
    resultOut = QString::number(val, 'g', 12);
    return true;
}

QVariantList SplashyQuickRun::search(const QString &query, int maxResults) const {
    QVariantList out;
    const QString q = query.trimmed();
    if (q.isEmpty()) return out;

    // 1. Math evaluation
    QString mathRes;
    if (tryEvalMath(q, mathRes)) {
        QVariantMap m;
        m[QStringLiteral("kind")] = QStringLiteral("math");
        m[QStringLiteral("title")] = QStringLiteral("= ") + mathRes;
        m[QStringLiteral("subtitle")] = q;
        m[QStringLiteral("exec")] = mathRes;
        out.append(m);
    }

    // 2. Direct shell / CLI command option (always prioritized if starts with ! or is an exact PATH binary)
    const QString firstTok = q.startsWith('!') ? q.mid(1).trimmed().section(' ', 0, 0) : q.section(' ', 0, 0);
    const bool exactBin = !firstTok.isEmpty() && !QStandardPaths::findExecutable(firstTok).isEmpty();

    if (q.startsWith('!')) {
        QVariantMap m;
        m[QStringLiteral("kind")] = QStringLiteral("terminal");
        m[QStringLiteral("title")] = q.mid(1).trimmed();
        m[QStringLiteral("subtitle")] = QStringLiteral("terminal :: ") + m_terminalCommand;
        m[QStringLiteral("exec")] = q.mid(1).trimmed();
        m[QStringLiteral("icon")] = QStringLiteral("utilities-terminal");
        out.append(m);
        return out;
    }

    // 3. Score matching desktop apps
    struct Scored { int score; const SplashyDesktopApp *app; };
    std::vector<Scored> matches;
    const QString ql = q.toLower();
    for (const auto &app : m_apps) {
        const QString nl = app.name.toLower();
        int score = 0;
        if (nl == ql) score = 100;
        else if (nl.startsWith(ql)) score = 80;
        else if (nl.contains(ql)) score = 60;
        else if (app.exec.toLower().startsWith(ql)) score = 55;
        else if (app.genericName.toLower().contains(ql) || app.keywords.toLower().contains(ql)) score = 35;

        if (score > 0) matches.push_back({score, &app});
    }
    std::sort(matches.begin(), matches.end(), [](const Scored &a, const Scored &b) {
        return a.score > b.score;
    });

    if (exactBin && (matches.empty() || matches[0].score < 100)) {
        QVariantMap m;
        m[QStringLiteral("kind")] = QStringLiteral("terminal");
        m[QStringLiteral("title")] = q;
        m[QStringLiteral("subtitle")] = QStringLiteral("terminal :: ") + m_terminalCommand;
        m[QStringLiteral("exec")] = q;
        out.append(m);
    }

    for (const auto &sc : matches) {
        if (out.size() >= maxResults) break;
        QVariantMap m;
        m[QStringLiteral("kind")] = sc.app->terminal ? QStringLiteral("terminal") : QStringLiteral("app");
        m[QStringLiteral("title")] = sc.app->name;
        m[QStringLiteral("subtitle")] = sc.app->genericName.isEmpty() ? sc.app->exec : sc.app->genericName;
        m[QStringLiteral("exec")] = sc.app->exec;
        m[QStringLiteral("icon")] = sc.app->icon;
        out.append(m);
    }

    if (out.isEmpty()) {
        QVariantMap m;
        m[QStringLiteral("kind")] = QStringLiteral("terminal");
        m[QStringLiteral("title")] = q;
        m[QStringLiteral("subtitle")] = QStringLiteral("shell :: ") + m_terminalCommand;
        m[QStringLiteral("exec")] = q;
        out.append(m);
    }

    return out;
}

bool SplashyQuickRun::launchInTerminal(const QString &shellCmd) const {
    const QString term = m_terminalCommand.isEmpty() ? detectTerminal() : m_terminalCommand;
    // Keep terminal open briefly after command exits so user can see `ls`, `fastfetch`, etc.
    const QString wrapped = shellCmd + QStringLiteral("; echo ''; echo '[Splashy] Devam etmek icin Enter...'; read -r _");

    if (term.contains(QStringLiteral("konsole"))) {
        return QProcess::startDetached(term, {QStringLiteral("-e"), QStringLiteral("bash"), QStringLiteral("-ic"), wrapped});
    }
    if (term.contains(QStringLiteral("kitty")) || term.contains(QStringLiteral("alacritty")) || term.contains(QStringLiteral("ghostty"))) {
        return QProcess::startDetached(term, {QStringLiteral("-e"), QStringLiteral("bash"), QStringLiteral("-ic"), wrapped});
    }
    return QProcess::startDetached(term, {QStringLiteral("-e"), QStringLiteral("bash"), QStringLiteral("-c"), wrapped});
}

bool SplashyQuickRun::launchDetachedExec(const QString &execStr) const {
    QString cleaned = execStr;
    // Strip desktop entry field codes (%u, %U, %f, %F, %i, %c, %k)
    static const QRegularExpression fieldCodes(QStringLiteral("%[uUfFdDnNickvm]"));
    cleaned.remove(fieldCodes);
    cleaned = cleaned.trimmed();
    if (cleaned.isEmpty()) return false;

    const QStringList args = QProcess::splitCommand(cleaned);
    if (args.isEmpty()) return false;
    return QProcess::startDetached(args.first(), args.mid(1));
}

bool SplashyQuickRun::execute(const QString &rawInput) {
    const QString q = rawInput.trimmed();
    if (q.isEmpty()) return false;

    const QVariantList results = search(q, 1);
    if (!results.isEmpty()) {
        return executeEntry(results.first().toMap());
    }
    return launchInTerminal(q);
}

bool SplashyQuickRun::executeEntry(const QVariantMap &entry) {
    const QString kind = entry.value(QStringLiteral("kind")).toString();
    const QString exec = entry.value(QStringLiteral("exec")).toString();

    if (kind == QStringLiteral("math")) {
        m_lastOutput = QStringLiteral("= ") + exec;
        emit lastOutputChanged();
        return true;
    }
    if (kind == QStringLiteral("app")) {
        const bool ok = launchDetachedExec(exec);
        m_lastOutput = ok
            ? (SplashyThemeEngine::translate(QStringLiteral("qr_launched"), QStringLiteral("launched: ")) + entry.value(QStringLiteral("title")).toString())
            : SplashyThemeEngine::translate(QStringLiteral("qr_launch_failed"), QStringLiteral("failed to launch"));
        emit lastOutputChanged();
        return ok;
    }
    const bool ok = launchInTerminal(exec);
    m_lastOutput = ok
        ? (QStringLiteral("terminal: ") + exec)
        : SplashyThemeEngine::translate(QStringLiteral("qr_terminal_failed"), QStringLiteral("failed to open terminal"));
    emit lastOutputChanged();
    return ok;
}
