#pragma once

#include <QMutex>
#include <QObject>
#include <QString>
#include <QThread>
#include <QTimer>
#include <QVariantList>
#include <atomic>
#include <vector>

class SplashyAudioVis : public QObject {
    Q_OBJECT

    Q_PROPERTY(bool active READ active WRITE setActive NOTIFY activeChanged)
    Q_PROPERTY(int pollRateMs READ pollRateMs WRITE setPollRateMs NOTIFY pollRateMsChanged)
    Q_PROPERTY(int barCount READ barCount WRITE setBarCount NOTIFY configChanged)
    Q_PROPERTY(double smoothing READ smoothing WRITE setSmoothing NOTIFY configChanged)
    Q_PROPERTY(double gain READ gain WRITE setGain NOTIFY configChanged)
    Q_PROPERTY(QString sourceDevice READ sourceDevice WRITE setSourceDevice NOTIFY configChanged)

    Q_PROPERTY(QVariantList bands READ bands NOTIFY bandsChanged)
    Q_PROPERTY(bool silent READ silent NOTIFY bandsChanged)
    Q_PROPERTY(double peakLevel READ peakLevel NOTIFY bandsChanged)

public:
    explicit SplashyAudioVis(QObject *parent = nullptr);
    ~SplashyAudioVis() override;

    bool active() const { return m_active; }
    int pollRateMs() const { return m_pollRateMs; }
    int barCount() const { return m_barCount; }
    double smoothing() const { return m_smoothing; }
    double gain() const { return m_gain; }
    QString sourceDevice() const { return m_sourceDevice; }

    QVariantList bands() const { return m_bands; }
    bool silent() const { return m_silent; }
    double peakLevel() const { return m_peakLevel; }

    void setActive(bool a);
    void setPollRateMs(int ms);
    void setBarCount(int n);
    void setSmoothing(double s);
    void setGain(double g);
    void setSourceDevice(const QString &dev);

signals:
    void activeChanged();
    void pollRateMsChanged();
    void configChanged();
    void bandsChanged();

private slots:
    void onFrameTick();

private:
    void startCapture();
    void stopCapture();
    void captureLoop();

    QTimer m_frameTimer;
    QThread *m_thread = nullptr;
    std::atomic<bool> m_running{false};

    bool m_active = true;
    int m_pollRateMs = 33; // ~30 FPS default (configurable up to 60fps or battery-saving 15fps)
    int m_barCount = 32;
    double m_smoothing = 0.65;
    double m_gain = 1.6;
    QString m_sourceDevice = QStringLiteral("@DEFAULT_MONITOR@");

    mutable QMutex m_mutex;
    std::vector<float> m_latestBands;
    std::vector<float> m_smoothedBands;
    QVariantList m_bands;
    bool m_silent = true;
    double m_peakLevel = 0.0;
    int m_silentFrames = 0;
};
