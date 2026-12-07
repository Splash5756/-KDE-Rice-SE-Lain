#include "RunnerWindow.h"
#include "RunnerSettingsDialog.h"

#include <QApplication>
#include <QClipboard>
#include <QCursor>
#include <QDBusConnection>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QIcon>
#include <QKeyEvent>
#include <QPainter>
#include <QPainterPath>
#include <QProcess>
#include <QRegularExpression>
#include <QScreen>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>
#include <algorithm>

RunnerWindow::RunnerWindow(QWidget *parent)
    : QWidget(parent) {
    m_cfg.load();
    m_history = RunnerConfig::loadHistory();
    m_quickRun.setTerminalCommand(m_cfg.terminalCommand);

    setWindowFlags(Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::Dialog);
    setAttribute(Qt::WA_TranslucentBackground);
    setFixedWidth(m_cfg.windowWidth);

    auto *outer = new QVBoxLayout(this);
    outer->setContentsMargins(18, 16, 18, 14);
    outer->setSpacing(10);

    // Top search bar row: [prompt] [input] [mode badge] [settings gear]
    auto *searchRow = new QHBoxLayout();
    searchRow->setSpacing(10);

    m_promptLabel = new QLabel(QStringLiteral(">"), this);
    searchRow->addWidget(m_promptLabel);

    m_input = new QLineEdit(this);
    m_input->setFrame(false);
    m_input->installEventFilter(this);
    connect(m_input, &QLineEdit::textChanged, this, &RunnerWindow::onQueryChanged);
    searchRow->addWidget(m_input, 1);

    m_modeBadge = new QLabel(QStringLiteral("WIRED"), this);
    m_modeBadge->setAlignment(Qt::AlignCenter);
    m_modeBadge->setFixedHeight(22);
    searchRow->addWidget(m_modeBadge);

    m_settingsBtn = new QToolButton(this);
    m_settingsBtn->setIcon(QIcon::fromTheme(QStringLiteral("systemsettings")));
    m_settingsBtn->setIconSize(QSize(16, 16));
    m_settingsBtn->setFixedSize(28, 28);
    m_settingsBtn->setCursor(Qt::PointingHandCursor);
    m_settingsBtn->setFocusPolicy(Qt::NoFocus);
    connect(m_settingsBtn, &QToolButton::clicked, this, &RunnerWindow::openSettings);
    searchRow->addWidget(m_settingsBtn);
    outer->addLayout(searchRow);

    // Separator line
    auto *sep = new QFrame(this);
    sep->setFixedHeight(1);
    sep->setObjectName(QStringLiteral("runnerSep"));
    outer->addWidget(sep);

    // Results list
    m_list = new QListWidget(this);
    m_list->setFrameShape(QFrame::NoFrame);
    m_list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_list->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_list->setIconSize(QSize(26, 26));
    m_list->setSpacing(2);
    m_list->setFocusPolicy(Qt::NoFocus);
    connect(m_list, &QListWidget::itemClicked, this, [this](QListWidgetItem *) {
        activateCurrent(false);
    });
    outer->addWidget(m_list);

    // Footer bar
    auto *footRow = new QHBoxLayout();
    footRow->setContentsMargins(2, 2, 2, 0);
    m_footerLeft = new QLabel(this);
    m_footerRight = new QLabel(QStringLiteral("wired::runner"), this);
    footRow->addWidget(m_footerLeft, 1);
    footRow->addWidget(m_footerRight);
    outer->addLayout(footRow);

    connect(&m_theme, &SplashyThemeEngine::themeChanged, this, &RunnerWindow::onThemeChanged);
    applyThemeStyling();
    rebuildResults(QString());

    // Expose single-instance toggle on D-Bus
    QDBusConnection bus = QDBusConnection::sessionBus();
    bus.registerService(QStringLiteral("org.splashy.Runner"));
    bus.registerObject(QStringLiteral("/Runner"), this, QDBusConnection::ExportScriptableSlots);
}

