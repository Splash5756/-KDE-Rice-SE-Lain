#include "SplashySystemControl.h"
#include "SplashyThemeEngine.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QDBusPendingCallWatcher>
#include <QDBusReply>
#include <QDBusVariant>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QRegularExpression>
#include <QSet>
#include <QStandardPaths>
#include <QSysInfo>
#include <QUrl>
#include <algorithm>
#include <pwd.h>
#include <unistd.h>

namespace {
QString readSmallFile(const QString &path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return {};
    return QString::fromUtf8(f.readAll()).trimmed();
}

QString runQuick(const QString &prog, const QStringList &args, int timeoutMs = 400, bool forceCLocale = true) {
    QProcess p;
    if (forceCLocale) {
        QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
        env.insert(QStringLiteral("LC_ALL"), QStringLiteral("C"));
        env.insert(QStringLiteral("LANG"), QStringLiteral("C"));
        p.setProcessEnvironment(env);
    }
    p.start(prog, args);
    if (!p.waitForFinished(timeoutMs)) {
        p.kill();
        p.waitForFinished(100);
        return {};
    }
    return QString::fromUtf8(p.readAllStandardOutput()).trimmed();
}
} // namespace

SplashySystemControl::SplashySystemControl(QObject *parent)
    : QObject(parent) {
    detectBacklight();
    refreshBrightnessDisplays();

    // Subscribe to KDE Plasma 6.2+ org.kde.ScreenBrightness live D-Bus signals
    // (handles Fn+Brightness keys AND display re-enumeration after suspend/resume!)
    QDBusConnection bus = QDBusConnection::sessionBus();
    bus.connect(QStringLiteral("org.kde.ScreenBrightness"),
                QStringLiteral("/org/kde/ScreenBrightness"),
                QStringLiteral("org.kde.ScreenBrightness"),
                QStringLiteral("BrightnessChanged"),
                this, SLOT(onDbusBrightnessChanged(QString,int,QString,QString)));
    bus.connect(QStringLiteral("org.kde.ScreenBrightness"),
                QStringLiteral("/org/kde/ScreenBrightness"),
                QStringLiteral("org.kde.ScreenBrightness"),
                QStringLiteral("DisplayAdded"),
                this, SLOT(onDbusDisplaysChanged(QString)));
    bus.connect(QStringLiteral("org.kde.ScreenBrightness"),
                QStringLiteral("/org/kde/ScreenBrightness"),
                QStringLiteral("org.kde.ScreenBrightness"),
                QStringLiteral("DisplayRemoved"),
                this, SLOT(onDbusDisplaysChanged(QString)));

    QDir psDir(QStringLiteral("/sys/class/power_supply"));
    for (const QString &e : psDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        const QString base = psDir.filePath(e);
        if (readSmallFile(base + QStringLiteral("/type")) == QStringLiteral("Battery")) {
            m_batteryDir = base;
            m_batteryPresent = true;
            break;
        }
    }

    reloadApps();
    refreshUserInfo();

    connect(&m_timer, &QTimer::timeout, this, &SplashySystemControl::refreshNow);
    m_timer.setInterval(m_pollRateMs);
    if (m_active) {
        refreshNow();
        m_timer.start();
    }
}

void SplashySystemControl::detectBacklight() {
    QDir blDir(QStringLiteral("/sys/class/backlight"));
    const QStringList entries = blDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    if (!entries.isEmpty()) {
        m_backlightDir = blDir.filePath(entries.first());
        bool ok = false;
        const int mx = readSmallFile(m_backlightDir + QStringLiteral("/max_brightness")).toInt(&ok);
        if (ok && mx > 0) {
            m_backlightMax = mx;
            m_brightnessAvailable = true;
        }
    }
}

void SplashySystemControl::refreshBrightnessDisplays() {
    m_dbusDisplayMax.clear();
    m_primaryBrightnessDisplay.clear();

    QDBusConnection bus = QDBusConnection::sessionBus();
    QDBusMessage getNames = QDBusMessage::createMethodCall(
        QStringLiteral("org.kde.ScreenBrightness"),
        QStringLiteral("/org/kde/ScreenBrightness"),
        QStringLiteral("org.freedesktop.DBus.Properties"),
        QStringLiteral("Get"));
    getNames << QStringLiteral("org.kde.ScreenBrightness") << QStringLiteral("DisplaysDBusNames");
    const QDBusMessage rep = bus.call(getNames, QDBus::Block, 300);
    if (rep.type() != QDBusMessage::ReplyMessage || rep.arguments().isEmpty()) {
        return;
    }

    const QVariant v = rep.arguments().first();
    const QStringList names = v.canConvert<QDBusVariant>()
        ? v.value<QDBusVariant>().variant().toStringList()
        : v.toStringList();

    for (const QString &disp : names) {
        if (disp.isEmpty()) continue;
        QDBusMessage getAll = QDBusMessage::createMethodCall(
            QStringLiteral("org.kde.ScreenBrightness"),
            QStringLiteral("/org/kde/ScreenBrightness/") + disp,
            QStringLiteral("org.freedesktop.DBus.Properties"),
            QStringLiteral("GetAll"));
        getAll << QStringLiteral("org.kde.ScreenBrightness.Display");
        const QDBusMessage dRep = bus.call(getAll, QDBus::Block, 300);
        if (dRep.type() != QDBusMessage::ReplyMessage || dRep.arguments().isEmpty()) continue;

        QVariantMap props;
        const QVariant arg0 = dRep.arguments().first();
        if (arg0.canConvert<QDBusArgument>()) {
            arg0.value<QDBusArgument>() >> props;
        } else {
            props = arg0.toMap();
        }
        const int maxB = props.value(QStringLiteral("MaxBrightness")).toInt();
        const int curB = props.value(QStringLiteral("Brightness")).toInt();
        const bool isInternal = props.value(QStringLiteral("IsInternal")).toBool();
        if (maxB > 0) {
            m_dbusDisplayMax.insert(disp, maxB);
            m_brightnessAvailable = true;
            if (m_primaryBrightnessDisplay.isEmpty() || isInternal) {
                m_primaryBrightnessDisplay = disp;
                if (!m_lastBrightnessWrite.isValid() || m_lastBrightnessWrite.elapsed() >= 900) {
                    m_brightness = qBound(0, int(qRound(100.0 * curB / maxB)), 100);
                }
            }
        }
    }
}

void SplashySystemControl::onDbusBrightnessChanged(const QString &displayName, int brightness, const QString &, const QString &) {
    if (m_lastBrightnessWrite.isValid() && m_lastBrightnessWrite.elapsed() < 500) return;
    if (!m_dbusDisplayMax.contains(displayName)) {
        refreshBrightnessDisplays();
    }
    const int maxB = m_dbusDisplayMax.value(displayName, 0);
    if (maxB > 0 && (displayName == m_primaryBrightnessDisplay || m_primaryBrightnessDisplay.isEmpty())) {
        const int pct = qBound(0, int(qRound(100.0 * brightness / maxB)), 100);
        if (pct != m_brightness) {
            m_brightness = pct;
            emit updated();
        }
    }
}

void SplashySystemControl::onDbusDisplaysChanged(const QString &) {
    refreshBrightnessDisplays();
    emit updated();
}

void SplashySystemControl::setActive(bool a) {
    if (m_active == a) return;
    m_active = a;
    if (m_active) {
        refreshNow();
        m_timer.start(m_pollRateMs);
    } else {
        m_timer.stop();
    }
    emit activeChanged();
}

void SplashySystemControl::setPollRateMs(int ms) {
    const int c = qBound(1000, ms, 60000);
    if (m_pollRateMs == c) return;
    m_pollRateMs = c;
    m_timer.setInterval(m_pollRateMs);
    emit configChanged();
}

void SplashySystemControl::refreshNow() {
    readBattery();
    readBrightness();
    readAudio();
    readAudioDeviceNames();
    readNetworkAndBt();
    readPowerProfile();
    emit updated();
}

void SplashySystemControl::refreshHoverDetails() {
    readBattery();
    readAudio();
    readAudioDeviceNames();
    readNetworkAndBt();
    readPowerProfile();
    emit updated();
}

