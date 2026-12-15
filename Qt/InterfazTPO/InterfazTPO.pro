QT += widgets serialport

CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    animaciones.cpp \
    main.cpp \
    mainwindow.cpp \
    pantallaled.cpp \
    pantallasconfondo.cpp

HEADERS += \
    animaciones.h \
    mainwindow.h \
    pantallaled.h \
    pantallasconfondo.h

FORMS += \
    mainwindow.ui

# Imagenes de fondo de cada pantalla (quedan adentro del .exe)
RESOURCES += \
    fondos.qrc

TRANSLATIONS += \
    InterfazTPO_es_AR.ts
CONFIG += lrelease
CONFIG += embed_translations

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
