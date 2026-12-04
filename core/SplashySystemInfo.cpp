#include "SplashySystemInfo.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSet>
#include <QSysInfo>
#include <QTextStream>

#include <cmath>
#include <dlfcn.h>
#include <malloc.h>
#include <pwd.h>
#include <sys/statvfs.h>
#include <unistd.h>

namespace {

QString readTrimmed(const QString &path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return {};
    return QString::fromUtf8(f.readAll()).trimmed();
}

bool readUint64(const QString &path, uint64_t &out) {
    const QString s = readTrimmed(path);
    if (s.isEmpty()) return false;
    bool ok = false;
    const uint64_t v = s.toULongLong(&ok);
    if (!ok) return false;
    out = v;
    return true;
}

bool readDoubleVal(const QString &path, double &out) {
    const QString s = readTrimmed(path);
    if (s.isEmpty()) return false;
    bool ok = false;
    const double v = s.toDouble(&ok);
    if (!ok) return false;
    out = v;
    return true;
}

// Minimal NVML C ABI declarations (loaded dynamically via dlopen)
struct NvmlUtilization { unsigned int gpu; unsigned int memory; };
struct NvmlMemory { unsigned long long total; unsigned long long free; unsigned long long used; };
using NvmlInitFn = int (*)();
using NvmlShutdownFn = int (*)();
using NvmlDeviceGetHandleByIndexFn = int (*)(unsigned int, void **);
using NvmlDeviceGetNameFn = int (*)(void *, char *, unsigned int);
using NvmlDeviceGetTemperatureFn = int (*)(void *, unsigned int, unsigned int *);
using NvmlDeviceGetUtilizationRatesFn = int (*)(void *, NvmlUtilization *);
using NvmlDeviceGetMemoryInfoFn = int (*)(void *, NvmlMemory *);
using NvmlDeviceGetPowerUsageFn = int (*)(void *, unsigned int *);
using NvmlDeviceGetClockInfoFn = int (*)(void *, unsigned int, unsigned int *);

} // namespace

SplashySystemInfo::SplashySystemInfo(QObject *parent)
    : QObject(parent) {
    m_elapsed.start();
    initStaticInfo();
    detectDrmCards();
    initNvml();

    connect(&m_timer, &QTimer::timeout, this, &SplashySystemInfo::pollNow);
    m_timer.setInterval(m_pollRateMs);
    if (m_active) {
        pollNow();
        m_timer.start();
    }
}

SplashySystemInfo::~SplashySystemInfo() {
    shutdownNvml();
}

void SplashySystemInfo::setActive(bool a) {
    if (m_active == a) return;
    m_active = a;
    if (m_active) {
        m_diskTick = 0;
        pollNow();
        m_timer.start(m_pollRateMs);
    } else {
        m_timer.stop();
        // Release rolling history & disk snapshots on sleep/fullscreen/lock
        m_cpuHist.clear(); m_cpuHist.squeeze();
        m_cpuTempHist.clear(); m_cpuTempHist.squeeze();
        m_igpuHist.clear(); m_igpuHist.squeeze();
        m_dgpuHist.clear(); m_dgpuHist.squeeze();
        m_ramHist.clear(); m_ramHist.squeeze();
        m_swapHist.clear(); m_swapHist.squeeze();
        m_netDownHist.clear(); m_netDownHist.squeeze();
        m_netUpHist.clear(); m_netUpHist.squeeze();
        m_disks.clear(); m_disks.squeeze();
        malloc_trim(0);
    }
    emit activeChanged();
}

void SplashySystemInfo::setPollRateMs(int ms) {
    const int clamped = qBound(250, ms, 60000);
    if (m_pollRateMs == clamped) return;
    m_pollRateMs = clamped;
    m_timer.setInterval(m_pollRateMs);
    emit pollRateMsChanged();
}

void SplashySystemInfo::setHistorySize(int n) {
    m_historySize = qBound(10, n, 300);
}

void SplashySystemInfo::setCustomMounts(const QString &mounts) {
    if (m_customMounts == mounts) return;
    m_customMounts = mounts;
    m_diskTick = 0;
    readDisks();
    emit updated();
}

void SplashySystemInfo::setManualRamFreqMhz(const QString &mhz) {
    if (m_manualRamFreqMhz == mhz) return;
    m_manualRamFreqMhz = mhz;
    bool ok = false;
    const int v = mhz.trimmed().toInt(&ok);
    if (ok && v > 0) m_ramFreqMhz = v;
    emit updated();
}

