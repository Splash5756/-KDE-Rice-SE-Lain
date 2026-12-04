#pragma once

#include <QObject>

class SplashyPowerMonitor : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool screenLocked READ screenLocked NOTIFY stateChanged)
    Q_PROPERTY(bool systemSleeping READ systemSleeping NOTIFY stateChanged)
    Q_PROPERTY(bool fullscreenActive READ fullscreenActive WRITE setFullscreenActive NOTIFY stateChanged)
    Q_PROPERTY(bool maximizedActive READ maximizedActive WRITE setMaximizedActive NOTIFY stateChanged)
    Q_PROPERTY(bool sleepOnLock READ sleepOnLock WRITE setSleepOnLock NOTIFY stateChanged)
    Q_PROPERTY(bool sleepOnFullscreen READ sleepOnFullscreen WRITE setSleepOnFullscreen NOTIFY stateChanged)
    Q_PROPERTY(bool sleepOnMaximized READ sleepOnMaximized WRITE setSleepOnMaximized NOTIFY stateChanged)
    Q_PROPERTY(bool ignorePowerSleep READ ignorePowerSleep WRITE setIgnorePowerSleep NOTIFY stateChanged)
    Q_PROPERTY(bool shouldSleep READ shouldSleep NOTIFY stateChanged)

public:
    explicit SplashyPowerMonitor(QObject *parent = nullptr);

    bool screenLocked() const { return m_screenLocked; }
    bool systemSleeping() const { return m_systemSleeping; }
    bool fullscreenActive() const { return m_fullscreenActive; }
    bool maximizedActive() const { return m_maximizedActive; }
    bool sleepOnLock() const { return m_sleepOnLock; }
    bool sleepOnFullscreen() const { return m_sleepOnFullscreen; }
    bool sleepOnMaximized() const { return m_sleepOnMaximized; }
    bool ignorePowerSleep() const { return m_ignorePowerSleep; }
    bool shouldSleep() const;

    void setFullscreenActive(bool v);
    void setMaximizedActive(bool v);
    void setSleepOnLock(bool v);
    void setSleepOnFullscreen(bool v);
    void setSleepOnMaximized(bool v);
    void setIgnorePowerSleep(bool v);

signals:
    void stateChanged();

private slots:
    void onScreenSaverActiveChanged(bool active);
    void onPrepareForSleep(bool sleeping);

private:
    bool m_screenLocked = false;
    bool m_systemSleeping = false;
    bool m_fullscreenActive = false;
    bool m_maximizedActive = false;
    bool m_sleepOnLock = true;
    bool m_sleepOnFullscreen = true;
    bool m_sleepOnMaximized = true;
    bool m_ignorePowerSleep = false;
};
