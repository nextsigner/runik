#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QtMultimedia>
#include <QSurfaceFormat>
#include <QQuickWindow> // <-- Asegúrate de incluir esto

#include "atajos.h"
#include "ul.h"
#include "qmlclipboardadapter.h"
#include "qmlerrorlogger.h"
#include "androidshare.h"
#include "accesibilidad.h"
#include "ventana.h"
#include "instancias.h"
#include "servidorhttp.h"
#include "dispositivo.h"
#include "plugins.h"
#include "actualizador.h"

int main(int argc, char *argv[])
{
    // Que Qt NO detenga su bucle de eventos cuando Android pausa la app
    // (p. ej. en la ventanita de imagen en imagen): así la cámara y la
    // interfaz siguen funcionando mientras Runik flota sobre otras apps.
    qputenv("QT_BLOCK_EVENT_LOOPS_WHEN_SUSPENDED", "0");

    // 1. FUERZA el backend gráfico de OpenGL para Quick3D ANTES de crear la app
    QQuickWindow::setGraphicsApi(QSGRendererInterface::OpenGL);

    // 2. Formato de superficie obligatorio para evitar el crash del contexto EGL
    QSurfaceFormat format;
    format.setDepthBufferSize(24);
    format.setStencilBufferSize(8);
    format.setSamples(4);
    QSurfaceFormat::setDefaultFormat(format);

    QGuiApplication app(argc, argv);

    QQmlApplicationEngine engine;
    QCoreApplication::setOrganizationName("Unikode.org");
    QCoreApplication::setApplicationName("Runik");


    UL u;
    u.setEngine(&engine);
    if(!u.isStorageManagerGranted()){
        u.checkPermissions();
    }
    //-->Preset App Name
    QByteArray presetFilePath="";
    presetFilePath.append(qApp->applicationDirPath().toUtf8());
    presetFilePath.append("/preset");

    QString presetAppName="";
    if(u.fileExist(presetFilePath)){
        presetAppName.append(u.getFile(presetFilePath));
        presetAppName=presetAppName.replace("\n", "");
    }else{
        presetAppName.append("Runik");    }

    qDebug()<<"Runing "<<presetAppName<<"...";
    //<--Preset App Name

    //Clipboard function for GNU/Linux, Windows and Macos
//#ifndef Q_OS_ANDROID
    QmlClipboardAdapter clipboard;
    AndroidShare androidShare;
//#endif


    // Exponer la instancia al contexto raíz de QML
    QmlErrorLogger logger;
    engine.rootContext()->setContextProperty("qmlErrorLogger", &logger);
    engine.rootContext()->setContextProperty("errorDeQml", &logger);

    //<--Register Types
    qmlRegisterType<UL>("unik.Unik", 1, 0, "Unik");
    qmlRegisterType<UnikQProcess>("unik.UnikQProcess", 1, 0, "UnikQProcess");
    // Swiss Ephemeris ya no va en la APK: es runik-swe-plugin (ver PLUGINS.md)
    // Servidor HTTP para las apps QML (páginas para navegadores de la red): ver HTTP.md
    qmlRegisterType<ServidorHttp>("runik.ServidorHttp", 1, 0, "ServidorHttp");
    engine.rootContext()->setContextProperty("unik", &u);
    engine.rootContext()->setContextProperty("engine", &engine);
    engine.rootContext()->setContextProperty("clipboard", &clipboard);
    engine.rootContext()->setContextProperty("AndroidShare", &androidShare);

    // Accesibilidad (TalkBack) para las apps QML: ver ACCESIBILIDAD.md
    Accesibilidad accesibilidad;
    engine.rootContext()->setContextProperty("accesibilidad", &accesibilidad);

    // Imagen en imagen (ventanita flotante sobre otras apps)
    Ventana ventana;
    engine.rootContext()->setContextProperty("ventana", &ventana);

    // Varias instancias de Runik a la vez (ranuras 2 y 3): ver INSTANCIAS.md
    Instancias instancias;
#ifndef Q_OS_ANDROID
    // Una app_id por instancia ("runik-1", "runik-2"...): el escritorio las distingue para ponerlas una al lado de la otra
    QGuiApplication::setDesktopFileName(QStringLiteral("runik-%1").arg(instancias.numero()));
#endif
    engine.rootContext()->setContextProperty("instancias", &instancias);
    // Escritorio: con -pantalla=N las ventanas de esta instancia van a esa pantalla
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreated, &instancias,
                     [&instancias](QObject *obj, const QUrl &) { instancias.ubicarVentana(obj); });

    // Escape y F5 en todas las apps: ver ATAJOS.md
    Atajos atajos(&engine);
    engine.rootContext()->setContextProperty("atajos", &atajos);

    // Vibración, pantalla encendida, brillo y permiso de GPS: ver DISPOSITIVO.md
    Dispositivo dispositivo;
    engine.rootContext()->setContextProperty("dispositivo", &dispositivo);

    // Plugins en C++ que se descargan y cargan en tiempo de ejecución: ver PLUGINS.md
    Plugins plugins(&u);
    engine.rootContext()->setContextProperty("plugins", &plugins);

    // Versión nueva de Runik en GitHub Releases: ver ACTUALIZAR.md
    Actualizador actualizador;
    engine.rootContext()->setContextProperty("actualizador", &actualizador);
#ifdef Q_OS_ANDROID
    engine.addImportPath("assets:/modules");
#else
    engine.addImportPath("/home/ns/nsp/zoolandv2/android/assets/modules");
#endif
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);
    //engine.loadFromModule("zoolandv2", "Main");
    //engine.load("qrc:/Main.qml");
    // Reemplaza estas líneas al final de tu main.cpp:
    // engine.load("qrc:/Main.qml");

    // Utiliza la forma recomendada y segura para Qt 6.11 con módulos QML:
    const QUrl url(QStringLiteral("qrc:/qt/qml/org/unikode/runik/Main.qml"));
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreated,
        &app,
        [url](QObject *obj, const QUrl &objUrl) {
            if (!obj && url == objUrl)
                QCoreApplication::exit(-1);
        },
        Qt::QueuedConnection);

    //engine.load(url);
    engine.load("qrc:/Main.qml");

    return QCoreApplication::exec();
}
