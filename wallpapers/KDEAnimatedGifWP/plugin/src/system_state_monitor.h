#pragma once

#include <QObject>
#include <QString>
#include <QVariantMap>

namespace kdeanimatedgifwp {

/**
 * Purely event-driven D-Bus monitor (zero polling, zero timers) for:
 *  - KDE Screen Locker (org.freedesktop.ScreenSaver ActiveChanged)
 *  - systemd-logind LockedHint & PrepareForSleep (org.freedesktop.login1)
 *  - Battery power state (org.freedesktop.UPower OnBattery)
 */
class SystemStateMonitor : public QObject {
    Q_OBJECT

    Q_PROPERTY(bool screenLocked READ screenLocked NOTIFY screenLockedChanged)
    Q_PROPERTY(bool systemSleeping READ systemSleeping NOTIFY systemSleepingChanged)
    Q_PROPERTY(bool onBattery READ onBattery NOTIFY onBatteryChanged)

public:
    explicit SystemStateMonitor(QObject *parent = nullptr);
    ~SystemStateMonitor() override = default;

    bool screenLocked() const { return m_screenSaverLocked || m_logindLockedHint; }
    bool systemSleeping() const { return m_systemSleeping; }
    bool onBattery() const { return m_onBattery; }

signals:
    void screenLockedChanged();
    void systemSleepingChanged();
    void onBatteryChanged();

private slots:
    void onScreenSaverActiveChanged(bool active);
    void onPrepareForSleep(bool goingToSleep);
    void onLogindPropertiesChanged(const QString &interfaceName,
                                   const QVariantMap &changedProperties,
                                   const QStringList &invalidatedProperties);
    void onUPowerPropertiesChanged(const QString &interfaceName,
                                   const QVariantMap &changedProperties,
                                   const QStringList &invalidatedProperties);

private:
    void setupScreenSaverMonitor();
    void setupLogindMonitor();
    void setupUPowerMonitor();
    void connectLogindSession(const QString &sessionPath);

    bool m_screenSaverLocked = false;
    bool m_logindLockedHint = false;
    bool m_systemSleeping = false;
    bool m_onBattery = false;
};

} // namespace kdeanimatedgifwp
