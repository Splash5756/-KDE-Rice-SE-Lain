#ifndef SPLASHY_WEATHER_API_H
#define SPLASHY_WEATHER_API_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SPLASHY_WEATHER_API_VERSION 1

typedef struct SplashyWeatherRequest {
    const char *location;   /* City name (e.g. "Istanbul") or empty if using lat/lon */
    double latitude;        /* Used when use_coordinates != 0 */
    double longitude;       /* Used when use_coordinates != 0 */
    int32_t use_coordinates;
    int32_t use_fahrenheit; /* 0 = Celsius, 1 = Fahrenheit */
    const char *language;   /* e.g. "tr", "en" */
    const char *extra_arg;  /* Optional API key / station ID / local endpoint URL */
} SplashyWeatherRequest;

typedef struct SplashyWeatherResult {
    int32_t ok;                 /* 1 = success, 0 = error */
    char error_msg[256];        /* Error description when ok == 0 */
    char provider[64];          /* Provider name (e.g. "Open-Meteo") */
    char resolved_location[128];/* Resolved city / station name */
    double temperature;         /* Current temperature (C or F per request) */
    double feels_like;          /* Apparent temperature */
    double temp_min;            /* Daily minimum */
    double temp_max;            /* Daily maximum */
    int32_t humidity;           /* Relative humidity % (0..100, -1 if unavailable) */
    double wind_speed;          /* km/h (or mph if fahrenheit) */
    int32_t weather_code;       /* WMO code (0..99) or -1 */
    char condition[128];        /* Human-readable condition text */
    char icon_symbol[16];       /* Minimal terminal/unicode symbol (e.g. "☀", "☁", "☂") */
    int64_t timestamp_unix;     /* Observation epoch seconds */
} SplashyWeatherResult;

/* Required exported symbols for any compatible WeatherAPI.so plugin: */
typedef int32_t (*SplashyWeatherApiVersionFn)(void);
typedef const char *(*SplashyWeatherProviderNameFn)(void);
typedef int32_t (*SplashyWeatherFetchFn)(const SplashyWeatherRequest *req,
                                         SplashyWeatherResult *out);

int32_t splashy_weather_api_version(void);
const char *splashy_weather_provider_name(void);
int32_t splashy_weather_fetch(const SplashyWeatherRequest *req,
                              SplashyWeatherResult *out);

#ifdef __cplusplus
}
#endif

#endif /* SPLASHY_WEATHER_API_H */