void RunnerWindow::applyThemeStyling() {
    setFixedWidth(m_cfg.windowWidth);
    const QString mono = m_theme.monoFont();
    const int basePx = qMax(11, m_theme.baseFontSize() + 2);
    const QColor fg = m_theme.text();
    const QColor fg2 = m_theme.textSecondary();
    const QColor mut = m_theme.muted();
    const QColor acc = m_theme.runnerAccent();
    const QColor hov = m_theme.panelHover();
    const QColor act = m_theme.panelActive();
    const QColor sep = m_theme.panelSeparatorColor();

    const QString promptPrefix = !m_theme.runnerPrompt().isEmpty()
        ? m_theme.runnerPrompt()
        : m_theme.widgetAttr(QStringLiteral("Widget.Splashy.QuickRun"), QStringLiteral("promptPrefix"), QStringLiteral("lain@wired:~$"));
    m_promptLabel->setText(promptPrefix);
    m_promptLabel->setStyleSheet(QStringLiteral(
        "color: %1; font-family: '%2'; font-size: %3px; font-weight: bold;")
        .arg(acc.name(), mono).arg(basePx + 1));

    m_input->setPlaceholderText(m_theme.t(QStringLiteral("runner_placeholder"),
        QStringLiteral("Search apps, calculate (2+2*8), ~/files, or web (g / yt / gh)...")));
    m_input->setStyleSheet(QStringLiteral(
        "QLineEdit { background: transparent; color: %1; selection-background-color: %2; selection-color: %1; font-family: '%3'; font-size: %4px; padding: 4px 2px; }")
        .arg(fg.name(), act.name(), mono).arg(basePx + 3));

    m_modeBadge->setStyleSheet(QStringLiteral(
        "background: rgba(%1,%2,%3,160); color: %4; border-radius: 6px; padding: 2px 8px; font-family: '%5'; font-size: %6px; font-weight: bold;")
        .arg(act.red()).arg(act.green()).arg(act.blue()).arg(acc.name(), mono).arg(qMax(9, basePx - 2)));

    m_settingsBtn->setToolTip(m_theme.t(QStringLiteral("runner_settings_title"), QStringLiteral("Splashy Runner — Settings")) + QStringLiteral(" (Ctrl+,)"));
    m_settingsBtn->setStyleSheet(QStringLiteral(
        "QToolButton { background: rgba(%1,%2,%3,100); border: none; border-radius: 7px; }"
        "QToolButton:hover { background: rgba(%4,%5,%6,180); }")
        .arg(hov.red()).arg(hov.green()).arg(hov.blue())
        .arg(act.red()).arg(act.green()).arg(act.blue()));

    if (auto *s = findChild<QFrame *>(QStringLiteral("runnerSep"))) {
        s->setStyleSheet(QStringLiteral("background: rgba(%1,%2,%3,140);").arg(sep.red()).arg(sep.green()).arg(sep.blue()));
    }

    m_list->setStyleSheet(QStringLiteral(
        "QListWidget { background: transparent; border: none; outline: none; font-family: '%1'; font-size: %2px; color: %3; }"
        "QListWidget::item { padding: 8px 10px; border-radius: 10px; color: %3; }"
        "QListWidget::item:hover { background: rgba(%4,%5,%6,130); }"
        "QListWidget::item:selected { background: rgba(%7,%8,%9,195); color: %10; font-weight: bold; }")
        .arg(mono).arg(basePx).arg(fg.name())
        .arg(hov.red()).arg(hov.green()).arg(hov.blue())
        .arg(act.red()).arg(act.green()).arg(act.blue())
        .arg(acc.name()));

    m_footerLeft->setText(m_theme.t(QStringLiteral("runner_footer_hint"),
        QStringLiteral("Enter: Run  ·  Shift+Enter: Terminal  ·  Tab: Autocomplete  ·  Esc: Close")));
    m_footerLeft->setStyleSheet(QStringLiteral("color: %1; font-family: '%2'; font-size: %3px;")
        .arg(mut.name(), mono).arg(qMax(9, basePx - 2)));
    m_footerRight->setStyleSheet(QStringLiteral("color: %1; font-family: '%2'; font-size: %3px;")
        .arg(fg2.name(), mono).arg(qMax(9, basePx - 2)));

    update();
}

