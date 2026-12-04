#include "system_state_monitor.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QDBusPendingCall>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusVariant>

#include <unistd.h>

namespace kdeanimatedgifwp {

SystemStateMonitor::SystemStateMonitor(QObject *parent)
    : QObject(parent)
{
    setupScreenSaverMonitor();
    setupLogindMonitor();
    setupUPowerMonitor();
}

void SystemStateMonitor::setupScreenSaverMonitor()
{
    QDBusConnection sessionBus = QDBusConnection::sessionBus();
    if (!sessionBus.isConnected()) {
        return;
    }

    sessionBus.connect(
        QStringLiteral("org.freedesktop.ScreenSaver"),
        QStringLiteral("/ScreenSaver"),
        QStringLiteral("org.freedesktop.ScreenSaver"),
        QStringLiteral("ActiveChanged"),
        this,
        SLOT(onScreenSaverActiveChanged(bool)));

    // Async initial state query (never blocks plasmashell startup)
    QDBusMessage msg = QDBusMessage::createMethodCall(
        QStringLiteral("org.freedesktop.ScreenSaver"),
        QStringLiteral("/ScreenSaver"),
        QStringLiteral("org.freedesktop.ScreenSaver"),
        QStringLiteral("GetActive"));

    auto *watcher = new QDBusPendingCallWatcher(sessionBus.asyncCall(msg), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher]() {
        QDBusPendingReply<bool> reply = *watcher;
        if (reply.isValid()) {
            onScreenSaverActiveChanged(reply.value());
        }
        watcher->deleteLater();
    });
}

void SystemStateMonitor::setupLogindMonitor()
{
    QDBusConnection systemBus = QDBusConnection::systemBus();
    if (!systemBus.isConnected()) {
        return;
    }

    // Listen for system suspend/resume (PrepareForSleep)
    systemBus.connect(
        QStringLiteral("org.freedesktop.login1"),
        QStringLiteral("/org/freedesktop/login1"),
        QStringLiteral("org.freedesktop.login1.Manager"),
        QStringLiteral("PrepareForSleep"),
        this,
        SLOT(onPrepareForSleep(bool)));

    // Resolve current session object path via PID asynchronously
    QDBusMessage msg = QDBusMessage::createMethodCall(
        QStringLiteral("org.freedesktop.login1"),
        QStringLiteral("/org/freedesktop/login1"),
        QStringLiteral("org.freedesktop.login1.Manager"),
        QStringLiteral("GetSessionByPID"));
    msg << static_cast<quint32>(::getpid());

    auto *watcher = new QDBusPendingCallWatcher(systemBus.asyncCall(msg), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher]() {
        QDBusPendingReply<QDBusObjectPath> reply = *watcher;
        if (reply.isValid() && !reply.value().path().isEmpty()) {
            connectLogindSession(reply.value().path());
        }
        watcher->deleteLater();
    });
}

void SystemStateMonitor::connectLogindSession(const QString &sessionPath)
{
    QDBusConnection systemBus = QDBusConnection::systemBus();
    if (!systemBus.isConnected()) {
        return;
    }

    systemBus.connect(
        QStringLiteral("org.freedesktop.login1"),
        sessionPath,
        QStringLiteral("org.freedesktop.DBus.Properties"),
        QStringLiteral("PropertiesChanged"),
        this,
        SLOT(onLogindPropertiesChanged(QString, QVariantMap, QStringList)));

    QDBusMessage msg = QDBusMessage::createMethodCall(
        QStringLiteral("org.freedesktop.login1"),
        sessionPath,
        QStringLiteral("org.freedesktop.DBus.Properties"),
        QStringLiteral("Get"));
    msg << QStringLiteral("org.freedesktop.login1.Session")
        << QStringLiteral("LockedHint");

    auto *watcher = new QDBusPendingCallWatcher(systemBus.asyncCall(msg), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher]() {
        QDBusPendingReply<QDBusVariant> reply = *watcher;
        if (reply.isValid()) {
            const bool prevLocked = screenLocked();
            m_logindLockedHint = reply.value().variant().toBool();
            if (prevLocked != screenLocked()) {
                emit screenLockedChanged();
            }
        }
        watcher->deleteLater();
    });
}

void SystemStateMonitor::setupUPowerMonitor()
{
    QDBusConnection systemBus = QDBusConnection::systemBus();
    if (!systemBus.isConnected()) {
        return;
    }

    systemBus.connect(
        QStringLiteral("org.freedesktop.UPower"),
        QStringLiteral("/org/freedesktop/UPower"),
        QStringLiteral("org.freedesktop.DBus.Properties"),
        QStringLiteral("PropertiesChanged"),
        this,
        SLOT(onUPowerPropertiesChanged(QString, QVariantMap, QStringList)));

    QDBusMessage msg = QDBusMessage::createMethodCall(
        QStringLiteral("org.freedesktop.UPower"),
        QStringLiteral("/org/freedesktop/UPower"),
        QStringLiteral("org.freedesktop.DBus.Properties"),
        QStringLiteral("Get"));
    msg << QStringLiteral("org.freedesktop.UPower")
        << QStringLiteral("OnBattery");

    auto *watcher = new QDBusPendingCallWatcher(systemBus.asyncCall(msg), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher]() {
        QDBusPendingReply<QDBusVariant> reply = *watcher;
        if (reply.isValid()) {
            const bool val = reply.value().variant().toBool();
            if (m_onBattery != val) {
                m_onBattery = val;
                emit onBatteryChanged();
            }
        }
        watcher->deleteLater();
    });
}

void SystemStateMonitor::onScreenSaverActiveChanged(bool active)
{
    const bool prevLocked = screenLocked();
    m_screenSaverLocked = active;
    if (prevLocked != screenLocked()) {
        emit screenLockedChanged();
    }
}

void SystemStateMonitor::onPrepareForSleep(bool goingToSleep)
{
    if (m_systemSleeping != goingToSleep) {
        m_systemSleeping = goingToSleep;
        emit systemSleepingChanged();
    }
}

void SystemStateMonitor::onLogindPropertiesChanged(const QString &interfaceName,
                                                   const QVariantMap &changedProperties,
                                                   const QStringList &)
{
    if (interfaceName != QLatin1String("org.freedesktop.login1.Session")) {
        return;
    }
    const auto it = changedProperties.constFind(QStringLiteral("LockedHint"));
    if (it != changedProperties.constEnd()) {
        const bool prevLocked = screenLocked();
        m_logindLockedHint = it.value().toBool();
        if (prevLocked != screenLocked()) {
            emit screenLockedChanged();
        }
    }
}

void SystemStateMonitor::onUPowerPropertiesChanged(const QString &interfaceName,
                                                   const QVariantMap &changedProperties,
                                                   const QStringList &)
{
    if (interfaceName != QLatin1String("org.freedesktop.UPower")) {
        return;
    }
    const auto it = changedProperties.constFind(QStringLiteral("OnBattery"));
    if (it != changedProperties.constEnd()) {
        const bool val = it.value().toBool();
        if (m_onBattery != val) {
            m_onBattery = val;
            emit onBatteryChanged();
        }
    }
}

} // namespace kdeanimatedgifwp