void SplashySystemInfo::initStaticInfo() {
    // Computer name (vendor + product)
    const QString vendor = readTrimmed(QStringLiteral("/sys/devices/virtual/dmi/id/sys_vendor"));
    const QString product = readTrimmed(QStringLiteral("/sys/devices/virtual/dmi/id/product_name"));
    m_computerName = (vendor + QStringLiteral(" ") + product).trimmed();
    if (m_computerName.isEmpty()) m_computerName = QSysInfo::machineHostName();

    // User name
    if (struct passwd *pw = getpwuid(getuid())) {
        m_userName = QString::fromLocal8Bit(pw->pw_name);
    } else {
        m_userName = qEnvironmentVariable("USER", QStringLiteral("user"));
    }

    // Hostname & architecture
    m_hostName = QSysInfo::machineHostName();
    m_cpuArch = QSysInfo::currentCpuArchitecture();

    // OS Name & Version from /etc/os-release
    QFile osf(QStringLiteral("/etc/os-release"));
    if (osf.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QTextStream in(&osf);
        while (!in.atEnd()) {
            const QString line = in.readLine();
            auto stripQuotes = [](QString v) {
                v = v.trimmed();
                if (v.startsWith('"') && v.endsWith('"') && v.size() >= 2)
                    v = v.mid(1, v.size() - 2);
                return v;
            };
            if (line.startsWith(QStringLiteral("PRETTY_NAME=")))
                m_osName = stripQuotes(line.mid(12));
            else if (line.startsWith(QStringLiteral("NAME=")) && m_osName.isEmpty())
                m_osName = stripQuotes(line.mid(5));
            else if (line.startsWith(QStringLiteral("VERSION_ID=")))
                m_osVersion = stripQuotes(line.mid(11));
            else if (line.startsWith(QStringLiteral("BUILD_ID=")) && m_osVersion.isEmpty())
                m_osVersion = stripQuotes(line.mid(9));
        }
    }
    if (m_osName.isEmpty()) m_osName = QSysInfo::prettyProductName();
    if (m_osVersion.isEmpty()) m_osVersion = QSysInfo::kernelVersion();

    // CPU model, cores, threads from /proc/cpuinfo (readAll required because /proc files report size=0)
    QFile cpuf(QStringLiteral("/proc/cpuinfo"));
    if (cpuf.open(QIODevice::ReadOnly | QIODevice::Text)) {
        int threads = 0;
        QSet<QString> coreKeys;
        QString physId = QStringLiteral("0");
        const QStringList lines = QString::fromUtf8(cpuf.readAll()).split('\n');
        for (const QString &line : lines) {
            if (line.startsWith(QStringLiteral("processor"))) {
                threads++;
            } else if (m_cpuModel.isEmpty() && line.startsWith(QStringLiteral("model name"))) {
                const int idx = line.indexOf(':');
                if (idx >= 0) m_cpuModel = line.mid(idx + 1).trimmed();
            } else if (line.startsWith(QStringLiteral("physical id"))) {
                const int idx = line.indexOf(':');
                if (idx >= 0) physId = line.mid(idx + 1).trimmed();
            } else if (line.startsWith(QStringLiteral("core id"))) {
                const int idx = line.indexOf(':');
                if (idx >= 0) coreKeys.insert(physId + QStringLiteral(":") + line.mid(idx + 1).trimmed());
            }
        }
        if (threads > 0) m_cpuThreads = threads;
        m_cpuCores = coreKeys.isEmpty() ? m_cpuThreads : coreKeys.size();
    }

    // Find CPU hwmon temperature path (coretemp / k10temp / zenpower / acpitz)
    QDir hwDir(QStringLiteral("/sys/class/hwmon"));
    QString fallbackTemp;
    for (const QString &entry : hwDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        const QString base = hwDir.filePath(entry);
        const QString name = readTrimmed(base + QStringLiteral("/name")).toLower();
        if (name == QStringLiteral("coretemp") || name == QStringLiteral("k10temp") || name == QStringLiteral("zenpower")) {
            if (QFileInfo::exists(base + QStringLiteral("/temp1_input"))) {
                m_cpuTempPath = base + QStringLiteral("/temp1_input");
                break;
            }
        } else if (fallbackTemp.isEmpty() && (name.contains(QStringLiteral("cpu")) || name == QStringLiteral("acpitz"))) {
            if (QFileInfo::exists(base + QStringLiteral("/temp1_input")))
                fallbackTemp = base + QStringLiteral("/temp1_input");
        }
    }
    if (m_cpuTempPath.isEmpty()) m_cpuTempPath = fallbackTemp;

    // RAPL paths for CPU package & iGPU uncore power (if readable)
    QDir raplDir(QStringLiteral("/sys/class/powercap"));
    for (const QString &entry : raplDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        if (!entry.startsWith(QStringLiteral("intel-rapl:"))) continue;
        const QString base = raplDir.filePath(entry);
        const QString rname = readTrimmed(base + QStringLiteral("/name")).toLower();
        const QString energyPath = base + QStringLiteral("/energy_uj");
        if (QFileInfo(energyPath).isReadable()) {
            if (rname.startsWith(QStringLiteral("package")) && m_cpuRaplPath.isEmpty())
                m_cpuRaplPath = energyPath;
            else if (rname == QStringLiteral("uncore") && m_igpuRaplPath.isEmpty())
                m_igpuRaplPath = energyPath;
        }
    }

    // Battery path
    QDir psDir(QStringLiteral("/sys/class/power_supply"));
    for (const QString &entry : psDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        const QString base = psDir.filePath(entry);
        if (readTrimmed(base + QStringLiteral("/type")) == QStringLiteral("Battery")) {
            m_batteryPath = base;
            m_batteryPresent = true;
            break;
        }
    }

    // Try reading RAM frequency from SMBIOS/DMI table (if readable without root)
    QFile dmi(QStringLiteral("/sys/firmware/dmi/tables/DMI"));
    if (dmi.open(QIODevice::ReadOnly)) {
        const QByteArray data = dmi.readAll();
        int i = 0;
        while (i + 4 <= data.size()) {
            const uint8_t type = static_cast<uint8_t>(data[i]);
            const uint8_t len = static_cast<uint8_t>(data[i + 1]);
            if (len < 4 || i + len > data.size()) break;
            if (type == 17 && len >= 0x17) {
                // Offset 0x15: Speed (MT/s), Offset 0x20: Configured Memory Speed
                uint16_t speed = static_cast<uint8_t>(data[i + 0x15]) | (static_cast<uint8_t>(data[i + 0x16]) << 8);
                if (len >= 0x22) {
                    uint16_t cfgSpeed = static_cast<uint8_t>(data[i + 0x20]) | (static_cast<uint8_t>(data[i + 0x21]) << 8);
                    if (cfgSpeed > 0 && cfgSpeed < 20000) speed = cfgSpeed;
                }
                if (speed > 200 && speed < 20000) {
                    m_ramFreqMhz = speed;
                    break;
                }
            }
            int next = i + len;
            while (next + 1 < data.size() && !(data[next] == 0 && data[next + 1] == 0)) next++;
            i = next + 2;
        }
    }
}

