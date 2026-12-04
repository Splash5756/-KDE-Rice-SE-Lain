QMAKE ?= qmake6
CXX ?= g++
JOBS ?= $(shell nproc)

PLUGIN_DIR := plugin
BUILD_DIR := $(PLUGIN_DIR)/build
PLUGIN_SO := $(BUILD_DIR)/libkdeanimatedgifwp.so
PACKAGE_BACKEND_DIR := package/contents/ui/backend

.PHONY: all build stage test clean install uninstall

all: stage

build:
	mkdir -p $(BUILD_DIR)
	cd $(BUILD_DIR) && $(QMAKE) ../kdeanimatedgifwp.pro
	$(MAKE) -C $(BUILD_DIR) -j$(JOBS)

stage: build
	mkdir -p $(PACKAGE_BACKEND_DIR)
	cp -f $(PLUGIN_SO) $(PACKAGE_BACKEND_DIR)/libkdeanimatedgifwp.so
	cp -f $(PLUGIN_DIR)/qmldir $(PACKAGE_BACKEND_DIR)/qmldir

test: stage
	mkdir -p tests/build
	$(CXX) -std=c++20 -O2 -fPIC -Wall -Wextra \
		-I$(PLUGIN_DIR)/src \
		$(shell pkg-config --cflags Qt6Gui Qt6Core) \
		tests/test_gif_decoder.cpp $(PLUGIN_DIR)/src/gif_decoder.cpp \
		$(shell pkg-config --libs Qt6Gui Qt6Core) -lgif \
		-o tests/build/test_gif_decoder
	./tests/build/test_gif_decoder
	$(CXX) -std=c++20 -O2 -fPIC -Wall -Wextra \
		$(shell pkg-config --cflags Qt6Quick Qt6Qml Qt6Gui Qt6Core) \
		tests/test_qml_load.cpp \
		$(shell pkg-config --libs Qt6Quick Qt6Qml Qt6Gui Qt6Core) -lgif \
		-o tests/build/test_qml_load
	./tests/build/test_qml_load

install: stage
	../../scripts/install.sh all

uninstall:
	../../scripts/uninstall.sh all

clean:
	rm -rf $(BUILD_DIR) tests/build $(PACKAGE_BACKEND_DIR)