void SplashySystemControl::readBattery() {
    if (!m_batteryPresent || m_batteryDir.isEmpty()) return;
    m_batteryPercent = readSmallFile(m_batteryDir + QStringLiteral("/capacity")).toInt();
    m_batteryStatus = readSmallFile(m_batteryDir + QStringLiteral("/status"));
    m_batteryMinutesRemaining = -1;
    m_batteryPowerWatts = 0.0;

    auto readDouble = [&](const QString &file) -> double {
        bool ok = false;
        const double v = readSmallFile(m_batteryDir + QLatin1Char('/') + file).toDouble(&ok);
        return ok ? v : -1.0;
    };

    const bool charging = m_batteryStatus.contains(QStringLiteral("Charging"), Qt::CaseInsensitive)
        && !m_batteryStatus.contains(QStringLiteral("Discharging"), Qt::CaseInsensitive);
    const bool discharging = m_batteryStatus.contains(QStringLiteral("Discharging"), Qt::CaseInsensitive);

    const double energyNow = readDouble(QStringLiteral("energy_now"));
    const double energyFull = readDouble(QStringLiteral("energy_full"));
    const double powerNow = readDouble(QStringLiteral("power_now"));

    if (energyNow >= 0.0 && energyFull > 0.0 && powerNow > 1000.0) {
        m_batteryPowerWatts = powerNow / 1000000.0;
        double hours = -1.0;
        if (discharging) hours = energyNow / powerNow;
        else if (charging && energyFull > energyNow) hours = (energyFull - energyNow) / powerNow;
        if (hours > 0.0) {
            const int mins = int(qRound(hours * 60.0));
            if (mins >= 1 && mins <= 99 * 60) m_batteryMinutesRemaining = mins;
        }
        return;
    }

    const double chargeNow = readDouble(QStringLiteral("charge_now"));
    const double chargeFull = readDouble(QStringLiteral("charge_full"));
    const double currentNow = readDouble(QStringLiteral("current_now"));
    const double voltageNow = readDouble(QStringLiteral("voltage_now"));

    if (currentNow > 1000.0 && voltageNow > 1000.0) {
        m_batteryPowerWatts = (currentNow / 1000000.0) * (voltageNow / 1000000.0);
    }
    if (chargeNow >= 0.0 && chargeFull > 0.0 && currentNow > 1000.0) {
        double hours = -1.0;
        if (discharging) hours = chargeNow / currentNow;
        else if (charging && chargeFull > chargeNow) hours = (chargeFull - chargeNow) / currentNow;
        if (hours > 0.0) {
            const int mins = int(qRound(hours * 60.0));
            if (mins >= 1 && mins <= 99 * 60) m_batteryMinutesRemaining = mins;
        }
    }
}

void SplashySystemControl::readBrightness() {
    // Grace window right after user moves the slider so stale polls never snap the thumb back
    if (m_lastBrightnessWrite.isValid() && m_lastBrightnessWrite.elapsed() < 900) return;

    // 1. Prefer KDE Plasma 6.2+ org.kde.ScreenBrightness (covers internal + external monitors & suspend/resume!)
    if (m_dbusDisplayMax.isEmpty()) {
        refreshBrightnessDisplays();
    }
    if (!m_primaryBrightnessDisplay.isEmpty()) {
        const int maxB = m_dbusDisplayMax.value(m_primaryBrightnessDisplay, 0);
        if (maxB > 0) {
            QDBusMessage getCur = QDBusMessage::createMethodCall(
                QStringLiteral("org.kde.ScreenBrightness"),
                QStringLiteral("/org/kde/ScreenBrightness/") + m_primaryBrightnessDisplay,
                QStringLiteral("org.freedesktop.DBus.Properties"),
                QStringLiteral("Get"));
            getCur << QStringLiteral("org.kde.ScreenBrightness.Display") << QStringLiteral("Brightness");
            const QDBusMessage rep = QDBusConnection::sessionBus().call(getCur, QDBus::Block, 250);
            if (rep.type() == QDBusMessage::ReplyMessage && !rep.arguments().isEmpty()) {
                const QVariant v = rep.arguments().first();
                const int curB = v.canConvert<QDBusVariant>() ? v.value<QDBusVariant>().variant().toInt() : v.toInt();
                m_brightness = qBound(0, int(qRound(100.0 * curB / maxB)), 100);
                return;
            }
            // Display object disappeared (e.g. suspend/resume re-enumeration) -> re-discover!
            refreshBrightnessDisplays();
            if (!m_primaryBrightnessDisplay.isEmpty()) return;
        }
    }

    // 2. Fallback to sysfs backlight
    if (!m_brightnessAvailable || m_backlightDir.isEmpty()) return;
    const int cur = readSmallFile(m_backlightDir + QStringLiteral("/brightness")).toInt();
    m_brightness = qBound(0, int(qRound(100.0 * cur / m_backlightMax)), 100);
}

void SplashySystemControl::readAudio() {
    if (m_lastAudioWrite.isValid() && m_lastAudioWrite.elapsed() < 800) return;

    const QString volOut = runQuick(QStringLiteral("pactl"), {QStringLiteral("get-sink-volume"), QStringLiteral("@DEFAULT_SINK@")});
    static const QRegularExpression pctRe(QStringLiteral("(\\d+)%"));
    const auto m = pctRe.match(volOut);
    if (m.hasMatch()) m_volume = qBound(0, m.captured(1).toInt(), 150);

    const QString muteOut = runQuick(QStringLiteral("pactl"), {QStringLiteral("get-sink-mute"), QStringLiteral("@DEFAULT_SINK@")});
    m_muted = muteOut.contains(QStringLiteral("yes"), Qt::CaseInsensitive);

    const QString mVol = runQuick(QStringLiteral("pactl"), {QStringLiteral("get-source-volume"), QStringLiteral("@DEFAULT_SOURCE@")});
    const auto mm = pctRe.match(mVol);
    if (mm.hasMatch()) m_micVolume = qBound(0, mm.captured(1).toInt(), 150);

    const QString mMute = runQuick(QStringLiteral("pactl"), {QStringLiteral("get-source-mute"), QStringLiteral("@DEFAULT_SOURCE@")});
    m_micMuted = mMute.contains(QStringLiteral("yes"), Qt::CaseInsensitive);
}

void SplashySystemControl::readAudioDeviceNames() {
    const QString defSink = runQuick(QStringLiteral("pactl"), {QStringLiteral("get-default-sink")}, 500, true);
    if (!defSink.isEmpty()) {
        const QString rawSinks = runQuick(QStringLiteral("pactl"), {QStringLiteral("list"), QStringLiteral("sinks")}, 700, false);
        QString curName, curDesc;
        bool matched = false;
        auto check = [&]() {
            if (curName == defSink && !curDesc.isEmpty()) {
                m_defaultOutputName = curDesc;
                matched = true;
            }
            curName.clear();
            curDesc.clear();
        };
        for (const QString &line : rawSinks.split('\n')) {
            const QString t = line.trimmed();
            if (t.startsWith(QStringLiteral("Sink #")) || t.startsWith(QStringLiteral("Hedef #"))) {
                check();
                if (matched) break;
            } else if (t.startsWith(QStringLiteral("Name:")) || t.startsWith(QStringLiteral("Ad:"))) {
                curName = t.section(':', 1).trimmed();
            } else if (t.startsWith(QStringLiteral("Description:")) || t.startsWith(QStringLiteral("Açıklama:"))) {
                curDesc = t.section(':', 1).trimmed();
            }
        }
        if (!matched) check();
        if (!matched) m_defaultOutputName = defSink;
    }

    const QString defSrc = runQuick(QStringLiteral("pactl"), {QStringLiteral("get-default-source")}, 500, true);
    if (!defSrc.isEmpty()) {
        const QString rawSrcs = runQuick(QStringLiteral("pactl"), {QStringLiteral("list"), QStringLiteral("sources")}, 700, false);
        QString curName, curDesc;
        bool matched = false;
        auto check = [&]() {
            if (curName == defSrc && !curDesc.isEmpty()) {
                m_defaultInputName = curDesc;
                matched = true;
            }
            curName.clear();
            curDesc.clear();
        };
        for (const QString &line : rawSrcs.split('\n')) {
            const QString t = line.trimmed();
            if (t.startsWith(QStringLiteral("Source #")) || t.startsWith(QStringLiteral("Kaynak #"))) {
                check();
                if (matched) break;
            } else if (t.startsWith(QStringLiteral("Name:")) || t.startsWith(QStringLiteral("Ad:"))) {
                curName = t.section(':', 1).trimmed();
            } else if (t.startsWith(QStringLiteral("Description:")) || t.startsWith(QStringLiteral("Açıklama:"))) {
                curDesc = t.section(':', 1).trimmed();
            }
        }
        if (!matched) check();
        if (!matched) m_defaultInputName = defSrc;
    }
}