void SplashySystemInfo::detectDrmCards() {
    QDir drm(QStringLiteral("/sys/class/drm"));
    for (const QString &entry : drm.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        if (!entry.startsWith(QStringLiteral("card")) || entry.contains('-')) continue;
        const QString cardPath = drm.filePath(entry);
        const QFileInfo drv(cardPath + QStringLiteral("/device/driver"));
        const QString driverName = QFileInfo(drv.symLinkTarget()).fileName().toLower();
        if (driverName == QStringLiteral("i915") || driverName == QStringLiteral("xe")) {
            m_igpuCardPath = cardPath;
            m_igpuName = QStringLiteral("Intel iGPU");
        } else if (driverName == QStringLiteral("amdgpu")) {
            // Check if integrated (boot_vga or small VRAM) vs discrete
            if (m_igpuCardPath.isEmpty()) {
                m_igpuCardPath = cardPath;
                m_igpuName = QStringLiteral("AMD GPU");
            } else {
                m_dgpuAmdCardPath = cardPath;
                m_dgpuName = QStringLiteral("AMD dGPU");
            }
        }
    }
}

void SplashySystemInfo::initNvml() {
    m_nvmlLib = dlopen("libnvidia-ml.so.1", RTLD_LAZY);
    if (!m_nvmlLib) m_nvmlLib = dlopen("libnvidia-ml.so", RTLD_LAZY);
    if (!m_nvmlLib) return;

    auto initFn = reinterpret_cast<NvmlInitFn>(dlsym(m_nvmlLib, "nvmlInit_v2"));
    if (!initFn) initFn = reinterpret_cast<NvmlInitFn>(dlsym(m_nvmlLib, "nvmlInit"));
    auto getHandle = reinterpret_cast<NvmlDeviceGetHandleByIndexFn>(dlsym(m_nvmlLib, "nvmlDeviceGetHandleByIndex_v2"));
    if (!getHandle) getHandle = reinterpret_cast<NvmlDeviceGetHandleByIndexFn>(dlsym(m_nvmlLib, "nvmlDeviceGetHandleByIndex"));
    if (!initFn || !getHandle) {
        shutdownNvml();
        return;
    }

    if (initFn() == 0 && getHandle(0, &m_nvmlDevice) == 0 && m_nvmlDevice != nullptr) {
        m_nvmlReady = true;
        auto getName = reinterpret_cast<NvmlDeviceGetNameFn>(dlsym(m_nvmlLib, "nvmlDeviceGetName"));
        if (getName) {
            char buf[96] = {};
            if (getName(m_nvmlDevice, buf, sizeof(buf)) == 0)
                m_dgpuName = QString::fromUtf8(buf);
        }
    } else {
        shutdownNvml();
    }
}

