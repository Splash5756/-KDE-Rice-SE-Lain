#pragma once

#include <QColor>
#include <QImage>
#include <QRect>
#include <QString>

#include <cstdint>
#include <cstdio>
#include <vector>

struct GifFileType;

namespace kdeanimatedgifwp {

struct DecodedFrameInfo {
    bool valid = false;
    bool eofReached = false;
    bool isStatic = false;
    int delayMs = 100;
    int frameIndex = 0;
    QRect dirtyRect;
};

/**
 * Low-memory streaming GIF87a/GIF89a decoder backed by libgif.
 *
 * Key optimizations:
 *  - Never calls DGifSlurp(): decodes strictly one frame at a time from a 64 KB
 *    buffered FILE stream (kernel page cache handles file caching cleanly).
 *  - Maintains a single RGBA8888 canvas (W * H * 4 bytes) with opaque alpha
 *    composited over backgroundColor so GPU rendering skips alpha blending.
 *  - Builds a 256-entry L1-cache-resident RGBA LUT per frame for fast inner loops.
 *  - Tracks exact dirty rectangles (union of previous disposal + current frame)
 *    for minimal partial GPU texture uploads.
 *  - Supports full memory purge (canvas + scratch + libgif + glibc malloc_trim).
 */
class StreamingGifDecoder {
public:
    StreamingGifDecoder();
    ~StreamingGifDecoder();

    StreamingGifDecoder(const StreamingGifDecoder &) = delete;
    StreamingGifDecoder &operator=(const StreamingGifDecoder &) = delete;

    bool open(const QString &filePath, const QColor &bgColor, QString *errorOut = nullptr);
    void setBackgroundColor(const QColor &bgColor);

    /**
     * Decodes the next animation frame onto the internal RGBA8888 canvas.
     * Automatically loops back to frame 0 when reaching the end of multi-frame GIFs.
     */
    DecodedFrameInfo decodeNextFrame();

    /**
     * Releases all pixel buffers, libgif structures, and file descriptors.
     * Keeps filePath and backgroundColor so reopen() can seamlessly resume.
     */
    void purgeMemory();

    bool isOpen() const { return m_gif != nullptr; }
    bool isStatic() const { return m_isStatic; }
    int width() const { return m_width; }
    int height() const { return m_height; }
    int currentFrameIndex() const { return m_frameIndex; }
    const QImage &canvas() const { return m_canvas; }
    const QString &filePath() const { return m_filePath; }

    qint64 estimatedRamBytes() const;

private:
    enum DisposalMethod : uint8_t {
        DisposeUnspecified = 0,
        DisposeDoNot = 1,
        DisposeBackground = 2,
        DisposePrevious = 3
    };

    bool openStream(QString *errorOut);
    void closeStream();
    bool rewindStream(QString *errorOut);
    void clearCanvas();
    void applyPreviousDisposal(QRect &dirtyRect);
    void savePreviousRect(const QRect &rect);
    static uint32_t packOpaqueRgba(uint8_t r, uint8_t g, uint8_t b);
    static int gifReadCallback(GifFileType *gif, unsigned char *buf, int len);

    QString m_filePath;
    QColor m_bgColor = Qt::black;
    uint32_t m_bgRgba = 0xFF000000u;

    FILE *m_file = nullptr;
    std::vector<char> m_ioBuffer;
    GifFileType *m_gif = nullptr;

    int m_width = 0;
    int m_height = 0;
    int m_frameIndex = -1;
    int m_framesInCurrentPass = 0;
    bool m_isStatic = false;
    bool m_hasBackgroundTransparency = false;

    // Single RGBA8888 canvas buffer
    QImage m_canvas;

    // Scanline scratch buffer (W bytes)
    std::vector<uint8_t> m_scanline;

    // Previous frame disposal tracking
    DisposalMethod m_prevDisposal = DisposeUnspecified;
    QRect m_prevRect;
    std::vector<uint32_t> m_prevBackup;
    QRect m_prevBackupRect;
};

} // namespace kdeanimatedgifwp