void SplashySystemControl::readNetworkAndBt() {
    const QString radio = runQuick(QStringLiteral("nmcli"), {QStringLiteral("radio"), QStringLiteral("wifi")}, 600, true);
    m_wifiEnabled = (radio.compare(QStringLiteral("enabled"), Qt::CaseInsensitive) == 0);
    m_wifiIp.clear();
    m_wifiSignal = 0;
    if (m_wifiEnabled) {
        const QString act = runQuick(
            QStringLiteral("nmcli"),
            {QStringLiteral("-t"), QStringLiteral("-f"), QStringLiteral("ACTIVE,SIGNAL,SSID"), QStringLiteral("dev"), QStringLiteral("wifi"), QStringLiteral("list"), QStringLiteral("--rescan"), QStringLiteral("no")},
            900, true);
        m_wifiName.clear();
        for (const QString &line : act.split('\n')) {
            if (line.startsWith(QStringLiteral("yes:"))) {
                const QString rest = line.mid(4);
                const int sep = rest.indexOf(':');
                if (sep > 0) {
                    m_wifiSignal = qBound(0, rest.left(sep).toInt(), 100);
                    m_wifiName = rest.mid(sep + 1).trimmed();
                } else {
                    m_wifiName = rest.trimmed();
                }
                break;
            }
        }
        // Fallback when AP is hidden or cache hasn't refreshed yet
        if (m_wifiName.isEmpty()) {
            const QString devs = runQuick(QStringLiteral("nmcli"), {QStringLiteral("-t"), QStringLiteral("-f"), QStringLiteral("TYPE,STATE,CONNECTION"), QStringLiteral("dev")}, 600, true);
            for (const QString &line : devs.split('\n')) {
                if (line.startsWith(QStringLiteral("wifi:connected:"))) {
                    m_wifiName = line.mid(15).trimmed();
                    if (m_wifiSignal <= 0) m_wifiSignal = 75;
                    break;
                }
            }
        }
        if (!m_wifiName.isEmpty()) {
            const QString ipOut = runQuick(QStringLiteral("nmcli"), {QStringLiteral("-g"), QStringLiteral("IP4.ADDRESS"), QStringLiteral("con"), QStringLiteral("show"), m_wifiName}, 600, true);
            m_wifiIp = ipOut.section('\n', 0, 0).section('/', 0, 0).trimmed();
        }
    } else {
        m_wifiName.clear();
    }

    const QString bt = runQuick(QStringLiteral("bluetoothctl"), {QStringLiteral("show")});
    m_bluetoothEnabled = bt.contains(QStringLiteral("Powered: yes"));
    m_bluetoothConnected = false;
    if (m_bluetoothEnabled) {
        const QString btConn = runQuick(QStringLiteral("bluetoothctl"), {QStringLiteral("devices"), QStringLiteral("Connected")});
        m_bluetoothConnected = btConn.contains(QStringLiteral("Device "));
        if (m_bluetoothConnected) {
            readConnectedBluetoothDetails(btConn);
        } else {
            m_connectedBluetoothDevices.clear();
        }
    } else {
        m_connectedBluetoothDevices.clear();
    }

    // Read KWin Night Light status (lightweight D-Bus property check)
    QDBusInterface nlIface(
        QStringLiteral("org.kde.KWin.NightLight"),
        QStringLiteral("/org/kde/KWin/NightLight"),
        QStringLiteral("org.kde.KWin.NightLight"),
        QDBusConnection::sessionBus());
    if (nlIface.isValid()) {
        const QVariant running = nlIface.property("running");
        if (running.isValid()) m_nightLightEnabled = running.toBool();
    }
}

void SplashySystemControl::readPowerProfile() {
    // 1. Prefer KDE PowerDevil PowerProfile D-Bus interface (stays 100% synced with KDE Power Management)
    QDBusInterface pd(
        QStringLiteral("org.kde.Solid.PowerManagement"),
        QStringLiteral("/org/kde/Solid/PowerManagement/Actions/PowerProfile"),
        QStringLiteral("org.kde.Solid.PowerManagement.Actions.PowerProfile"),
        QDBusConnection::sessionBus());
    if (pd.isValid()) {
        QDBusReply<QString> rep = pd.call(QStringLiteral("currentProfile"));
        if (rep.isValid() && !rep.value().trimmed().isEmpty()) {
            m_powerProfile = rep.value().trimmed();
            return;
        }
    }
    const QString p = runQuick(QStringLiteral("powerprofilesctl"), {QStringLiteral("get")});
    if (!p.isEmpty()) m_powerProfile = p;
}