void SplashySystemInfo::shutdownNvml() {
    if (m_nvmlLib) {
        if (m_nvmlReady) {
            auto shutFn = reinterpret_cast<NvmlShutdownFn>(dlsym(m_nvmlLib, "nvmlShutdown"));
            if (shutFn) shutFn();
        }
        dlclose(m_nvmlLib);
    }
    m_nvmlLib = nullptr;
    m_nvmlDevice = nullptr;
    m_nvmlReady = false;
}

void SplashySystemInfo::pushHistory(QVariantList &list, double val) {
    list.append(val);
    while (list.size() > m_historySize) list.removeFirst();
}

void SplashySystemInfo::pollNow() {
    readUptime();
    readCpu();
    readIgpu();
    readDgpu();
    readMemory();
    readBattery();
    readNetwork();

    // Disks change slowly; refresh every 3rd poll or on first run
    if (m_diskTick % 3 == 0) readDisks();
    m_diskTick++;

    pushHistory(m_cpuHist, m_cpuUsage);
    pushHistory(m_cpuTempHist, m_cpuTemp >= 0 ? m_cpuTemp : 0.0);
    pushHistory(m_igpuHist, m_igpuUsage >= 0 ? m_igpuUsage : 0.0);
    pushHistory(m_dgpuHist, m_dgpuUsage >= 0 ? m_dgpuUsage : 0.0);
    pushHistory(m_ramHist, m_ramPercent);
    pushHistory(m_swapHist, m_swapPercent);
    pushHistory(m_netDownHist, m_netDownKbps);
    pushHistory(m_netUpHist, m_netUpKbps);

    emit updated();
}

void SplashySystemInfo::readUptime() {
    const QString s = readTrimmed(QStringLiteral("/proc/uptime"));
    if (s.isEmpty()) return;
    const double secs = s.section(' ', 0, 0).toDouble();
    m_uptimeSeconds = static_cast<qint64>(secs);
    const qint64 d = m_uptimeSeconds / 86400;
    const qint64 h = (m_uptimeSeconds % 86400) / 3600;
    const qint64 m = (m_uptimeSeconds % 3600) / 60;
    const qint64 sec = m_uptimeSeconds % 60;
    if (d > 0) {
        m_uptimeText = QStringLiteral("%1g %2:%3:%4")
            .arg(d).arg(h, 2, 10, QLatin1Char('0'))
            .arg(m, 2, 10, QLatin1Char('0')).arg(sec, 2, 10, QLatin1Char('0'));
    } else {
        m_uptimeText = QStringLiteral("%1:%2:%3")
            .arg(h).arg(m, 2, 10, QLatin1Char('0')).arg(sec, 2, 10, QLatin1Char('0'));
    }
}

