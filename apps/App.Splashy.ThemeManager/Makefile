CXX := g++
MOC := $(shell qmake6 -query QT_HOST_LIBEXECS)/moc
PKG_CFLAGS := $(shell pkg-config --cflags Qt6Core Qt6Gui Qt6Widgets Qt6DBus Qt6Xml)
PKG_LIBS := $(shell pkg-config --libs Qt6Core Qt6Gui Qt6Widgets Qt6DBus Qt6Xml)

CXXFLAGS := -std=c++20 -O3 -fPIC -MMD -MP -Wall -Wextra -Wno-unused-parameter $(PKG_CFLAGS)
LDFLAGS := -Wl,-O1 $(PKG_LIBS)

TARGET := ../../build/bin/splashy-theme-manager

OBJS := \
	obj/main.o \
	obj/ThemeManagerWindow.o \
	obj/moc_ThemeManagerWindow.o \
	obj/SplashyThemeEngine.o \
	obj/moc_SplashyThemeEngine.o
DEPS := $(OBJS:.o=.d)

all: $(TARGET)

-include $(DEPS)

obj:
	mkdir -p obj

../../build/bin:
	mkdir -p ../../build/bin

obj/moc_ThemeManagerWindow.cpp: ThemeManagerWindow.h | obj
	$(MOC) $(PKG_CFLAGS) $< -o $@

obj/moc_SplashyThemeEngine.cpp: ../../core/SplashyThemeEngine.h | obj
	$(MOC) $(PKG_CFLAGS) $< -o $@

obj/main.o: main.cpp ThemeManagerWindow.h | obj
	$(CXX) $(CXXFLAGS) -c $< -o $@

obj/ThemeManagerWindow.o: ThemeManagerWindow.cpp ThemeManagerWindow.h | obj
	$(CXX) $(CXXFLAGS) -c $< -o $@

obj/moc_ThemeManagerWindow.o: obj/moc_ThemeManagerWindow.cpp | obj
	$(CXX) $(CXXFLAGS) -c $< -o $@

obj/SplashyThemeEngine.o: ../../core/SplashyThemeEngine.cpp ../../core/SplashyThemeEngine.h | obj
	$(CXX) $(CXXFLAGS) -c $< -o $@

obj/moc_SplashyThemeEngine.o: obj/moc_SplashyThemeEngine.cpp | obj
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(TARGET): $(OBJS) | ../../build/bin
	$(CXX) $(OBJS) $(LDFLAGS) -o $@

clean:
	rm -rf obj $(TARGET)

.PHONY: all clean
