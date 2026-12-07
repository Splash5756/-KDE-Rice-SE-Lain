#include "SplashyWeatherLoader.h"
#include "SplashyThemeEngine.h"
#include "../include/splashy_weather_api.h"

#include <QDir>
#include <QFileInfo>
#include <QMetaObject>
#include <QStandardPaths>
#include <QThread>
#include <QTime>
#include <dlfcn.h>

SplashyWeatherLoader::SplashyWeatherLoader(QObject *parent)
    : QObject(parent) {
    m_pluginPath = defaultPluginPath();

    connect(&m_timer, &QTimer::timeout, this, &SplashyWeatherLoader::refresh);
    m_timer.setInterval(m_pollRateMs);

    m_debounce.setSingleShot(true);
    m_debounce.setInterval(450);
    connect(&m_debounce, &QTimer::timeout, this, &SplashyWeatherLoader::refresh);

    if (m_active) {
        m_timer.start();
        QTimer::singleShot(250, this, &SplashyWeatherLoader::refresh);
    }
}

SplashyWeatherLoader::~SplashyWeatherLoader() {
    m_alive.store(false);
}

QString SplashyWeatherLoader::defaultPluginPath() {
    const QString home = QDir::homePath();
    const QString userDefault = home + QStringLiteral("/.local/lib/splashy/WeatherAPI.so");
    if (QFileInfo::exists(userDefault)) return userDefault;
    return userDefault;
}

QString SplashyWeatherLoader::iconName() const {
    const QString cond = m_condition.toLower();
    const QString sym = m_iconSymbol;
    const int hr = QTime::currentTime().hour();
    const bool isNight = (hr < 6 || hr >= 20);

    if (sym.contains(QStringLiteral("⚡")) || cond.contains(QStringLiteral("storm")) || cond.contains(QStringLiteral("fırtına")))
        return QStringLiteral("weather-storm");
    if (sym.contains(QStringLiteral("❄")) || cond.contains(QStringLiteral("snow")) || cond.contains(QStringLiteral("kar")))
        return QStringLiteral("weather-snow");
    if (sym.contains(QStringLiteral("☂")) || cond.contains(QStringLiteral("rain")) || cond.contains(QStringLiteral("shower"))
        || cond.contains(QStringLiteral("drizzle")) || cond.contains(QStringLiteral("yağmur"))
        || cond.contains(QStringLiteral("sağanak")) || cond.contains(QStringLiteral("çisenti")))
        return QStringLiteral("weather-showers");
    if (sym.contains(QStringLiteral("▒")) || cond.contains(QStringLiteral("fog")) || cond.contains(QStringLiteral("mist"))
        || cond.contains(QStringLiteral("sis")))
        return QStringLiteral("weather-fog");
    if (sym.contains(QStringLiteral("☀")) || cond == QStringLiteral("clear") || cond == QStringLiteral("açık"))
        return isNight ? QStringLiteral("weather-clear-night") : QStringLiteral("weather-clear");
    if (sym.contains(QStringLiteral("🌤")) || sym.contains(QStringLiteral("⛅"))
        || cond.contains(QStringLiteral("partly")) || cond.contains(QStringLiteral("mainly"))
        || cond.contains(QStringLiteral("parçalı")) || cond.contains(QStringLiteral("çoğunlukla")))
        return isNight ? QStringLiteral("weather-few-clouds-night") : QStringLiteral("weather-few-clouds");
    return QStringLiteral("weather-clouds");
}

void SplashyWeatherLoader::setActive(bool a) {
    if (m_active == a) return;
    m_active = a;
    if (m_active) {
        m_timer.start(m_pollRateMs);
        if (!m_ok) refresh();
    } else {
        m_timer.stop();
    }
    emit activeChanged();
}

void SplashyWeatherLoader::setPollRateMs(int ms) {
    const int clamped = qBound(60000, ms, 86400000);
    if (m_pollRateMs == clamped) return;
    m_pollRateMs = clamped;
    m_timer.setInterval(m_pollRateMs);
    emit pollRateMsChanged();
}

void SplashyWeatherLoader::setPluginPath(const QString &p) {
    const QString v = p.trimmed().isEmpty() ? defaultPluginPath() : p.trimmed();
    if (m_pluginPath == v) return;
    m_pluginPath = v;
    emit configChanged();
    m_debounce.start();
}

void SplashyWeatherLoader::setLocation(const QString &loc) {
    if (m_location == loc) return;
    m_location = loc;
    emit configChanged();
    m_debounce.start();
}

void SplashyWeatherLoader::setLatitude(double v) {
    if (qFuzzyCompare(m_latitude, v)) return;
    m_latitude = v;
    emit configChanged();
    m_debounce.start();
}

void SplashyWeatherLoader::setLongitude(double v) {
    if (qFuzzyCompare(m_longitude, v)) return;
    m_longitude = v;
    emit configChanged();
    m_debounce.start();
}

void SplashyWeatherLoader::setUseCoordinates(bool v) {
    if (m_useCoordinates == v) return;
    m_useCoordinates = v;
    emit configChanged();
    m_debounce.start();
}

