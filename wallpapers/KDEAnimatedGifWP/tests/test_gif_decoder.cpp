#include "gif_decoder.h"

#include <gif_lib.h>

#include <QColor>
#include <QDir>
#include <QFile>
#include <QImage>
#include <QRect>
#include <QTemporaryDir>

#include <cassert>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <vector>

using kdeanimatedgifwp::DecodedFrameInfo;
using kdeanimatedgifwp::StreamingGifDecoder;

namespace {

bool writeTestAnimatedGif(const QString &path)
{
    int err = 0;
    const QByteArray encoded = QFile::encodeName(path);
    GifFileType *gif = EGifOpenFileName(encoded.constData(), false, &err);
    if (!gif) {
        return false;
    }

    EGifSetGifVersion(gif, true); // GIF89a

    // 4-color global palette: 0=Black, 1=Red, 2=Green, 3=Blue
    GifColorType colors[4] = {
        {0, 0, 0},
        {255, 0, 0},
        {0, 255, 0},
        {0, 0, 255}
    };
    ColorMapObject *cmap = GifMakeMapObject(4, colors);
    assert(cmap != nullptr);

    const int W = 16;
    const int H = 16;
    if (EGifPutScreenDesc(gif, W, H, 8, 0, cmap) == GIF_ERROR) {
        GifFreeMapObject(cmap);
        EGifCloseFile(gif, &err);
        return false;
    }

    auto putGce = [&](uint8_t disposal, uint16_t delayCs, int transparentIdx) {
        uint8_t ext[4];
        ext[0] = static_cast<uint8_t>((disposal << 2) | (transparentIdx >= 0 ? 1 : 0));
        ext[1] = static_cast<uint8_t>(delayCs & 0xFF);
        ext[2] = static_cast<uint8_t>((delayCs >> 8) & 0xFF);
        ext[3] = static_cast<uint8_t>(transparentIdx >= 0 ? transparentIdx : 0);
        assert(EGifPutExtension(gif, GRAPHICS_EXT_FUNC_CODE, 4, ext) == GIF_OK);
    };

    // Frame 0: Full 16x16 Red, DisposeDoNot (1), delay 50ms
    putGce(1, 5, -1);
    assert(EGifPutImageDesc(gif, 0, 0, W, H, false, nullptr) == GIF_OK);
    std::vector<GifByteType> line(W, 1);
    for (int y = 0; y < H; ++y) {
        assert(EGifPutLine(gif, line.data(), W) == GIF_OK);
    }

    // Frame 1: Sub-rect (4, 4, 4, 4) Green with index 0 transparent, DisposePrevious (3), delay 60ms
    putGce(3, 6, 0);
    assert(EGifPutImageDesc(gif, 4, 4, 4, 4, false, nullptr) == GIF_OK);
    GifByteType sub1[4] = {2, 0, 2, 2}; // pixel (5, y) transparent -> should remain Red!
    for (int y = 0; y < 4; ++y) {
        assert(EGifPutLine(gif, sub1, 4) == GIF_OK);
    }

    // Frame 2: Sub-rect (10, 10, 4, 4) Blue, DisposeBackground (2), delay 80ms
    // Because Frame 1 had DisposePrevious, (4,4,4,4) MUST revert to Red and dirtyRect MUST cover union((4,4,4,4), (10,10,4,4))!
    putGce(2, 8, -1);
    assert(EGifPutImageDesc(gif, 10, 10, 4, 4, false, nullptr) == GIF_OK);
    GifByteType sub2[4] = {3, 3, 3, 3};
    for (int y = 0; y < 4; ++y) {
        assert(EGifPutLine(gif, sub2, 4) == GIF_OK);
    }

    // Frame 3: Sub-rect (0, 0, 2, 2) Green, DisposeDoNot (1), delay 40ms
    // Because Frame 2 had DisposeBackground, (10,10,4,4) MUST revert to background color!
    putGce(1, 4, -1);
    assert(EGifPutImageDesc(gif, 0, 0, 2, 2, false, nullptr) == GIF_OK);
    GifByteType sub3[2] = {2, 2};
    for (int y = 0; y < 2; ++y) {
        assert(EGifPutLine(gif, sub3, 2) == GIF_OK);
    }

    GifFreeMapObject(cmap);
    return EGifCloseFile(gif, &err) == GIF_OK;
}

bool writeTestStaticGif(const QString &path)
{
    int err = 0;
    const QByteArray encoded = QFile::encodeName(path);
    GifFileType *gif = EGifOpenFileName(encoded.constData(), false, &err);
    if (!gif) {
        return false;
    }
    GifColorType colors[2] = {{10, 20, 30}, {200, 150, 100}};
    ColorMapObject *cmap = GifMakeMapObject(2, colors);
    assert(EGifPutScreenDesc(gif, 8, 8, 8, 0, cmap) == GIF_OK);
    assert(EGifPutImageDesc(gif, 0, 0, 8, 8, false, nullptr) == GIF_OK);
    GifByteType row[8] = {1, 1, 1, 1, 1, 1, 1, 1};
    for (int y = 0; y < 8; ++y) {
        assert(EGifPutLine(gif, row, 8) == GIF_OK);
    }
    GifFreeMapObject(cmap);
    return EGifCloseFile(gif, &err) == GIF_OK;
}

} // namespace

