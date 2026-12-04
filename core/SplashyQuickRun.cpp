#include "SplashyQuickRun.h"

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
        m_lastOutput = ok ? (QStringLiteral("başlatıldı: ") + entry.value(QStringLiteral("title")).toString())
                          : QStringLiteral("başlatılamadı");
        emit lastOutputChanged();
        return ok;
    }
    const bool ok = launchInTerminal(exec);
    m_lastOutput = ok ? (QStringLiteral("terminal: ") + exec) : QStringLiteral("terminal açılamadı");
    emit lastOutputChanged();
    return ok;
}