void RunnerWindow::onThemeChanged() {
    applyThemeStyling();
}

void RunnerWindow::showCentered() {
    m_cfg.load();
    m_history = RunnerConfig::loadHistory();
    m_quickRun.setTerminalCommand(m_cfg.terminalCommand);
    m_quickRun.reindexApps();
    applyThemeStyling();

    m_input->clear();
    rebuildResults(QString());

    QScreen *scr = QGuiApplication::screenAt(QCursor::pos());
    if (!scr) scr = QGuiApplication::primaryScreen();
    if (scr) {
        const QRect g = scr->availableGeometry();
        const int x = g.x() + (g.width() - width()) / 2;
        const int y = g.y() + int(g.height() * (m_cfg.verticalPosPct / 100.0));
        move(x, y);
    }

    show();
    raise();
    activateWindow();
    m_input->setFocus(Qt::ActiveWindowFocusReason);
}

void RunnerWindow::toggle() {
    if (isVisible()) {
        hide();
    } else {
        showCentered();
    }
}

void RunnerWindow::showSettingsDialog() {
    openSettings();
}

void RunnerWindow::openSettings() {
    if (m_settingsOpen) return;
    m_settingsOpen = true;
    hide();
    RunnerSettingsDialog dlg(m_theme, m_quickRun, m_cfg, nullptr);
    connect(&dlg, &RunnerSettingsDialog::configSaved, this, [this]() {
        applyThemeStyling();
        rebuildResults(m_input->text());
    });
    connect(&dlg, &RunnerSettingsDialog::historyCleared, this, [this]() {
        m_history.clear();
    });
    dlg.exec();
    m_settingsOpen = false;
}

void RunnerWindow::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const QRectF r = QRectF(rect()).adjusted(1.5, 1.5, -1.5, -1.5);
    const qreal rad = qMax(0, m_theme.runnerCornerRadius());

    QPainterPath path;
    path.addRoundedRect(r, rad, rad);

    QColor topCol = m_theme.runnerBg();
    QColor botCol = m_theme.runnerBgBottom();
    const double op = qBound(0.25, m_theme.runnerOpacity(), 1.0);
    topCol.setAlphaF(op);
    botCol.setAlphaF(op);

    QLinearGradient grad(r.topLeft(), r.bottomLeft());
    grad.setColorAt(0.0, topCol);
    grad.setColorAt(1.0, botCol);
    p.fillPath(path, grad);

    const double gloss = qBound(0.0, m_theme.runnerGlossOpacity(), 0.6);
    if (gloss > 0.01) {
        p.save();
        p.setClipPath(path);
        const qreal glossH = r.height() * 0.44;
        QLinearGradient gg(r.topLeft(), QPointF(r.left(), r.top() + glossH));
        gg.setColorAt(0.0, QColor(255, 255, 255, int(255 * gloss)));
        gg.setColorAt(0.55, QColor(255, 255, 255, int(85 * gloss)));
        gg.setColorAt(1.0, QColor(255, 255, 255, 0));
        p.fillRect(QRectF(r.left(), r.top(), r.width(), glossH), gg);

        // Subtle crisp Aero top specular rim
        QColor rim(255, 255, 255, qMin(160, int(255 * gloss * 1.35)));
        p.setPen(QPen(rim, 1.0));
        p.drawLine(QPointF(r.left() + rad * 0.6, r.top() + 1.0),
                   QPointF(r.right() - rad * 0.6, r.top() + 1.0));
        p.restore();
    }

    if (m_theme.runnerBorderWidth() > 0) {
        QColor borderCol = m_theme.runnerBorderColor();
        borderCol.setAlphaF(0.72);
        p.setPen(QPen(borderCol, m_theme.runnerBorderWidth()));
        p.drawPath(path);
    }
}

