#ifndef UL_H
#define UL_H

#include <QObject>

//-->UL
#include <QGuiApplication>
#include <QScreen>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickItem>


//Librerías Varias
#include <QTimer>
#include <QRegularExpression>
#include <QTextStream>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QBuffer>
#include <QDebug>
#include <QMimeDatabase>
#include <QPdfWriter>
#include <QPainter>
#include <QProcess>
#include <QSettings>
//#include <QtWidgets/QDesktopWidget>

//Librerias Android
#ifdef Q_OS_ANDROID

//Permisos
#include <QCoreApplication>
#include <QJniObject>
#include <QPermission>
//#include <QtCore/qandroidpermission.h>


#include <QJniObject>      // Reemplaza a QAndroidJniObject
#include <QJniEnvironment> // Reemplaza a QAndroidJniEnvironment
#include <QtCore/qnativeinterface.h> // Para acceder a interfaces nativas
// IMPORTANTE: Asegúrate de incluir este header específico de Android

//#include <QtCore/qandroidpermission.h>

#endif



//Libreria QtQuick
#include <QQuickWindow>
#include <QQuickItemGrabResult>

//Librerías NetworkAccesManager
#include <QtNetwork/QNetworkInterface>
#include <QtNetwork/QNetworkAccessManager>
#include <QtNetwork/QNetworkRequest>
#include <QtNetwork/QNetworkReply>
#include <QtNetwork/QNetworkCacheMetaData>
#include <QtNetwork/QAbstractNetworkCache>
#include <QUrl>
#include <QUrlQuery>
#include <QEventLoop>
//#include "recvthread.h" //TcpClient

//Librerías Sqlite
#include <QtSql/QSqlDatabase>
#include <QtSql/QSqlError>
#include <QtSql/QSqlQuery>
#include <QtSql/QSqlRecord>

//Librelias Multimedia
//#include <QMediaPlayer>

//Librerias Json
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QJsonArray>

#include <QDateTime>
#include <QStandardPaths>
#include <QThread>


#include "unikqprocess.h"
#include "row.h"
//#include "unikimageprovider.h"

//-->Librerias Chat Server
//#include "qwebchannel.h"
//#include "chatserver.h"
//#include "websocketclientwrapper.h"
//#include "websockettransport.h"
//#include <QtWebSockets/QWebSocketServer>
//<--Librerias Chat Server

//#include <QTextToSpeech>

//ENCDEC DEF
#define rA1 "9cc9"
#define rA2 "1dd1"
#define rB1 "9dd9"
#define rB2 "1cc1"
#define rC1 "6dd6"
#define rC2 "2cc2"

#define rpA1 "3cc3"
#define rpA2 "2dd2"
#define rpB1 "2aa2";
#define rpB2 "3cc3";
#define rpC1 "6006"
#define rpC2 "4cc4"

//#include "uniksqlitecrypto.h"

#ifdef UNIK_COMPILE_LINUX_RPI
#include "mmapGpio.h"
#endif

//<--UL


class UL : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int porc READ getPorc  NOTIFY porcChanged)
    Q_PROPERTY(QString uploadState READ getUploadState WRITE setUploadState NOTIFY uploadStateChanged)
    Q_PROPERTY(bool runCL READ getRunCL WRITE setRunCL NOTIFY runCLChanged)
    Q_PROPERTY(bool debugLog READ getDebugLog WRITE setDebugLog NOTIFY debugLogChanged)
    Q_PROPERTY(QString ukStd READ getUkStd() WRITE setUkStd NOTIFY ukStdChanged)
    Q_PROPERTY(QString stdErr READ getStdErr WRITE setStdErr NOTIFY stdErrChanged)
    Q_PROPERTY(QString initStdString READ getInitStdString WRITE setInitStdString)
    Q_INVOKABLE void setStdErr(QString s){
        stdErr = s;
        emit stdErrChanged();
    }
    Q_INVOKABLE QString getInitStdString(){
        return initStdString;
    }
    Q_INVOKABLE void setInitStdString(QString s){
        initStdString = s;
    }

    Q_INVOKABLE void setDebugLog(bool b){
        debugLog = b;
        emit debugLogChanged();
    }
    Q_INVOKABLE bool getDebugLog(){
        return debugLog;
    }
    Q_PROPERTY(QString uWarning READ getUWarning WRITE setUWarning NOTIFY uWarningChanged)
