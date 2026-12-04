CXX := g++
MOC := $(shell qmake6 -query QT_HOST_LIBEXECS)/moc
PKG_CFLAGS := $(shell pkg-config --cflags Qt6Core Qt6Gui Qt6Qml Qt6DBus Qt6Xml libpulse-simple fftw3f)
PKG_LIBS := $(shell pkg-config --libs Qt6Core Qt6Gui Qt6Qml Qt6DBus Qt6Xml libpulse-simple fftw3f) -ldl

CXXFLAGS := -std=c++20 -O3 -fPIC -MMD -MP -Wall -Wextra -Wno-unused-parameter $(PKG_CFLAGS)
LDFLAGS := -shared -Wl,-O1 $(PKG_LIBS)

HEADERS := \
	SplashyThemeEngine.h \
	SplashyPowerMonitor.h \
	SplashySystemInfo.h \
	SplashyWeatherLoader.h \
	SplashyAudioVis.h \
	SplashyQuickRun.h \
	SplashySystemControl.h \
	SplashyNotesStore.h \
	SplashyPlugin.h

SRCS := \
	SplashyThemeEngine.cpp \
	SplashyPowerMonitor.cpp \
	SplashySystemInfo.cpp \
	SplashyWeatherLoader.cpp \
	SplashyAudioVis.cpp \
	SplashyQuickRun.cpp \
	SplashySystemControl.cpp \
	SplashyNotesStore.cpp \
	SplashyPlugin.cpp

MOC_SRCS := $(patsubst %.h,obj/moc_%.cpp,$(HEADERS))
OBJS := $(patsubst %.cpp,obj/%.o,$(SRCS)) $(patsubst obj/moc_%.cpp,obj/moc_%.o,$(MOC_SRCS))
DEPS := $(OBJS:.o=.d)

TARGET := ../build/lib/libsplashycore.so

all: $(TARGET)

-include $(DEPS)

obj:
	mkdir -p obj

../build/lib:
	mkdir -p ../build/lib

obj/moc_%.cpp: %.h | obj
	$(MOC) $(PKG_CFLAGS) $< -o $@

obj/%.o: %.cpp | obj
	$(CXX) $(CXXFLAGS) -c $< -o $@

obj/moc_%.o: obj/moc_%.cpp | obj
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(TARGET): $(OBJS) | ../build/lib
	$(CXX) $(OBJS) $(LDFLAGS) -o $@

clean:
	rm -rf obj $(TARGET)

.PHONY: all clean
