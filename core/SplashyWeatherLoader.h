#pragma once

#include <QObject>
#include <QString>
#include <QTimer>
#include <atomic>

class SplashyWeatherLoader : public QObject {
    Q_OBJECT

    Q_PROPERTY(bool active READ active WRITE setActive NOTIFY activeChanged)
    Q_PROPERTY(int pollRateMs READ pollRateMs WRITE setPollRateMs NOTIFY pollRateMsChanged)
    Q_PROPERTY(QString pluginPath READ pluginPath WRITE setPluginPath NOTIFY configChanged)
    Q_PROPERTY(QString location READ location WRITE setLocation NOTIFY configChanged)
    Q_PROPERTY(double latitude READ latitude WRITE setLatitude NOTIFY configChanged)
    Q_PROPERTY(double longitude READ longitude WRITE setLongitude NOTIFY configChanged)
    Q_PROPERTY(bool useCoordinates READ useCoordinates WRITE setUseCoordinates NOTIFY configChanged)
    Q_PROPERTY(bool useFahrenheit READ useFahrenheit WRITE setUseFahrenheit NOTIFY configChanged)
    Q_PROPERTY(QString language READ language WRITE setLanguage NOTIFY configChanged)
    Q_PROPERTY(QString extraArg READ extraArg WRITE setExtraArg NOTIFY configChanged)

    // Results
    Q_PROPERTY(bool ok READ ok NOTIFY updated)
    Q_PROPERTY(bool loading READ loading NOTIFY loadingChanged)
    Q_PROPERTY(QString errorMessage READ errorMessage NOTIFY updated)
    Q_PROPERTY(QString providerName READ providerName NOTIFY updated)
    Q_PROPERTY(QString resolvedLocation READ resolvedLocation NOTIFY updated)
    Q_PROPERTY(double temperature READ temperature NOTIFY updated)
    Q_PROPERTY(double feelsLike READ feelsLike NOTIFY updated)
    Q_PROPERTY(double tempMin READ tempMin NOTIFY updated)
    Q_PROPERTY(double tempMax READ tempMax NOTIFY updated)
    Q_PROPERTY(int humidity READ humidity NOTIFY updated)
    Q_PROPERTY(double windSpeed READ windSpeed NOTIFY updated)
    Q_PROPERTY(QString condition READ condition NOTIFY updated)
    Q_PROPERTY(QString iconSymbol READ iconSymbol NOTIFY updated)
    Q_PROPERTY(QString iconName READ iconName NOTIFY updated)

public:
    explicit SplashyWeatherLoader(QObject *parent = nullptr);
    ~SplashyWeatherLoader() override;

    static QString defaultPluginPath();

    bool active() const { return m_active; }
    int pollRateMs() const { return m_pollRateMs; }
    QString pluginPath() const { return m_pluginPath; }
    QString location() const { return m_location; }
    double latitude() const { return m_latitude; }
    double longitude() const { return m_longitude; }
    bool useCoordinates() const { return m_useCoordinates; }
    bool useFahrenheit() const { return m_useFahrenheit; }
    QString language() const { return m_language; }
    QString extraArg() const { return m_extraArg; }

    bool ok() const { return m_ok; }
    bool loading() const { return m_loading; }
    QString errorMessage() const { return m_errorMessage; }
    QString providerName() const { return m_providerName; }
    QString resolvedLocation() const { return m_resolvedLocation; }
    double temperature() const { return m_temperature; }
    double feelsLike() const { return m_feelsLike; }
    double tempMin() const { return m_tempMin; }
    double tempMax() const { return m_tempMax; }
    int humidity() const { return m_humidity; }
    double windSpeed() const { return m_windSpeed; }
    QString condition() const { return m_condition; }
    QString iconSymbol() const { return m_iconSymbol; }
    QString iconName() const;

    void setActive(bool a);
    void setPollRateMs(int ms);
    void setPluginPath(const QString &p);
    void setLocation(const QString &loc);
    void setLatitude(double v);
    void setLongitude(double v);
    void setUseCoordinates(bool v);
    void setUseFahrenheit(bool v);
    void setLanguage(const QString &lang);
    void setExtraArg(const QString &arg);

    Q_INVOKABLE void refresh();

signals:
    void activeChanged();
    void pollRateMsChanged();
    void configChanged();
    void loadingChanged();
    void updated();

private:
    QTimer m_timer;
    QTimer m_debounce;
    bool m_active = true;
    int m_pollRateMs = 1800000; // 30 min default
    QString m_pluginPath;
    QString m_location = QStringLiteral("Istanbul");
    double m_latitude = 41.0082;
    double m_longitude = 28.9784;
    bool m_useCoordinates = false;
    bool m_useFahrenheit = false;
    QString m_language = QStringLiteral("auto");
    QString m_extraArg;

    bool m_ok = false;
    bool m_loading = false;
    std::atomic<bool> m_alive{true};
    QString m_errorMessage;
    QString m_providerName = QStringLiteral("Open-Meteo");
    QString m_resolvedLocation;
    double m_temperature = 0.0;
    double m_feelsLike = 0.0;
    double m_tempMin = 0.0;
    double m_tempMax = 0.0;
    int m_humidity = -1;
    double m_windSpeed = 0.0;
    QString m_condition;
    QString m_iconSymbol = QStringLiteral("·");
};
