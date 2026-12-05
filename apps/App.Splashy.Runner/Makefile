CXX := g++
MOC := $(shell qmake6 -query QT_HOST_LIBEXECS)/moc
PKG_CFLAGS := $(shell pkg-config --cflags Qt6Widgets Qt6Gui Qt6DBus Qt6Xml Qt6Core)
PKG_LIBS := $(shell pkg-config --libs Qt6Widgets Qt6Gui Qt6DBus Qt6Xml Qt6Core)

CXXFLAGS := -std=c++20 -O3 -fPIC -MMD -MP -Wall -Wextra -Wno-unused-parameter $(PKG_CFLAGS)
LDFLAGS := -Wl,-O1 $(PKG_LIBS)

TARGET := ../../build/bin/splashy-runner

OBJS := \
	obj/main.o \
	obj/RunnerWindow.o \
	obj/moc_RunnerWindow.o \
	obj/RunnerSettingsDialog.o \
	obj/moc_RunnerSettingsDialog.o \
	obj/SplashyThemeEngine.o \
	obj/moc_SplashyThemeEngine.o \
	obj/SplashyQuickRun.o \
	obj/moc_SplashyQuickRun.o

DEPS := $(OBJS:.o=.d)

all: $(TARGET)

-include $(DEPS)

obj:
	mkdir -p obj

../../build/bin:
	mkdir -p ../../build/bin

obj/moc_RunnerWindow.cpp: RunnerWindow.h | obj
	$(MOC) $(PKG_CFLAGS) $< -o $@

obj/moc_RunnerSettingsDialog.cpp: RunnerSettingsDialog.h | obj
	$(MOC) $(PKG_CFLAGS) $< -o $@

obj/moc_SplashyThemeEngine.cpp: ../../core/SplashyThemeEngine.h | obj
	$(MOC) $(PKG_CFLAGS) $< -o $@

obj/moc_SplashyQuickRun.cpp: ../../core/SplashyQuickRun.h | obj
	$(MOC) $(PKG_CFLAGS) $< -o $@

obj/main.o: main.cpp | obj
	$(CXX) $(CXXFLAGS) -c $< -o $@

obj/RunnerWindow.o: RunnerWindow.cpp | obj
	$(CXX) $(CXXFLAGS) -c $< -o $@

obj/moc_RunnerWindow.o: obj/moc_RunnerWindow.cpp | obj
	$(CXX) $(CXXFLAGS) -c $< -o $@

obj/RunnerSettingsDialog.o: RunnerSettingsDialog.cpp | obj
	$(CXX) $(CXXFLAGS) -c $< -o $@

obj/moc_RunnerSettingsDialog.o: obj/moc_RunnerSettingsDialog.cpp | obj
	$(CXX) $(CXXFLAGS) -c $< -o $@

obj/SplashyThemeEngine.o: ../../core/SplashyThemeEngine.cpp | obj
	$(CXX) $(CXXFLAGS) -c $< -o $@

obj/moc_SplashyThemeEngine.o: obj/moc_SplashyThemeEngine.cpp | obj
	$(CXX) $(CXXFLAGS) -c $< -o $@

obj/SplashyQuickRun.o: ../../core/SplashyQuickRun.cpp | obj
	$(CXX) $(CXXFLAGS) -c $< -o $@

obj/moc_SplashyQuickRun.o: obj/moc_SplashyQuickRun.cpp | obj
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(TARGET): $(OBJS) | ../../build/bin
	$(CXX) $(OBJS) $(LDFLAGS) -o $@

clean:
	rm -rf obj $(TARGET)

.PHONY: all clean