public:
    explicit UL(QObject *parent = nullptr);

    QByteArray lba;

    QQmlApplicationEngine *_engine;
    Q_INVOKABLE void setEngine(QQmlApplicationEngine *e){
        _engine = e;
        //connect(_engine, SIGNAL(quit()), this, SLOT(engineQuited()));
    }
    Q_INVOKABLE void clearComponentCache(){
        _engine->clearComponentCache();
    }
    Q_INVOKABLE void addImportPath(const QByteArray p){
        _engine->addImportPath(p);
    }
    //<--Engine

    //-->UkStd
    QString uploadState;
    QString ukStd;
    QString stdErr;
    bool runCL;

    Q_INVOKABLE QString getUWarning(){
        return uWarning;
    }
    Q_INVOKABLE void setUWarning(QString uw){
        uWarning.clear();
        uWarning.append(uw);
        emit uWarningChanged();
    }
    Q_INVOKABLE int getPorc(){
        return porc;
    }
    Q_INVOKABLE void setPorc(int p, int mode){
        porc = p;
        emit porcChanged();
        if(porc>0){
            QByteArray porcent;
            if(mode==0){
                porcent.append("downloaded ");
            }
            if(mode==1){
                porcent.append("uploaded ");
            }
            porcent.append("%");
            porcent.append(QString::number(porc).toUtf8());
            log(porcent);
            }
    }
    Q_INVOKABLE QString getUploadState(){
        return uploadState;
    }
    Q_INVOKABLE void setUploadState(QString us){
        uploadState = us;
        emit uploadStateChanged();
    }
    QString getUkStd(){
        return ukStd;
    }
    void setUkStd(const QString s){
        setUkStd(s, false);
    }

    void setUkStd(const QString s, bool htmlEscaped){
        QString u="";
        if(htmlEscaped){
            u.append(s.toHtmlEscaped());
        }else{
            u.append(s);
        }
        u.append("\n");
        ukStd=u;
        if(debugLog){
            qDebug()<<s;
        }
        emit ukStdChanged();
    }
    Q_INVOKABLE QString getStdErr(){
        return stdErr;
    }
//    Q_INVOKABLE void setStdErr(QString s){
//        stdErr = s;
//        emit stdErrChanged();
//    }
    Q_INVOKABLE bool getRunCL(){
        return runCL;
    }
    Q_INVOKABLE void setRunCL(bool b){
        runCL = b;
        emit runCLChanged();
    }
    //<--UkStd

    Q_INVOKABLE void speak(const QString &text) {
        if (text.trimmed().isEmpty()) return;

#if defined(Q_OS_ANDROID)
        qDebug() << "[TTS Android] Recibido texto para reproducir:" << text;

        // Nota: En Android, si el módulo texttospeech de Qt no está enlazado por QMake,
        // la manera estándar de emitir voz sin crashear el hilo gráfico es mediante
        // un puente multimedia o asegurando que el motor de voz del sistema esté activo.
        // Actualmente el método está en blanco en esta plataforma.

#elif defined(Q_OS_LINUX)
        QStringList args;
        args << text;
        QProcess::startDetached("spd-say", args);
#endif
    }

    //Funciones JNI
//     Q_INVOKABLE void createRunikDesktopShortcut(const QString &shortcutId, const QString &shortLabel, const QString &paramValue, const QString iconPath) {
// #if defined(Q_OS_ANDROID)
//         // 1. Obtener contexto
//         QJniObject context = QNativeInterface::QAndroidApplication::context();
//         if (!context.isValid()) {
//             qWarning() << "Error: Contexto de Android no válido.";
//             return;
//         }

