#include "SplashyAudioVis.h"

#include <cmath>
#include <fftw3.h>
#include <malloc.h>
#include <pulse/error.h>
#include <pulse/simple.h>
#include <thread>
#include <chrono>

SplashyAudioVis::SplashyAudioVis(QObject *parent)
    : QObject(parent) {
    m_latestBands.assign(m_barCount, 0.0f);
    m_smoothedBands.assign(m_barCount, 0.0f);
    for (int i = 0; i < m_barCount; ++i) m_bands.append(0.0);

    connect(&m_frameTimer, &QTimer::timeout, this, &SplashyAudioVis::onFrameTick);
    m_frameTimer.setInterval(m_pollRateMs);
    if (m_active) {
        startCapture();
        m_frameTimer.start();
    }
}

SplashyAudioVis::~SplashyAudioVis() {
    stopCapture();
}

void SplashyAudioVis::setActive(bool a) {
    if (m_active == a) return;
    m_active = a;
    if (m_active) {
        {
            QMutexLocker lock(&m_mutex);
            m_latestBands.assign(m_barCount, 0.0f);
            m_smoothedBands.assign(m_barCount, 0.0f);
        }
        startCapture();
        m_frameTimer.start(m_pollRateMs);
    } else {
        m_frameTimer.stop();
        stopCapture();
        // Free spectrum memory immediately when sleeping/fullscreen/locked
        {
            QMutexLocker lock(&m_mutex);
            m_latestBands.clear();
            m_latestBands.shrink_to_fit();
            m_smoothedBands.clear();
            m_smoothedBands.shrink_to_fit();
        }
        m_bands.clear();
        m_bands.squeeze();
        m_silent = true;
        m_peakLevel = 0.0;
        malloc_trim(0);
        emit bandsChanged();
    }
    emit activeChanged();
}

void SplashyAudioVis::setPollRateMs(int ms) {
    const int clamped = qBound(16, ms, 500);
    if (m_pollRateMs == clamped) return;
    m_pollRateMs = clamped;
    m_frameTimer.setInterval(m_pollRateMs);
    emit pollRateMsChanged();
}

void SplashyAudioVis::setBarCount(int n) {
    const int clamped = qBound(8, n, 96);
    if (m_barCount == clamped) return;
    {
        QMutexLocker lock(&m_mutex);
        m_barCount = clamped;
        m_latestBands.assign(m_barCount, 0.0f);
        m_smoothedBands.assign(m_barCount, 0.0f);
    }
    emit configChanged();
}

void SplashyAudioVis::setSmoothing(double s) {
    const double clamped = qBound(0.0, s, 0.95);
    if (qFuzzyCompare(m_smoothing, clamped)) return;
    m_smoothing = clamped;
    emit configChanged();
}

void SplashyAudioVis::setGain(double g) {
    const double clamped = qBound(0.2, g, 10.0);
    if (qFuzzyCompare(m_gain, clamped)) return;
    m_gain = clamped;
    emit configChanged();
}

void SplashyAudioVis::setSourceDevice(const QString &dev) {
    const QString d = dev.trimmed().isEmpty() ? QStringLiteral("@DEFAULT_MONITOR@") : dev.trimmed();
    if (m_sourceDevice == d) return;
    m_sourceDevice = d;
    emit configChanged();
    if (m_active) {
        stopCapture();
        startCapture();
    }
}

void SplashyAudioVis::startCapture() {
    if (m_running.load()) return;
    m_running.store(true);
    m_thread = QThread::create([this]() { captureLoop(); });
    m_thread->start();
}

void SplashyAudioVis::stopCapture() {
    m_running.store(false);
    if (m_thread) {
        m_thread->wait(1200);
        delete m_thread;
        m_thread = nullptr;
    }
}

