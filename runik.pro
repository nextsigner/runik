TARGET = runik_exec
DESTDIR = $$PWD/bin

QT += quick sql core gui
QT += network multimedia
QT += websockets
QT += httpserver
QT += texttospeech
QT += sensors
# GPS para las apps QML (ubi). Si el kit de Qt no tiene el módulo
# Qt Positioning instalado, Runik compila igual, pero sin GPS.
qtHaveModule(positioning) {
    QT += positioning
    DEFINES += RUNIK_GPS
} else {
    message("Falta Qt Positioning: instalarlo con el Maintenance Tool para tener GPS")
}

QT += quick3d shadertools
QT += quick3dparticles

android {
    # Forzar alineación de ELF de 16k para compatibilidad con Android 15/16
    QMAKE_LFLAGS += -Wl,-z,max-page-size=16384 -Wl,-z,common-page-size=16384
}


# Evita APIs obsoletas
DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000

SOURCES += \
        accesibilidad.cpp \
        actualizador.cpp \
        androidshare.cpp \
        dispositivo.cpp \
        instancias.cpp \
        main.cpp \
        plugins.cpp \
        qmlerrorlogger.cpp \
        row.cpp \
        servidorhttp.cpp \
        swissephmanager.cpp \
        ul.cpp \
        unikargsproc.cpp \
        unikqprocess.cpp \
        ventana.cpp

RESOURCES += qml.qrc

# Rutas de importación QML
QML_IMPORT_PATH =
QML_DESIGNER_IMPORT_PATH =

# --- INCLUSIÓN DE PLATAFORMAS ---

# Si estamos compilando para Android:
android {
    include(android.pri)
}

# Si estamos en Linux pero NO es Android (Desktop):
unix:!android:!macx {
    include(linux.pri)
}

# Reglas de despliegue por defecto
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

HEADERS += \
    accesibilidad.h \
    actualizador.h \
    androidshare.h \
    dispositivo.h \
    instancias.h \
    plugins.h \
    qmlclipboardadapter.h \
    qmlerrorlogger.h \
    row.h \
    servidorhttp.h \
    swissephmanager.h \
    ul.h \
    unikargsproc.h \
    unikqprocess.h \
    ventana.h


###-----QUAZIP----->###
# Añade core5compat a los módulos de Qt requeridos
QT += core gui


INCLUDEPATH += /usr/local/zlib/include
INCLUDEPATH += $$PWD/quazip   # <-- Importante para que los .cpp encuentren los headers internos
INCLUDEPATH += $$PWD/quazip
HEADERS += $$PWD/quazip/*.h
HEADERS += $$PWD/quazip/*.h
SOURCES += $$PWD/quazip/*.cpp
SOURCES += $$PWD/quazip/*.c
###<-----QUAZIP-----###

DISTFILES += \
    apk_release.sh \
    cambiar_version.sh \
    deploy_to_release.sh \
    VERSION \
    APK_RELEASE.md \
    PLUGINS.md \
    android/AndroidManifest.xml \
    android/build.gradle \
    android/src/org/unikode/runik/Ble.java \
    android/src/org/unikode/runik/CapaExploracion.java \
    android/src/org/unikode/runik/Captura.java \
    android/src/org/unikode/runik/CapturaPermiso.java \
    android/src/org/unikode/runik/IconosEscritorio.java \
    android/src/org/unikode/runik/InstaladorApk.java \
    android/src/org/unikode/runik/RunikInstancia2.java \
    android/src/org/unikode/runik/RunikInstancia3.java \
    android/src/org/unikode/runik/SegundoPlano.java \
    android/src/org/unikode/runik/Vibrador.java \
    android/res/values/libs.xml \
    android/res/xml/qtprovider_paths.xml

# Para todas las arquitecturas (arm64-v8a y armeabi-v7a)
android {
    ANDROID_PACKAGE_SOURCE_DIR = \
        $$PWD/android
}
#android: include(/home/ns/Android/Sdk/android_openssl/openssl.pri)