//         // 2. Verificar si el launcher soporta fijar accesos directos (Pin Shortcuts)
//         QJniObject shortcutManager = context.callObjectMethod(
//             "getSystemService",
//             "(Ljava/lang/String;)Ljava/lang/Object;",
//             QJniObject::fromString("shortcut").object<jstring>()
//             );

//         if (!shortcutManager.isValid()) {
//             qWarning() << "Error: ShortcutManager no disponible.";
//             return;
//         }

//         jboolean isPinSupported = shortcutManager.callMethod<jboolean>("isRequestPinShortcutSupported", "()Z");
//         if (!isPinSupported) {
//             qWarning() << "Aviso: Este Launcher no soporta la creación de accesos directos mediante Pin.";
//             return;
//         }

//         // 3. Crear el Intent utilizando el método getClass() del contexto actual (Sin hardcodear strings de rutas)
//         QJniObject javaClass = context.callObjectMethod("getClass", "()Ljava/lang/Class;");
//         if (!javaClass.isValid()) {
//             qWarning() << "Error: No se pudo obtener la clase de la actividad actual.";
//             return;
//         }

//         QJniObject intent("android/content/Intent", "(Landroid/content/Context;Ljava/lang/Class;)V",
//                           context.object(), javaClass.object());

//         intent.callObjectMethod("setAction", "(Ljava/lang/String;)Landroid/content/Intent;",
//                                 QJniObject::fromString("android.intent.action.VIEW").object<jstring>());

//         intent.callObjectMethod("putExtra", "(Ljava/lang/String;Ljava/lang/String;)Landroid/content/Intent;",
//                                 QJniObject::fromString("runik_param").object<jstring>(),
//                                 QJniObject::fromString(paramValue).object<jstring>());


//         // ... (después de configurar el setIntent en el builder)



//         // 4. Construir el ShortcutInfo
//         QJniObject builder("android/content/pm/ShortcutInfo$Builder", "(Landroid/content/Context;Ljava/lang/String;)V",
//                            context.object(), QJniObject::fromString(shortcutId).object<jstring>());

//         builder.callObjectMethod("setShortLabel", "(Ljava/lang/CharSequence;)Landroid/content/pm/ShortcutInfo$Builder;",
//                                  QJniObject::fromString(shortLabel).object<jstring>());

//         builder.callObjectMethod("setIntent", "(Landroid/content/Intent;)Landroid/content/pm/ShortcutInfo$Builder;",
//                                  intent.object());

//         // Opcional: Asignar un icono personalizado desde una ruta de archivo local
//         //QString iconPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/tu_icono.png"; // O la ruta absoluta donde tengas la imagen

//         QJniObject javaIconPath = QJniObject::fromString(iconPath);
//         QJniObject androidIcon = QJniObject::callStaticObjectMethod(
//             "android/graphics/drawable/Icon",
//             "createWithFilePath",
//             "(Ljava/lang/String;)Landroid/graphics/drawable/Icon;",
//             javaIconPath.object()
//             );

//         if (androidIcon.isValid()) {
//             builder.callObjectMethod(
//                 "setIcon",
//                 "(Landroid/graphics/drawable/Icon;)Landroid/content/pm/ShortcutInfo$Builder;",
//                 androidIcon.object()
//                 );
//             qDebug() << ">>> Icono personalizado cargado desde:" << iconPath;
//         } else {
//             qWarning() << ">>> No se pudo cargar el icono desde la ruta especificada, se usará el predeterminado.";
//         }

//         QJniObject shortcutInfo = builder.callObjectMethod("build", "()Landroid/content/pm/ShortcutInfo;");
//         if (!shortcutInfo.isValid()) {
//             qWarning() << "Error: No se pudo construir el ShortcutInfo.";
//             return;
//         }

