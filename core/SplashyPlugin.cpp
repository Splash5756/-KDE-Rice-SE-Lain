#include "SplashyPlugin.h"
#include "SplashyAudioVis.h"
#include "SplashyNotesStore.h"
#include "SplashyPowerMonitor.h"
#include "SplashyQuickRun.h"
#include "SplashySystemControl.h"
#include "SplashySystemInfo.h"
#include "SplashyThemeEngine.h"
#include "SplashyWeatherLoader.h"

#include <QQmlEngine>

void SplashyPlugin::registerTypes(const char *uri) {
    qmlRegisterType<SplashyThemeEngine>(uri, 1, 0, "SplashyThemeEngine");
    qmlRegisterType<SplashyPowerMonitor>(uri, 1, 0, "SplashyPowerMonitor");
    qmlRegisterType<SplashySystemInfo>(uri, 1, 0, "SplashySystemInfo");
    qmlRegisterType<SplashyWeatherLoader>(uri, 1, 0, "SplashyWeatherLoader");
    qmlRegisterType<SplashyAudioVis>(uri, 1, 0, "SplashyAudioVis");
    qmlRegisterType<SplashyQuickRun>(uri, 1, 0, "SplashyQuickRun");
    qmlRegisterType<SplashySystemControl>(uri, 1, 0, "SplashySystemControl");
    qmlRegisterType<SplashyNotesStore>(uri, 1, 0, "SplashyNotesStore");
}