void SplashySystemControl::readConnectedBluetoothDetails(const QString &btConnOut) {
    // Map active PulseAudio/PipeWire Bluetooth card profiles by uppercase MAC
    QMap<QString, QString> activeProfiles;
    const QString cardsOut = runQuick(QStringLiteral("pactl"), {QStringLiteral("list"), QStringLiteral("cards")}, 800);
    QString curCardMac;
    for (const QString &line : cardsOut.split('\n')) {
        const QString t = line.trimmed();
        if (t.startsWith(QStringLiteral("Card #"))) {
            curCardMac.clear();
        } else if (t.startsWith(QStringLiteral("Name:")) && t.contains(QStringLiteral("bluez_card."))) {
            QString raw = t.section(QStringLiteral("bluez_card."), 1).trimmed();
            raw.replace('_', ':');
            curCardMac = raw.toUpper();
        } else if (!curCardMac.isEmpty() && t.startsWith(QStringLiteral("Active Profile:"))) {
            const QString prof = t.mid(15).trimmed().toLower();
            if (prof.contains(QStringLiteral("a2dp"))) {
                if (prof.contains(QStringLiteral("ldac"))) activeProfiles[curCardMac] = QStringLiteral("Audio (LDAC)");
                else if (prof.contains(QStringLiteral("aptx"))) activeProfiles[curCardMac] = QStringLiteral("Audio (aptX)");
                else if (prof.contains(QStringLiteral("aac"))) activeProfiles[curCardMac] = QStringLiteral("Audio (AAC)");
                else activeProfiles[curCardMac] = QStringLiteral("Audio (A2DP)");
            } else if (prof.contains(QStringLiteral("headset")) || prof.contains(QStringLiteral("handsfree")) || prof.contains(QStringLiteral("hfp")) || prof.contains(QStringLiteral("hsp"))) {
                activeProfiles[curCardMac] = QStringLiteral("Call / Mic (HFP)");
            } else if (prof != QStringLiteral("off") && !prof.isEmpty()) {
                activeProfiles[curCardMac] = prof;
            }
        }
    }

    QVariantList result;
    static const QRegularExpression batParenRe(QStringLiteral("\\((\\d+)\\)"));
    for (const QString &line : btConnOut.split('\n', Qt::SkipEmptyParts)) {
        if (!line.startsWith(QStringLiteral("Device "))) continue;
        const QString rest = line.mid(7).trimmed();
        const QString mac = rest.section(' ', 0, 0).trimmed();
        const QString name = rest.section(' ', 1).trimmed();
        if (mac.isEmpty()) continue;

        const QString info = runQuick(QStringLiteral("bluetoothctl"), {QStringLiteral("info"), mac}, 700);
        int battery = -1;
        QString icon = QStringLiteral("bluetooth-connected");
        QStringList modes;

        const QString upperMac = mac.toUpper();
        if (activeProfiles.contains(upperMac)) {
            modes.append(activeProfiles.value(upperMac));
        }

        bool hasAudio = false, hasCall = false, hasInput = false;
        for (const QString &il : info.split('\n')) {
            const QString it = il.trimmed();
            if (it.startsWith(QStringLiteral("Battery Percentage:"))) {
                const auto m = batParenRe.match(it);
                if (m.hasMatch()) battery = qBound(0, m.captured(1).toInt(), 100);
            } else if (it.startsWith(QStringLiteral("Icon:"))) {
                const QString ic = it.mid(5).trimmed().toLower();
                if (ic.contains(QStringLiteral("headset")) || ic.contains(QStringLiteral("headphone"))) icon = QStringLiteral("audio-headphones");
                else if (ic.contains(QStringLiteral("mouse"))) icon = QStringLiteral("input-mouse");
                else if (ic.contains(QStringLiteral("keyboard"))) icon = QStringLiteral("input-keyboard");
                else if (ic.contains(QStringLiteral("phone"))) icon = QStringLiteral("phone");
                else if (ic.contains(QStringLiteral("audio"))) icon = QStringLiteral("audio-speakers");
            } else if (it.startsWith(QStringLiteral("UUID:"))) {
                if (it.contains(QStringLiteral("Audio Sink"), Qt::CaseInsensitive)) hasAudio = true;
                else if (it.contains(QStringLiteral("Handsfree"), Qt::CaseInsensitive) || it.contains(QStringLiteral("Headset"), Qt::CaseInsensitive)) hasCall = true;
                else if (it.contains(QStringLiteral("Human Interface Device"), Qt::CaseInsensitive)) hasInput = true;
            }
        }

        if (modes.isEmpty()) {
            if (hasAudio) modes.append(QStringLiteral("Audio"));
            if (hasCall) modes.append(QStringLiteral("Call"));
            if (hasInput) modes.append(QStringLiteral("Input"));
        } else {
            if (hasCall && !modes.first().contains(QStringLiteral("Call"), Qt::CaseInsensitive)) {
                modes.append(QStringLiteral("Call"));
            }
            if (hasAudio && !modes.first().contains(QStringLiteral("Audio"), Qt::CaseInsensitive)) {
                modes.append(QStringLiteral("Audio"));
            }
            if (hasInput) modes.append(QStringLiteral("Input"));
        }

        QVariantMap dev;
        dev[QStringLiteral("mac")] = mac;
        dev[QStringLiteral("name")] = name.isEmpty() ? mac : name;
        dev[QStringLiteral("battery")] = battery;
        dev[QStringLiteral("modes")] = modes;
        dev[QStringLiteral("icon")] = icon;
        result.append(dev);
    }
    m_connectedBluetoothDevices = result;
}

QString SplashySystemControl::wifiIconName() const {
    if (!m_wifiEnabled) return QStringLiteral("network-wireless-disabled");
    if (m_wifiName.isEmpty()) return QStringLiteral("network-wireless-disconnected");
    if (m_wifiSignal >= 75) return QStringLiteral("network-wireless");
    if (m_wifiSignal >= 40) return QStringLiteral("network-wireless-connected-75");
    return QStringLiteral("network-wireless-connected-25");
}

QString SplashySystemControl::bluetoothIconName() const {
    if (!m_bluetoothEnabled) return QStringLiteral("bluetooth-disabled");
    return m_bluetoothConnected ? QStringLiteral("bluetooth-connected") : QStringLiteral("bluetooth");
}

QString SplashySystemControl::batteryIconName() const {
    const bool charging = m_batteryStatus.contains(QStringLiteral("Charging"), Qt::CaseInsensitive)
        && !m_batteryStatus.contains(QStringLiteral("Discharging"), Qt::CaseInsensitive);
    if (charging) {
        if (m_batteryPercent >= 85) return QStringLiteral("battery-charging");
        if (m_batteryPercent >= 40) return QStringLiteral("battery-good-charging");
        return QStringLiteral("battery-low-charging");
    }
    if (m_batteryPercent <= 5) return QStringLiteral("battery-empty");
    if (m_batteryPercent <= 20) return QStringLiteral("battery-caution");
    if (m_batteryPercent <= 45) return QStringLiteral("battery-low");
    if (m_batteryPercent <= 80) return QStringLiteral("battery-good");
    return QStringLiteral("battery");
}

QString SplashySystemControl::audioIconName() const {
    if (m_muted || m_volume <= 0) return QStringLiteral("audio-volume-muted");
    if (m_volume < 35) return QStringLiteral("audio-volume-low");
    if (m_volume < 75) return QStringLiteral("audio-volume-medium");
    return QStringLiteral("audio-volume-high");
}

QString SplashySystemControl::brightnessIconName() const {
    if (m_brightness < 35) return QStringLiteral("brightness-low");
    if (m_brightness < 75) return QStringLiteral("brightness-medium");
    return QStringLiteral("brightness-high");
}

void SplashySystemControl::setVolume(int percent) {
    const int v = qBound(0, percent, 150);
    m_volume = v;
    m_lastAudioWrite.restart();
    QProcess::startDetached(QStringLiteral("pactl"), {QStringLiteral("set-sink-volume"), QStringLiteral("@DEFAULT_SINK@"), QString::number(v) + QStringLiteral("%")});
    emit updated();
}

void SplashySystemControl::toggleMute() {
    m_muted = !m_muted;
    m_lastAudioWrite.restart();
    QProcess::startDetached(QStringLiteral("pactl"), {QStringLiteral("set-sink-mute"), QStringLiteral("@DEFAULT_SINK@"), QStringLiteral("toggle")});
    emit updated();
}

void SplashySystemControl::setMicVolume(int percent) {
    const int v = qBound(0, percent, 150);
    m_micVolume = v;
    m_lastAudioWrite.restart();
    QProcess::startDetached(QStringLiteral("pactl"), {QStringLiteral("set-source-volume"), QStringLiteral("@DEFAULT_SOURCE@"), QString::number(v) + QStringLiteral("%")});
    emit updated();
}

void SplashySystemControl::toggleMicMute() {
    m_micMuted = !m_micMuted;
    m_lastAudioWrite.restart();
    QProcess::startDetached(QStringLiteral("pactl"), {QStringLiteral("set-source-mute"), QStringLiteral("@DEFAULT_SOURCE@"), QStringLiteral("toggle")});
    emit updated();
}