//         // 5. Solicitar a Android que fije el acceso directo en el escritorio
//         jboolean success = shortcutManager.callMethod<jboolean>(
//             "requestPinShortcut",
//             "(Landroid/content/pm/ShortcutInfo;Landroid/content/IntentSender;)Z",
//             shortcutInfo.object(),
//             static_cast<jobject>(nullptr)
//             );

//         if (success) {
//             qDebug() << ">>> ÉXITO: Solicitud de acceso directo de escritorio enviada correctamente.";
//         } else {
//             qWarning() << ">>> RECHAZADO: El launcher o el sistema denegaron la creación del acceso directo.";
//         }
// #else
//         Q_UNUSED(shortcutId);
//         Q_UNUSED(shortLabel);
//         Q_UNUSED(paramValue);
// #endif
//     }

//


    Q_INVOKABLE void createRunikDesktopShortcut(const QString &shortcutId, const QString &shortLabel, const QString &paramValue, const QString &iconPath) {
#if defined(Q_OS_ANDROID)
        // 1. Obtener contexto
        QJniObject context = QNativeInterface::QAndroidApplication::context();
        if (!context.isValid()) {
            qWarning() << "Error: Contexto de Android no válido.";
            return;
        }

        // 2. Verificar si el launcher soporta fijar accesos directos
        QJniObject shortcutManager = context.callObjectMethod(
            "getSystemService",
            "(Ljava/lang/String;)Ljava/lang/Object;",
            QJniObject::fromString("shortcut").object<jstring>()
            );

        if (!shortcutManager.isValid()) {
            qWarning() << "Error: ShortcutManager no disponible.";
            return;
        }

        jboolean isPinSupported = shortcutManager.callMethod<jboolean>("isRequestPinShortcutSupported", "()Z");
        if (!isPinSupported) {
            qWarning() << "Aviso: Este Launcher no soporta la creación de accesos directos mediante Pin.";
            return;
        }

        // 3. Cargar la imagen desde el archivo de caché indicado por iconPath usando BitmapFactory
        QJniObject androidIcon;
        if (!iconPath.isEmpty() && QFile::exists(iconPath)) {
            // Asegurar formato de ruta local limpia para Android
            QString cleanPath = iconPath;
            if (cleanPath.startsWith("file://")) {
                cleanPath.remove(0, 7);
            }

            QJniObject jPath = QJniObject::fromString(cleanPath);
            QJniObject bitmap = QJniObject::callStaticObjectMethod(
                "android/graphics/BitmapFactory",
                "decodeFile",
                "(Ljava/lang/String;)Landroid/graphics/Bitmap;",
                jPath.object()
                );

            if (bitmap.isValid()) {
                androidIcon = QJniObject::callStaticObjectMethod(
                    "android/graphics/drawable/Icon",
                    "createWithBitmap",
                    "(Landroid/graphics/Bitmap;)Landroid/graphics/drawable/Icon;",
                    bitmap.object()
                    );
                qDebug() << ">>> Icono cargado exitosamente desde el caché:" << cleanPath;
            } else {
                qWarning() << ">>> ADVERTENCIA: No se pudo decodificar el Bitmap desde la ruta:" << cleanPath;
            }
        } else {
            qWarning() << ">>> ADVERTENCIA: iconPath está vacío o el archivo no existe en:" << iconPath;
        }

        // 4. Crear el Intent
        QJniObject javaClass = context.callObjectMethod("getClass", "()Ljava/lang/Class;");
        if (!javaClass.isValid()) {
            qWarning() << "Error: No se pudo obtener la clase de la actividad actual.";
            return;
        }

        QJniObject intent("android/content/Intent", "(Landroid/content/Context;Ljava/lang/Class;)V",
                          context.object(), javaClass.object());

        intent.callObjectMethod("setAction", "(Ljava/lang/String;)Landroid/content/Intent;",
                                QJniObject::fromString("android.intent.action.VIEW").object<jstring>());

        intent.callObjectMethod("putExtra", "(Ljava/lang/String;Ljava/lang/String;)Landroid/content/Intent;",
                                QJniObject::fromString("runik_param").object<jstring>(),
                                QJniObject::fromString(paramValue).object<jstring>());

        // 5. Construir el ShortcutInfo
        QJniObject builder("android/content/pm/ShortcutInfo$Builder", "(Landroid/content/Context;Ljava/lang/String;)V",
                           context.object(), QJniObject::fromString(shortcutId).object<jstring>());

        builder.callObjectMethod("setShortLabel", "(Ljava/lang/CharSequence;)Landroid/content/pm/ShortcutInfo$Builder;",
                                 QJniObject::fromString(shortLabel).object<jstring>());

        builder.callObjectMethod("setIntent", "(Landroid/content/Intent;)Landroid/content/pm/ShortcutInfo$Builder;",
                                 intent.object());

        if (androidIcon.isValid()) {
            builder.callObjectMethod(
                "setIcon",
                "(Landroid/graphics/drawable/Icon;)Landroid/content/pm/ShortcutInfo$Builder;",
                androidIcon.object()
                );
            qDebug() << ">>> Icono personalizado asignado correctamente al shortcut.";
        }

        QJniObject shortcutInfo = builder.callObjectMethod("build", "()Landroid/content/pm/ShortcutInfo;");
        if (!shortcutInfo.isValid()) {
            qWarning() << "Error: No se pudo construir el ShortcutInfo.";
            return;
        }

        // 6. Solicitar a Android que fije el acceso directo
        jboolean success = shortcutManager.callMethod<jboolean>(
            "requestPinShortcut",
            "(Landroid/content/pm/ShortcutInfo;Landroid/content/IntentSender;)Z",
            shortcutInfo.object(),
            static_cast<jobject>(nullptr)
            );

        if (success) {
            qDebug() << ">>> ÉXITO: Solicitud de acceso directo de escritorio enviada correctamente.";
        } else {
            qWarning() << ">>> RECHAZADO: El launcher o el sistema denegaron la creación del acceso directo.";
        }
#else
        Q_UNUSED(shortcutId);
        Q_UNUSED(shortLabel);
        Q_UNUSED(paramValue);
        Q_UNUSED(iconPath);
#endif
    }

    // true si ya hay un ícono de Runik en la pantalla de inicio con ese texto en su id o en
    // su pedido (ej. "movete"). Ver IconosEscritorio.java
    Q_INVOKABLE bool runikDesktopShortcutExists(const QString &texto) {
#if defined(Q_OS_ANDROID)
        QJniObject context = QNativeInterface::QAndroidApplication::context();
        if (!context.isValid()) return false;
        QJniObject jTexto = QJniObject::fromString(texto);
        return QJniObject::callStaticMethod<jboolean>("org/unikode/runik/IconosEscritorio", "existe",
                                                      "(Landroid/content/Context;Ljava/lang/String;)Z",
                                                      context.object(), jTexto.object());
#else
        Q_UNUSED(texto);
        return false;
#endif
    }

    //--->Variables
    QString initStdString;
    bool debugLog;
    QStringList uErrors;
    QString uWarning;
    int porc;
    //<--Variables

    //Funciones de Sistema de Archivos
    Q_INVOKABLE void cd(const QString &path);
    Q_INVOKABLE bool deleteFolder(const QString &path);
    Q_INVOKABLE QString currentFolderPath();
    Q_INVOKABLE QString currentFolderName();
    Q_INVOKABLE bool deleteFile(QByteArray f);
    Q_INVOKABLE bool setFile(QByteArray fileName, QByteArray fileData);
    Q_INVOKABLE bool setFile(QByteArray fileName, QByteArray fileData, QByteArray codec);
    Q_INVOKABLE QString getFile(QByteArray n);
    Q_INVOKABLE bool folderExist(const QString &path);
    Q_INVOKABLE bool fileExist(QByteArray fileName);
    Q_INVOKABLE QList<QString> getFileList(QByteArray folder, const QStringList types);
    Q_INVOKABLE bool cpFile(const QString &origen, const QString &destino) {
        // 1. Verificar si el archivo de origen existe
        if (!QFile::exists(origen)) {
            qWarning() << ">>> cpFile Error: El archivo de origen no existe:" << origen;
            return false;
        }

        // 2. Asegurarse de que el directorio de destino exista
        QFileInfo destFileInfo(destino);
        QDir destDir = destFileInfo.dir();
        if (!destDir.exists()) {
            if (!destDir.mkpath(".")) {
                qWarning() << ">>> cpFile Error: No se pudo crear el directorio de destino:" << destDir.path();
                return false;
            }
        }

        // 3. Si ya existe un archivo en el destino, eliminarlo para permitir la sobrescritura limpia
        if (QFile::exists(destino)) {
            if (!QFile::remove(destino)) {
                qWarning() << ">>> cpFile Error: No se pudo sobrescribir/eliminar el archivo existente en destino:" << destino;
                return false;
            }
        }

        // 4. Ejecutar la copia
        if (QFile::copy(origen, destino)) {
            qDebug() << ">>> cpFile ÉXITO: Archivo copiado correctamente de" << origen << "a" << destino;
            return true;
        } else {
            qWarning() << ">>> cpFile Error: Falló la operación QFile::copy.";
            return false;
        }
    }
    Q_INVOKABLE QString getRunikLaunchParameter() {
#if defined(Q_OS_ANDROID)
        QJniObject context = QNativeInterface::QAndroidApplication::context();
        if (!context.isValid()) return QString();

        // Obtener la Activity actual
        QJniObject activity = QJniObject::callStaticObjectMethod(
            "org/qtproject/qt/android/QtNative",
            "activity",
            "()Landroid/app/Activity;"
            );
        if (!activity.isValid()) return QString();

        // Obtener el Intent que inició la actividad
        QJniObject intent = activity.callObjectMethod("getIntent", "()Landroid/content/Intent;");
        if (!intent.isValid()) return QString();

        // Leer el extra "runik_param" que definimos al crear el shortcut
        QJniObject jParam = intent.callObjectMethod(
            "getStringExtra",
            "(Ljava/lang/String;)Ljava/lang/String;",
            QJniObject::fromString("runik_param").object<jstring>()
            );

        if (jParam.isValid()) {
            return jParam.toString();
        }
#else
        // En escritorio: otra instancia lanzada con -runik_param=... (ver INSTANCIAS.md)
        const QStringList args = QCoreApplication::arguments();
        for (const QString &a : args) {
            if (a.startsWith(QStringLiteral("-runik_param=")))
                return a.mid(13);
        }
#endif
        return QString();
    }
    Q_INVOKABLE bool isStorageManagerGranted();
    Q_INVOKABLE void checkPermissions();
