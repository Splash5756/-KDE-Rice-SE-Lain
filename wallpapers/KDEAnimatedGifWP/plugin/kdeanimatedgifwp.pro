TEMPLATE = lib
TARGET = kdeanimatedgifwp
CONFIG += plugin c++20 release hide_symbols
QT += core gui qml quick dbus

!contains(DEFINES, DISABLE_QRHI_PARTIAL_UPLOAD) {
    QT += gui-private
    DEFINES += USE_QRHI_PARTIAL_UPLOAD
}

QMAKE_CXXFLAGS += -O3 -Wall -Wextra

LIBS += -lgif

OBJECTS_DIR = obj
MOC_DIR = moc

HEADERS += \
    src/gif_decoder.h \
    src/gif_texture.h \
    src/gif_wallpaper_item.h \
    src/system_state_monitor.h \
    src/plugin.h

SOURCES += \
    src/gif_decoder.cpp \
    src/gif_texture.cpp \
    src/gif_wallpaper_item.cpp \
    src/system_state_monitor.cpp \
    src/plugin.cpp
