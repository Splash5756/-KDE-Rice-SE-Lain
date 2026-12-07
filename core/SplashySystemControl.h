#pragma once

#include <QElapsedTimer>
#include <QMap>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QVariantList>

class SplashySystemControl : public QObject {
    Q_OBJECT

    Q_PROPERTY(bool active READ active WRITE setActive NOTIFY activeChanged)
    Q_PROPERTY(int pollRateMs READ pollRateMs WRITE setPollRateMs NOTIFY configChanged)

    // Audio
    Q_PROPERTY(int volume READ volume NOTIFY updated)
    Q_PROPERTY(bool muted READ muted NOTIFY updated)
    Q_PROPERTY(int micVolume READ micVolume NOTIFY updated)
    Q_PROPERTY(bool micMuted READ micMuted NOTIFY updated)
    Q_PROPERTY(QString defaultOutputName READ defaultOutputName NOTIFY updated)
    Q_PROPERTY(QString defaultInputName READ defaultInputName NOTIFY updated)

    // Brightness
    Q_PROPERTY(bool brightnessAvailable READ brightnessAvailable NOTIFY updated)
    Q_PROPERTY(int brightness READ brightness NOTIFY updated)

    // Connectivity & Quick Toggles
    Q_PROPERTY(bool wifiEnabled READ wifiEnabled NOTIFY updated)
    Q_PROPERTY(QString wifiName READ wifiName NOTIFY updated)
    Q_PROPERTY(QString wifiIp READ wifiIp NOTIFY updated)
    Q_PROPERTY(int wifiSignal READ wifiSignal NOTIFY updated)
    Q_PROPERTY(bool bluetoothEnabled READ bluetoothEnabled NOTIFY updated)
    Q_PROPERTY(bool bluetoothConnected READ bluetoothConnected NOTIFY updated)
    Q_PROPERTY(QVariantList connectedBluetoothDevices READ connectedBluetoothDevices NOTIFY updated)
    Q_PROPERTY(QString wifiIconName READ wifiIconName NOTIFY updated)
    Q_PROPERTY(QString bluetoothIconName READ bluetoothIconName NOTIFY updated)
    Q_PROPERTY(QString batteryIconName READ batteryIconName NOTIFY updated)
    Q_PROPERTY(QString audioIconName READ audioIconName NOTIFY updated)
    Q_PROPERTY(QString brightnessIconName READ brightnessIconName NOTIFY updated)
    Q_PROPERTY(bool nightLightEnabled READ nightLightEnabled NOTIFY updated)
    Q_PROPERTY(bool dndEnabled READ dndEnabled NOTIFY updated)

    // Lists for expandable Control Center sub-pages
    Q_PROPERTY(QVariantList wifiNetworks READ wifiNetworks NOTIFY listsUpdated)
    Q_PROPERTY(QVariantList bluetoothDevices READ bluetoothDevices NOTIFY listsUpdated)
    Q_PROPERTY(QVariantList audioSinks READ audioSinks NOTIFY listsUpdated)
    Q_PROPERTY(QVariantList audioSources READ audioSources NOTIFY listsUpdated)
    Q_PROPERTY(QVariantList appStreams READ appStreams NOTIFY listsUpdated)
    Q_PROPERTY(QString actionStatus READ actionStatus NOTIFY listsUpdated)

    // Battery & Power Profile
    Q_PROPERTY(bool batteryPresent READ batteryPresent NOTIFY updated)
    Q_PROPERTY(int batteryPercent READ batteryPercent NOTIFY updated)
    Q_PROPERTY(QString batteryStatus READ batteryStatus NOTIFY updated)
    Q_PROPERTY(int batteryMinutesRemaining READ batteryMinutesRemaining NOTIFY updated)
    Q_PROPERTY(double batteryPowerWatts READ batteryPowerWatts NOTIFY updated)
    Q_PROPERTY(QString powerProfile READ powerProfile NOTIFY updated)