#ifdef Q_OS_ANDROID
    Q_INVOKABLE QString getAndroidPublicDocumentsPath();
#endif
    Q_INVOKABLE bool mkdir(const QString &path);
    Q_INVOKABLE bool isFolder(const QString &folder);
    Q_INVOKABLE QList<QString> getFolderFileList(const QByteArray folder);

    //Funciones Sqlite
    Q_INVOKABLE bool sqliteInit(QString pathName);
    Q_INVOKABLE bool sqlQuery(QString query);
    Q_INVOKABLE QList<QObject *> getSqlData(QString query);
    Q_INVOKABLE bool mysqlInit(QString hostName, QString dataBaseName, QString userName, QString password, int firtOrSecondDB);
    Q_INVOKABLE void setMySqlDatabase(QString databaseName, int firtOrSecondDB);
    Q_INVOKABLE void sqliteClose();


    //Funciones Restart
    // Reinicia Runik y le pasa "param" (como un acceso directo). Ver ENLACES.md
    Q_INVOKABLE void reiniciar(const QString &param);
    // Pedido pendiente de un enlace runik:// ("git=https://github.com/..."), o ""
    Q_INVOKABLE QString tomarEnlace();
    Q_INVOKABLE void restart(const QStringList &args, const QString &newWorkingDirectory);
    Q_INVOKABLE void restartApp();
    Q_INVOKABLE void restartApp(QString args);
    Q_INVOKABLE bool run(QString commandLine);
    Q_INVOKABLE bool run(QString commandLine, bool waitingForFinished, int milliseconds);
    Q_INVOKABLE void writeRun(QString data);
    Q_INVOKABLE bool runOut(QString lineaDeComando);
    Q_INVOKABLE void salidaRun();
    Q_INVOKABLE void salidaRunError();
    Q_INVOKABLE void finalizaRun(int e);
    Q_INVOKABLE void log(QByteArray d);
    Q_INVOKABLE void log(QByteArray d, bool htmlEscaped);
    Q_INVOKABLE void sleep(int ms);
    Q_INVOKABLE QString getPath(int path);
    Q_INVOKABLE QString encData(QByteArray d, QString user, QString key);
    Q_INVOKABLE QString decData(QByteArray d0, QString user, QString key);
    Q_INVOKABLE QQuickWindow *mainWindow(int n);
    Q_INVOKABLE void setProperty(const QString name, const QVariant &value);
    Q_INVOKABLE QVariant getProperty(const QString name);
    Q_INVOKABLE int getEngineObjectsCount();
    Q_INVOKABLE bool isRPI();

    //Funciones Network
    Q_INVOKABLE QByteArray getHttpFile(QByteArray url);
    Q_INVOKABLE QStringList getLocalIps();
    void httpReadyRead();
    Q_INVOKABLE void downloadGitHubZip(const QString &url, const QString &outputFileName = "downloaded.zip");
    Q_INVOKABLE bool uncompressZip(const QString &zipFilePath, const QString &destinationDir);


    Q_INVOKABLE void sendFile(QString file, QString phpReceiver);
    void uploadProgress(qint64 bytesSend, qint64 bytesTotal);
    //void downloadProgress(qint64 bytesSend, qint64 bytesTotal);
    void sendFinished();
    bool startWSS(QByteArray ip,  int port, QByteArray serverName);


