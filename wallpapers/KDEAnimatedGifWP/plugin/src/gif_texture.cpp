#include "gif_texture.h"

#ifdef USE_QRHI_PARTIAL_UPLOAD

namespace kdeanimatedgifwp {

StreamingGifTexture::StreamingGifTexture(const QSize &size)
    : m_size(size)
{
    setFiltering(QSGTexture::Linear);
    setMipmapFiltering(QSGTexture::None);
    setHorizontalWrapMode(QSGTexture::ClampToEdge);
    setVerticalWrapMode(QSGTexture::ClampToEdge);
}

StreamingGifTexture::~StreamingGifTexture()
{
    m_rhiTexture.reset();
}

qint64 StreamingGifTexture::comparisonKey() const
{
    if (m_rhiTexture) {
        return reinterpret_cast<qint64>(m_rhiTexture.get());
    }
    return reinterpret_cast<qint64>(this);
}

QRhiTexture *StreamingGifTexture::rhiTexture() const
{
    return m_rhiTexture.get();
}

QSize StreamingGifTexture::textureSize() const
{
    return m_size;
}

bool StreamingGifTexture::hasAlphaChannel() const
{
    // Decoder composites transparent GIF pixels onto backgroundColor with A=255,
    // allowing QSGOpaqueTextureMaterial (zero GPU blending overhead).
    return false;
}

bool StreamingGifTexture::hasMipmaps() const
{
    return false;
}

void StreamingGifTexture::queueUpload(const QImage &patch,
                                      const QPoint &destTopLeft,
                                      const QSize &fullSize,
                                      bool fullFrame)
{
    m_size = fullSize;
    m_pendingPatch = patch;
    m_pendingDestTopLeft = destTopLeft;
    m_pendingFullFrame = fullFrame;
}

void StreamingGifTexture::commitTextureOperations(QRhi *rhi, QRhiResourceUpdateBatch *resourceUpdates)
{
    if (!rhi || !resourceUpdates || m_size.isEmpty()) {
        return;
    }

    bool recreated = false;
    if (!m_rhiTexture || m_rhiTexture->pixelSize() != m_size) {
        m_rhiTexture.reset(rhi->newTexture(QRhiTexture::RGBA8, m_size, 1, {}));
        if (!m_rhiTexture || !m_rhiTexture->create()) {
            m_rhiTexture.reset();
            return;
        }
        recreated = true;
    }

    if (m_pendingPatch.isNull()) {
        return;
    }

    QImage uploadImg = (m_pendingPatch.format() == QImage::Format_RGBA8888)
        ? m_pendingPatch
        : m_pendingPatch.convertToFormat(QImage::Format_RGBA8888);

    if (m_pendingFullFrame || recreated
        || (m_pendingDestTopLeft.isNull() && uploadImg.size() == m_size)) {
        if (uploadImg.size() == m_size) {
            resourceUpdates->uploadTexture(m_rhiTexture.get(), uploadImg);
        } else {
            QRhiTextureSubresourceUploadDescription sub(uploadImg);
            sub.setSourceTopLeft(QPoint(0, 0));
            sub.setSourceSize(uploadImg.size());
            sub.setDestinationTopLeft(m_pendingDestTopLeft);
            resourceUpdates->uploadTexture(
                m_rhiTexture.get(),
                QRhiTextureUploadDescription({0, 0, sub}));
        }
    } else {
        QRhiTextureSubresourceUploadDescription sub(uploadImg);
        sub.setSourceTopLeft(QPoint(0, 0));
        sub.setSourceSize(uploadImg.size());
        sub.setDestinationTopLeft(m_pendingDestTopLeft);
        resourceUpdates->uploadTexture(
            m_rhiTexture.get(),
            QRhiTextureUploadDescription({0, 0, sub}));
    }

    m_pendingPatch = QImage();
    m_pendingFullFrame = false;
}

qint64 StreamingGifTexture::vramBytes() const
{
    if (!m_rhiTexture) {
        return 0;
    }
    return static_cast<qint64>(m_size.width()) * static_cast<qint64>(m_size.height()) * 4;
}

} // namespace kdeanimatedgifwp

#endif // USE_QRHI_PARTIAL_UPLOAD