int RunnerWindow::fuzzyScore(const QString &query, const QString &text) {
    const QString q = query.toLower();
    const QString t = text.toLower();
    if (q.isEmpty() || t.isEmpty()) return 0;
    if (t == q) return 120;
    if (t.startsWith(q)) return 95;
    if (t.contains(q)) return 75;
    int qi = 0;
    int consecutive = 0;
    int bonus = 0;
    for (int ti = 0; ti < t.size() && qi < q.size(); ++ti) {
        if (t[ti] == q[qi]) {
            qi++;
            consecutive++;
            bonus += consecutive * 3;
            if (ti == 0 || !t[ti - 1].isLetterOrNumber()) bonus += 8;
        } else {
            consecutive = 0;
        }
    }
    return (qi == q.size()) ? (35 + qMin(35, bonus)) : 0;
}

void RunnerWindow::recordLaunch(const QString &key) {
    if (key.isEmpty()) return;
    m_history[key] = m_history.value(key, 0) + 1;
    RunnerConfig::saveHistory(m_history);
}

void RunnerWindow::appendFrequentResults() {
    if (!m_cfg.showFrequentOnEmpty || m_history.isEmpty()) return;
    QList<QPair<int, QString>> ranked;
    for (auto it = m_history.constBegin(); it != m_history.constEnd(); ++it) {
        ranked.append({it.value(), it.key()});
    }
    std::sort(ranked.begin(), ranked.end(), [](const auto &a, const auto &b) { return a.first > b.first; });
    for (int i = 0; i < ranked.size() && m_currentEntries.size() < qMin(5, m_cfg.maxResults); ++i) {
        const QVariantList found = m_quickRun.search(ranked[i].second, 1);
        if (!found.isEmpty()) {
            const QVariantMap m = found.first().toMap();
            if (m.value(QStringLiteral("kind")).toString() == QStringLiteral("app") ||
                m.value(QStringLiteral("title")).toString().compare(ranked[i].second, Qt::CaseInsensitive) == 0) {
                m_currentEntries.append(m);
            }
        }
    }
}

void RunnerWindow::appendFileBrowserResults(const QString &rawPath) {
    QString expanded = rawPath;
    if (expanded.startsWith(QStringLiteral("~/"))) {
        expanded = QDir::homePath() + expanded.mid(1);
    } else if (expanded == QStringLiteral("~")) {
        expanded = QDir::homePath() + QStringLiteral("/");
    }

    QFileInfo fi(expanded);
    QString dirPath;
    QString prefix;
    if (expanded.endsWith('/') && fi.isDir()) {
        dirPath = expanded;
    } else {
        dirPath = fi.path();
        prefix = fi.fileName().toLower();
    }

    QDir dir(dirPath);
    if (!dir.exists()) return;

    QFileInfoList entries = dir.entryInfoList(QDir::Dirs | QDir::Files | QDir::NoDotAndDotDot, QDir::DirsFirst | QDir::Name | QDir::IgnoreCase);
    for (const QFileInfo &e : entries) {
        if (m_currentEntries.size() >= m_cfg.maxResults) break;
        if (!prefix.isEmpty() && !e.fileName().toLower().contains(prefix)) continue;
        QVariantMap m;
        m[QStringLiteral("kind")] = QStringLiteral("file");
        m[QStringLiteral("title")] = e.fileName() + (e.isDir() ? QStringLiteral("/") : QString());
        m[QStringLiteral("subtitle")] = e.absoluteFilePath();
        m[QStringLiteral("exec")] = e.absoluteFilePath();
        m[QStringLiteral("isDir")] = e.isDir();
        m[QStringLiteral("icon")] = e.isDir() ? QStringLiteral("folder") : QStringLiteral("text-x-generic");
        m_currentEntries.append(m);
    }
}