void SplashySystemControl::setBrightness(int percent) {
    const int v = qBound(5, percent, 100);
    m_brightness = v;
    m_lastBrightnessWrite.restart();

    QDBusConnection bus = QDBusConnection::sessionBus();

    // 1. Official KDE Plasma 6.2+ org.kde.ScreenBrightness API (non-blocking, multi-display & resume-safe!)
    if (m_dbusDisplayMax.isEmpty()) {
        refreshBrightnessDisplays();
    }
    if (!m_dbusDisplayMax.isEmpty()) {
        for (auto it = m_dbusDisplayMax.cbegin(); it != m_dbusDisplayMax.cend(); ++it) {
            const int target = qBound(1, int(qRound(double(v) * it.value() / 100.0)), it.value());
            QDBusMessage msg = QDBusMessage::createMethodCall(
                QStringLiteral("org.kde.ScreenBrightness"),
                QStringLiteral("/org/kde/ScreenBrightness/") + it.key(),
                QStringLiteral("org.kde.ScreenBrightness.Display"),
                QStringLiteral("SetBrightness"));
            msg << target << uint(1); // flags=1 suppresses OSD spam while dragging
            auto *watcher = new QDBusPendingCallWatcher(bus.asyncCall(msg), this);
            connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, v](QDBusPendingCallWatcher *w) {
                const bool failed = w->isError();
                w->deleteLater();
                if (failed) {
                    // Display object changed (e.g. after sleep/resume) -> re-discover & retry once
                    refreshBrightnessDisplays();
                    for (auto it2 = m_dbusDisplayMax.cbegin(); it2 != m_dbusDisplayMax.cend(); ++it2) {
                        const int t2 = qBound(1, int(qRound(double(v) * it2.value() / 100.0)), it2.value());
                        QDBusMessage retry = QDBusMessage::createMethodCall(
                            QStringLiteral("org.kde.ScreenBrightness"),
                            QStringLiteral("/org/kde/ScreenBrightness/") + it2.key(),
                            QStringLiteral("org.kde.ScreenBrightness.Display"),
                            QStringLiteral("SetBrightness"));
                        retry << t2 << uint(1);
                        QDBusConnection::sessionBus().asyncCall(retry);
                    }
                }
            });
        }
        emit updated();
        // Self-heal KDE Plasma 6 PowerDevil post-sleep stuck-dimming bug (dimming stuck at 30% while Brightness=100%)
        if (v >= 55 && !m_backlightDir.isEmpty() && m_backlightMax > 0) {
            QTimer::singleShot(450, this, [this, targetPct = v]() {
                if (m_brightness != targetPct) return;
                if (m_lastPowerdevilHeal.isValid() && m_lastPowerdevilHeal.elapsed() < 20000) return;
                const int cur = readSmallFile(m_backlightDir + QStringLiteral("/brightness")).toInt();
                const int sysPct = qBound(0, int(qRound(100.0 * cur / m_backlightMax)), 100);
                if (sysPct > 0 && sysPct < int(targetPct * 0.55)) {
                    m_lastPowerdevilHeal.restart();
                    QProcess::startDetached(QStringLiteral("systemctl"), {QStringLiteral("--user"), QStringLiteral("restart"), QStringLiteral("plasma-powerdevil")});
                    QTimer::singleShot(1300, this, [this, targetPct]() {
                        refreshBrightnessDisplays();
                        setBrightness(targetPct);
                    });
                }
            });
        }
        return;
    }

    // 2. Legacy KDE Plasma 5 / 6.0-6.1 PowerManagement D-Bus fallback
    QDBusMessage getMax = QDBusMessage::createMethodCall(
        QStringLiteral("org.kde.Solid.PowerManagement"),
        QStringLiteral("/org/kde/Solid/PowerManagement/Actions/BrightnessControl"),
        QStringLiteral("org.kde.Solid.PowerManagement.Actions.BrightnessControl"),
        QStringLiteral("brightnessMax"));
    const QDBusMessage maxRep = bus.call(getMax, QDBus::Block, 300);
    if (maxRep.type() == QDBusMessage::ReplyMessage && !maxRep.arguments().isEmpty()) {
        const int maxVal = maxRep.arguments().first().toInt();
        if (maxVal > 0) {
            QDBusMessage setMsg = QDBusMessage::createMethodCall(
                QStringLiteral("org.kde.Solid.PowerManagement"),
                QStringLiteral("/org/kde/Solid/PowerManagement/Actions/BrightnessControl"),
                QStringLiteral("org.kde.Solid.PowerManagement.Actions.BrightnessControl"),
                QStringLiteral("setBrightnessSilent"));
            setMsg << int(qRound(double(v) * maxVal / 100.0));
            bus.asyncCall(setMsg);
            emit updated();
            return;
        }
    }

    // 3. CLI fallback (brightnessctl)
    if (!QStandardPaths::findExecutable(QStringLiteral("brightnessctl")).isEmpty()) {
        QProcess::startDetached(QStringLiteral("brightnessctl"), {QStringLiteral("set"), QString::number(v) + QStringLiteral("%")});
    }
    emit updated();
}

void SplashySystemControl::toggleWifi() {
    const bool next = !m_wifiEnabled;
    m_wifiEnabled = next;
    QProcess::startDetached(QStringLiteral("nmcli"), {QStringLiteral("radio"), QStringLiteral("wifi"), next ? QStringLiteral("on") : QStringLiteral("off")});
    emit updated();
}

void SplashySystemControl::toggleBluetooth() {
    const bool next = !m_bluetoothEnabled;
    m_bluetoothEnabled = next;
    QProcess::startDetached(QStringLiteral("bluetoothctl"), {QStringLiteral("power"), next ? QStringLiteral("on") : QStringLiteral("off")});
    emit updated();
}

void SplashySystemControl::toggleNightLight() {
    const bool next = !m_nightLightEnabled;
    m_nightLightEnabled = next;
    // Toggle via kwinrc NightColor Active + notify KWin D-Bus
    QString kw = QStandardPaths::findExecutable(QStringLiteral("kwriteconfig6"));
    if (!kw.isEmpty()) {
        QProcess::execute(kw, {QStringLiteral("--file"), QStringLiteral("kwinrc"),
                               QStringLiteral("--group"), QStringLiteral("NightColor"),
                               QStringLiteral("--key"), QStringLiteral("Active"),
                               next ? QStringLiteral("true") : QStringLiteral("false")});
        QProcess::execute(kw, {QStringLiteral("--file"), QStringLiteral("kwinrc"),
                               QStringLiteral("--group"), QStringLiteral("NightColor"),
                               QStringLiteral("--key"), QStringLiteral("Mode"),
                               QStringLiteral("Constant")});
    }
    QDBusInterface kwin(QStringLiteral("org.kde.KWin"), QStringLiteral("/KWin"), QStringLiteral("org.kde.KWin"), QDBusConnection::sessionBus());
    if (kwin.isValid()) kwin.asyncCall(QStringLiteral("reconfigure"));
    emit updated();
}

void SplashySystemControl::toggleDnd() {
    QDBusInterface notif(
        QStringLiteral("org.freedesktop.Notifications"),
        QStringLiteral("/org/freedesktop/Notifications"),
        QStringLiteral("org.freedesktop.Notifications"),
        QDBusConnection::sessionBus());
    if (!m_dndEnabled) {
        m_dndEnabled = true;
        if (notif.isValid()) {
            const auto rep = notif.call(QStringLiteral("Inhibit"), QStringLiteral("Splashy Control Center"), QStringLiteral("Do Not Disturb"), QVariantMap{});
            if (rep.arguments().size() > 0) m_dndCookie = rep.arguments().first().toUInt();
        }
    } else {
        m_dndEnabled = false;
        if (notif.isValid() && m_dndCookie > 0) {
            notif.asyncCall(QStringLiteral("UnInhibit"), m_dndCookie);
            m_dndCookie = 0;
        }
    }
    emit updated();
}

void SplashySystemControl::scanWifi() {
    const QString out = runQuick(
        QStringLiteral("nmcli"),
        {QStringLiteral("-t"), QStringLiteral("-f"), QStringLiteral("IN-USE,SSID,SIGNAL,SECURITY"), QStringLiteral("dev"), QStringLiteral("wifi"), QStringLiteral("list")},
        2500);
    QVariantList list;
    QSet<QString> seen;
    for (const QString &line : out.split('\n', Qt::SkipEmptyParts)) {
        // Format: *:MyWifi:85:WPA2
        const QStringList parts = line.split(':');
        if (parts.size() < 4) continue;
        const bool inUse = (parts[0].trimmed() == QStringLiteral("*"));
        const QString ssid = parts[1].trimmed();
        if (ssid.isEmpty() || seen.contains(ssid)) continue;
        seen.insert(ssid);
        const int signal = parts[2].toInt();
        const QString sec = parts.mid(3).join(':').trimmed();

        QVariantMap m;
        m[QStringLiteral("ssid")] = ssid;
        m[QStringLiteral("active")] = inUse;
        m[QStringLiteral("signal")] = signal;
        m[QStringLiteral("secured")] = !sec.isEmpty() && sec != QStringLiteral("--");
        list.append(m);
    }
    std::sort(list.begin(), list.end(), [](const QVariant &a, const QVariant &b) {
        const auto ma = a.toMap(), mb = b.toMap();
        if (ma[QStringLiteral("active")].toBool() != mb[QStringLiteral("active")].toBool())
            return ma[QStringLiteral("active")].toBool();
        return ma[QStringLiteral("signal")].toInt() > mb[QStringLiteral("signal")].toInt();
    });
    m_wifiNetworks = list;
    emit listsUpdated();
}

