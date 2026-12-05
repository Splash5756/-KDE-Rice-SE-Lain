#include "../../include/splashy_weather_api.h"

#include <curl/curl.h>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <string>

namespace {

size_t curlWriteCb(void *contents, size_t size, size_t nmemb, void *userp) {
    auto *str = static_cast<std::string *>(userp);
    str->append(static_cast<const char *>(contents), size * nmemb);
    return size * nmemb;
}

bool httpGet(const std::string &url, std::string &bodyOut, std::string &errOut) {
    CURL *curl = curl_easy_init();
    if (!curl) {
        errOut = "libcurl init failed";
        return false;
    }
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 10L);
    curl_easy_setopt(curl, CURLOPT_USERAGENT, "SplashyWeather/1.0");
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, curlWriteCb);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &bodyOut);

    CURLcode res = curl_easy_perform(curl);
    long code = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &code);
    curl_easy_cleanup(curl);

    if (res != CURLE_OK) {
        errOut = curl_easy_strerror(res);
        return false;
    }
    if (code < 200 || code >= 300) {
        errOut = "HTTP " + std::to_string(code);
        return false;
    }
    return true;
}

std::string urlEncode(const std::string &s) {
    CURL *curl = curl_easy_init();
    if (!curl) return s;
    char *esc = curl_easy_escape(curl, s.c_str(), int(s.size()));
    std::string out = esc ? std::string(esc) : s;
    if (esc) curl_free(esc);
    curl_easy_cleanup(curl);
    return out;
}

// Lightweight JSON value extractors (zero external JSON library dependency)
bool extractNumber(const std::string &json, const std::string &key, double &out, size_t startPos = 0) {
    const std::string needle = "\"" + key + "\"";
    size_t pos = json.find(needle, startPos);
    if (pos == std::string::npos) return false;
    pos = json.find(':', pos + needle.size());
    if (pos == std::string::npos) return false;
    pos++;
    while (pos < json.size() && (json[pos] == ' ' || json[pos] == '\t' || json[pos] == '[')) pos++;
    char *endPtr = nullptr;
    double v = std::strtod(json.c_str() + pos, &endPtr);
    if (endPtr == json.c_str() + pos) return false;
    out = v;
    return true;
}

bool extractString(const std::string &json, const std::string &key, std::string &out, size_t startPos = 0) {
    const std::string needle = "\"" + key + "\"";
    size_t pos = json.find(needle, startPos);
    if (pos == std::string::npos) return false;
    pos = json.find(':', pos + needle.size());
    if (pos == std::string::npos) return false;
    pos = json.find('"', pos + 1);
    if (pos == std::string::npos) return false;
    size_t end = json.find('"', pos + 1);
    if (end == std::string::npos) return false;
    out = json.substr(pos + 1, end - pos - 1);
    return true;
}

void describeWmoCode(int code, bool tr, const char *&desc, const char *&sym) {
    switch (code) {
        case 0:  desc = tr ? "Açık" : "Clear"; sym = "☀"; return;
        case 1:  desc = tr ? "Çoğunlukla açık" : "Mainly clear"; sym = "🌤"; return;
        case 2:  desc = tr ? "Parçalı bulutlu" : "Partly cloudy"; sym = "⛅"; return;
        case 3:  desc = tr ? "Kapalı" : "Overcast"; sym = "☁"; return;
        case 45: case 48: desc = tr ? "Sisli" : "Fog"; sym = "▒"; return;
        case 51: case 53: case 55: desc = tr ? "Çisenti" : "Drizzle"; sym = "☂"; return;
        case 61: case 63: case 65: desc = tr ? "Yağmurlu" : "Rain"; sym = "☂"; return;
        case 66: case 67: desc = tr ? "Dondurucu yağmur" : "Freezing rain"; sym = "☂"; return;
        case 71: case 73: case 75: case 77: desc = tr ? "Karlı" : "Snow"; sym = "❄"; return;
        case 80: case 81: case 82: desc = tr ? "Sağanak" : "Showers"; sym = "☂"; return;
        case 85: case 86: desc = tr ? "Kar sağanağı" : "Snow showers"; sym = "❄"; return;
        case 95: case 96: case 99: desc = tr ? "Fırtına" : "Thunderstorm"; sym = "⚡"; return;
        default: desc = tr ? "Bilinmiyor" : "Unknown"; sym = "·"; return;
    }
}

void copyStr(char *dst, size_t dstSize, const std::string &src) {
    if (!dst || dstSize == 0) return;
    std::snprintf(dst, dstSize, "%s", src.c_str());
}

} // namespace

