#pragma once

#include <QElapsedTimer>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>
#include <cstdint>

class SplashySystemInfo : public QObject {
    Q_OBJECT

    Q_PROPERTY(bool active READ active WRITE setActive NOTIFY activeChanged)
    Q_PROPERTY(int pollRateMs READ pollRateMs WRITE setPollRateMs NOTIFY pollRateMsChanged)
    Q_PROPERTY(int historySize READ historySize WRITE setHistorySize NOTIFY updated)
    Q_PROPERTY(QString customMounts READ customMounts WRITE setCustomMounts NOTIFY updated)
    Q_PROPERTY(QString manualRamFreqMhz READ manualRamFreqMhz WRITE setManualRamFreqMhz NOTIFY updated)

    // System
    Q_PROPERTY(QString computerName READ computerName NOTIFY updated)
    Q_PROPERTY(QString userName READ userName NOTIFY updated)
    Q_PROPERTY(QString osName READ osName NOTIFY updated)
    Q_PROPERTY(QString osVersion READ osVersion NOTIFY updated)
    Q_PROPERTY(QString hostName READ hostName NOTIFY updated)
    Q_PROPERTY(QString uptimeText READ uptimeText NOTIFY updated)
    Q_PROPERTY(qint64 uptimeSeconds READ uptimeSeconds NOTIFY updated)

    // CPU
    Q_PROPERTY(QString cpuModel READ cpuModel NOTIFY updated)
    Q_PROPERTY(QString cpuArch READ cpuArch NOTIFY updated)
    Q_PROPERTY(int cpuCores READ cpuCores NOTIFY updated)
    Q_PROPERTY(int cpuThreads READ cpuThreads NOTIFY updated)
    Q_PROPERTY(double cpuUsage READ cpuUsage NOTIFY updated)
    Q_PROPERTY(double cpuTemp READ cpuTemp NOTIFY updated)
    Q_PROPERTY(double cpuFreqGhz READ cpuFreqGhz NOTIFY updated)
    Q_PROPERTY(double cpuWatt READ cpuWatt NOTIFY updated)

    // iGPU
    Q_PROPERTY(QString igpuName READ igpuName NOTIFY updated)
    Q_PROPERTY(double igpuTemp READ igpuTemp NOTIFY updated)
    Q_PROPERTY(double igpuUsage READ igpuUsage NOTIFY updated)
    Q_PROPERTY(double igpuWatt READ igpuWatt NOTIFY updated)
    Q_PROPERTY(double igpuMemUsedMb READ igpuMemUsedMb NOTIFY updated)
    Q_PROPERTY(double igpuMemTotalMb READ igpuMemTotalMb NOTIFY updated)
    Q_PROPERTY(double igpuFreqMhz READ igpuFreqMhz NOTIFY updated)

    // dGPU
    Q_PROPERTY(QString dgpuName READ dgpuName NOTIFY updated)
    Q_PROPERTY(double dgpuTemp READ dgpuTemp NOTIFY updated)
    Q_PROPERTY(double dgpuUsage READ dgpuUsage NOTIFY updated)
    Q_PROPERTY(double dgpuWatt READ dgpuWatt NOTIFY updated)
    Q_PROPERTY(double dgpuFreqMhz READ dgpuFreqMhz NOTIFY updated)
    Q_PROPERTY(double dgpuMemUsedMb READ dgpuMemUsedMb NOTIFY updated)
    Q_PROPERTY(double dgpuMemTotalMb READ dgpuMemTotalMb NOTIFY updated)
    Q_PROPERTY(double dgpuMemPercent READ dgpuMemPercent NOTIFY updated)

    // Physical RAM
    Q_PROPERTY(double ramTotalGb READ ramTotalGb NOTIFY updated)
    Q_PROPERTY(double ramUsedGb READ ramUsedGb NOTIFY updated)
    Q_PROPERTY(double ramFreeGb READ ramFreeGb NOTIFY updated)
    Q_PROPERTY(double ramPercent READ ramPercent NOTIFY updated)
    Q_PROPERTY(int ramFreqMhz READ ramFreqMhz NOTIFY updated)

    // Swap
    Q_PROPERTY(double swapTotalGb READ swapTotalGb NOTIFY updated)
    Q_PROPERTY(double swapUsedGb READ swapUsedGb NOTIFY updated)
    Q_PROPERTY(double swapFreeGb READ swapFreeGb NOTIFY updated)
    Q_PROPERTY(double swapPercent READ swapPercent NOTIFY updated)

    // Battery / Charge
    Q_PROPERTY(bool batteryPresent READ batteryPresent NOTIFY updated)
    Q_PROPERTY(double batteryPercent READ batteryPercent NOTIFY updated)
    Q_PROPERTY(QString batteryStatus READ batteryStatus NOTIFY updated)
    Q_PROPERTY(double batteryWatt READ batteryWatt NOTIFY updated)

