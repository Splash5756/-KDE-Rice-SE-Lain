CXX := g++
PKG_CFLAGS := $(shell pkg-config --cflags libcurl)
PKG_LIBS := $(shell pkg-config --libs libcurl)

CXXFLAGS := -std=c++20 -O3 -fPIC -Wall -Wextra $(PKG_CFLAGS)
LDFLAGS := -shared -Wl,-O1 $(PKG_LIBS)

TARGET := ../../build/lib/WeatherAPI.so

all: $(TARGET)

../../build/lib:
	mkdir -p ../../build/lib

$(TARGET): openmeteo_weather.cpp ../../include/splashy_weather_api.h | ../../build/lib
	$(CXX) $(CXXFLAGS) openmeteo_weather.cpp $(LDFLAGS) -o $@

clean:
	rm -f $(TARGET)

.PHONY: all clean