extern "C" {

int32_t splashy_weather_api_version(void) {
    return SPLASHY_WEATHER_API_VERSION;
}

const char *splashy_weather_provider_name(void) {
    return "Open-Meteo (Default)";
}

int32_t splashy_weather_fetch(const SplashyWeatherRequest *req, SplashyWeatherResult *out) {
    if (!req || !out) return 0;
    std::memset(out, 0, sizeof(*out));
    copyStr(out->provider, sizeof(out->provider), splashy_weather_provider_name());
    out->humidity = -1;
    out->weather_code = -1;

    const bool isTr = (req->language && std::strncmp(req->language, "tr", 2) == 0);
    double lat = req->latitude;
    double lon = req->longitude;
    std::string resolvedName = (req->location && req->location[0]) ? std::string(req->location) : (isTr ? "Konum" : "Location");

    // 1. Geocode city name if not using explicit coordinates
    if (!req->use_coordinates && req->location && req->location[0] != '\0') {
        std::string geoBody, geoErr;
        const std::string geoUrl =
            "https://geocoding-api.open-meteo.com/v1/search?count=1&format=json&language=" +
            std::string(isTr ? "tr" : "en") + "&name=" + urlEncode(req->location);

        if (!httpGet(geoUrl, geoBody, geoErr)) {
            copyStr(out->error_msg, sizeof(out->error_msg), (isTr ? "Konum çözümlenemedi: " : "Location lookup failed: ") + geoErr);
            return 0;
        }
        size_t resPos = geoBody.find("\"results\"");
        if (resPos == std::string::npos ||
            !extractNumber(geoBody, "latitude", lat, resPos) ||
            !extractNumber(geoBody, "longitude", lon, resPos)) {
            copyStr(out->error_msg, sizeof(out->error_msg), isTr ? "Şehir bulunamadı" : "City not found");
            return 0;
        }
        std::string cityName;
        if (extractString(geoBody, "name", cityName, resPos)) resolvedName = cityName;
    }

    // 2. Fetch current & daily forecast from Open-Meteo
    char urlBuf[512];
    std::snprintf(
        urlBuf, sizeof(urlBuf),
        "https://api.open-meteo.com/v1/forecast?latitude=%.5f&longitude=%.5f"
        "&current=temperature_2m,relative_humidity_2m,apparent_temperature,weather_code,wind_speed_10m"
        "&daily=temperature_2m_max,temperature_2m_min&forecast_days=1"
        "&temperature_unit=%s&wind_speed_unit=%s&timezone=auto",
        lat, lon,
        req->use_fahrenheit ? "fahrenheit" : "celsius",
        req->use_fahrenheit ? "mph" : "kmh");

    std::string body, err;
    if (!httpGet(urlBuf, body, err)) {
        copyStr(out->error_msg, sizeof(out->error_msg), (isTr ? "Hava durumu alınamadı: " : "Failed to fetch weather: ") + err);
        return 0;
    }

    size_t curPos = body.find("\"current\"");
    if (curPos == std::string::npos) {
        copyStr(out->error_msg, sizeof(out->error_msg), isTr ? "Geçersiz API yanıtı" : "Invalid API response");
        return 0;
    }

    double temp = 0.0, feels = 0.0, hum = -1.0, wind = 0.0, wcode = -1.0;
    if (!extractNumber(body, "temperature_2m", temp, curPos)) {
        copyStr(out->error_msg, sizeof(out->error_msg), isTr ? "Sıcaklık alanı eksik" : "Missing temperature field");
        return 0;
    }
    extractNumber(body, "apparent_temperature", feels, curPos);
    extractNumber(body, "relative_humidity_2m", hum, curPos);
    extractNumber(body, "wind_speed_10m", wind, curPos);
    extractNumber(body, "weather_code", wcode, curPos);

    double tMin = temp, tMax = temp;
    size_t dailyPos = body.find("\"daily\"");
    if (dailyPos != std::string::npos) {
        extractNumber(body, "temperature_2m_min", tMin, dailyPos);
        extractNumber(body, "temperature_2m_max", tMax, dailyPos);
    }

    const char *desc = nullptr;
    const char *sym = nullptr;
    describeWmoCode(int(std::round(wcode)), isTr, desc, sym);

    out->ok = 1;
    copyStr(out->resolved_location, sizeof(out->resolved_location), resolvedName);
    out->temperature = temp;
    out->feels_like = feels;
    out->temp_min = tMin;
    out->temp_max = tMax;
    out->humidity = int32_t(std::round(hum));
    out->wind_speed = wind;
    out->weather_code = int32_t(std::round(wcode));
    copyStr(out->condition, sizeof(out->condition), desc);
    copyStr(out->icon_symbol, sizeof(out->icon_symbol), sym);
    out->timestamp_unix = int64_t(std::time(nullptr));
    return 1;
}

} // extern "C"
