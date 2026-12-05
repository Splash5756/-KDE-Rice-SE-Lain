#include "RunnerConfig.h"
#include "RunnerWindow.h"

#include <QApplication>
#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusReply>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("App.Splashy.Runner"));
    app.setDesktopFileName(QStringLiteral("App.Splashy.Runner"));
    app.setQuitOnLastWindowClosed(false);

    bool smartMode = false;
    bool openSettingsFlag = false;
    for (int i = 1; i < argc; ++i) {
        const QString arg = QString::fromLocal8Bit(argv[i]);
        if (arg == QStringLiteral("--smart")) smartMode = true;
        else if (arg == QStringLiteral("--settings")) openSettingsFlag = true;
    }

    // 1. Smart mode: if user enabled preferDesktopWidget & desktop QuickRun is unobscured, focus it!
    if (smartMode && !openSettingsFlag) {
        RunnerConfig cfg;
        cfg.load();
        if (cfg.preferDesktopWidget) {
            QDBusInterface qrIface(
                QStringLiteral("org.splashy.QuickRun"),
                QStringLiteral("/QuickRun"),
                QStringLiteral("org.splashy.QuickRun"),
                QDBusConnection::sessionBus());
            if (qrIface.isValid()) {
                QDBusReply<bool> rep = qrIface.call(QStringLiteral("tryFocusWidget"));
                if (rep.isValid() && rep.value()) {
                    return 0;
                }
            }
        }
    }

    // 2. Single-instance toggle or settings trigger via D-Bus
    {
        QDBusInterface runIface(
            QStringLiteral("org.splashy.Runner"),
            QStringLiteral("/Runner"),
            QStringLiteral("org.splashy.Runner"),
            QDBusConnection::sessionBus());
        if (runIface.isValid()) {
            runIface.call(openSettingsFlag ? QStringLiteral("showSettingsDialog") : QStringLiteral("toggle"));
            return 0;
        }
    }

    RunnerWindow w;
    if (openSettingsFlag) {
        w.openSettings();
        return 0;
    }
    w.showCentered();
    return app.exec();
}