signals:
    void log();
    void uWarningChanged();
    void porcChanged();
    void uploadStateChanged();
    void ukStdChanged();
    void stdErrChanged();
    void debugLogChanged();
    void runCLChanged();

    void downloadProgress(qint64 bytesReceived, qint64 bytesTotal);
    void downloadFinished(bool success, QString filePath);

private slots:
    QString encPrivateData(QByteArray d, QString user, QString key);
    QString decPrivateData(QByteArray d0, QString user, QString key);

    QString compData(QString d);
    QString desCompData(QString d);


private:
    QNetworkAccessManager *networkManager;
    QSqlDatabase db;
    QSqlDatabase firstDB;
    QSqlDatabase secondDB;
    QStringList lsim;//=QStringList()<<"g"<<"h,i,j,k,l,m,n,o,p,q,r,s,t,u,v,w,x,y,z";
    QStringList lnum;//=QStringList("11,33,66,77,88,99,20,30,40,60,70,80,90,12,21,57,82,92,84,72");
    QString h;

    //UnikSqliteCrypto dbc;

   QString uZipUrl;
   QString uZipLocalLocation;
   qint64 uZipSize;
   int uZipSizeReg;
   bool doResume;
   bool httpRequestAborted;
   bool retried;
   int bytesWritten;
   QNetworkReply *reply2;
   QNetworkAccessManager *qnam;
   QFile *file;
   QByteArray dzip;

    //QQuickItem itemLogView;

    QProcess *proc;

    QNetworkReply *respuentaSendDatos;
    QImage *frame;

    //Variables de Imagen
    //UnikImageProvider *uip;

    //Variables Multimedia
    //QMediaPlayer *mPlayer;
    QBuffer *mBuffer;
    QByteArray databuf;



#ifndef Q_OS_ANDROID
#ifdef __arm__
    mmapGpio *rpiGpio;
#endif
#endif


};

#endif // UL_H
