#include "SplashyPowerMonitor.h"

#include <QDBusConnection>

SplashyPowerMonitor::SplashyPowerMonitor(QObject *parent)
    : QObject(parent) {
    QDBusConnection::sessionBus().connect(
        QStringLiteral("org.freedesktop.ScreenSaver"),
        QStringLiteral("/ScreenSaver"),
        QStringLiteral("org.freedesktop.ScreenSaver"),
        QStringLiteral("ActiveChanged"),
        this,
        SLOT(onScreenSaverActiveChanged(bool)));

    QDBusConnection::sessionBus().connect(
        QStringLiteral("org.kde.screensaver"),
        QStringLiteral("/ScreenSaver"),
        QStringLiteral("org.freedesktop.ScreenSaver"),
        QStringLiteral("ActiveChanged"),
        this,
        SLOT(onScreenSaverActiveChanged(bool)));

    QDBusConnection::systemBus().connect(
        QStringLiteral("org.freedesktop.login1"),
        QStringLiteral("/org/freedesktop/login1"),
        QStringLiteral("org.freedesktop.login1.Manager"),
        QStringLiteral("PrepareForSleep"),
        this,
        SLOT(onPrepareForSleep(bool)));
}

bool SplashyPowerMonitor::shouldSleep() const {
    if (m_ignorePowerSleep) return false;
    if (m_systemSleeping) return true;
    if (m_sleepOnLock && m_screenLocked) return true;
    if (m_sleepOnFullscreen && m_fullscreenActive) return true;
    if (m_sleepOnMaximized && m_maximizedActive) return true;
    return false;
}

void SplashyPowerMonitor::setFullscreenActive(bool v) {
    if (m_fullscreenActive == v) return;
    m_fullscreenActive = v;
    emit stateChanged();
}

void SplashyPowerMonitor::setMaximizedActive(bool v) {
    if (m_maximizedActive == v) return;
    m_maximizedActive = v;
    emit stateChanged();
}

void SplashyPowerMonitor::setSleepOnLock(bool v) {
    if (m_sleepOnLock == v) return;
    m_sleepOnLock = v;
    emit stateChanged();
}

void SplashyPowerMonitor::setSleepOnFullscreen(bool v) {
    if (m_sleepOnFullscreen == v) return;
    m_sleepOnFullscreen = v;
    emit stateChanged();
}

void SplashyPowerMonitor::setSleepOnMaximized(bool v) {
    if (m_sleepOnMaximized == v) return;
    m_sleepOnMaximized = v;
    emit stateChanged();
}

void SplashyPowerMonitor::setIgnorePowerSleep(bool v) {
    if (m_ignorePowerSleep == v) return;
    m_ignorePowerSleep = v;
    emit stateChanged();
}

void SplashyPowerMonitor::onScreenSaverActiveChanged(bool active) {
    if (m_screenLocked == active) return;
    m_screenLocked = active;
    emit stateChanged();
}

void SplashyPowerMonitor::onPrepareForSleep(bool sleeping) {
    if (m_systemSleeping == sleeping) return;
    m_systemSleeping = sleeping;
    emit stateChanged();
}