    // Network (merged into SystemInfo)
    Q_PROPERTY(QString netInterface READ netInterface NOTIFY updated)
    Q_PROPERTY(double netDownKbps READ netDownKbps NOTIFY updated)
    Q_PROPERTY(double netUpKbps READ netUpKbps NOTIFY updated)
    Q_PROPERTY(double netTotalRxGb READ netTotalRxGb NOTIFY updated)
    Q_PROPERTY(double netTotalTxGb READ netTotalTxGb NOTIFY updated)

    // Disks / Mounted Folders
    Q_PROPERTY(QVariantList disks READ disks NOTIFY updated)

    // Rolling histories for LineChart mode
    Q_PROPERTY(QVariantList cpuHistory READ cpuHistory NOTIFY updated)
    Q_PROPERTY(QVariantList cpuTempHistory READ cpuTempHistory NOTIFY updated)
    Q_PROPERTY(QVariantList igpuHistory READ igpuHistory NOTIFY updated)
    Q_PROPERTY(QVariantList dgpuHistory READ dgpuHistory NOTIFY updated)
    Q_PROPERTY(QVariantList ramHistory READ ramHistory NOTIFY updated)
    Q_PROPERTY(QVariantList swapHistory READ swapHistory NOTIFY updated)
    Q_PROPERTY(QVariantList netDownHistory READ netDownHistory NOTIFY updated)
    Q_PROPERTY(QVariantList netUpHistory READ netUpHistory NOTIFY updated)

public:
    explicit SplashySystemInfo(QObject *parent = nullptr);
    ~SplashySystemInfo() override;

    bool active() const { return m_active; }
    int pollRateMs() const { return m_pollRateMs; }
    int historySize() const { return m_historySize; }
    QString customMounts() const { return m_customMounts; }
    QString manualRamFreqMhz() const { return m_manualRamFreqMhz; }

    void setActive(bool a);
    void setPollRateMs(int ms);
    void setHistorySize(int n);
    void setCustomMounts(const QString &mounts);
    void setManualRamFreqMhz(const QString &mhz);

    QString computerName() const { return m_computerName; }
    QString userName() const { return m_userName; }
    QString osName() const { return m_osName; }
    QString osVersion() const { return m_osVersion; }
    QString hostName() const { return m_hostName; }
    QString uptimeText() const { return m_uptimeText; }
    qint64 uptimeSeconds() const { return m_uptimeSeconds; }

    QString cpuModel() const { return m_cpuModel; }
    QString cpuArch() const { return m_cpuArch; }
    int cpuCores() const { return m_cpuCores; }
    int cpuThreads() const { return m_cpuThreads; }
    double cpuUsage() const { return m_cpuUsage; }
    double cpuTemp() const { return m_cpuTemp; }
    double cpuFreqGhz() const { return m_cpuFreqGhz; }
    double cpuWatt() const { return m_cpuWatt; }

    QString igpuName() const { return m_igpuName; }
    double igpuTemp() const { return m_igpuTemp; }
    double igpuUsage() const { return m_igpuUsage; }
    double igpuWatt() const { return m_igpuWatt; }
    double igpuMemUsedMb() const { return m_igpuMemUsedMb; }
    double igpuMemTotalMb() const { return m_igpuMemTotalMb; }
    double igpuFreqMhz() const { return m_igpuFreqMhz; }

    QString dgpuName() const { return m_dgpuName; }
    double dgpuTemp() const { return m_dgpuTemp; }
    double dgpuUsage() const { return m_dgpuUsage; }
    double dgpuWatt() const { return m_dgpuWatt; }
    double dgpuFreqMhz() const { return m_dgpuFreqMhz; }
    double dgpuMemUsedMb() const { return m_dgpuMemUsedMb; }
    double dgpuMemTotalMb() const { return m_dgpuMemTotalMb; }
    double dgpuMemPercent() const { return m_dgpuMemPercent; }

    double ramTotalGb() const { return m_ramTotalGb; }
    double ramUsedGb() const { return m_ramUsedGb; }
    double ramFreeGb() const { return m_ramFreeGb; }
    double ramPercent() const { return m_ramPercent; }
    int ramFreqMhz() const { return m_ramFreqMhz; }

    double swapTotalGb() const { return m_swapTotalGb; }
    double swapUsedGb() const { return m_swapUsedGb; }
    double swapFreeGb() const { return m_swapFreeGb; }
    double swapPercent() const { return m_swapPercent; }

    bool batteryPresent() const { return m_batteryPresent; }
    double batteryPercent() const { return m_batteryPercent; }
    QString batteryStatus() const { return m_batteryStatus; }
    double batteryWatt() const { return m_batteryWatt; }

    QString netInterface() const { return m_netInterface; }
    double netDownKbps() const { return m_netDownKbps; }
    double netUpKbps() const { return m_netUpKbps; }
    double netTotalRxGb() const { return m_netTotalRxGb; }
    double netTotalTxGb() const { return m_netTotalTxGb; }

