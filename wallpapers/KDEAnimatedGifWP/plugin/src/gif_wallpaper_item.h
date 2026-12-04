#pragma once

#include "gif_decoder.h"

#include <QColor>
#include <QImage>
#include <QPoint>
#include <QQuickItem>
#include <QRect>
#include <QSize>
#include <QString>
#include <QUrl>

#include <atomic>
#include <condition_variable>
#include <mutex>
#include <thread>

namespace kdeanimatedgifwp {

class GifWallpaperItem : public QQuickItem {
    Q_OBJECT

    Q_PROPERTY(QUrl source READ source WRITE setSource NOTIFY sourceChanged)
    Q_PROPERTY(FillMode fillMode READ fillMode WRITE setFillMode NOTIFY fillModeChanged)
    Q_PROPERTY(bool smoothScaling READ smoothScaling WRITE setSmoothScaling NOTIFY smoothScalingChanged)
    Q_PROPERTY(QColor backgroundColor READ backgroundColor WRITE setBackgroundColor NOTIFY backgroundColorChanged)
    Q_PROPERTY(bool paused READ paused WRITE setPaused NOTIFY pausedChanged)
    Q_PROPERTY(bool suspended READ suspended WRITE setSuspended NOTIFY suspendedChanged)
    Q_PROPERTY(qreal playbackSpeed READ playbackSpeed WRITE setPlaybackSpeed NOTIFY playbackSpeedChanged)
    Q_PROPERTY(int maxFps READ maxFps WRITE setMaxFps NOTIFY maxFpsChanged)

    // Read-only telemetry / diagnostics properties
    Q_PROPERTY(int gifWidth READ gifWidth NOTIFY metadataChanged)
    Q_PROPERTY(int gifHeight READ gifHeight NOTIFY metadataChanged)
    Q_PROPERTY(int frameIndex READ frameIndex NOTIFY telemetryChanged)
    Q_PROPERTY(bool isStatic READ isStatic NOTIFY metadataChanged)
    Q_PROPERTY(bool loaded READ loaded NOTIFY metadataChanged)
    Q_PROPERTY(QString errorString READ errorString NOTIFY errorStringChanged)
    Q_PROPERTY(qint64 estimatedRamBytes READ estimatedRamBytes NOTIFY telemetryChanged)
    Q_PROPERTY(qint64 estimatedVramBytes READ estimatedVramBytes NOTIFY telemetryChanged)
    Q_PROPERTY(QString rendererBackend READ rendererBackend CONSTANT)

public:
    enum FillMode {
        PreserveAspectCrop = 0,
        PreserveAspectFit = 1,
        Stretch = 2,
        Pad = 3,
        Tile = 4
    };
    Q_ENUM(FillMode)

    explicit GifWallpaperItem(QQuickItem *parent = nullptr);
    ~GifWallpaperItem() override;

    QUrl source() const { return m_source; }
    void setSource(const QUrl &url);

    FillMode fillMode() const { return m_fillMode; }
    void setFillMode(FillMode mode);

    bool smoothScaling() const { return m_smoothScaling; }
    void setSmoothScaling(bool smooth);

    QColor backgroundColor() const { return m_backgroundColor; }
    void setBackgroundColor(const QColor &color);

    bool paused() const { return m_paused; }
    void setPaused(bool paused);

    bool suspended() const { return m_suspended; }
    void setSuspended(bool suspended);

    qreal playbackSpeed() const { return m_playbackSpeed; }
    void setPlaybackSpeed(qreal speed);

    int maxFps() const { return m_maxFps; }
    void setMaxFps(int fps);

    int gifWidth() const { return m_gifWidth.load(std::memory_order_relaxed); }
    int gifHeight() const { return m_gifHeight.load(std::memory_order_relaxed); }
    int frameIndex() const { return m_frameIndex.load(std::memory_order_relaxed); }
    bool isStatic() const { return m_isStatic.load(std::memory_order_relaxed); }
    bool loaded() const { return m_loaded.load(std::memory_order_relaxed); }
    QString errorString() const;
    qint64 estimatedRamBytes() const { return m_ramBytes.load(std::memory_order_relaxed); }
    qint64 estimatedVramBytes() const { return m_vramBytes.load(std::memory_order_relaxed); }
    QString rendererBackend() const;

    Q_INVOKABLE void forcePurge();

signals:
    void sourceChanged();
    void fillModeChanged();
    void smoothScalingChanged();
    void backgroundColorChanged();
    void pausedChanged();
    void suspendedChanged();
    void playbackSpeedChanged();
    void maxFpsChanged();
    void metadataChanged();
    void telemetryChanged();
    void errorStringChanged();

protected:
    QSGNode *updatePaintNode(QSGNode *oldNode, UpdatePaintNodeData *data) override;
    void releaseResources() override;
    void itemChange(ItemChange change, const ItemChangeData &value) override;

private:
    void workerLoop();
    void notifyGuiUpdate(bool metadataUpdated, bool errorUpdated);
    static QString urlToLocalPath(const QUrl &url);

    // GUI-thread properties
    QUrl m_source;
    FillMode m_fillMode = PreserveAspectCrop;
    bool m_smoothScaling = true;
    QColor m_backgroundColor = Qt::black;
    bool m_paused = false;
    bool m_suspended = false;
    qreal m_playbackSpeed = 1.0;
    int m_maxFps = 30;

    // Atomic telemetry
    std::atomic<int> m_gifWidth{0};
    std::atomic<int> m_gifHeight{0};
    std::atomic<int> m_frameIndex{0};
    std::atomic<bool> m_isStatic{false};
    std::atomic<bool> m_loaded{false};
    std::atomic<qint64> m_ramBytes{0};
    std::atomic<qint64> m_vramBytes{0};

    // Worker control state (protected by m_ctrlMutex)
    mutable std::mutex m_ctrlMutex;
    std::condition_variable m_ctrlCv;
    bool m_stopWorker = false;
    bool m_reloadRequested = false;
    bool m_fullSnapshotRequested = false;
    bool m_bgColorDirty = false;
    bool m_ctrlPaused = false;
    bool m_ctrlSuspended = false;
    qreal m_ctrlSpeed = 1.0;
    int m_ctrlMaxFps = 30;
    QString m_ctrlFilePath;
    QColor m_ctrlBgColor = Qt::black;
    QString m_errorString;

    // Frame handoff from worker -> render thread (protected by m_frameMutex)
    std::mutex m_frameMutex;
    QImage m_pendingPatch;
    QPoint m_pendingDestTopLeft;
    QSize m_pendingFullSize;
    QRect m_pendingDirtyUnion;
    bool m_pendingFullFrame = false;
    bool m_hasPendingUpload = false;

    std::atomic<bool> m_guiUpdateQueued{false};
    std::thread m_workerThread;
};

} // namespace kdeanimatedgifwp