void SplashySystemInfo::readCpu() {
    // 1. CPU usage from /proc/stat
    QFile statf(QStringLiteral("/proc/stat"));
    if (statf.open(QIODevice::ReadOnly | QIODevice::Text)) {
        const QString line = QString::fromUtf8(statf.readLine()).trimmed();
        const QStringList parts = line.split(' ', Qt::SkipEmptyParts);
        if (parts.size() >= 8 && parts[0] == QStringLiteral("cpu")) {
            uint64_t user = parts[1].toULongLong();
            uint64_t nice = parts[2].toULongLong();
            uint64_t sys = parts[3].toULongLong();
            uint64_t idle = parts[4].toULongLong();
            uint64_t iowait = parts[5].toULongLong();
            uint64_t irq = parts[6].toULongLong();
            uint64_t softirq = parts[7].toULongLong();
            uint64_t steal = parts.size() > 8 ? parts[8].toULongLong() : 0;

            uint64_t idleAll = idle + iowait;
            uint64_t total = user + nice + sys + idleAll + irq + softirq + steal;
            if (m_prevCpuTotal > 0 && total > m_prevCpuTotal) {
                uint64_t dt = total - m_prevCpuTotal;
                uint64_t di = idleAll - m_prevCpuIdle;
                m_cpuUsage = qBound(0.0, 100.0 * double(dt - di) / double(dt), 100.0);
            }
            m_prevCpuTotal = total;
            m_prevCpuIdle = idleAll;
        }
    }

    // 2. CPU temperature
    if (!m_cpuTempPath.isEmpty()) {
        double milli = 0;
        if (readDoubleVal(m_cpuTempPath, milli)) m_cpuTemp = milli / 1000.0;
    }

    // 3. Average CPU frequency across online cores
    double freqSumKhz = 0.0;
    int freqCount = 0;
    for (int i = 0; i < m_cpuThreads; ++i) {
        double khz = 0;
        const QString p = QStringLiteral("/sys/devices/system/cpu/cpu%1/cpufreq/scaling_cur_freq").arg(i);
        if (readDoubleVal(p, khz)) {
            freqSumKhz += khz;
            freqCount++;
        }
    }
    if (freqCount > 0) {
        m_cpuFreqGhz = (freqSumKhz / freqCount) / 1000000.0;
    }

    // 4. CPU & iGPU power via RAPL (if readable)
    const qint64 nowMs = m_elapsed.elapsed();
    if (!m_cpuRaplPath.isEmpty()) {
        uint64_t uj = 0;
        if (readUint64(m_cpuRaplPath, uj)) {
            if (m_prevEnergyTimeMs > 0 && nowMs > m_prevEnergyTimeMs && uj >= m_prevCpuEnergyUj) {
                const double dtSec = double(nowMs - m_prevEnergyTimeMs) / 1000.0;
                m_cpuWatt = double(uj - m_prevCpuEnergyUj) / 1e6 / dtSec;
            }
            m_prevCpuEnergyUj = uj;
        }
    }
    if (!m_igpuRaplPath.isEmpty()) {
        uint64_t uj = 0;
        if (readUint64(m_igpuRaplPath, uj)) {
            if (m_prevEnergyTimeMs > 0 && nowMs > m_prevEnergyTimeMs && uj >= m_prevIgpuEnergyUj) {
                const double dtSec = double(nowMs - m_prevEnergyTimeMs) / 1000.0;
                m_igpuWatt = double(uj - m_prevIgpuEnergyUj) / 1e6 / dtSec;
            }
            m_prevIgpuEnergyUj = uj;
        }
    }
    m_prevEnergyTimeMs = nowMs;
}

void SplashySystemInfo::readIgpu() {
    if (m_igpuCardPath.isEmpty()) return;

    // Intel i915 / Xe frequency
    double curMhz = -1.0, maxMhz = -1.0;
    if (readDoubleVal(m_igpuCardPath + QStringLiteral("/gt_act_freq_mhz"), curMhz) ||
        readDoubleVal(m_igpuCardPath + QStringLiteral("/gt_cur_freq_mhz"), curMhz)) {
        m_igpuFreqMhz = curMhz;
    }
    if (readDoubleVal(m_igpuCardPath + QStringLiteral("/gt_max_freq_mhz"), maxMhz) && curMhz >= 0 && maxMhz > 0) {
        // Intel i915 doesn't expose raw busy% in sysfs without perf; active freq ratio is a reliable real-time proxy
        // unless gpu_busy_percent exists (AMD)
        m_igpuUsage = qBound(0.0, (curMhz / maxMhz) * 100.0, 100.0);
    }

    // AMD GPU sysfs (overrides proxy if present)
    double busy = -1.0;
    if (readDoubleVal(m_igpuCardPath + QStringLiteral("/device/gpu_busy_percent"), busy)) {
        m_igpuUsage = busy;
    }
    uint64_t vUsed = 0, vTotal = 0;
    if (readUint64(m_igpuCardPath + QStringLiteral("/device/mem_info_vram_used"), vUsed))
        m_igpuMemUsedMb = double(vUsed) / (1024.0 * 1024.0);
    if (readUint64(m_igpuCardPath + QStringLiteral("/device/mem_info_vram_total"), vTotal))
        m_igpuMemTotalMb = double(vTotal) / (1024.0 * 1024.0);

    // Check card's hwmon for temp/power
    QDir hw(m_igpuCardPath + QStringLiteral("/device/hwmon"));
    for (const QString &e : hw.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        double t = 0, p = 0;
        if (readDoubleVal(hw.filePath(e) + QStringLiteral("/temp1_input"), t)) m_igpuTemp = t / 1000.0;
        if (readDoubleVal(hw.filePath(e) + QStringLiteral("/power1_average"), p)) m_igpuWatt = p / 1e6;
    }
    // On Intel integrated GPUs sharing CPU die, package temp matches iGPU die temp if no dedicated sensor exists
    if (m_igpuTemp < 0 && m_cpuTemp >= 0 && m_igpuName.startsWith(QStringLiteral("Intel"))) {
        m_igpuTemp = m_cpuTemp;
    }
}