    QVariantList disks() const { return m_disks; }

    QVariantList cpuHistory() const { return m_cpuHist; }
    QVariantList cpuTempHistory() const { return m_cpuTempHist; }
    QVariantList igpuHistory() const { return m_igpuHist; }
    QVariantList dgpuHistory() const { return m_dgpuHist; }
    QVariantList ramHistory() const { return m_ramHist; }
    QVariantList swapHistory() const { return m_swapHist; }
    QVariantList netDownHistory() const { return m_netDownHist; }
    QVariantList netUpHistory() const { return m_netUpHist; }

    Q_INVOKABLE void pollNow();
    Q_INVOKABLE QString formatSpeed(double kbps) const;

signals:
    void activeChanged();
    void pollRateMsChanged();
    void updated();

private:
    void initStaticInfo();
    void initNvml();
    void shutdownNvml();
    void detectDrmCards();
    void readCpu();
    void readMemory();
    void readBattery();
    void readNetwork();
    void readDisks();
    void readIgpu();
    void readDgpu();
    void readUptime();
    void pushHistory(QVariantList &list, double val);

    QTimer m_timer;
    QElapsedTimer m_elapsed;
    bool m_active = true;
    int m_pollRateMs = 2000;
    int m_historySize = 60;
    QString m_customMounts;
    QString m_manualRamFreqMhz;
    int m_diskTick = 0;

    // Static info
    QString m_computerName;
    QString m_userName;
    QString m_osName;
    QString m_osVersion;
    QString m_hostName;
    QString m_cpuModel;
    QString m_cpuArch;
    int m_cpuCores = 1;
    int m_cpuThreads = 1;
    QString m_cpuTempPath;
    QString m_cpuRaplPath;
    QString m_igpuRaplPath;
    QString m_igpuCardPath;
    QString m_dgpuAmdCardPath;
    QString m_batteryPath;

    // NVML dynamic handles
    void *m_nvmlLib = nullptr;
    void *m_nvmlDevice = nullptr;
    bool m_nvmlReady = false;

    // Delta trackers
    uint64_t m_prevCpuTotal = 0;
    uint64_t m_prevCpuIdle = 0;
    uint64_t m_prevCpuEnergyUj = 0;
    uint64_t m_prevIgpuEnergyUj = 0;
    qint64 m_prevEnergyTimeMs = 0;
    uint64_t m_prevNetRxBytes = 0;
    uint64_t m_prevNetTxBytes = 0;
    qint64 m_prevNetTimeMs = 0;
    QString m_prevNetIface;

    // Live metrics
    QString m_uptimeText;
    qint64 m_uptimeSeconds = 0;

    double m_cpuUsage = 0.0;
    double m_cpuTemp = -1.0;
    double m_cpuFreqGhz = 0.0;
    double m_cpuWatt = -1.0;

    QString m_igpuName = QStringLiteral("iGPU");
    double m_igpuTemp = -1.0;
    double m_igpuUsage = -1.0;
    double m_igpuWatt = -1.0;
    double m_igpuMemUsedMb = -1.0;
    double m_igpuMemTotalMb = -1.0;
    double m_igpuFreqMhz = -1.0;

    QString m_dgpuName = QStringLiteral("dGPU");
    double m_dgpuTemp = -1.0;
    double m_dgpuUsage = -1.0;
    double m_dgpuWatt = -1.0;
    double m_dgpuFreqMhz = -1.0;
    double m_dgpuMemUsedMb = -1.0;
    double m_dgpuMemTotalMb = -1.0;
    double m_dgpuMemPercent = 0.0;

    double m_ramTotalGb = 0.0;
    double m_ramUsedGb = 0.0;
    double m_ramFreeGb = 0.0;
    double m_ramPercent = 0.0;
    int m_ramFreqMhz = -1;

    double m_swapTotalGb = 0.0;
    double m_swapUsedGb = 0.0;
    double m_swapFreeGb = 0.0;
    double m_swapPercent = 0.0;

    bool m_batteryPresent = false;
    double m_batteryPercent = 0.0;
    QString m_batteryStatus = QStringLiteral("N/A");
    double m_batteryWatt = -1.0;

    QString m_netInterface = QStringLiteral("offline");
    double m_netDownKbps = 0.0;
    double m_netUpKbps = 0.0;
    double m_netTotalRxGb = 0.0;
    double m_netTotalTxGb = 0.0;

    QVariantList m_disks;

    QVariantList m_cpuHist;
    QVariantList m_cpuTempHist;
    QVariantList m_igpuHist;
    QVariantList m_dgpuHist;
    QVariantList m_ramHist;
    QVariantList m_swapHist;
    QVariantList m_netDownHist;
    QVariantList m_netUpHist;
};
