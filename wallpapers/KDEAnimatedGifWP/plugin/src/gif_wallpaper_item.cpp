#include "gif_wallpaper_item.h"
#include "gif_texture.h"

#include <QMetaObject>
#include <QQuickWindow>
#include <QSGSimpleRectNode>
#include <QSGSimpleTextureNode>

#include <algorithm>
#include <chrono>
#include <cmath>

namespace kdeanimatedgifwp {

namespace {

class GifRootNode final : public QSGNode {
public:
    QSGSimpleRectNode *bgNode = nullptr;
    QSGSimpleTextureNode *texNode = nullptr;
#ifdef USE_QRHI_PARTIAL_UPLOAD
    StreamingGifTexture *streamingTexture = nullptr;
#endif
    QSize currentTextureSize;

    GifRootNode()
    {
        bgNode = new QSGSimpleRectNode();
        appendChildNode(bgNode);
    }

    void releaseTextureNode()
    {
        if (texNode) {
            removeChildNode(texNode);
            delete texNode;
            texNode = nullptr;
#ifdef USE_QRHI_PARTIAL_UPLOAD
            streamingTexture = nullptr;
#endif
            currentTextureSize = QSize();
        }
    }
};

} // namespace

GifWallpaperItem::GifWallpaperItem(QQuickItem *parent)
    : QQuickItem(parent)
{
    setFlag(ItemHasContents, true);
    m_workerThread = std::thread(&GifWallpaperItem::workerLoop, this);
}

GifWallpaperItem::~GifWallpaperItem()
{
    {
        std::lock_guard<std::mutex> lock(m_ctrlMutex);
        m_stopWorker = true;
    }
    m_ctrlCv.notify_all();
    if (m_workerThread.joinable()) {
        m_workerThread.join();
    }
}

QString GifWallpaperItem::urlToLocalPath(const QUrl &url)
{
    if (url.isEmpty()) {
        return {};
    }
    if (url.isLocalFile()) {
        return url.toLocalFile();
    }
    return url.toString();
}

void GifWallpaperItem::setSource(const QUrl &url)
{
    if (m_source == url) {
        return;
    }
    m_source = url;
    {
        std::lock_guard<std::mutex> lock(m_ctrlMutex);
        m_ctrlFilePath = urlToLocalPath(url);
        m_reloadRequested = true;
    }
    m_ctrlCv.notify_all();
    emit sourceChanged();
    update();
}

void GifWallpaperItem::setFillMode(FillMode mode)
{
    if (m_fillMode == mode) {
        return;
    }
    m_fillMode = mode;
    emit fillModeChanged();
    update();
}

void GifWallpaperItem::setSmoothScaling(bool smooth)
{
    if (m_smoothScaling == smooth) {
        return;
    }
    m_smoothScaling = smooth;
    emit smoothScalingChanged();
    update();
}

void GifWallpaperItem::setBackgroundColor(const QColor &color)
{
    if (m_backgroundColor == color) {
        return;
    }
    m_backgroundColor = color;
    {
        std::lock_guard<std::mutex> lock(m_ctrlMutex);
        m_ctrlBgColor = color;
        m_bgColorDirty = true;
    }
    m_ctrlCv.notify_all();
    emit backgroundColorChanged();
    update();
}

void GifWallpaperItem::setPaused(bool paused)
{
    if (m_paused == paused) {
        return;
    }
    m_paused = paused;
    {
        std::lock_guard<std::mutex> lock(m_ctrlMutex);
        m_ctrlPaused = paused;
    }
    m_ctrlCv.notify_all();
    emit pausedChanged();
}

void GifWallpaperItem::setSuspended(bool suspended)
{
    if (m_suspended == suspended) {
        return;
    }
    m_suspended = suspended;
    {
        std::lock_guard<std::mutex> lock(m_ctrlMutex);
        m_ctrlSuspended = suspended;
        if (!suspended && !m_ctrlFilePath.isEmpty()) {
            m_reloadRequested = true;
        }
    }
    if (suspended) {
        std::lock_guard<std::mutex> flock(m_frameMutex);
        m_pendingPatch = QImage();
        m_pendingDirtyUnion = QRect();
        m_hasPendingUpload = false;
        m_pendingFullFrame = false;
    }
    m_ctrlCv.notify_all();
    emit suspendedChanged();
    update();
}

void GifWallpaperItem::setPlaybackSpeed(qreal speed)
{
    const qreal clamped = std::clamp(speed, 0.1, 4.0);
    if (qFuzzyCompare(m_playbackSpeed, clamped)) {
        return;
    }
    m_playbackSpeed = clamped;
    {
        std::lock_guard<std::mutex> lock(m_ctrlMutex);
        m_ctrlSpeed = clamped;
    }
    m_ctrlCv.notify_all();
    emit playbackSpeedChanged();
}

void GifWallpaperItem::setMaxFps(int fps)
{
    const int clamped = std::clamp(fps, 0, 120);
    if (m_maxFps == clamped) {
        return;
    }
    m_maxFps = clamped;
    {
        std::lock_guard<std::mutex> lock(m_ctrlMutex);
        m_ctrlMaxFps = clamped;
    }
    m_ctrlCv.notify_all();
    emit maxFpsChanged();
}

QString GifWallpaperItem::errorString() const
{
    std::lock_guard<std::mutex> lock(m_ctrlMutex);
    return m_errorString;
}

QString GifWallpaperItem::rendererBackend() const
{
#ifdef USE_QRHI_PARTIAL_UPLOAD
    return QStringLiteral("QRhi Single-Texture Partial Upload");
#else
    return QStringLiteral("Qt SceneGraph Standard Texture");
#endif
}

void GifWallpaperItem::forcePurge()
{
    setSuspended(true);
}

void GifWallpaperItem::itemChange(ItemChange change, const ItemChangeData &value)
{
    QQuickItem::itemChange(change, value);
    if (change == ItemSceneChange && value.window) {
        connect(value.window, &QQuickWindow::sceneGraphInvalidated, this, [this]() {
            m_vramBytes.store(0, std::memory_order_relaxed);
            {
                std::lock_guard<std::mutex> lock(m_ctrlMutex);
                if (!m_ctrlSuspended) {
                    m_fullSnapshotRequested = true;
                }
            }
            m_ctrlCv.notify_all();
            QMetaObject::invokeMethod(this, &GifWallpaperItem::telemetryChanged, Qt::QueuedConnection);
        }, Qt::DirectConnection);
    }
}

void GifWallpaperItem::releaseResources()
{
    m_vramBytes.store(0, std::memory_order_relaxed);
    {
        std::lock_guard<std::mutex> lock(m_ctrlMutex);
        if (!m_ctrlSuspended) {
            m_fullSnapshotRequested = true;
        }
    }
    m_ctrlCv.notify_all();
}

void GifWallpaperItem::notifyGuiUpdate(bool metadataUpdated, bool errorUpdated)
{
    bool expected = false;
    if (m_guiUpdateQueued.compare_exchange_strong(expected, true, std::memory_order_acq_rel)) {
        QMetaObject::invokeMethod(
            this,
            [this, metadataUpdated, errorUpdated]() {
                m_guiUpdateQueued.store(false, std::memory_order_release);
                if (metadataUpdated) {
                    emit metadataChanged();
                }
                if (errorUpdated) {
                    emit errorStringChanged();
                }
                emit telemetryChanged();
                update();
            },
            Qt::QueuedConnection);
    } else if (metadataUpdated || errorUpdated) {
        QMetaObject::invokeMethod(
            this,
            [this, metadataUpdated, errorUpdated]() {
                if (metadataUpdated) {
                    emit metadataChanged();
                }
                if (errorUpdated) {
                    emit errorStringChanged();
                }
                emit telemetryChanged();
            },
            Qt::QueuedConnection);
    }
}

void GifWallpaperItem::workerLoop()
{
    StreamingGifDecoder decoder;
    using Clock = std::chrono::steady_clock;

    bool haveNextWake = false;
    Clock::time_point nextWakeTime = Clock::now();
    bool currentlyPurged = true;

    while (true) {
        bool stop = false;
        bool reload = false;
        bool fullSnap = false;
        bool bgChanged = false;
        bool paused = false;
        bool suspended = false;
        qreal speed = 1.0;
        int maxFps = 30;
        QString filePath;
        QColor bgColor;

        {
            std::unique_lock<std::mutex> lock(m_ctrlMutex);

            auto hasImmediateWork = [&]() {
                return m_stopWorker
                    || m_reloadRequested
                    || m_fullSnapshotRequested
                    || m_bgColorDirty
                    || (m_ctrlSuspended && !currentlyPurged);
            };

            if (!hasImmediateWork()) {
                const bool shouldSleepIndefinitely =
                    m_ctrlSuspended
                    || m_ctrlPaused
                    || !decoder.isOpen()
                    || decoder.isStatic()
                    || !haveNextWake;

                if (shouldSleepIndefinitely) {
                    m_ctrlCv.wait(lock, [&]() {
                        return hasImmediateWork()
                            || (!m_ctrlSuspended && !m_ctrlPaused && decoder.isOpen() && !decoder.isStatic());
                    });
                    // Reset pacing clock after waking from pause/sleep so we don't burst frames
                    nextWakeTime = Clock::now();
                } else {
                    m_ctrlCv.wait_until(lock, nextWakeTime, [&]() {
                        return hasImmediateWork() || m_ctrlPaused || m_ctrlSuspended;
                    });
                }
            }

            stop = m_stopWorker;
            reload = m_reloadRequested;
            fullSnap = m_fullSnapshotRequested;
            bgChanged = m_bgColorDirty;
            paused = m_ctrlPaused;
            suspended = m_ctrlSuspended;
            speed = m_ctrlSpeed;
            maxFps = m_ctrlMaxFps;
            filePath = m_ctrlFilePath;
            bgColor = m_ctrlBgColor;

            m_reloadRequested = false;
            m_fullSnapshotRequested = false;
            m_bgColorDirty = false;
        }

        if (stop) {
            decoder.purgeMemory();
            break;
        }

        // Handle suspend -> release 100% of decoder RAM immediately
        if (suspended) {
            if (!currentlyPurged) {
                decoder.purgeMemory();
                currentlyPurged = true;
                haveNextWake = false;
                m_loaded.store(false, std::memory_order_relaxed);
                m_ramBytes.store(0, std::memory_order_relaxed);
                notifyGuiUpdate(true, false);
            }
            continue;
        }

        // Handle background color update
        if (bgChanged && decoder.isOpen()) {
            decoder.setBackgroundColor(bgColor);
            if (decoder.isStatic()) {
                reload = true;
            }
        }

        // Handle open / reload
        if (reload || (currentlyPurged && !filePath.isEmpty())) {
            QString err;
            if (filePath.isEmpty()) {
                decoder.purgeMemory();
                currentlyPurged = true;
                haveNextWake = false;
                m_loaded.store(false, std::memory_order_relaxed);
                m_gifWidth.store(0, std::memory_order_relaxed);
                m_gifHeight.store(0, std::memory_order_relaxed);
                m_isStatic.store(false, std::memory_order_relaxed);
                m_ramBytes.store(0, std::memory_order_relaxed);
                {
                    std::lock_guard<std::mutex> lock(m_ctrlMutex);
                    m_errorString.clear();
                }
                notifyGuiUpdate(true, true);
                continue;
            }

            if (!decoder.open(filePath, bgColor, &err)) {
                currentlyPurged = true;
                haveNextWake = false;
                m_loaded.store(false, std::memory_order_relaxed);
                m_ramBytes.store(0, std::memory_order_relaxed);
                {
                    std::lock_guard<std::mutex> lock(m_ctrlMutex);
                    m_errorString = err;
                }
                notifyGuiUpdate(true, true);
                continue;
            }

            currentlyPurged = false;
            m_gifWidth.store(decoder.width(), std::memory_order_relaxed);
            m_gifHeight.store(decoder.height(), std::memory_order_relaxed);
            m_isStatic.store(false, std::memory_order_relaxed);
            m_loaded.store(true, std::memory_order_relaxed);
            {
                std::lock_guard<std::mutex> lock(m_ctrlMutex);
                m_errorString.clear();
            }

            // Decode frame 0 immediately even if paused so the user sees the wallpaper
            const DecodedFrameInfo first = decoder.decodeNextFrame();
            if (!first.valid) {
                decoder.purgeMemory();
                currentlyPurged = true;
                m_loaded.store(false, std::memory_order_relaxed);
                m_ramBytes.store(0, std::memory_order_relaxed);
                {
                    std::lock_guard<std::mutex> lock(m_ctrlMutex);
                    m_errorString = QStringLiteral("Failed to decode first GIF frame.");
                }
                notifyGuiUpdate(true, true);
                continue;
            }

            {
                std::lock_guard<std::mutex> flock(m_frameMutex);
                m_pendingPatch = decoder.canvas().copy();
                m_pendingDestTopLeft = QPoint(0, 0);
                m_pendingFullSize = decoder.canvas().size();
                m_pendingDirtyUnion = QRect(QPoint(0, 0), m_pendingFullSize);
                m_pendingFullFrame = true;
                m_hasPendingUpload = true;
            }

            m_frameIndex.store(first.frameIndex, std::memory_order_relaxed);
            m_ramBytes.store(decoder.estimatedRamBytes(), std::memory_order_relaxed);

            int delayMs = static_cast<int>(std::lround(first.delayMs / std::max(speed, 0.1)));
            if (maxFps > 0) {
                delayMs = std::max(delayMs, 1000 / maxFps);
            }
            delayMs = std::clamp(delayMs, 16, 60000);
            nextWakeTime = Clock::now() + std::chrono::milliseconds(delayMs);
            haveNextWake = true;

            notifyGuiUpdate(true, true);
            continue;
        }

        // Handle scene-graph recovery full snapshot request
        if (fullSnap && decoder.isOpen() && !decoder.canvas().isNull()) {
            {
                std::lock_guard<std::mutex> flock(m_frameMutex);
                m_pendingPatch = decoder.canvas().copy();
                m_pendingDestTopLeft = QPoint(0, 0);
                m_pendingFullSize = decoder.canvas().size();
                m_pendingDirtyUnion = QRect(QPoint(0, 0), m_pendingFullSize);
                m_pendingFullFrame = true;
                m_hasPendingUpload = true;
            }
            notifyGuiUpdate(false, false);
            continue;
        }

        if (paused || !decoder.isOpen() || decoder.isStatic()) {
            continue;
        }

        if (haveNextWake && Clock::now() < nextWakeTime) {
            continue;
        }

        // Decode next frame on worker thread (zero GUI thread blocking!)
        const DecodedFrameInfo frame = decoder.decodeNextFrame();
        if (!frame.valid) {
            haveNextWake = false;
            continue;
        }

        if (frame.isStatic) {
            m_isStatic.store(true, std::memory_order_relaxed);
            haveNextWake = false;
            notifyGuiUpdate(true, false);
            continue;
        }

        const QSize fullSize = decoder.canvas().size();
        const QRect fullBounds(QPoint(0, 0), fullSize);
        const QRect frameDirty = frame.dirtyRect.intersected(fullBounds);

        if (!frameDirty.isEmpty()) {
            std::lock_guard<std::mutex> flock(m_frameMutex);
            const QRect combinedDirty = m_hasPendingUpload
                ? m_pendingDirtyUnion.united(frameDirty).intersected(fullBounds)
                : frameDirty;

            const bool isFull = m_pendingFullFrame || (combinedDirty == fullBounds);
            if (isFull) {
                m_pendingPatch = decoder.canvas().copy();
                m_pendingDestTopLeft = QPoint(0, 0);
                m_pendingDirtyUnion = fullBounds;
                m_pendingFullFrame = true;
            } else {
                m_pendingPatch = decoder.canvas().copy(combinedDirty);
                m_pendingDestTopLeft = combinedDirty.topLeft();
                m_pendingDirtyUnion = combinedDirty;
                m_pendingFullFrame = false;
            }
            m_pendingFullSize = fullSize;
            m_hasPendingUpload = true;
        }

        m_frameIndex.store(frame.frameIndex, std::memory_order_relaxed);
        m_ramBytes.store(decoder.estimatedRamBytes(), std::memory_order_relaxed);

        int delayMs = static_cast<int>(std::lround(frame.delayMs / std::max(speed, 0.1)));
        if (maxFps > 0) {
            delayMs = std::max(delayMs, 1000 / maxFps);
        }
        delayMs = std::clamp(delayMs, 16, 60000);

        // Drift-free pacing without frame-burst catch-up on heavy stalls
        const auto now = Clock::now();
        const auto target = nextWakeTime + std::chrono::milliseconds(delayMs);
        nextWakeTime = (target < now - std::chrono::milliseconds(delayMs))
            ? (now + std::chrono::milliseconds(delayMs))
            : target;
        haveNextWake = true;

        notifyGuiUpdate(false, false);
    }
}

QSGNode *GifWallpaperItem::updatePaintNode(QSGNode *oldNode, UpdatePaintNodeData *)
{
    auto *rootNode = static_cast<GifRootNode *>(oldNode);
    if (!rootNode) {
        rootNode = new GifRootNode();
    }

    const qreal itemW = width();
    const qreal itemH = height();
    const QRectF itemRect(0.0, 0.0, itemW, itemH);

    rootNode->bgNode->setColor(m_backgroundColor);

    // Suspended (Lock Screen / Fullscreen Game Mode VRAM purge) or empty source:
    // Destroy texture node immediately -> 0 bytes VRAM!
    if (m_suspended || m_source.isEmpty()) {
        rootNode->releaseTextureNode();
        rootNode->bgNode->setRect(itemRect);
        if (m_vramBytes.exchange(0, std::memory_order_relaxed) != 0) {
            QMetaObject::invokeMethod(this, &GifWallpaperItem::telemetryChanged, Qt::QueuedConnection);
        }
        return rootNode;
    }

    // Grab any pending decoded patch from worker thread (lock held ~1 us)
    QImage patch;
    QPoint destTopLeft;
    QSize fullSize;
    bool fullFrame = false;
    bool hasUpload = false;

    {
        std::lock_guard<std::mutex> flock(m_frameMutex);
        if (m_hasPendingUpload) {
            patch = std::move(m_pendingPatch);
            destTopLeft = m_pendingDestTopLeft;
            fullSize = m_pendingFullSize;
            fullFrame = m_pendingFullFrame;
            m_pendingDirtyUnion = QRect();
            m_pendingFullFrame = false;
            m_hasPendingUpload = false;
            hasUpload = !patch.isNull() && !fullSize.isEmpty();
        }
    }

#ifdef USE_QRHI_PARTIAL_UPLOAD
    if (hasUpload) {
        const bool needNewTex = !rootNode->texNode
            || !rootNode->streamingTexture
            || rootNode->currentTextureSize != fullSize;

        if (needNewTex) {
            if (!fullFrame) {
                // Texture doesn't exist yet but we only have a partial patch;
                // request an immediate full canvas snapshot from the worker.
                {
                    std::lock_guard<std::mutex> lock(m_ctrlMutex);
                    m_fullSnapshotRequested = true;
                }
                m_ctrlCv.notify_all();
            } else {
                rootNode->releaseTextureNode();
                auto *tex = new StreamingGifTexture(fullSize);
                tex->queueUpload(patch, QPoint(0, 0), fullSize, true);

                auto *texNode = new QSGSimpleTextureNode();
                texNode->setOwnsTexture(true);
                texNode->setTexture(tex);
                rootNode->appendChildNode(texNode);
                rootNode->texNode = texNode;
                rootNode->streamingTexture = tex;
                rootNode->currentTextureSize = fullSize;
            }
        } else {
            rootNode->streamingTexture->queueUpload(patch, destTopLeft, fullSize, fullFrame);
            rootNode->texNode->markDirty(QSGNode::DirtyMaterial);
        }
    }
#else
    if (hasUpload && window()) {
        // Fallback path when built without QtGui RHI private headers
        if (fullFrame) {
            QSGTexture *tex = window()->createTextureFromImage(
                patch, QQuickWindow::TextureIsOpaque);
            if (tex) {
                if (!rootNode->texNode) {
                    auto *texNode = new QSGSimpleTextureNode();
                    texNode->setOwnsTexture(true);
                    rootNode->appendChildNode(texNode);
                    rootNode->texNode = texNode;
                }
                rootNode->texNode->setTexture(tex);
                rootNode->currentTextureSize = fullSize;
            }
        } else {
            std::lock_guard<std::mutex> lock(m_ctrlMutex);
            m_fullSnapshotRequested = true;
            m_ctrlCv.notify_all();
        }
    }
#endif

    if (!rootNode->texNode || rootNode->currentTextureSize.isEmpty() || itemW <= 0.0 || itemH <= 0.0) {
        rootNode->bgNode->setRect(itemRect);
        return rootNode;
    }

    // Configure GPU filtering & wrap mode
    const QSGTexture::Filtering filter = m_smoothScaling ? QSGTexture::Linear : QSGTexture::Nearest;
    rootNode->texNode->setFiltering(filter);
    if (QSGTexture *tex = rootNode->texNode->texture()) {
        tex->setFiltering(filter);
        const QSGTexture::WrapMode wrap =
            (m_fillMode == Tile) ? QSGTexture::Repeat : QSGTexture::ClampToEdge;
        tex->setHorizontalWrapMode(wrap);
        tex->setVerticalWrapMode(wrap);
    }

    const qreal tw = static_cast<qreal>(rootNode->currentTextureSize.width());
    const qreal th = static_cast<qreal>(rootNode->currentTextureSize.height());

    QRectF dstRect = itemRect;
    QRectF srcRect(0.0, 0.0, tw, th);
    bool coversEntireItem = true;

    switch (m_fillMode) {
    case PreserveAspectCrop: {
        const qreal scale = std::max(itemW / tw, itemH / th);
        const qreal visW = itemW / scale;
        const qreal visH = itemH / scale;
        srcRect = QRectF((tw - visW) * 0.5, (th - visH) * 0.5, visW, visH);
        dstRect = itemRect;
        coversEntireItem = true;
        break;
    }
    case PreserveAspectFit: {
        const qreal scale = std::min(itemW / tw, itemH / th);
        const qreal dstW = tw * scale;
        const qreal dstH = th * scale;
        dstRect = QRectF((itemW - dstW) * 0.5, (itemH - dstH) * 0.5, dstW, dstH);
        srcRect = QRectF(0.0, 0.0, tw, th);
        coversEntireItem = (dstW >= itemW - 0.5 && dstH >= itemH - 0.5);
        break;
    }
    case Stretch: {
        dstRect = itemRect;
        srcRect = QRectF(0.0, 0.0, tw, th);
        coversEntireItem = true;
        break;
    }
    case Pad: {
        const qreal visW = std::min(itemW, tw);
        const qreal visH = std::min(itemH, th);
        dstRect = QRectF((itemW - visW) * 0.5, (itemH - visH) * 0.5, visW, visH);
        srcRect = QRectF((tw - visW) * 0.5, (th - visH) * 0.5, visW, visH);
        coversEntireItem = (visW >= itemW - 0.5 && visH >= itemH - 0.5);
        break;
    }
    case Tile: {
        dstRect = itemRect;
        srcRect = QRectF(0.0, 0.0, itemW, itemH);
        coversEntireItem = true;
        break;
    }
    }

    rootNode->texNode->setRect(dstRect);
    rootNode->texNode->setSourceRect(srcRect);

    // Zero GPU overdraw: hide solid background quad when opaque GIF covers 100% of screen
    rootNode->bgNode->setRect(coversEntireItem ? QRectF(0, 0, 0, 0) : itemRect);

    const qint64 vram = static_cast<qint64>(rootNode->currentTextureSize.width())
        * static_cast<qint64>(rootNode->currentTextureSize.height()) * 4;
    if (m_vramBytes.exchange(vram, std::memory_order_relaxed) != vram) {
        QMetaObject::invokeMethod(this, &GifWallpaperItem::telemetryChanged, Qt::QueuedConnection);
    }

    return rootNode;
}

} // namespace kdeanimatedgifwp