void SplashySystemControl::connectWifi(const QString &ssid, const QString &password) {
    if (ssid.trimmed().isEmpty()) return;
    QStringList args = {QStringLiteral("dev"), QStringLiteral("wifi"), QStringLiteral("connect"), ssid};
    if (!password.isEmpty()) {
        args << QStringLiteral("password") << password;
    }
    m_actionStatus = SplashyThemeEngine::translate(QStringLiteral("cc_status_connecting"), QStringLiteral("Connecting: ")) + ssid;
    emit listsUpdated();

    auto *proc = new QProcess(this);
    connect(proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this, [this, proc, ssid](int code, QProcess::ExitStatus) {
        m_actionStatus = (code == 0)
            ? (SplashyThemeEngine::translate(QStringLiteral("cc_status_connected"), QStringLiteral("Connected: ")) + ssid)
            : SplashyThemeEngine::translate(QStringLiteral("cc_status_failed"), QStringLiteral("Connection failed (password may be required)"));
        refreshNow();
        scanWifi();
        proc->deleteLater();
    });
    proc->start(QStringLiteral("nmcli"), args);
}

void SplashySystemControl::disconnectWifi() {
    const QString dev = runQuick(QStringLiteral("nmcli"), {QStringLiteral("-t"), QStringLiteral("-f"), QStringLiteral("DEVICE,TYPE"), QStringLiteral("dev")});
    for (const QString &line : dev.split('\n')) {
        if (line.endsWith(QStringLiteral(":wifi"))) {
            const QString iface = line.section(':', 0, 0);
            QProcess::startDetached(QStringLiteral("nmcli"), {QStringLiteral("dev"), QStringLiteral("disconnect"), iface});
            break;
        }
    }
    QTimer::singleShot(600, this, [this]() { refreshNow(); scanWifi(); });
}

void SplashySystemControl::forgetWifi(const QString &ssid) {
    if (ssid.trimmed().isEmpty()) return;
    QProcess::startDetached(QStringLiteral("nmcli"), {QStringLiteral("connection"), QStringLiteral("delete"), ssid});
    QTimer::singleShot(600, this, [this]() { refreshNow(); scanWifi(); });
}

void SplashySystemControl::scanBluetooth() {
    m_actionStatus = SplashyThemeEngine::translate(QStringLiteral("cc_bt_scanning"), QStringLiteral("Scanning nearby devices..."));
    emit listsUpdated();
    auto *proc = new QProcess(this);
    connect(proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this, [this, proc](int, QProcess::ExitStatus) {
        m_actionStatus.clear();
        refreshBluetoothDevices();
        proc->deleteLater();
    });
    proc->start(QStringLiteral("bluetoothctl"), {QStringLiteral("--timeout"), QStringLiteral("6"), QStringLiteral("scan"), QStringLiteral("on")});
}

void SplashySystemControl::refreshBluetoothDevices() {
    const QString paired = runQuick(QStringLiteral("bluetoothctl"), {QStringLiteral("devices")}, 1000);
    const QString connOut = runQuick(QStringLiteral("bluetoothctl"), {QStringLiteral("devices"), QStringLiteral("Connected")}, 1000);
    QVariantList list;
    for (const QString &line : paired.split('\n', Qt::SkipEmptyParts)) {
        if (!line.startsWith(QStringLiteral("Device "))) continue;
        const QString rest = line.mid(7).trimmed();
        const QString mac = rest.section(' ', 0, 0);
        const QString name = rest.section(' ', 1).trimmed();
        if (mac.isEmpty()) continue;
        QVariantMap m;
        m[QStringLiteral("mac")] = mac;
        m[QStringLiteral("name")] = name.isEmpty() ? mac : name;
        m[QStringLiteral("connected")] = connOut.contains(mac);
        list.append(m);
    }
    m_bluetoothDevices = list;
    emit listsUpdated();
}

void SplashySystemControl::toggleBluetoothDevice(const QString &mac, bool connected) {
    if (mac.isEmpty()) return;
    const QString verb = connected ? QStringLiteral("disconnect") : QStringLiteral("connect");
    m_actionStatus = connected
        ? SplashyThemeEngine::translate(QStringLiteral("cc_status_disconnecting"), QStringLiteral("Disconnecting..."))
        : SplashyThemeEngine::translate(QStringLiteral("cc_status_bt_connecting"), QStringLiteral("Connecting..."));
    emit listsUpdated();
    auto *proc = new QProcess(this);
    connect(proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), this, [this, proc](int, QProcess::ExitStatus) {
        m_actionStatus.clear();
        refreshBluetoothDevices();
        proc->deleteLater();
    });
    proc->start(QStringLiteral("bluetoothctl"), {verb, mac});
}

void SplashySystemControl::refreshAudioSinks() {
    const QString defSink = runQuick(QStringLiteral("pactl"), {QStringLiteral("get-default-sink")}, 600);
    const QString raw = runQuick(QStringLiteral("pactl"), {QStringLiteral("list"), QStringLiteral("sinks")}, 1000);
    QVariantList list;
    QString curName, curDesc;
    auto flush = [&]() {
        if (curName.isEmpty()) return;
        QVariantMap m;
        m[QStringLiteral("name")] = curName;
        m[QStringLiteral("label")] = curDesc.isEmpty() ? curName : curDesc;
        m[QStringLiteral("active")] = (curName == defSink);
        list.append(m);
        curName.clear();
        curDesc.clear();
    };
    for (const QString &line : raw.split('\n')) {
        const QString t = line.trimmed();
        if (t.startsWith(QStringLiteral("Sink #"))) {
            flush();
        } else if (t.startsWith(QStringLiteral("Name:"))) {
            curName = t.mid(5).trimmed();
        } else if (t.startsWith(QStringLiteral("Description:"))) {
            curDesc = t.mid(12).trimmed();
        }
    }
    flush();
    m_audioSinks = list;

    // Input Sources (Microphones, excluding .monitor loopbacks)
    const QString defSrc = runQuick(QStringLiteral("pactl"), {QStringLiteral("get-default-source")}, 600);
    const QString rawSrc = runQuick(QStringLiteral("pactl"), {QStringLiteral("list"), QStringLiteral("sources")}, 1000);
    QVariantList srcList;
    QString sName, sDesc;
    auto flushSrc = [&]() {
        if (sName.isEmpty() || sName.endsWith(QStringLiteral(".monitor"))) { sName.clear(); sDesc.clear(); return; }
        QVariantMap m;
        m[QStringLiteral("name")] = sName;
        m[QStringLiteral("label")] = sDesc.isEmpty() ? sName : sDesc;
        m[QStringLiteral("active")] = (sName == defSrc);
        srcList.append(m);
        sName.clear(); sDesc.clear();
    };
    for (const QString &line : rawSrc.split('\n')) {
        const QString t = line.trimmed();
        if (t.startsWith(QStringLiteral("Source #"))) flushSrc();
        else if (t.startsWith(QStringLiteral("Name:"))) sName = t.mid(5).trimmed();
        else if (t.startsWith(QStringLiteral("Description:"))) sDesc = t.mid(12).trimmed();
    }
    flushSrc();
    m_audioSources = srcList;

    // Per-Application Volume Streams (pactl list sink-inputs)
    const QString rawIn = runQuick(QStringLiteral("pactl"), {QStringLiteral("list"), QStringLiteral("sink-inputs")}, 1000);
    QVariantList streams;
    static const QRegularExpression pctRe(QStringLiteral("(\\d+)%"));
    int curId = -1;
    int curVol = 100;
    bool curMuted = false;
    QString curApp;
    auto flushApp = [&]() {
        if (curId < 0) return;
        QVariantMap m;
        m[QStringLiteral("id")] = curId;
        m[QStringLiteral("name")] = curApp.isEmpty() ? (QStringLiteral("Stream #") + QString::number(curId)) : curApp;
        m[QStringLiteral("volume")] = curVol;
        m[QStringLiteral("muted")] = curMuted;
        streams.append(m);
        curId = -1; curVol = 100; curMuted = false; curApp.clear();
    };
    for (const QString &line : rawIn.split('\n')) {
        const QString t = line.trimmed();
        if (t.startsWith(QStringLiteral("Sink Input #"))) {
            flushApp();
            curId = t.mid(12).toInt();
        } else if (t.startsWith(QStringLiteral("Mute:"))) {
            curMuted = t.contains(QStringLiteral("yes"), Qt::CaseInsensitive);
        } else if (t.startsWith(QStringLiteral("Volume:"))) {
            const auto m = pctRe.match(t);
            if (m.hasMatch()) curVol = qBound(0, m.captured(1).toInt(), 150);
        } else if (t.startsWith(QStringLiteral("application.name ="))) {
            curApp = t.section('=', 1).trimmed().remove('"');
        }
    }
    flushApp();
    m_appStreams = streams;

    emit listsUpdated();
}