    // Applications catalog for Panel.Splashy.AppsIsland
    Q_PROPERTY(QVariantList allApps READ allApps NOTIFY appsChanged)
    Q_PROPERTY(QStringList categories READ categories NOTIFY appsChanged)

    // User account info (KDE Kickoff-style profile section)
    Q_PROPERTY(QString userName READ userName NOTIFY userChanged)
    Q_PROPERTY(QString userFullName READ userFullName NOTIFY userChanged)
    Q_PROPERTY(QString userHost READ userHost NOTIFY userChanged)
    Q_PROPERTY(QString userAvatarUrl READ userAvatarUrl NOTIFY userChanged)

public:
    explicit SplashySystemControl(QObject *parent = nullptr);

    bool active() const { return m_active; }
    int pollRateMs() const { return m_pollRateMs; }
    int volume() const { return m_volume; }
    bool muted() const { return m_muted; }
    int micVolume() const { return m_micVolume; }
    bool micMuted() const { return m_micMuted; }
    QString defaultOutputName() const { return m_defaultOutputName; }
    QString defaultInputName() const { return m_defaultInputName; }
    bool brightnessAvailable() const { return m_brightnessAvailable; }
    int brightness() const { return m_brightness; }
    bool wifiEnabled() const { return m_wifiEnabled; }
    QString wifiName() const { return m_wifiName; }
    QString wifiIp() const { return m_wifiIp; }
    int wifiSignal() const { return m_wifiSignal; }
    bool bluetoothEnabled() const { return m_bluetoothEnabled; }
    bool bluetoothConnected() const { return m_bluetoothConnected; }
    QVariantList connectedBluetoothDevices() const { return m_connectedBluetoothDevices; }
    QString wifiIconName() const;
    QString bluetoothIconName() const;
    QString batteryIconName() const;
    QString audioIconName() const;
    QString brightnessIconName() const;
    bool nightLightEnabled() const { return m_nightLightEnabled; }
    bool dndEnabled() const { return m_dndEnabled; }
    bool batteryPresent() const { return m_batteryPresent; }
    int batteryPercent() const { return m_batteryPercent; }
    QString batteryStatus() const { return m_batteryStatus; }
    int batteryMinutesRemaining() const { return m_batteryMinutesRemaining; }
    double batteryPowerWatts() const { return m_batteryPowerWatts; }
    QString powerProfile() const { return m_powerProfile; }
    QVariantList allApps() const { return m_allApps; }
    QStringList categories() const { return m_categories; }
    QVariantList wifiNetworks() const { return m_wifiNetworks; }
    QVariantList bluetoothDevices() const { return m_bluetoothDevices; }
    QVariantList audioSinks() const { return m_audioSinks; }
    QVariantList audioSources() const { return m_audioSources; }
    QVariantList appStreams() const { return m_appStreams; }
    QString actionStatus() const { return m_actionStatus; }
    QString userName() const { return m_userName; }
    QString userFullName() const { return m_userFullName; }
    QString userHost() const { return m_userHost; }
    QString userAvatarUrl() const { return m_userAvatarUrl; }

    void setActive(bool a);
    void setPollRateMs(int ms);

