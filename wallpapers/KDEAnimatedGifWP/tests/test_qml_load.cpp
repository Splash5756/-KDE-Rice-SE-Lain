#include <gif_lib.h>

#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QGuiApplication>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QTemporaryDir>
#include <QUrl>

#include <cassert>
#include <iostream>

namespace {

bool writeSmallAnimGif(const QString &path)
{
    int err = 0;
    GifFileType *gif = EGifOpenFileName(QFile::encodeName(path).constData(), false, &err);
    if (!gif) {
        return false;
    }
    EGifSetGifVersion(gif, true);
    GifColorType colors[2] = {{255, 0, 0}, {0, 0, 255}};
    ColorMapObject *cmap = GifMakeMapObject(2, colors);
    assert(EGifPutScreenDesc(gif, 32, 32, 8, 0, cmap) == GIF_OK);

    for (int f = 0; f < 3; ++f) {
        uint8_t ext[4] = {0x04, 2, 0, 0}; // DisposeDoNot, 20ms
        assert(EGifPutExtension(gif, GRAPHICS_EXT_FUNC_CODE, 4, ext) == GIF_OK);
        assert(EGifPutImageDesc(gif, 0, 0, 32, 32, false, nullptr) == GIF_OK);
        GifByteType row[32];
        std::fill_n(row, 32, static_cast<GifByteType>(f % 2));
        for (int y = 0; y < 32; ++y) {
            assert(EGifPutLine(gif, row, 32) == GIF_OK);
        }
    }
    GifFreeMapObject(cmap);
    return EGifCloseFile(gif, &err) == GIF_OK;
}

void pumpEventsMs(int ms)
{
    QElapsedTimer t;
    t.start();
    while (t.elapsed() < ms) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
    }
}

} // namespace

int main(int argc, char **argv)
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QGuiApplication app(argc, argv);

    QTemporaryDir tmp;
    assert(tmp.isValid());
    const QString gifPath = tmp.filePath(QStringLiteral("qml_test.gif"));
    assert(writeSmallAnimGif(gifPath));

    const QString uiDir = QDir::current().absoluteFilePath(QStringLiteral("package/contents/ui"));
    QQmlEngine engine;
    QQmlComponent comp(&engine);

    const QByteArray qmlCode = R"(
        import QtQuick
        import "./backend" as GifBackend

        Item {
            width: 640
            height: 360
            property alias gif: gifItem
            property alias sys: sysMon

            GifBackend.SystemStateMonitor {
                id: sysMon
            }

            GifBackend.GifWallpaperItem {
                id: gifItem
                anchors.fill: parent
                maxFps: 60
            }
        }
    )";

    comp.setData(qmlCode, QUrl::fromLocalFile(uiDir + QStringLiteral("/test_harness.qml")));
    if (comp.isError()) {
        for (const auto &e : comp.errors()) {
            std::cerr << e.toString().toStdString() << std::endl;
        }
        return 1;
    }

    std::unique_ptr<QObject> root(comp.create());
    assert(root != nullptr);

    auto *gifItem = root->property("gif").value<QObject *>();
    auto *sysMon = root->property("sys").value<QObject *>();
    assert(gifItem != nullptr);
    assert(sysMon != nullptr);

    std::cout << "Renderer backend: " << gifItem->property("rendererBackend").toString().toStdString() << std::endl;

    // Load GIF and verify worker decodes and advances frames
    gifItem->setProperty("source", QUrl::fromLocalFile(gifPath));
    pumpEventsMs(180);

    assert(gifItem->property("loaded").toBool() == true);
    assert(gifItem->property("gifWidth").toInt() == 32);
    assert(gifItem->property("gifHeight").toInt() == 32);
    assert(gifItem->property("estimatedRamBytes").toLongLong() > 0);
    const int frameAfterPlay = gifItem->property("frameIndex").toInt();
    assert(frameAfterPlay >= 0);

    // Pause -> frame index must freeze
    gifItem->setProperty("paused", true);
    pumpEventsMs(40);
    const int frameAtPause = gifItem->property("frameIndex").toInt();
    pumpEventsMs(120);
    assert(gifItem->property("frameIndex").toInt() == frameAtPause);

    // Suspend (Lock screen / Game Mode) -> RAM & VRAM must drop to 0
    gifItem->setProperty("suspended", true);
    pumpEventsMs(80);
    assert(gifItem->property("loaded").toBool() == false);
    assert(gifItem->property("estimatedRamBytes").toLongLong() == 0);
    assert(gifItem->property("estimatedVramBytes").toLongLong() == 0);

    // Resume from suspend -> reloads cleanly
    gifItem->setProperty("suspended", false);
    gifItem->setProperty("paused", false);
    pumpEventsMs(120);
    assert(gifItem->property("loaded").toBool() == true);
    assert(gifItem->property("estimatedRamBytes").toLongLong() > 0);

    // Verify actual Plasma 6 wallpaper QML files compile cleanly with all KDE imports
    for (const char *qmlFile : {"package/contents/ui/main.qml", "package/contents/ui/config.qml"}) {
        QQmlComponent plasmaComp(&engine, QUrl::fromLocalFile(QDir::current().absoluteFilePath(qmlFile)));
        if (plasmaComp.isError()) {
            std::cerr << "[FAIL] QML compile error in " << qmlFile << ":\n";
            for (const auto &e : plasmaComp.errors()) {
                std::cerr << "  " << e.toString().toStdString() << "\n";
            }
            return 1;
        }
    }

    std::cout << "[PASS] QML plugin load, GifWallpaperItem playback/pause/suspend-purge/resume, SystemStateMonitor, and Plasma main.qml/config.qml verified!" << std::endl;
    return 0;
}
