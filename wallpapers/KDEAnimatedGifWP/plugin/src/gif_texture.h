#pragma once

#include <QImage>
#include <QPoint>
#include <QSGTexture>
#include <QSize>

#include <memory>

#ifdef USE_QRHI_PARTIAL_UPLOAD
#include <rhi/qrhi.h>
#endif

namespace kdeanimatedgifwp {

#ifdef USE_QRHI_PARTIAL_UPLOAD

/**
 * Persistent single-allocation GPU texture for animated GIF playback.
 *
 * - Allocates exactly ONE QRhiTexture (RGBA8) in VRAM (W * H * 4 bytes).
 * - Never reallocates VRAM between frames.
 * - Uploads only the dirty sub-rectangle (changed pixels) on each frame via
 *   QRhiResourceUpdateBatch::uploadTexture().
 * - Reports hasAlphaChannel() == false so Qt Scene Graph uses an opaque
 *   material with zero GPU alpha-blending overhead.
 * - Destroying this object immediately destroys the QRhiTexture, freeing 100%
 *   of its VRAM on lock screen or fullscreen game mode.
 */
class StreamingGifTexture final : public QSGTexture {
    Q_OBJECT

public:
    explicit StreamingGifTexture(const QSize &size);
    ~StreamingGifTexture() override;

    qint64 comparisonKey() const override;
    QRhiTexture *rhiTexture() const override;
    QSize textureSize() const override;
    bool hasAlphaChannel() const override;
    bool hasMipmaps() const override;
    void commitTextureOperations(QRhi *rhi, QRhiResourceUpdateBatch *resourceUpdates) override;

    void queueUpload(const QImage &patch, const QPoint &destTopLeft, const QSize &fullSize, bool fullFrame);
    bool isAllocated() const { return m_rhiTexture != nullptr; }
    qint64 vramBytes() const;

private:
    QSize m_size;
    std::unique_ptr<QRhiTexture> m_rhiTexture;
    QImage m_pendingPatch;
    QPoint m_pendingDestTopLeft;
    bool m_pendingFullFrame = false;
};

#endif // USE_QRHI_PARTIAL_UPLOAD

} // namespace kdeanimatedgifwp
