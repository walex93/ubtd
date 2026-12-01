TEMPLATE = app
TARGET = app

load(ubuntu-click)

QT += qml quick dbus bluetooth
CONFIG += c++11

SOURCES += main.cpp \
    adapter.cpp \
    obexd.cpp \
    obexagent.cpp \
    obexagentadaptor.cpp \
    transfer.cpp \
    bttransfer.cpp \
    filebrowser.cpp

RESOURCES += app.qrc

OTHER_FILES += app.apparmor \
               app.desktop \
               icon.svg

config_files.path = /app
config_files.files += $${OTHER_FILES}
INSTALLS+=config_files

target.path = $${UBUNTU_CLICK_BINARY_PATH}
INSTALLS+=target

HEADERS += \
    adapter.h \
    obexd.h \
    obexagent.h \
    obexagentadaptor.h \
    transfer.h \
    bttransfer.h \
    filebrowser.h
