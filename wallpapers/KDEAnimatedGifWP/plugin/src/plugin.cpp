#include "plugin.h"
#include "gif_wallpaper_item.h"
#include "system_state_monitor.h"

#include <QtQml/qqml.h>

void KdeAnimatedGifWpPlugin::registerTypes(const char *uri)
{
    qmlRegisterType<kdeanimatedgifwp::GifWallpaperItem>(uri, 1, 0, "GifWallpaperItem");
    qmlRegisterType<kdeanimatedgifwp::SystemStateMonitor>(uri, 1, 0, "SystemStateMonitor");
}