void SplashySystemControl::setDefaultSink(const QString &sinkName) {
    if (sinkName.isEmpty()) return;
    QProcess::startDetached(QStringLiteral("pactl"), {QStringLiteral("set-default-sink"), sinkName});
    QTimer::singleShot(250, this, [this]() { refreshNow(); refreshAudioSinks(); });
}

void SplashySystemControl::setDefaultSource(const QString &sourceName) {
    if (sourceName.isEmpty()) return;
    QProcess::startDetached(QStringLiteral("pactl"), {QStringLiteral("set-default-source"), sourceName});
    QTimer::singleShot(250, this, [this]() { refreshNow(); refreshAudioSinks(); });
}

void SplashySystemControl::setAppStreamVolume(int streamId, int percent) {
    if (streamId < 0) return;
    const int v = qBound(0, percent, 150);
    QProcess::startDetached(QStringLiteral("pactl"), {QStringLiteral("set-sink-input-volume"), QString::number(streamId), QString::number(v) + QStringLiteral("%")});
    for (QVariant &item : m_appStreams) {
        QVariantMap m = item.toMap();
        if (m.value(QStringLiteral("id")).toInt() == streamId) {
            m[QStringLiteral("volume")] = v;
            item = m;
            break;
        }
    }
    emit listsUpdated();
}

void SplashySystemControl::toggleAppStreamMute(int streamId) {
    if (streamId < 0) return;
    QProcess::startDetached(QStringLiteral("pactl"), {QStringLiteral("set-sink-input-mute"), QString::number(streamId), QStringLiteral("toggle")});
    QTimer::singleShot(180, this, [this]() { refreshAudioSinks(); });
}

void SplashySystemControl::openKcm(const QString &kcmModule) {
    if (kcmModule.isEmpty()) QProcess::startDetached(QStringLiteral("systemsettings"), {});
    else QProcess::startDetached(QStringLiteral("systemsettings"), {kcmModule});
}

void SplashySystemControl::toggleSafeEditMode() {
    const QString script = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + QStringLiteral("/splashy/scripts/toggle-edit-mode.sh");
    if (QFile::exists(script)) {
        QProcess::startDetached(QStringLiteral("bash"), {script});
    }
}

void SplashySystemControl::cyclePowerProfile() {
    stepPowerProfile(1);
}

void SplashySystemControl::stepPowerProfile(int delta) {
    static const QStringList order = {
        QStringLiteral("power-saver"),
        QStringLiteral("balanced"),
        QStringLiteral("performance")
    };
    int cur = order.indexOf(m_powerProfile);
    if (cur < 0) cur = 1;
    const int step = delta >= 0 ? 1 : -1;
    const int nextIdx = (cur + step + order.size()) % order.size();
    const QString next = order.at(nextIdx);
    m_powerProfile = next;

    // 1. Call KDE PowerDevil's PowerProfile D-Bus action so KDE applies ALL power-mode hooks
    //    (screen dimming on power-saver, keyboard backlight, OSD, CPU governor, etc.!)
    bool sentViaPowerDevil = false;
    QDBusInterface pd(
        QStringLiteral("org.kde.Solid.PowerManagement"),
        QStringLiteral("/org/kde/Solid/PowerManagement/Actions/PowerProfile"),
        QStringLiteral("org.kde.Solid.PowerManagement.Actions.PowerProfile"),
        QDBusConnection::sessionBus());
    if (pd.isValid()) {
        pd.setTimeout(300);
        QDBusMessage rep = pd.call(QDBus::Block, QStringLiteral("setProfile"), next);
        sentViaPowerDevil = (rep.type() != QDBusMessage::ErrorMessage);
    }
    if (!sentViaPowerDevil) {
        QProcess::startDetached(QStringLiteral("powerprofilesctl"), {QStringLiteral("set"), next});
    }
    emit updated();
    // Re-read brightness & profile shortly after PowerDevil adjusts screen brightness for the new profile
    QTimer::singleShot(350, this, [this]() {
        readPowerProfile();
        readBrightness();
        emit updated();
    });
}

void SplashySystemControl::powerAction(const QString &action) {
    if (action == QStringLiteral("lock")) {
        QProcess::startDetached(QStringLiteral("loginctl"), {QStringLiteral("lock-session")});
    } else if (action == QStringLiteral("suspend")) {
        QProcess::startDetached(QStringLiteral("systemctl"), {QStringLiteral("suspend")});
    } else if (action == QStringLiteral("reboot")) {
        QProcess::startDetached(QStringLiteral("systemctl"), {QStringLiteral("reboot")});
    } else if (action == QStringLiteral("poweroff")) {
        QProcess::startDetached(QStringLiteral("systemctl"), {QStringLiteral("poweroff")});
    } else if (action == QStringLiteral("logout")) {
        QProcess::startDetached(QStringLiteral("qdbus6"), {QStringLiteral("org.kde.Shutdown"), QStringLiteral("/Shutdown"), QStringLiteral("logout")});
    }
}

void SplashySystemControl::launchThemeManager() {
    const QString bin = QDir::homePath() + QStringLiteral("/.local/bin/splashy-theme-manager");
    if (QFile::exists(bin)) {
        QProcess::startDetached(bin, {});
    } else {
        QProcess::startDetached(QStringLiteral("splashy-theme-manager"), {});
    }
}

void SplashySystemControl::openUserSettings() {
    QProcess::startDetached(QStringLiteral("systemsettings"), {QStringLiteral("kcm_users")});
}

void SplashySystemControl::switchVirtualDesktop(int desktopNumber, const QString &desktopId) {
    QDBusConnection bus = QDBusConnection::sessionBus();
    // On Wayland KWin uses UUID strings on org.kde.KWin.VirtualDesktopManager.current
    if (!desktopId.isEmpty() && desktopId.contains('-')) {
        QDBusMessage setMsg = QDBusMessage::createMethodCall(
            QStringLiteral("org.kde.KWin"),
            QStringLiteral("/VirtualDesktopManager"),
            QStringLiteral("org.freedesktop.DBus.Properties"),
            QStringLiteral("Set"));
        setMsg << QStringLiteral("org.kde.KWin.VirtualDesktopManager")
               << QStringLiteral("current")
               << QVariant::fromValue(QDBusVariant(desktopId));
        bus.asyncCall(setMsg);
        return;
    }
    // 1-based desktop index works universally on both KWin Wayland & X11
    if (desktopNumber >= 1) {
        QDBusMessage msg = QDBusMessage::createMethodCall(
            QStringLiteral("org.kde.KWin"),
            QStringLiteral("/KWin"),
            QStringLiteral("org.kde.KWin"),
            QStringLiteral("setCurrentDesktop"));
        msg << desktopNumber;
        bus.asyncCall(msg);
    }
}

void SplashySystemControl::createVirtualDesktop(int position, const QString &name) {
    QDBusMessage msg = QDBusMessage::createMethodCall(
        QStringLiteral("org.kde.KWin"),
        QStringLiteral("/VirtualDesktopManager"),
        QStringLiteral("org.kde.KWin.VirtualDesktopManager"),
        QStringLiteral("createDesktop"));
    const uint pos = position >= 0 ? static_cast<uint>(position) : 99u;
    msg << pos << name;
    QDBusConnection::sessionBus().asyncCall(msg);
}