void SplashyAudioVis::captureLoop() {
    constexpr int kFftSize = 1024;
    constexpr int kSampleRate = 44100;

    pa_sample_spec ss{};
    ss.format = PA_SAMPLE_FLOAT32LE;
    ss.rate = kSampleRate;
    ss.channels = 1;

    pa_buffer_attr attr{};
    attr.maxlength = static_cast<uint32_t>(-1);
    attr.fragsize = kFftSize * sizeof(float);

    std::vector<float> pcm(kFftSize, 0.0f);
    std::vector<float> window(kFftSize, 0.0f);
    for (int i = 0; i < kFftSize; ++i) {
        window[i] = 0.5f * (1.0f - std::cos(2.0f * float(M_PI) * i / (kFftSize - 1)));
    }

    float *inBuf = fftwf_alloc_real(kFftSize);
    fftwf_complex *outBuf = fftwf_alloc_complex(kFftSize / 2 + 1);
    fftwf_plan plan = fftwf_plan_dft_r2c_1d(kFftSize, inBuf, outBuf, FFTW_ESTIMATE);

    while (m_running.load()) {
        int error = 0;
        const QByteArray devBytes = m_sourceDevice.toUtf8();
        pa_simple *pa = pa_simple_new(
            nullptr,
            "SplashySoundVisualizer",
            PA_STREAM_RECORD,
            devBytes.isEmpty() ? nullptr : devBytes.constData(),
            "desktop-audio-fft",
            &ss,
            nullptr,
            &attr,
            &error);

        if (!pa) {
            // Audio daemon might be restarting; wait briefly and retry if still active
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
            continue;
        }

        while (m_running.load()) {
            if (pa_simple_read(pa, pcm.data(), pcm.size() * sizeof(float), &error) < 0) {
                break;
            }

            for (int i = 0; i < kFftSize; ++i) {
                inBuf[i] = pcm[i] * window[i];
            }
            fftwf_execute(plan);

            const int numBins = kFftSize / 2;
            int bars = 32;
            {
                QMutexLocker lock(&m_mutex);
                bars = m_barCount;
            }

            std::vector<float> localBands(bars, 0.0f);
            constexpr float fMin = 40.0f;
            constexpr float fMax = 14000.0f;
            const float binHz = float(kSampleRate) / float(kFftSize);

            for (int b = 0; b < bars; ++b) {
                const float t0 = float(b) / float(bars);
                const float t1 = float(b + 1) / float(bars);
                const float hz0 = fMin * std::pow(fMax / fMin, t0);
                const float hz1 = fMin * std::pow(fMax / fMin, t1);
                int i0 = std::max(1, int(std::floor(hz0 / binHz)));
                int i1 = std::min(numBins - 1, std::max(i0, int(std::ceil(hz1 / binHz))));

                float sum = 0.0f;
                int cnt = 0;
                for (int k = i0; k <= i1; ++k) {
                    const float re = outBuf[k][0];
                    const float im = outBuf[k][1];
                    const float mag = std::sqrt(re * re + im * im) / (kFftSize * 0.25f);
                    sum += mag;
                    cnt++;
                }
                const float avg = cnt > 0 ? (sum / cnt) : 0.0f;
                // Gentle perceptual log compression + high-freq compensation
                const float boost = 1.0f + 0.85f * t0;
                float val = std::log1p(avg * 18.0f * float(m_gain) * boost) / 3.2f;
                localBands[b] = std::clamp(val, 0.0f, 1.0f);
            }

            {
                QMutexLocker lock(&m_mutex);
                if (int(m_latestBands.size()) == bars) {
                    m_latestBands = std::move(localBands);
                }
            }
        }

        pa_simple_free(pa);
    }

    fftwf_destroy_plan(plan);
    fftwf_free(inBuf);
    fftwf_free(outBuf);
}

void SplashyAudioVis::onFrameTick() {
    std::vector<float> target;
    {
        QMutexLocker lock(&m_mutex);
        target = m_latestBands;
    }

    if (int(m_smoothedBands.size()) != int(target.size())) {
        m_smoothedBands.assign(target.size(), 0.0f);
    }

    const float alpha = float(m_smoothing);
    float peak = 0.0f;
    for (size_t i = 0; i < target.size(); ++i) {
        // Fast attack, smooth decay
        if (target[i] > m_smoothedBands[i]) {
            m_smoothedBands[i] = target[i] * 0.7f + m_smoothedBands[i] * 0.3f;
        } else {
            m_smoothedBands[i] = m_smoothedBands[i] * alpha + target[i] * (1.0f - alpha);
        }
        if (m_smoothedBands[i] < 0.008f) m_smoothedBands[i] = 0.0f;
        if (m_smoothedBands[i] > peak) peak = m_smoothedBands[i];
    }

    if (peak < 0.01f) {
        m_silentFrames++;
        // Avoid spamming QML repaints when completely silent
        if (m_silentFrames > 10 && m_silent) return;
    } else {
        m_silentFrames = 0;
    }

    m_silent = (peak < 0.01f);
    m_peakLevel = peak;

    QVariantList out;
    out.reserve(int(m_smoothedBands.size()));
    for (float v : m_smoothedBands) out.append(double(v));
    m_bands = out;
    emit bandsChanged();
}