void SplashyWeatherLoader::setUseFahrenheit(bool v) {
    if (m_useFahrenheit == v) return;
    m_useFahrenheit = v;
    emit configChanged();
    m_debounce.start();
}

void SplashyWeatherLoader::setLanguage(const QString &lang) {
    if (m_language == lang) return;
    m_language = lang;
    emit configChanged();
    m_debounce.start();
}

void SplashyWeatherLoader::setExtraArg(const QString &arg) {
    if (m_extraArg == arg) return;
    m_extraArg = arg;
    emit configChanged();
    m_debounce.start();
}

void SplashyWeatherLoader::refresh() {
    if (!m_active || m_loading) return;

    m_loading = true;
    emit loadingChanged();

    const QString soPath = m_pluginPath.isEmpty() ? defaultPluginPath() : m_pluginPath;
    const QByteArray locBytes = m_location.toUtf8();
    const QString resolvedLang = SplashyThemeEngine::resolveLanguageCode(
        m_language.isEmpty() ? SplashyThemeEngine::activeLanguageCode() : m_language);
    const QByteArray langBytes = resolvedLang.toUtf8();
    const QByteArray extraBytes = m_extraArg.toUtf8();
    const double lat = m_latitude;
    const double lon = m_longitude;
    const bool useCoords = m_useCoordinates;
    const bool useFahr = m_useFahrenheit;
    const QString errLoadPrefix = SplashyThemeEngine::translate(QStringLiteral("weather_err_load"), QStringLiteral("Failed to load WeatherAPI.so: "));
    const QString errSymbols = SplashyThemeEngine::translate(QStringLiteral("weather_err_symbols"), QStringLiteral("Invalid WeatherAPI.so (missing required C symbols)"));
    const QString errAbiPrefix = SplashyThemeEngine::translate(QStringLiteral("weather_err_abi"), QStringLiteral("Incompatible WeatherAPI ABI version: "));
    const QString errFetch = SplashyThemeEngine::translate(QStringLiteral("weather_err_fetch"), QStringLiteral("Failed to fetch weather"));

    QThread *worker = QThread::create([this, soPath, locBytes, langBytes, extraBytes, lat, lon, useCoords, useFahr, errLoadPrefix, errSymbols, errAbiPrefix, errFetch]() {
        SplashyWeatherResult res{};
        QString err;
        QString prov;

        void *handle = dlopen(soPath.toLocal8Bit().constData(), RTLD_NOW);
        if (!handle) {
            err = errLoadPrefix + QString::fromLocal8Bit(dlerror());
        } else {
            auto verFn = reinterpret_cast<SplashyWeatherApiVersionFn>(dlsym(handle, "splashy_weather_api_version"));
            auto nameFn = reinterpret_cast<SplashyWeatherProviderNameFn>(dlsym(handle, "splashy_weather_provider_name"));
            auto fetchFn = reinterpret_cast<SplashyWeatherFetchFn>(dlsym(handle, "splashy_weather_fetch"));

            if (!verFn || !fetchFn) {
                err = errSymbols;
            } else if (verFn() != SPLASHY_WEATHER_API_VERSION) {
                err = errAbiPrefix + QString::number(verFn());
            } else {
                if (nameFn) {
                    const char *pn = nameFn();
                    if (pn) prov = QString::fromUtf8(pn);
                }
                SplashyWeatherRequest req{};
                req.location = locBytes.constData();
                req.latitude = lat;
                req.longitude = lon;
                req.use_coordinates = useCoords ? 1 : 0;
                req.use_fahrenheit = useFahr ? 1 : 0;
                req.language = langBytes.constData();
                req.extra_arg = extraBytes.constData();

                fetchFn(&req, &res);
                if (!res.ok) {
                    err = QString::fromUtf8(res.error_msg);
                    if (err.isEmpty()) err = errFetch;
                }
            }
            dlclose(handle);
        }

        if (!m_alive.load()) return;

        QMetaObject::invokeMethod(this, [this, res, err, prov]() {
            if (!m_alive.load()) return;
            m_loading = false;
            emit loadingChanged();

            if (!err.isEmpty() || !res.ok) {
                m_ok = false;
                m_errorMessage = err;
                if (!prov.isEmpty()) m_providerName = prov;
            } else {
                m_ok = true;
                m_errorMessage.clear();
                m_providerName = QString::fromUtf8(res.provider);
                if (m_providerName.isEmpty()) m_providerName = prov;
                m_resolvedLocation = QString::fromUtf8(res.resolved_location);
                m_temperature = res.temperature;
                m_feelsLike = res.feels_like;
                m_tempMin = res.temp_min;
                m_tempMax = res.temp_max;
                m_humidity = res.humidity;
                m_windSpeed = res.wind_speed;
                m_condition = QString::fromUtf8(res.condition);
                m_iconSymbol = QString::fromUtf8(res.icon_symbol);
            }
            emit updated();
        }, Qt::QueuedConnection);
    });

    connect(worker, &QThread::finished, worker, &QObject::deleteLater);
    worker->start();
}