void RunnerWindow::onQueryChanged(const QString &text) {
    rebuildResults(text);
}

void RunnerWindow::rebuildResults(const QString &query) {
    m_list->clear();
    m_currentEntries.clear();
    const QString q = query.trimmed();

    if (q.isEmpty()) {
        m_modeBadge->setText(QStringLiteral("WIRED"));
        appendFrequentResults();
    } else if (m_cfg.enableFileBrowser && (q.startsWith('/') || q.startsWith('~'))) {
        // Ulauncher-style File & Folder Browser
        m_modeBadge->setText(QStringLiteral("FILES"));
        appendFileBrowserResults(q);
    } else {
        // 1. Direct URL detection (https://... or http://...)
        if (q.startsWith(QStringLiteral("http://")) || q.startsWith(QStringLiteral("https://"))) {
            QVariantMap u;
            u[QStringLiteral("kind")] = QStringLiteral("url");
            u[QStringLiteral("title")] = m_theme.t(QStringLiteral("runner_open_url"), QStringLiteral("Open URL in Browser"));
            u[QStringLiteral("subtitle")] = q;
            u[QStringLiteral("exec")] = q;
            u[QStringLiteral("icon")] = QStringLiteral("internet-web-browser");
            m_currentEntries.append(u);
            m_modeBadge->setText(QStringLiteral("URL"));
        }

        // 2. Ulauncher Web Keyword Shortcuts (e.g. "g lain", "yt serial experiments", "gh kde")
        if (m_cfg.enableWebShortcuts) {
            const int sp = q.indexOf(' ');
            const QString kw = (sp > 0 ? q.left(sp) : q).toLower();
            const QString rest = sp > 0 ? q.mid(sp + 1).trimmed() : QString();
            for (const auto &s : m_cfg.webShortcuts) {
                if (s.keyword.compare(kw, Qt::CaseInsensitive) == 0 && !rest.isEmpty()) {
                    QString url = s.urlTemplate;
                    url.replace(QStringLiteral("%s"), QString::fromUtf8(QUrl::toPercentEncoding(rest)));
                    QVariantMap wm;
                    wm[QStringLiteral("kind")] = QStringLiteral("url");
                    QString title = m_theme.t(QStringLiteral("runner_search_web"), QStringLiteral("Search {name} for \"{q}\""));
                    title.replace(QStringLiteral("{name}"), s.name);
                    title.replace(QStringLiteral("{q}"), rest);
                    wm[QStringLiteral("title")] = title;
                    wm[QStringLiteral("subtitle")] = s.name + QStringLiteral(" · ") + s.keyword;
                    wm[QStringLiteral("exec")] = url;
                    wm[QStringLiteral("icon")] = QStringLiteral("internet-web-browser");
                    m_currentEntries.append(wm);
                    m_modeBadge->setText(QStringLiteral("WEB"));
                    break;
                }
            }
        }

        // 3. Built-in Quick System Actions + Runner Settings
        if (m_cfg.enableSystemActions) {
            struct SysAct { QString keys; QString titleKey; QString titleDef; QString act; QString icon; };
            const QList<SysAct> acts = {
                {QStringLiteral("settings ayarlar runner config"), QStringLiteral("runner_settings_item"), QStringLiteral("Splashy Runner Settings"), QStringLiteral("runner_settings"), QStringLiteral("systemsettings")},
                {QStringLiteral("theme tema splashy-theme-manager"), QStringLiteral("apps_theme_manager_tooltip"), QStringLiteral("Splashy Theme Manager"), QStringLiteral("theme_manager"), QStringLiteral("preferences-desktop-theme")},
                {QStringLiteral("edit mode duzenleme düzenleme panel"), QStringLiteral("cc_edit_mode"), QStringLiteral("Edit Mode (Safe Panels)"), QStringLiteral("edit_mode"), QStringLiteral("document-edit")},
                {QStringLiteral("lock kilitle ekran"), QStringLiteral("power_lock_screen"), QStringLiteral("Lock Screen"), QStringLiteral("lock"), QStringLiteral("system-lock-screen")},
                {QStringLiteral("sleep suspend uyku"), QStringLiteral("power_suspend"), QStringLiteral("Sleep"), QStringLiteral("suspend"), QStringLiteral("system-suspend")},
                {QStringLiteral("reboot restart yeniden"), QStringLiteral("power_restart"), QStringLiteral("Restart"), QStringLiteral("reboot"), QStringLiteral("system-reboot")},
                {QStringLiteral("shutdown poweroff kapat"), QStringLiteral("power_shutdown"), QStringLiteral("Shut Down"), QStringLiteral("poweroff"), QStringLiteral("system-shutdown")},
                {QStringLiteral("logout oturum"), QStringLiteral("power_logout"), QStringLiteral("Log Out"), QStringLiteral("logout"), QStringLiteral("system-log-out")}
            };
            const QString ql = q.toLower();
            for (const auto &a : acts) {
                const QString locTitle = m_theme.t(a.titleKey, a.titleDef);
                if (a.keys.contains(ql) || locTitle.toLower().contains(ql)) {
                    QVariantMap sm;
                    sm[QStringLiteral("kind")] = QStringLiteral("action");
                    sm[QStringLiteral("title")] = locTitle;
                    sm[QStringLiteral("subtitle")] = a.act == QStringLiteral("runner_settings")
                        ? m_theme.t(QStringLiteral("runner_settings_sub"), QStringLiteral("Configure shortcuts & keywords (Ctrl+,)"))
                        : QStringLiteral("wired::system");
                    sm[QStringLiteral("exec")] = a.act;
                    sm[QStringLiteral("icon")] = a.icon;
                    m_currentEntries.append(sm);
                }
            }
        }

        // 4. Apps, Math, Custom CLI Commands & Shell via SplashyQuickRun (boosted by frequency + fuzzy!)
        QVariantList qrRes = m_quickRun.search(q, m_cfg.maxResults + 4);
        // Filter out math if disabled
        if (!m_cfg.enableCalculator) {
            qrRes.erase(std::remove_if(qrRes.begin(), qrRes.end(), [](const QVariant &v) {
                return v.toMap().value(QStringLiteral("kind")).toString() == QStringLiteral("math");
            }), qrRes.end());
        }

        // Rank app entries by fuzzy + launch frequency
        std::stable_sort(qrRes.begin(), qrRes.end(), [&](const QVariant &a, const QVariant &b) {
            const auto ma = a.toMap(), mb = b.toMap();
            const QString ka = ma.value(QStringLiteral("kind")).toString();
            const QString kb = mb.value(QStringLiteral("kind")).toString();
            if (ka == QStringLiteral("math") || kb == QStringLiteral("math")) return ka == QStringLiteral("math");
            const QString ta = ma.value(QStringLiteral("title")).toString();
            const QString tb = mb.value(QStringLiteral("title")).toString();
            const int sa = (m_cfg.enableFuzzy ? fuzzyScore(q, ta) : 50) + qMin(40, m_history.value(ta, 0) * 6);
            const int sb = (m_cfg.enableFuzzy ? fuzzyScore(q, tb) : 50) + qMin(40, m_history.value(tb, 0) * 6);
            return sa > sb;
        });

        for (const QVariant &v : qrRes) {
            if (m_currentEntries.size() >= m_cfg.maxResults) break;
            m_currentEntries.append(v);
        }

        if (!m_currentEntries.isEmpty()) {
            const QString k0 = m_currentEntries.first().toMap().value(QStringLiteral("kind")).toString();
            if (q.startsWith('!')) m_modeBadge->setText(QStringLiteral("TERM"));
            else if (k0 == QStringLiteral("math")) m_modeBadge->setText(QStringLiteral("CALC"));
            else if (k0 == QStringLiteral("url")) m_modeBadge->setText(QStringLiteral("WEB"));
            else if (k0 == QStringLiteral("action")) m_modeBadge->setText(QStringLiteral("SYS"));
            else if (k0 == QStringLiteral("app")) m_modeBadge->setText(QStringLiteral("APP"));
            else m_modeBadge->setText(QStringLiteral("EXEC"));
        }
    }

    for (const QVariant &v : m_currentEntries) {
        const QVariantMap m = v.toMap();
        const QString title = m.value(QStringLiteral("title")).toString();
        const QString sub = m.value(QStringLiteral("subtitle")).toString();
        const QString kind = m.value(QStringLiteral("kind")).toString();
        const QString iconName = m.value(QStringLiteral("icon")).toString();

        QIcon ico;
        if (!iconName.isEmpty()) ico = QIcon::fromTheme(iconName);
        if (ico.isNull()) {
            if (kind == QStringLiteral("math")) ico = QIcon::fromTheme(QStringLiteral("accessories-calculator"));
            else if (kind == QStringLiteral("url")) ico = QIcon::fromTheme(QStringLiteral("internet-web-browser"));
            else if (kind == QStringLiteral("file")) ico = QIcon::fromTheme(QStringLiteral("folder"));
            else if (kind == QStringLiteral("terminal")) ico = QIcon::fromTheme(QStringLiteral("utilities-terminal"));
            else ico = QIcon::fromTheme(QStringLiteral("application-x-executable"));
        }

        const QString display = sub.isEmpty() ? title : (title + QStringLiteral("   ·   ") + sub);
        auto *item = new QListWidgetItem(ico, display);
        item->setSizeHint(QSize(0, 44));
        m_list->addItem(item);
    }

    m_list->setVisible(m_list->count() > 0);
    if (m_list->count() > 0) m_list->setCurrentRow(0);
    updateWindowHeight();
}