void SplashySystemControl::removeVirtualDesktop(const QString &desktopId) {
    if (desktopId.isEmpty()) return;
    QDBusMessage msg = QDBusMessage::createMethodCall(
        QStringLiteral("org.kde.KWin"),
        QStringLiteral("/VirtualDesktopManager"),
        QStringLiteral("org.kde.KWin.VirtualDesktopManager"),
        QStringLiteral("removeDesktop"));
    msg << desktopId;
    QDBusConnection::sessionBus().asyncCall(msg);
}

void SplashySystemControl::refreshUserInfo() {
    QString uname = qEnvironmentVariable("USER");
    QString fullName;
    if (struct passwd *pw = getpwuid(getuid())) {
        if (pw->pw_name && *pw->pw_name) uname = QString::fromLocal8Bit(pw->pw_name);
        if (pw->pw_gecos && *pw->pw_gecos) {
            fullName = QString::fromLocal8Bit(pw->pw_gecos).section(',', 0, 0).trimmed();
        }
    }
    if (uname.isEmpty()) uname = QStringLiteral("user");
    if (fullName.isEmpty()) {
        fullName = uname;
        fullName[0] = fullName[0].toUpper();
    }
    const QString host = QSysInfo::machineHostName();

    QString avatarUrl;
    const QString home = QDir::homePath();
    const QStringList candidates = {
        home + QStringLiteral("/.face.icon"),
        home + QStringLiteral("/.face"),
        QStringLiteral("/var/lib/AccountsService/icons/") + uname
    };
    for (const QString &cand : candidates) {
        QFileInfo fi(cand);
        if (fi.exists() && fi.size() > 0) {
            avatarUrl = QUrl::fromLocalFile(fi.canonicalFilePath().isEmpty() ? fi.absoluteFilePath() : fi.canonicalFilePath()).toString();
            break;
        }
    }

    m_userName = uname;
    m_userFullName = fullName;
    m_userHost = host.isEmpty() ? QStringLiteral("localhost") : host;
    m_userAvatarUrl = avatarUrl;
    emit userChanged();
}

void SplashySystemControl::launchApp(const QString &execCmd, bool inTerminal) {
    QString cleaned = execCmd;
    static const QRegularExpression fieldCodes(QStringLiteral("%[uUfFdDnNickvm]"));
    cleaned.remove(fieldCodes);
    cleaned = cleaned.trimmed();
    if (cleaned.isEmpty()) return;

    if (inTerminal) {
        QString term = QStringLiteral("alacritty");
        for (const QString &cand : {QStringLiteral("alacritty"), QStringLiteral("konsole"), QStringLiteral("kitty")}) {
            if (!QStandardPaths::findExecutable(cand).isEmpty()) { term = cand; break; }
        }
        QProcess::startDetached(term, {QStringLiteral("-e"), QStringLiteral("bash"), QStringLiteral("-ic"), cleaned});
        return;
    }

    const QStringList args = QProcess::splitCommand(cleaned);
    if (!args.isEmpty()) QProcess::startDetached(args.first(), args.mid(1));
}

void SplashySystemControl::reloadApps() {
    QVariantList apps;
    QSet<QString> seenNames;
    QSet<QString> catSet;

    const QStringList dirs = {
        QDir::homePath() + QStringLiteral("/.local/share/applications"),
        QStringLiteral("/usr/share/applications")
    };

    auto mapCategory = [](const QString &raw) -> QString {
        if (raw.contains(QStringLiteral("Game"))) return QStringLiteral("games");
        if (raw.contains(QStringLiteral("Development"))) return QStringLiteral("development");
        if (raw.contains(QStringLiteral("Network"))) return QStringLiteral("internet");
        if (raw.contains(QStringLiteral("Audio")) || raw.contains(QStringLiteral("Video")) || raw.contains(QStringLiteral("Multimedia"))) return QStringLiteral("media");
        if (raw.contains(QStringLiteral("Graphics"))) return QStringLiteral("graphics");
        if (raw.contains(QStringLiteral("Office"))) return QStringLiteral("office");
        if (raw.contains(QStringLiteral("System")) || raw.contains(QStringLiteral("Settings"))) return QStringLiteral("system");
        return QStringLiteral("utilities");
    };

    for (const QString &dirPath : dirs) {
        QDir dir(dirPath);
        if (!dir.exists()) continue;
        for (const QString &file : dir.entryList({QStringLiteral("*.desktop")}, QDir::Files)) {
            QFile f(dir.filePath(file));
            if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) continue;
            const QStringList lines = QString::fromUtf8(f.readAll()).split('\n');
            bool inEntry = false, noDisplay = false, hidden = false, term = false;
            QString name, generic, exec, icon, cats;

            for (const QString &rawLine : lines) {
                const QString line = rawLine.trimmed();
                if (line.startsWith('[')) { inEntry = (line == QStringLiteral("[Desktop Entry]")); continue; }
                if (!inEntry || line.isEmpty() || line.startsWith('#')) continue;
                const int eq = line.indexOf('=');
                if (eq <= 0) continue;
                const QString k = line.left(eq).trimmed();
                const QString v = line.mid(eq + 1).trimmed();

                if (k == QStringLiteral("Name") && name.isEmpty()) name = v;
                else if (k == QStringLiteral("GenericName") && generic.isEmpty()) generic = v;
                else if (k == QStringLiteral("Exec") && exec.isEmpty()) exec = v;
                else if (k == QStringLiteral("Icon") && icon.isEmpty()) icon = v;
                else if (k == QStringLiteral("Categories") && cats.isEmpty()) cats = v;
                else if (k == QStringLiteral("Terminal")) term = (v == QStringLiteral("true"));
                else if (k == QStringLiteral("NoDisplay")) noDisplay = (v == QStringLiteral("true"));
                else if (k == QStringLiteral("Hidden")) hidden = (v == QStringLiteral("true"));
            }

            if (noDisplay || hidden || name.isEmpty() || exec.isEmpty() || seenNames.contains(name)) continue;
            seenNames.insert(name);
            const QString cat = mapCategory(cats);
            catSet.insert(cat);

            QVariantMap m;
            m[QStringLiteral("name")] = name;
            m[QStringLiteral("generic")] = generic;
            m[QStringLiteral("exec")] = exec;
            m[QStringLiteral("icon")] = icon.isEmpty() ? QStringLiteral("application-x-executable") : icon;
            m[QStringLiteral("category")] = cat;
            m[QStringLiteral("terminal")] = term;
            m[QStringLiteral("desktopId")] = file;
            apps.append(m);
        }
    }

    std::sort(apps.begin(), apps.end(), [](const QVariant &a, const QVariant &b) {
        return a.toMap().value(QStringLiteral("name")).toString().toLower() <
               b.toMap().value(QStringLiteral("name")).toString().toLower();
    });

    m_allApps = apps;
    m_categories = {QStringLiteral("all")};
    const QStringList order = {
        QStringLiteral("utilities"), QStringLiteral("development"), QStringLiteral("graphics"),
        QStringLiteral("media"), QStringLiteral("office"), QStringLiteral("games"),
        QStringLiteral("system"), QStringLiteral("internet")
    };
    for (const QString &c : order) {
        if (catSet.contains(c)) m_categories.append(c);
    }
    emit appsChanged();
}

QVariantList SplashySystemControl::filterApps(const QString &query, const QString &category) const {
    const QString q = query.trimmed().toLower();
    const bool allCat = category.isEmpty() || category == QStringLiteral("all") || category == QStringLiteral("Tümü");
    QVariantList out;
    for (const QVariant &v : m_allApps) {
        const QVariantMap m = v.toMap();
        if (!allCat && m.value(QStringLiteral("category")).toString() != category) continue;
        if (!q.isEmpty()) {
            const QString n = m.value(QStringLiteral("name")).toString().toLower();
            const QString g = m.value(QStringLiteral("generic")).toString().toLower();
            const QString e = m.value(QStringLiteral("exec")).toString().toLower();
            if (!n.contains(q) && !g.contains(q) && !e.contains(q)) continue;
        }
        out.append(m);
    }
    return out;
}