void SplashySystemInfo::readDgpu() {
    if (m_nvmlReady && m_nvmlLib && m_nvmlDevice) {
        auto getTemp = reinterpret_cast<NvmlDeviceGetTemperatureFn>(dlsym(m_nvmlLib, "nvmlDeviceGetTemperature"));
        auto getUtil = reinterpret_cast<NvmlDeviceGetUtilizationRatesFn>(dlsym(m_nvmlLib, "nvmlDeviceGetUtilizationRates"));
        auto getMem = reinterpret_cast<NvmlDeviceGetMemoryInfoFn>(dlsym(m_nvmlLib, "nvmlDeviceGetMemoryInfo"));
        auto getPwr = reinterpret_cast<NvmlDeviceGetPowerUsageFn>(dlsym(m_nvmlLib, "nvmlDeviceGetPowerUsage"));
        auto getClk = reinterpret_cast<NvmlDeviceGetClockInfoFn>(dlsym(m_nvmlLib, "nvmlDeviceGetClockInfo"));

        unsigned int val = 0;
        if (getTemp && getTemp(m_nvmlDevice, 0, &val) == 0) m_dgpuTemp = val;
        NvmlUtilization util{};
        if (getUtil && getUtil(m_nvmlDevice, &util) == 0) m_dgpuUsage = util.gpu;
        NvmlMemory mem{};
        if (getMem && getMem(m_nvmlDevice, &mem) == 0) {
            m_dgpuMemUsedMb = double(mem.used) / (1024.0 * 1024.0);
            m_dgpuMemTotalMb = double(mem.total) / (1024.0 * 1024.0);
            m_dgpuMemPercent = mem.total > 0 ? (100.0 * double(mem.used) / double(mem.total)) : 0.0;
        }
        if (getPwr && getPwr(m_nvmlDevice, &val) == 0) m_dgpuWatt = double(val) / 1000.0;
        if (getClk && getClk(m_nvmlDevice, 0, &val) == 0) m_dgpuFreqMhz = val;
        return;
    }

    if (!m_dgpuAmdCardPath.isEmpty()) {
        double busy = -1.0;
        if (readDoubleVal(m_dgpuAmdCardPath + QStringLiteral("/device/gpu_busy_percent"), busy)) m_dgpuUsage = busy;
        uint64_t vUsed = 0, vTotal = 0;
        if (readUint64(m_dgpuAmdCardPath + QStringLiteral("/device/mem_info_vram_used"), vUsed))
            m_dgpuMemUsedMb = double(vUsed) / (1024.0 * 1024.0);
        if (readUint64(m_dgpuAmdCardPath + QStringLiteral("/device/mem_info_vram_total"), vTotal))
            m_dgpuMemTotalMb = double(vTotal) / (1024.0 * 1024.0);
        if (m_dgpuMemTotalMb > 0) m_dgpuMemPercent = 100.0 * m_dgpuMemUsedMb / m_dgpuMemTotalMb;
        QDir hw(m_dgpuAmdCardPath + QStringLiteral("/device/hwmon"));
        for (const QString &e : hw.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
            double t = 0, p = 0;
            if (readDoubleVal(hw.filePath(e) + QStringLiteral("/temp1_input"), t)) m_dgpuTemp = t / 1000.0;
            if (readDoubleVal(hw.filePath(e) + QStringLiteral("/power1_average"), p)) m_dgpuWatt = p / 1e6;
        }
    }
}