void RunnerWindow::updateWindowHeight() {
    const int baseH = 98;
    const int rows = qMin(m_list->count(), qMin(m_cfg.maxResults, 8));
    const int listH = rows > 0 ? (rows * 48 + 10) : 0;
    m_list->setFixedHeight(listH);
    setFixedHeight(baseH + listH);
}

void RunnerWindow::activateCurrent(bool forceTerminal) {
    const QString raw = m_input->text().trimmed();
    if (raw.isEmpty() && m_currentEntries.isEmpty()) {
        hide();
        return;
    }

    if (forceTerminal || raw.startsWith('!')) {
        m_quickRun.executeInTerminal(raw);
        hide();
        return;
    }

    const int row = m_list->currentRow();
    if (row >= 0 && row < m_currentEntries.size()) {
        const QVariantMap entry = m_currentEntries.at(row).toMap();
        const QString kind = entry.value(QStringLiteral("kind")).toString();
        const QString exec = entry.value(QStringLiteral("exec")).toString();

        if (kind == QStringLiteral("math")) {
            if (QClipboard *cb = QGuiApplication::clipboard()) cb->setText(exec);
            m_footerLeft->setText(QStringLiteral("= ") + exec + QStringLiteral("  ·  ") +
                m_theme.t(QStringLiteral("runner_copied"), QStringLiteral("Copied to clipboard!")));
            m_input->setText(exec);
            m_input->selectAll();
            return;
        }
        if (kind == QStringLiteral("url")) {
            QDesktopServices::openUrl(QUrl(exec));
            hide();
            return;
        }
        if (kind == QStringLiteral("file")) {
            QDesktopServices::openUrl(QUrl::fromLocalFile(exec));
            hide();
            return;
        }
        if (kind == QStringLiteral("action")) {
            if (exec == QStringLiteral("runner_settings")) { openSettings(); return; }
            if (exec == QStringLiteral("theme_manager")) {
                QProcess::startDetached(QDir::homePath() + QStringLiteral("/.local/bin/splashy-theme-manager"), {});
            } else if (exec == QStringLiteral("edit_mode")) {
                QProcess::startDetached(QDir::homePath() + QStringLiteral("/.local/bin/splashy-edit-mode"), {});
            } else if (exec == QStringLiteral("lock")) {
                QProcess::startDetached(QStringLiteral("loginctl"), {QStringLiteral("lock-session")});
            } else if (exec == QStringLiteral("suspend")) {
                QProcess::startDetached(QStringLiteral("systemctl"), {QStringLiteral("suspend")});
            } else if (exec == QStringLiteral("reboot")) {
                QProcess::startDetached(QStringLiteral("systemctl"), {QStringLiteral("reboot")});
            } else if (exec == QStringLiteral("poweroff")) {
                QProcess::startDetached(QStringLiteral("systemctl"), {QStringLiteral("poweroff")});
            } else if (exec == QStringLiteral("logout")) {
                QProcess::startDetached(QStringLiteral("qdbus6"), {QStringLiteral("org.kde.Shutdown"), QStringLiteral("/Shutdown"), QStringLiteral("logout")});
            }
            hide();
            return;
        }

        recordLaunch(entry.value(QStringLiteral("title")).toString());
        m_quickRun.executeEntry(entry);
    } else if (!raw.isEmpty()) {
        m_quickRun.execute(raw);
    }
    hide();
}