int main()
{
    QTemporaryDir tmp;
    assert(tmp.isValid());

    const QString animPath = tmp.filePath(QStringLiteral("anim_test.gif"));
    const QString staticPath = tmp.filePath(QStringLiteral("static_test.gif"));
    assert(writeTestAnimatedGif(animPath));
    assert(writeTestStaticGif(staticPath));

    const QColor bg(12, 34, 56);
    StreamingGifDecoder dec;
    QString err;
    assert(dec.open(animPath, bg, &err));
    assert(dec.width() == 16 && dec.height() == 16);
    assert(dec.estimatedRamBytes() > 0);

    // Frame 0: all Red
    DecodedFrameInfo f0 = dec.decodeNextFrame();
    assert(f0.valid && f0.frameIndex == 0 && f0.delayMs == 50);
    assert(f0.dirtyRect == QRect(0, 0, 16, 16));
    assert(dec.canvas().pixelColor(0, 0) == QColor(255, 0, 0, 255));
    assert(dec.canvas().pixelColor(5, 5) == QColor(255, 0, 0, 255));

    // Frame 1: partial rect (4,4,4,4), Green with transparent col x=5
    DecodedFrameInfo f1 = dec.decodeNextFrame();
    assert(f1.valid && f1.frameIndex == 1 && f1.delayMs == 60);
    assert(f1.dirtyRect == QRect(4, 4, 4, 4));
    assert(dec.canvas().pixelColor(4, 4) == QColor(0, 255, 0, 255));
    assert(dec.canvas().pixelColor(5, 4) == QColor(255, 0, 0, 255)); // transparent preserved Red!
    assert(dec.canvas().pixelColor(0, 0) == QColor(255, 0, 0, 255));

    // Frame 2: DisposePrevious restored (4,4,4,4) to Red, painted (10,10,4,4) Blue
    DecodedFrameInfo f2 = dec.decodeNextFrame();
    assert(f2.valid && f2.frameIndex == 2 && f2.delayMs == 80);
    assert(f2.dirtyRect == QRect(4, 4, 10, 10)); // union of (4,4,4,4) and (10,10,4,4)
    assert(dec.canvas().pixelColor(4, 4) == QColor(255, 0, 0, 255));
    assert(dec.canvas().pixelColor(11, 11) == QColor(0, 0, 255, 255));

    // Frame 3: DisposeBackground cleared (10,10,4,4) to bg(12,34,56), painted (0,0,2,2) Green
    DecodedFrameInfo f3 = dec.decodeNextFrame();
    assert(f3.valid && f3.frameIndex == 3 && f3.delayMs == 40);
    assert(f3.dirtyRect == QRect(0, 0, 14, 14)); // union of (10,10,4,4) and (0,0,2,2)
    assert(dec.canvas().pixelColor(11, 11) == QColor(12, 34, 56, 255));
    assert(dec.canvas().pixelColor(0, 0) == QColor(0, 255, 0, 255));

    // Loop rewind back to Frame 0
    DecodedFrameInfo fLoop = dec.decodeNextFrame();
    assert(fLoop.valid && fLoop.frameIndex == 0 && fLoop.delayMs == 50);
    assert(dec.canvas().pixelColor(11, 11) == QColor(255, 0, 0, 255));

    // Full RAM purge check (Lock screen / Game Mode)
    dec.purgeMemory();
    assert(!dec.isOpen());
    assert(dec.estimatedRamBytes() == 0);

    // Static single-frame GIF detection check
    assert(dec.open(staticPath, bg, &err));
    DecodedFrameInfo s0 = dec.decodeNextFrame();
    assert(s0.valid && !s0.isStatic);
    assert(dec.canvas().pixelColor(3, 3) == QColor(200, 150, 100, 255));
    DecodedFrameInfo s1 = dec.decodeNextFrame();
    assert(s1.valid && s1.isStatic && s1.eofReached);

    std::cout << "[PASS] All StreamingGifDecoder tests passed (disposal 1/2/3, transparency, dirtyRect, rewind, purgeMemory, static detection)!" << std::endl;
    return 0;
}