void SplashySystemInfo::readMemory() {
    QFile f(QStringLiteral("/proc/meminfo"));
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return;

    uint64_t memTotal = 0, memAvail = 0, swapTotal = 0, swapFree = 0;
    const QStringList lines = QString::fromUtf8(f.readAll()).split('\n');
    for (const QString &line : lines) {
        auto extractKb = [&]() -> uint64_t {
            const QStringList p = line.split(' ', Qt::SkipEmptyParts);
            return p.size() >= 2 ? p[1].toULongLong() : 0;
        };
        if (line.startsWith(QStringLiteral("MemTotal:"))) memTotal = extractKb();
        else if (line.startsWith(QStringLiteral("MemAvailable:"))) memAvail = extractKb();
        else if (line.startsWith(QStringLiteral("SwapTotal:"))) swapTotal = extractKb();
        else if (line.startsWith(QStringLiteral("SwapFree:"))) swapFree = extractKb();
    }

    constexpr double kKbToGiB = 1024.0 * 1024.0;
    if (memTotal > 0) {
        const uint64_t used = memTotal > memAvail ? (memTotal - memAvail) : 0;
        m_ramTotalGb = double(memTotal) / kKbToGiB;
        m_ramUsedGb = double(used) / kKbToGiB;
        m_ramFreeGb = double(memAvail) / kKbToGiB;
        m_ramPercent = 100.0 * double(used) / double(memTotal);
    }
    if (swapTotal > 0) {
        const uint64_t sUsed = swapTotal > swapFree ? (swapTotal - swapFree) : 0;
        m_swapTotalGb = double(swapTotal) / kKbToGiB;
        m_swapUsedGb = double(sUsed) / kKbToGiB;
        m_swapFreeGb = double(swapFree) / kKbToGiB;
        m_swapPercent = 100.0 * double(sUsed) / double(swapTotal);
    } else {
        m_swapTotalGb = m_swapUsedGb = m_swapFreeGb = m_swapPercent = 0.0;
    }
}

void SplashySystemInfo::readBattery() {
    if (!m_batteryPresent || m_batteryPath.isEmpty()) return;
    double cap = 0;
    if (readDoubleVal(m_batteryPath + QStringLiteral("/capacity"), cap)) m_batteryPercent = cap;
    m_batteryStatus = readTrimmed(m_batteryPath + QStringLiteral("/status"));

    double pwrUw = 0;
    if (readDoubleVal(m_batteryPath + QStringLiteral("/power_now"), pwrUw)) {
        m_batteryWatt = pwrUw / 1e6;
    } else {
        double curUa = 0, voltUv = 0;
        if (readDoubleVal(m_batteryPath + QStringLiteral("/current_now"), curUa) &&
            readDoubleVal(m_batteryPath + QStringLiteral("/voltage_now"), voltUv)) {
            m_batteryWatt = (curUa * voltUv) / 1e12;
        }
    }
}

void SplashySystemInfo::readNetwork() {
    QDir netDir(QStringLiteral("/sys/class/net"));
    QString activeIface;
    for (const QString &iface : netDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        if (iface == QStringLiteral("lo") || iface.startsWith(QStringLiteral("docker")) ||
            iface.startsWith(QStringLiteral("veth")) || iface.startsWith(QStringLiteral("br-")))
            continue;
        const QString oper = readTrimmed(netDir.filePath(iface) + QStringLiteral("/operstate"));
        if (oper == QStringLiteral("up")) {
            activeIface = iface;
            break;
        }
    }
    if (activeIface.isEmpty()) {
        m_netInterface = QStringLiteral("offline");
        m_netDownKbps = 0.0;
        m_netUpKbps = 0.0;
        return;
    }

    uint64_t rx = 0, tx = 0;
    readUint64(netDir.filePath(activeIface) + QStringLiteral("/statistics/rx_bytes"), rx);
    readUint64(netDir.filePath(activeIface) + QStringLiteral("/statistics/tx_bytes"), tx);

    const qint64 nowMs = m_elapsed.elapsed();
    if (m_prevNetIface == activeIface && m_prevNetTimeMs > 0 && nowMs > m_prevNetTimeMs) {
        const double dtSec = double(nowMs - m_prevNetTimeMs) / 1000.0;
        m_netDownKbps = rx >= m_prevNetRxBytes ? double(rx - m_prevNetRxBytes) / 1024.0 / dtSec : 0.0;
        m_netUpKbps = tx >= m_prevNetTxBytes ? double(tx - m_prevNetTxBytes) / 1024.0 / dtSec : 0.0;
    } else {
        m_netDownKbps = 0.0;
        m_netUpKbps = 0.0;
    }

    m_netInterface = activeIface;
    m_netTotalRxGb = double(rx) / (1024.0 * 1024.0 * 1024.0);
    m_netTotalTxGb = double(tx) / (1024.0 * 1024.0 * 1024.0);
    m_prevNetIface = activeIface;
    m_prevNetRxBytes = rx;
    m_prevNetTxBytes = tx;
    m_prevNetTimeMs = nowMs;
}