    Q_INVOKABLE void refreshNow();
    Q_INVOKABLE void refreshHoverDetails();
    Q_INVOKABLE void setVolume(int percent);
    Q_INVOKABLE void toggleMute();
    Q_INVOKABLE void setMicVolume(int percent);
    Q_INVOKABLE void toggleMicMute();
    Q_INVOKABLE void setBrightness(int percent);
    Q_INVOKABLE void toggleWifi();
    Q_INVOKABLE void toggleBluetooth();
    Q_INVOKABLE void toggleNightLight();
    Q_INVOKABLE void toggleDnd();
    Q_INVOKABLE void scanWifi();
    Q_INVOKABLE void connectWifi(const QString &ssid, const QString &password = QString());
    Q_INVOKABLE void disconnectWifi();
    Q_INVOKABLE void forgetWifi(const QString &ssid);
    Q_INVOKABLE void refreshBluetoothDevices();
    Q_INVOKABLE void scanBluetooth();
    Q_INVOKABLE void toggleBluetoothDevice(const QString &mac, bool connected);
    Q_INVOKABLE void refreshAudioSinks();
    Q_INVOKABLE void setDefaultSink(const QString &sinkName);
    Q_INVOKABLE void setDefaultSource(const QString &sourceName);
    Q_INVOKABLE void setAppStreamVolume(int streamId, int percent);
    Q_INVOKABLE void toggleAppStreamMute(int streamId);
    Q_INVOKABLE void openKcm(const QString &kcmModule);
    Q_INVOKABLE void toggleSafeEditMode();
    Q_INVOKABLE void switchVirtualDesktop(int desktopNumber, const QString &desktopId = QString());
    Q_INVOKABLE void createVirtualDesktop(int position = -1, const QString &name = QString());
    Q_INVOKABLE void removeVirtualDesktop(const QString &desktopId);
    Q_INVOKABLE void cyclePowerProfile();
    Q_INVOKABLE void stepPowerProfile(int delta);
    Q_INVOKABLE void powerAction(const QString &action); // lock | suspend | reboot | poweroff | logout
    Q_INVOKABLE void launchThemeManager();
    Q_INVOKABLE void openUserSettings();
    Q_INVOKABLE void refreshUserInfo();
    Q_INVOKABLE void launchApp(const QString &execCmd, bool inTerminal = false);
    Q_INVOKABLE void reloadApps();
    Q_INVOKABLE QVariantList filterApps(const QString &query, const QString &category) const;

signals:
    void activeChanged();
    void configChanged();
    void updated();
    void appsChanged();
    void listsUpdated();
    void userChanged();

private slots:
    void onDbusBrightnessChanged(const QString &displayName, int brightness, const QString &client, const QString &context);
    void onDbusDisplaysChanged(const QString &displayName);

private:
    void detectBacklight();
    void refreshBrightnessDisplays();
    void readBattery();
    void readBrightness();
    void readAudio();
    void readAudioDeviceNames();
    void readNetworkAndBt();
    void readConnectedBluetoothDetails(const QString &btConnOut);
    void readPowerProfile();

    QTimer m_timer;
    bool m_active = true;
    int m_pollRateMs = 3000;

    int m_volume = 50;
    bool m_muted = false;
    int m_micVolume = 100;
    bool m_micMuted = false;
    QString m_defaultOutputName;
    QString m_defaultInputName;
    bool m_brightnessAvailable = false;
    int m_brightness = 100;
    QString m_backlightDir;
    int m_backlightMax = 100;
    QMap<QString, int> m_dbusDisplayMax;
    QString m_primaryBrightnessDisplay;
    QElapsedTimer m_lastBrightnessWrite;
    QElapsedTimer m_lastPowerdevilHeal;
    QElapsedTimer m_lastAudioWrite;

    bool m_wifiEnabled = true;
    QString m_wifiName;
    QString m_wifiIp;
    int m_wifiSignal = 0;
    bool m_bluetoothEnabled = false;
    bool m_bluetoothConnected = false;
    QVariantList m_connectedBluetoothDevices;
    bool m_nightLightEnabled = false;
    bool m_dndEnabled = false;
    uint m_dndCookie = 0;

    bool m_batteryPresent = false;
    QString m_batteryDir;
    int m_batteryPercent = 100;
    QString m_batteryStatus = QStringLiteral("Full");
    int m_batteryMinutesRemaining = -1;
    double m_batteryPowerWatts = 0.0;
    QString m_powerProfile = QStringLiteral("balanced");

    QVariantList m_allApps;
    QStringList m_categories;
    QVariantList m_wifiNetworks;
    QVariantList m_bluetoothDevices;
    QVariantList m_audioSinks;
    QVariantList m_audioSources;
    QVariantList m_appStreams;
    QString m_actionStatus;

    QString m_userName;
    QString m_userFullName;
    QString m_userHost;
    QString m_userAvatarUrl;
};
