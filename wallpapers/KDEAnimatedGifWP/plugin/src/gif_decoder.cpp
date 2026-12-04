#include "gif_decoder.h"

#include <gif_lib.h>

#include <QFile>

#include <algorithm>
#include <cstring>

#if defined(__GLIBC__)
#include <malloc.h>
#endif

namespace kdeanimatedgifwp {

namespace {

constexpr size_t kIoBufferSize = 64 * 1024;
constexpr int kMaxGifDimension = 8192;

// GIF89a interlace pass offsets and row strides
constexpr int kInterlaceOffset[4] = {0, 4, 2, 1};
constexpr int kInterlaceJump[4] = {8, 8, 4, 2};

} // namespace

StreamingGifDecoder::StreamingGifDecoder() = default;

StreamingGifDecoder::~StreamingGifDecoder()
{
    purgeMemory();
}

uint32_t StreamingGifDecoder::packOpaqueRgba(uint8_t r, uint8_t g, uint8_t b)
{
    // Format_RGBA8888 in memory order: byte0=R, byte1=G, byte2=B, byte3=A(0xFF)
#if Q_BYTE_ORDER == Q_LITTLE_ENDIAN
    return static_cast<uint32_t>(r)
        | (static_cast<uint32_t>(g) << 8)
        | (static_cast<uint32_t>(b) << 16)
        | 0xFF000000u;
#else
    return (static_cast<uint32_t>(r) << 24)
        | (static_cast<uint32_t>(g) << 16)
        | (static_cast<uint32_t>(b) << 8)
        | 0x000000FFu;
#endif
}

int StreamingGifDecoder::gifReadCallback(GifFileType *gif, unsigned char *buf, int len)
{
    if (!gif || !gif->UserData || !buf || len <= 0) {
        return 0;
    }
    auto *self = static_cast<StreamingGifDecoder *>(gif->UserData);
    if (!self->m_file) {
        return 0;
    }
    return static_cast<int>(std::fread(buf, 1, static_cast<size_t>(len), self->m_file));
}

bool StreamingGifDecoder::open(const QString &filePath, const QColor &bgColor, QString *errorOut)
{
    purgeMemory();

    m_filePath = filePath;
    m_bgColor = bgColor;
    m_bgRgba = packOpaqueRgba(
        static_cast<uint8_t>(bgColor.red()),
        static_cast<uint8_t>(bgColor.green()),
        static_cast<uint8_t>(bgColor.blue()));

    if (m_filePath.isEmpty()) {
        if (errorOut) {
            *errorOut = QStringLiteral("GIF file path is empty.");
        }
        return false;
    }

    if (!openStream(errorOut)) {
        purgeMemory();
        return false;
    }

    if (m_width <= 0 || m_height <= 0 || m_width > kMaxGifDimension || m_height > kMaxGifDimension) {
        if (errorOut) {
            *errorOut = QStringLiteral("Invalid GIF dimensions: %1x%2").arg(m_width).arg(m_height);
        }
        purgeMemory();
        return false;
    }

    m_canvas = QImage(m_width, m_height, QImage::Format_RGBA8888);
    if (m_canvas.isNull()) {
        if (errorOut) {
            *errorOut = QStringLiteral("Failed to allocate RGBA canvas (%1x%2)").arg(m_width).arg(m_height);
        }
        purgeMemory();
        return false;
    }

    m_scanline.resize(static_cast<size_t>(m_width));
    clearCanvas();

    m_frameIndex = -1;
    m_framesInCurrentPass = 0;
    m_isStatic = false;
    m_prevDisposal = DisposeUnspecified;
    m_prevRect = QRect();
    m_prevBackup.clear();
    m_prevBackupRect = QRect();

    return true;
}

void StreamingGifDecoder::setBackgroundColor(const QColor &bgColor)
{
    m_bgColor = bgColor;
    m_bgRgba = packOpaqueRgba(
        static_cast<uint8_t>(bgColor.red()),
        static_cast<uint8_t>(bgColor.green()),
        static_cast<uint8_t>(bgColor.blue()));
}

bool StreamingGifDecoder::openStream(QString *errorOut)
{
    closeStream();

    const QByteArray encoded = QFile::encodeName(m_filePath);
    m_file = std::fopen(encoded.constData(), "rb");
    if (!m_file) {
        if (errorOut) {
            *errorOut = QStringLiteral("Could not open GIF file: %1").arg(m_filePath);
        }
        return false;
    }

    if (m_ioBuffer.size() != kIoBufferSize) {
        m_ioBuffer.resize(kIoBufferSize);
    }
    std::setvbuf(m_file, m_ioBuffer.data(), _IOFBF, m_ioBuffer.size());

    int gifError = D_GIF_SUCCEEDED;
    m_gif = DGifOpen(this, &StreamingGifDecoder::gifReadCallback, &gifError);
    if (!m_gif) {
        if (errorOut) {
            *errorOut = QStringLiteral("libgif failed to parse header: %1")
                            .arg(QString::fromLatin1(GifErrorString(gifError)));
        }
        closeStream();
        return false;
    }

    m_width = m_gif->SWidth;
    m_height = m_gif->SHeight;
    return true;
}

void StreamingGifDecoder::closeStream()
{
    if (m_gif) {
        int err = 0;
        DGifCloseFile(m_gif, &err);
        m_gif = nullptr;
    }
    if (m_file) {
        std::fclose(m_file);
        m_file = nullptr;
    }
}

bool StreamingGifDecoder::rewindStream(QString *errorOut)
{
    if (m_gif) {
        int err = 0;
        DGifCloseFile(m_gif, &err);
        m_gif = nullptr;
    }

    if (!m_file) {
        return openStream(errorOut);
    }

    if (std::fseek(m_file, 0, SEEK_SET) != 0) {
        return openStream(errorOut);
    }

    int gifError = D_GIF_SUCCEEDED;
    m_gif = DGifOpen(this, &StreamingGifDecoder::gifReadCallback, &gifError);
    if (!m_gif) {
        if (errorOut) {
            *errorOut = QStringLiteral("libgif failed on loop rewind: %1")
                            .arg(QString::fromLatin1(GifErrorString(gifError)));
        }
        closeStream();
        return false;
    }
    return true;
}

void StreamingGifDecoder::clearCanvas()
{
    if (m_canvas.isNull()) {
        return;
    }
    const int w = m_canvas.width();
    const int h = m_canvas.height();
    for (int y = 0; y < h; ++y) {
        auto *row = reinterpret_cast<uint32_t *>(m_canvas.scanLine(y));
        std::fill_n(row, w, m_bgRgba);
    }
}

void StreamingGifDecoder::applyPreviousDisposal(QRect &dirtyRect)
{
    if (m_prevRect.isEmpty()) {
        return;
    }

    if (m_prevDisposal == DisposeBackground) {
        const QRect clipped = m_prevRect.intersected(QRect(0, 0, m_width, m_height));
        if (!clipped.isEmpty()) {
            const int x0 = clipped.left();
            const int cw = clipped.width();
            for (int y = clipped.top(); y <= clipped.bottom(); ++y) {
                auto *row = reinterpret_cast<uint32_t *>(m_canvas.scanLine(y)) + x0;
                std::fill_n(row, cw, m_bgRgba);
            }
            dirtyRect = dirtyRect.isEmpty() ? clipped : dirtyRect.united(clipped);
        }
    } else if (m_prevDisposal == DisposePrevious && !m_prevBackupRect.isEmpty()) {
        const int x0 = m_prevBackupRect.left();
        const int cw = m_prevBackupRect.width();
        const int ch = m_prevBackupRect.height();
        if (static_cast<int>(m_prevBackup.size()) >= cw * ch) {
            for (int rowIdx = 0; rowIdx < ch; ++rowIdx) {
                auto *dst = reinterpret_cast<uint32_t *>(
                                m_canvas.scanLine(m_prevBackupRect.top() + rowIdx))
                    + x0;
                std::memcpy(dst, m_prevBackup.data() + static_cast<size_t>(rowIdx) * cw,
                            static_cast<size_t>(cw) * sizeof(uint32_t));
            }
            dirtyRect = dirtyRect.isEmpty() ? m_prevBackupRect : dirtyRect.united(m_prevBackupRect);
        }
    }
}

void StreamingGifDecoder::savePreviousRect(const QRect &rect)
{
    const QRect clipped = rect.intersected(QRect(0, 0, m_width, m_height));
    m_prevBackupRect = clipped;
    if (clipped.isEmpty()) {
        return;
    }

    const int cw = clipped.width();
    const int ch = clipped.height();
    m_prevBackup.resize(static_cast<size_t>(cw) * static_cast<size_t>(ch));
    const int x0 = clipped.left();
    for (int rowIdx = 0; rowIdx < ch; ++rowIdx) {
        const auto *src = reinterpret_cast<const uint32_t *>(
                              m_canvas.constScanLine(clipped.top() + rowIdx))
            + x0;
        std::memcpy(m_prevBackup.data() + static_cast<size_t>(rowIdx) * cw,
                    src,
                    static_cast<size_t>(cw) * sizeof(uint32_t));
    }
}

DecodedFrameInfo StreamingGifDecoder::decodeNextFrame()
{
    DecodedFrameInfo result;
    if (!m_gif || m_canvas.isNull()) {
        return result;
    }

    DisposalMethod frameDisposal = DisposeUnspecified;
    int transparentIndex = -1;
    int delayCs = 10; // default 100ms if no GCE present

    for (int pass = 0; pass < 2; ++pass) {
        GifRecordType recordType = UNDEFINED_RECORD_TYPE;
        while (DGifGetRecordType(m_gif, &recordType) == GIF_OK) {
            if (recordType == EXTENSION_RECORD_TYPE) {
                int extCode = 0;
                GifByteType *extension = nullptr;
                if (DGifGetExtension(m_gif, &extCode, &extension) == GIF_ERROR) {
                    return result;
                }
                if (extCode == GRAPHICS_EXT_FUNC_CODE && extension != nullptr && extension[0] >= 4) {
                    const uint8_t packed = extension[1];
                    frameDisposal = static_cast<DisposalMethod>((packed >> 2) & 0x07);
                    const bool hasTransparent = (packed & 0x01) != 0;
                    delayCs = static_cast<int>(extension[2]) | (static_cast<int>(extension[3]) << 8);
                    transparentIndex = hasTransparent ? static_cast<int>(extension[4]) : -1;
                    if (hasTransparent) {
                        m_hasBackgroundTransparency = true;
                    }
                }
                while (extension != nullptr) {
                    if (DGifGetExtensionNext(m_gif, &extension) == GIF_ERROR) {
                        return result;
                    }
                }
            } else if (recordType == IMAGE_DESC_RECORD_TYPE) {
                if (DGifGetImageDesc(m_gif) == GIF_ERROR) {
                    return result;
                }

                const GifImageDesc &desc = m_gif->Image;
                const QRect canvasBounds(0, 0, m_width, m_height);
                const QRect rawFrameRect(desc.Left, desc.Top, desc.Width, desc.Height);
                const QRect clippedFrameRect = rawFrameRect.intersected(canvasBounds);

                QRect dirtyRect;

                // On first frame of loop, reset canvas cleanly
                if (m_framesInCurrentPass == 0) {
                    clearCanvas();
                    dirtyRect = canvasBounds;
                    m_prevDisposal = DisposeUnspecified;
                    m_prevRect = QRect();
                } else {
                    applyPreviousDisposal(dirtyRect);
                }

                if (frameDisposal == DisposePrevious) {
                    savePreviousRect(clippedFrameRect);
                }

                // Build L1-friendly 256-entry RGBA8888 palette LUT
                alignas(64) uint32_t lut[256];
                std::fill_n(lut, 256, m_bgRgba);
                const ColorMapObject *cmap = desc.ColorMap ? desc.ColorMap : m_gif->SColorMap;
                if (cmap && cmap->Colors) {
                    const int count = std::min(cmap->ColorCount, 256);
                    for (int i = 0; i < count; ++i) {
                        const GifColorType &c = cmap->Colors[i];
                        lut[i] = packOpaqueRgba(c.Red, c.Green, c.Blue);
                    }
                }

                // Ensure scanline buffer is large enough for raw frame width
                if (desc.Width > static_cast<int>(m_scanline.size())) {
                    m_scanline.resize(static_cast<size_t>(desc.Width));
                }

                auto blitLine = [&](int canvasY) {
                    if (DGifGetLine(m_gif, m_scanline.data(), desc.Width) == GIF_ERROR) {
                        return false;
                    }
                    if (canvasY < 0 || canvasY >= m_height || desc.Width <= 0) {
                        return true;
                    }
                    const int srcStart = std::max(0, -desc.Left);
                    const int dstStart = std::max(0, desc.Left);
                    const int copyWidth = std::min(desc.Width - srcStart, m_width - dstStart);
                    if (copyWidth <= 0) {
                        return true;
                    }

                    uint32_t *dst = reinterpret_cast<uint32_t *>(m_canvas.scanLine(canvasY)) + dstStart;
                    const uint8_t *src = m_scanline.data() + srcStart;

                    if (transparentIndex < 0) {
                        for (int x = 0; x < copyWidth; ++x) {
                            dst[x] = lut[src[x]];
                        }
                    } else {
                        const uint8_t tIdx = static_cast<uint8_t>(transparentIndex);
                        for (int x = 0; x < copyWidth; ++x) {
                            const uint8_t idx = src[x];
                            if (idx != tIdx) {
                                dst[x] = lut[idx];
                            }
                        }
                    }
                    return true;
                };

                if (desc.Interlace) {
                    for (int p = 0; p < 4; ++p) {
                        for (int y = kInterlaceOffset[p]; y < desc.Height; y += kInterlaceJump[p]) {
                            if (!blitLine(desc.Top + y)) {
                                return result;
                            }
                        }
                    }
                } else {
                    for (int y = 0; y < desc.Height; ++y) {
                        if (!blitLine(desc.Top + y)) {
                            return result;
                        }
                    }
                }

                if (!clippedFrameRect.isEmpty()) {
                    dirtyRect = dirtyRect.isEmpty() ? clippedFrameRect : dirtyRect.united(clippedFrameRect);
                }

                m_prevDisposal = frameDisposal;
                m_prevRect = clippedFrameRect;
                m_frameIndex = m_framesInCurrentPass;
                ++m_framesInCurrentPass;

                // Standard browser/GIF89a delay normalization
                int delayMs = (delayCs <= 1) ? 100 : (delayCs * 10);

                result.valid = true;
                result.delayMs = delayMs;
                result.frameIndex = m_frameIndex;
                result.dirtyRect = dirtyRect;
                result.isStatic = m_isStatic;
                return result;
            } else if (recordType == TERMINATE_RECORD_TYPE) {
                break;
            }
        }

        // End of stream reached
        if (m_framesInCurrentPass == 0) {
            return result; // Corrupted / empty GIF with zero image frames
        }
        if (m_framesInCurrentPass == 1) {
            // Single-frame static GIF: no need to loop or wake up CPU again!
            m_isStatic = true;
            result.valid = true;
            result.eofReached = true;
            result.isStatic = true;
            result.frameIndex = 0;
            result.delayMs = 0;
            return result;
        }

        // Loop back to frame 0 cleanly
        m_framesInCurrentPass = 0;
        m_prevDisposal = DisposeUnspecified;
        m_prevRect = QRect();
        if (!rewindStream(nullptr)) {
            return result;
        }
    }

    return result;
}

void StreamingGifDecoder::purgeMemory()
{
    closeStream();

    m_canvas = QImage();
    m_scanline.clear();
    m_scanline.shrink_to_fit();
    m_prevBackup.clear();
    m_prevBackup.shrink_to_fit();
    m_ioBuffer.clear();
    m_ioBuffer.shrink_to_fit();

    m_width = 0;
    m_height = 0;
    m_frameIndex = -1;
    m_framesInCurrentPass = 0;
    m_prevDisposal = DisposeUnspecified;
    m_prevRect = QRect();
    m_prevBackupRect = QRect();

#if defined(__GLIBC__)
    malloc_trim(0);
#endif
}

qint64 StreamingGifDecoder::estimatedRamBytes() const
{
    qint64 total = 0;
    if (!m_canvas.isNull()) {
        total += static_cast<qint64>(m_canvas.sizeInBytes());
    }
    total += static_cast<qint64>(m_scanline.capacity());
    total += static_cast<qint64>(m_prevBackup.capacity() * sizeof(uint32_t));
    total += static_cast<qint64>(m_ioBuffer.capacity());
    return total;
}

} // namespace kdeanimatedgifwp