void SplashySystemInfo::readDisks() {
    QVariantList result;
    QSet<QString> seenDevices;

    auto addMount = [&](const QString &label, const QString &mountPoint, const QString &device) {
        struct statvfs st{};
        if (statvfs(mountPoint.toLocal8Bit().constData(), &st) != 0) return;
        const double total = double(st.f_blocks) * double(st.f_frsize);
        if (total <= 0.0) return;
        const double freeBytes = double(st.f_bavail) * double(st.f_frsize);
        const double usedBytes = total - (double(st.f_bfree) * double(st.f_frsize));
        constexpr double kGiB = 1024.0 * 1024.0 * 1024.0;
        QVariantMap m;
        m[QStringLiteral("name")] = label;
        m[QStringLiteral("mountPoint")] = mountPoint;
        m[QStringLiteral("device")] = device;
        m[QStringLiteral("totalGb")] = total / kGiB;
        m[QStringLiteral("usedGb")] = usedBytes / kGiB;
        m[QStringLiteral("freeGb")] = freeBytes / kGiB;
        m[QStringLiteral("percent")] = qBound(0.0, 100.0 * usedBytes / total, 100.0);
        result.append(m);
    };

    if (!m_customMounts.trimmed().isEmpty()) {
        // Format: "Root:/,Data:/mnt/sata" or "/,/mnt/sata"
        const QStringList entries = m_customMounts.split(',', Qt::SkipEmptyParts);
        for (const QString &e : entries) {
            const QString t = e.trimmed();
            if (t.contains(':')) {
                addMount(t.section(':', 0, 0).trimmed(), t.section(':', 1).trimmed(), QStringLiteral("custom"));
            } else {
                const QString lbl = t == QStringLiteral("/") ? QStringLiteral("Root") : QFileInfo(t).fileName();
                addMount(lbl, t, QStringLiteral("custom"));
            }
        }
    } else {
        QFile f(QStringLiteral("/proc/mounts"));
        if (f.open(QIODevice::ReadOnly | QIODevice::Text)) {
            const QStringList lines = QString::fromUtf8(f.readAll()).split('\n');
            for (const QString &rawLine : lines) {
                const QStringList cols = rawLine.split(' ', Qt::SkipEmptyParts);
                if (cols.size() < 3) continue;
                const QString dev = cols[0];
                QString mnt = cols[1];
                mnt.replace(QStringLiteral("\\040"), QStringLiteral(" "));
                const QString fstype = cols[2];
                if (!dev.startsWith(QStringLiteral("/dev/"))) continue;
                if (dev.startsWith(QStringLiteral("/dev/loop"))) continue;
                if (fstype == QStringLiteral("squashfs") || fstype == QStringLiteral("tmpfs")) continue;
                if (mnt.startsWith(QStringLiteral("/boot")) && mnt != QStringLiteral("/")) continue;
                if (mnt.startsWith(QStringLiteral("/.snapshots")) || mnt.startsWith(QStringLiteral("/var/"))) continue;
                if (seenDevices.contains(dev)) continue;
                seenDevices.insert(dev);

                QString label = mnt == QStringLiteral("/") ? QFileInfo(dev).fileName() : QFileInfo(mnt).fileName();
                if (label.isEmpty()) label = QFileInfo(dev).fileName();
                addMount(label, mnt, dev);
            }
        }
    }

    m_disks = result;
}

QString SplashySystemInfo::formatSpeed(double kbps) const {
    if (kbps >= 1024.0 * 1024.0) return QString::number(kbps / (1024.0 * 1024.0), 'f', 2) + QStringLiteral(" GB/s");
    if (kbps >= 1024.0) return QString::number(kbps / 1024.0, 'f', 2) + QStringLiteral(" MB/s");
    return QString::number(kbps, 'f', 1) + QStringLiteral(" KB/s");
}
