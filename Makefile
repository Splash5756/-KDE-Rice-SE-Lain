.PHONY: all core app weather desktop-wallpaper clean

all: core app weather desktop-wallpaper

core:
	$(MAKE) -C core

app:
	$(MAKE) -C apps/App.Splashy.ThemeManager

weather:
	$(MAKE) -C plugins/weather-openmeteo

desktop-wallpaper:
	$(MAKE) -C wallpapers/KDEAnimatedGifWP stage

clean:
	$(MAKE) -C core clean
	$(MAKE) -C apps/App.Splashy.ThemeManager clean
	$(MAKE) -C plugins/weather-openmeteo clean
	$(MAKE) -C wallpapers/KDEAnimatedGifWP clean
	rm -rf build