bool RunnerWindow::eventFilter(QObject *obj, QEvent *event) {
    if (obj == m_input && event->type() == QEvent::KeyPress) {
        auto *ke = static_cast<QKeyEvent *>(event);
        if (ke->key() == Qt::Key_Comma && (ke->modifiers() & Qt::ControlModifier)) {
            openSettings();
            return true;
        }
        if (ke->key() == Qt::Key_Escape) {
            hide();
            return true;
        }
        // Ulauncher-style Tab autocomplete for file browser paths!
        if (ke->key() == Qt::Key_Tab && !(ke->modifiers() & Qt::ShiftModifier)) {
            const int row = m_list->currentRow();
            if (row >= 0 && row < m_currentEntries.size()) {
                const QVariantMap e = m_currentEntries.at(row).toMap();
                if (e.value(QStringLiteral("kind")).toString() == QStringLiteral("file")) {
                    QString p = e.value(QStringLiteral("exec")).toString();
                    if (e.value(QStringLiteral("isDir")).toBool() && !p.endsWith('/')) p += '/';
                    m_input->setText(p);
                    return true;
                }
            }
            if (m_list->count() > 0) {
                m_list->setCurrentRow((m_list->currentRow() + 1) % m_list->count());
            }
            return true;
        }
        if (ke->key() == Qt::Key_Down) {
            if (m_list->count() > 0) m_list->setCurrentRow((m_list->currentRow() + 1) % m_list->count());
            return true;
        }
        if (ke->key() == Qt::Key_Up || ke->key() == Qt::Key_Backtab) {
            if (m_list->count() > 0) m_list->setCurrentRow((m_list->currentRow() - 1 + m_list->count()) % m_list->count());
            return true;
        }
        if (ke->key() == Qt::Key_Return || ke->key() == Qt::Key_Enter) {
            activateCurrent(ke->modifiers() & Qt::ShiftModifier);
            return true;
        }
    }
    return QWidget::eventFilter(obj, event);
}

void RunnerWindow::changeEvent(QEvent *event) {
    if (event->type() == QEvent::ActivationChange && !isActiveWindow() && isVisible() && !m_settingsOpen) {
        hide();
    }
    QWidget::changeEvent(event);
}
