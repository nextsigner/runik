#include "ul.h"
#include <QVariant>

#include <JlCompress.h> // O #include <quazip/JlCompress.h> según tu instalación
#include <cstdlib>

UL::UL(QObject *parent) : QObject(parent)
{
    networkManager = new QNetworkAccessManager(this);
}

void UL::cd(const QString &path)
{
    QDir dir; // QDir con el directorio de trabajo actual

    // Verifica si la ruta existe y es un directorio
    QDir targetDir(path);
    if (!targetDir.exists() || !targetDir.isReadable()) { // También verificamos si es legible
        qWarning() << "No se puede cambiar al directorio:" << path << "- El directorio no existe o no es accesible.";
        //emit currentDirectoryChanged(path, false);
        return;
    }

    // Intenta cambiar el directorio de trabajo actual
    if (dir.setCurrent(path)) {
        //qDebug() << "Directorio de trabajo cambiado a:" << dir.currentPath();
        //emit currentDirectoryChanged(dir.currentPath(), true);
    } else {
        qWarning() << "Error al cambiar el directorio de trabajo a:" << path;
        //emit currentDirectoryChanged(path, false);
    }
}
bool UL::deleteFolder(const QString &path)
{
    QDir dir(path);

    // Verifica si el directorio existe
    if (!dir.exists()) {
        qWarning() << "El directorio no existe:" << path;
        //emit directoryRemoved(path, false); // Emite la señal con fallo
        return false;
    }

    // Intenta eliminar el directorio y su contenido recursivamente
    // (Esto funciona tanto en Linux como en Windows)
    if (dir.removeRecursively()) {
        qDebug() << "Directorio eliminado exitosamente:" << path;
        //emit directoryRemoved(path, true); // Emite la señal con éxito
        return true;
    } else {
        qWarning() << "Error al eliminar el directorio:" << path;
        // Puedes agregar más detalles sobre el error si es necesario
        // QDirF:Recursively() puede fallar por permisos, archivos abiertos, etc.
        //emit directoryRemoved(path, false); // Emite la señal con fallo
        return false;
    }
}

QString UL::currentFolderPath()
{
    QString currentPath = QDir::currentPath(); // Obtiene el directorio de trabajo actual

    //qDebug() << "Directorio de trabajo actual:" << currentPath;
    //emit currentFolderPathRetrieved(currentPath); // Emite la señal con la ruta (opcional)

    return currentPath;
}

QString UL::currentFolderName()
{
    QDir f(QDir::currentPath());
    return f.dirName();
}
bool UL::deleteFile(QByteArray f)
{
    QFile arch(f);
    return arch.remove();
}

bool UL::setFile(QByteArray fileName, QByteArray fileData)
{
    return setFile(fileName, fileData, "UTF-8");
}

bool UL::setFile(QByteArray fileName, QByteArray fileData, QByteArray codec)
{
    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly)) {
        lba="";
        lba.append("Cannot open file for writing: ");
        lba.append(file.errorString().toUtf8());
        //u.log(lba);
        return false;
    }
    QTextStream out(&file);
    //out.setCodec(codec);
    out << fileData;
    file.close();
    return true;
}

QString UL::getFile(QByteArray n)
{
    QString r;
    QFile file(n);
    if(!file.open(QIODevice::ReadOnly | QIODevice::Text)){
        return "error";
    }
    return file.readAll();
}

bool UL::folderExist(const QString &path)
{
    QDir dir(path);
    bool exists = dir.exists(); // <-- Aquí es donde se verifica la existencia

    if (exists) {
        log("La carpeta existe:");
    } else {
        log("La carpeta NO existe, creando con mkdir()...");
    }
    //emit folderExistenceChecked(path, exists); // Emite la señal con el resultado (opcional)
    return exists;
}
bool UL::fileExist(QByteArray fileName)
{
    QFile a(fileName);
    if(!a.exists()){
        QFile a2(QString(fileName).replace("\"", ""));
        if(a2.exists()){
            return a2.exists();
        }
    }
    return a.exists();
}


QList<QString> UL::getFileList(QByteArray folder, const QStringList types)
{
    QList<QString> list;
    QString path = QString::fromUtf8(folder);

    // Si la ruta no es absoluta y no tiene prefijo, y estamos en Android,
    // podríamos estar queriendo entrar a assets.
    // Pero lo ideal es pasarle "assets:/NombreCarpeta" desde QML.

    QDirIterator it(path, types, QDir::Files);
    while (it.hasNext()) {
        list.append(it.next()); // Esto devuelve la ruta completa
        // Si solo quieres el nombre del archivo:
        // list.append(it.fileName());
    }

    return list;
}

bool UL::sqliteInit(QString pathName)
{
    bool ret=false;
    if(db.isOpen()){
        db.close();
    }
    db = QSqlDatabase::addDatabase("QSQLITE");
    QByteArray rutaBD;
    rutaBD.append(pathName.toUtf8());
    db.setDatabaseName(rutaBD.constData());
    if(!db.open()){
        if(debugLog){
            lba="";
            lba.append("Sqlite open error");
            log(lba);
        }
    }else{
        if(debugLog){
            lba="";
            lba.append("Sqlite open ");
            lba.append(rutaBD);
            log(lba);
        }
    }
    return ret;
}

bool UL::sqlQuery(QString query)
{
    QSqlQuery q;
    q.prepare(query);
    if(q.exec()){
        if(debugLog){
            lba="";
            lba.append("sql query exec: ");
            lba.append(query.toUtf8());
            log(lba);

            QByteArray d;
            d.append("sql query exec: ");
            d.append(query.toUtf8());
            //d.append("AAA");//append(query.constData());
            log(d);
        }
        return true;
    }
    if(debugLog){
        lba="";
        lba.append("Last command sqlite failed: ");
        lba.append(QString(query).toUtf8());
        lba.append(" \nError SQL! ");
        lba.append(q.lastError().text().toUtf8());
        log(lba);
    }
    return false;
}

QList<QObject *> UL::getSqlData(QString query)
{
    QList<QObject*> ret;
    QSqlQuery consultar;
    consultar.prepare(query);
    int cantcols=0;
    if(consultar.exec()){
        cantcols = consultar.record().count();
        ret.clear();
        if(debugLog){
            qDebug()<<"Sql query is exec...";
            qInfo("Sql query is exec...");
            QString cc;
            cc.append("Column count: ");
            cc.append(QString::number(cantcols));
            qInfo()<<cc;
        }
        int v=0;
        while (consultar.next()) {
            Row *r = new Row(this);
            for (int i = 0; i < cantcols; ++i) {
                r->col.append(consultar.value(i).toString());
                v++;
            }
            ret.append(r);
        }
        if(debugLog){
            QByteArray cc;
            cc.append("Row count result: ");
            cc.append(QString::number(v).toUtf8());
            cc.append(" ");
            cc.append("Column count result: ");
            cc.append(QString::number(cantcols).toUtf8());
            log(cc);
        }
    }else{
        if(debugLog){
            lba="";
            lba.append("Sql query no exec: ");
            lba.append(consultar.lastError().text().toUtf8());
            log(lba);
        }
    }
    return ret;
}

bool UL::mysqlInit(QString hostName, QString dataBaseName, QString userName, QString password, int firtOrSecondDB)
{
    bool ret=false;
    if(firtOrSecondDB==1){
        firstDB = QSqlDatabase::addDatabase("QMYSQL");
        firstDB.setHostName(hostName);
        firstDB.setDatabaseName(dataBaseName);
        firstDB.setUserName(userName);
        firstDB.setPassword(password);
        bool o=firstDB.open();
        qDebug()<<"Open: "<<o;
        ret = o;

    }else{
        secondDB = QSqlDatabase::addDatabase("QMYSQL");
        secondDB.setHostName(hostName);
        secondDB.setDatabaseName(dataBaseName);
        secondDB.setUserName(userName);
        secondDB.setPassword(password);
        ret = secondDB.open();
    }
    return ret;
}

void UL::setMySqlDatabase(QString databaseName, int firtOrSecondDB)
{
    if(firtOrSecondDB==1){
        firstDB.setDatabaseName(databaseName);
    }else{
        secondDB.setDatabaseName(databaseName);
    }
}

void UL::sqliteClose()
{
    db.removeDatabase(QSqlDatabase::database().connectionName());
    db.close();

}
bool UL::isStorageManagerGranted()
{
#ifdef Q_OS_ANDROID
    // isExternalStorageManager() existe recién desde Android 11 (API 30).
    // En Android 10 o menor (ej. radio del auto) se usa el permiso clásico de escritura.
    if (QNativeInterface::QAndroidApplication::sdkVersion() < 30) {
        QPermission storagePerm = QVariant::fromValue(QString("android.permission.WRITE_EXTERNAL_STORAGE")).value<QPermission>();
        return qApp->checkPermission(storagePerm) == Qt::PermissionStatus::Granted;
    }
    // 1. Invocamos a android.os.Environment.isExternalStorageManager()
    // Esta es la forma oficial de saber si tenemos el permiso de "Administrar todos los archivos"
    jboolean granted = QJniObject::callStaticMethod<jboolean>(
        "android/os/Environment",
        "isExternalStorageManager"
        );

    return (granted == JNI_TRUE);
#else
    // Si no es Android (Linux/Windows), asumimos que tenemos permiso para manejar nuestros archivos
    return true;
#endif
}

void UL::checkPermissions()
{
#ifdef Q_OS_ANDROID
    // 1. Creamos el permiso usando un QVariant con el nombre del permiso de Android.
    // Esto es compatible con Qt 6 y no requiere headers de Android.
    QString permName = "android.permission.WRITE_EXTERNAL_STORAGE";
    QPermission storagePerm = QVariant::fromValue(permName).value<QPermission>();

    // 2. Verificamos el estado
    auto status = qApp->checkPermission(storagePerm);

    if (status == Qt::PermissionStatus::Undetermined) {
        qDebug() << "zoolandv2: Estado indeterminado, solicitando...";
        qApp->requestPermission(storagePerm, [](const QPermission &p) {
            if (p.status() == Qt::PermissionStatus::Granted) {
                qDebug() << "zoolandv2: Permiso concedido exitosamente.";
            } else {
                qWarning() << "zoolandv2: El usuario denegó el permiso.";
            }
        });
    } else if (status == Qt::PermissionStatus::Granted) {
        qDebug() << "zoolandv2: Permiso ya concedido previamente.";
    } else {
        qWarning() << "zoolandv2: Permiso denegado permanentemente.";
    }
#endif
#ifdef Q_OS_ANDROID
    // "Acceso a todos los archivos" existe recién desde Android 11 (API 30).
    // En Android 10 el campo Settings.ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION
    // no existe y leerlo dejaba una excepción JNI pendiente que cerraba Runik al abrir.
    if (QNativeInterface::QAndroidApplication::sdkVersion() < 30)
        return;
    // 1. Obtener el nombre del paquete nativo (Package Name)
    QJniObject context = QNativeInterface::QAndroidApplication::context();
    QString packageName = context.callObjectMethod("getPackageName", "()Ljava/lang/String;").toString();

    // 2. Preparar el URI: "package:org.unikode.zool"
    QJniObject packageUri = QJniObject::callStaticObjectMethod(
        "android/net/Uri",
        "parse",
        "(Ljava/lang/String;)Landroid/net/Uri;",
        QJniObject::fromString("package:" + packageName).object());

    // 3. Crear el Intent para la configuración de "All Files Access"
    // Settings.ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION
    QJniObject intent("android/content/Intent", "(Ljava/lang/String;Landroid/net/Uri;)V",
                      QJniObject::fromString("android.settings.MANAGE_APP_ALL_FILES_ACCESS_PERMISSION").object(),
                      packageUri.object());

    // 4. Lanzar la actividad
    if (intent.isValid()) {
        QNativeInterface::QAndroidApplication::runOnAndroidMainThread([intent]() {
            QJniObject activity = QNativeInterface::QAndroidApplication::context();
            // En Android, el context a menudo se puede usar para startActivity
            activity.callMethod<void>("startActivity", "(Landroid/content/Intent;)V", intent.object());
        });
        qDebug() << "zoolandv2: Abriendo configuración de permisos de archivos...";
    }
#endif
}

#ifdef Q_OS_ANDROID
QString UL::getAndroidPublicDocumentsPath() {
    // Obtenemos la ruta mediante el Environment de Android
    // Equivale a: Environment.getExternalStoragePublicDirectory(Environment.DIRECTORY_DOCUMENTS)
    QJniObject dirType = QJniObject::getStaticObjectField(
        "android/os/Environment", "DIRECTORY_DOCUMENTS", "Ljava/lang/String;");

    QJniObject publicDir = QJniObject::callStaticObjectMethod(
        "android/os/Environment",
        "getExternalStoragePublicDirectory",
        "(Ljava/lang/String;)Ljava/io/File;",
        dirType.object());

    if (publicDir.isValid()) {
        QString path = publicDir.callObjectMethod("getAbsolutePath", "()Ljava/lang/String;").toString();

        // Creamos tu subcarpeta ZoolData
        QDir dir(path);
        if (!dir.exists("Zool")) {
            dir.mkpath("Zool");
        }
        return dir.absoluteFilePath("Zool");
    }

    return QString(); // Error al obtener la ruta
}
#endif

    bool UL::mkdir(const QString &path)
{
    QDir dir(path);

    // Verifica si el directorio ya existe
    if (dir.exists()) {
        qWarning() << "El directorio ya existe:" << path;
        //emit directoryCreated(path, false); // Emite la señal con fallo (ya existe)
        return false;
    }

    // Intenta crear el directorio.
    // QDir::mkpath() es preferible a QDir::mkdir() porque crea todos los directorios
    // intermedios necesarios si no existen (similar a 'mkdir -p' en Linux).
    if (dir.mkpath(path)) {
        qDebug() << "Directorio creado exitosamente:" << path;
        //emit directoryCreated(path, true); // Emite la señal con éxito
        return true;
    } else {
        qWarning() << "Error al crear el directorio:" << path;
        // Esto podría fallar por permisos insuficientes o si la ruta es inválida.
        //emit directoryCreated(path, false); // Emite la señal con fallo
        return false;
    }
}

bool UL::isFolder(const QString &folder)
{
          QFileInfo archivoInfo(folder);
          return archivoInfo.isDir();
}

QList<QString> UL::getFolderFileList(const QByteArray folder)
{
    QList<QString> ret;
    QDir d(folder);
    for (int i=0;i<d.entryList().length();i++) {
        ret.append(d.entryList().at(i));
    }
    return  ret;
}

void UL::restart(const QStringList &args, const QString &newWorkingDirectory)
{
    Q_UNUSED(args);
    Q_UNUSED(newWorkingDirectory);

    qDebug() << "Programando reinicio seguro en Android...";

    // 1. Obtener el contexto de Android
    QJniObject context = QNativeInterface::QAndroidApplication::context();
    if (!context.isValid()) {
        qWarning() << "No se pudo obtener el contexto de Android.";
        return;
    }

    // 2. Obtener el paquete y su Intent de lanzamiento
    QJniObject packageName = context.callObjectMethod("getPackageName", "()Ljava/lang/String;");
    QJniObject packageManager = context.callObjectMethod("getPackageManager", "()Landroid/content/pm/PackageManager;");

    if (!packageManager.isValid() || !packageName.isValid()) {
        qWarning() << "No se pudo acceder al PackageManager.";
        return;
    }

    QJniObject launchIntent = packageManager.callObjectMethod(
        "getLaunchIntentForPackage",
        "(Ljava/lang/String;)Landroid/content/Intent;",
        packageName.object<jstring>()
        );

    if (!launchIntent.isValid()) {
        qWarning() << "No se pudo obtener el Intent de lanzamiento.";
        return;
    }

    // Limpiar tareas anteriores para evitar duplicar pilas de actividades
    jint intentFlags = 0x4000000 | 0x10000000 | 0x00008000; // CLEAR_TASK | NEW_TASK | CLEAR_TOP
    launchIntent.callObjectMethod("addFlags", "(I)Landroid/content/Intent;", intentFlags);

    // 3. Crear el PendingIntent
    jint pendingFlags = 0x04000000 | 0x08000000; // FLAG_IMMUTABLE | FLAG_UPDATE_CURRENT
    QJniObject pendingIntent = QJniObject::callStaticObjectMethod(
        "android/app/PendingIntent",
        "getActivity",
        "(Landroid/content/Context;ILandroid/content/Intent;I)Landroid/app/PendingIntent;",
        context.object<jobject>(),
        0,
        launchIntent.object<jobject>(),
        pendingFlags
        );

    if (!pendingIntent.isValid()) {
        qWarning() << "No se pudo crear el PendingIntent.";
    } else {
        // 4. Configurar el AlarmManager para que dispare el arranque en 400 ms
        QJniObject alarmManager = context.callObjectMethod(
            "getSystemService",
            "(Ljava/lang/String;)Ljava/lang/Object;",
            QJniObject::fromString("alarm").object<jstring>()
            );

        if (alarmManager.isValid()) {
            jlong currentTime = QJniObject::callStaticMethod<jlong>("java/lang/System", "currentTimeMillis");
            jlong triggerTime = currentTime + 400;
            jint alarmType = 0; // AlarmManager.RTC

            alarmManager.callMethod<void>(
                "set",
                "(IJLandroid/app/PendingIntent;)V",
                alarmType,
                triggerTime,
                pendingIntent.object<jobject>()
                );
            qDebug() << "Alarma de sistema configurada con éxito.";
        }
    }

    // 5. Cierre suave: En lugar de matar el proceso por la fuerza con std::exit,
    // programamos la salida de Qt a través del event loop unos milisegundos después
    // para que el motor gráfico cierre sus hilos ordenadamente.
    QTimer::singleShot(100, []() {
        QCoreApplication::quit();
    });
}

void UL::restartApp()
{

#ifndef Q_OS_ANDROID
#ifndef Q_OS_IOS
    qApp->quit();
    //QProcess::startDetached(qApp->arguments()[0], qApp->arguments());
    QProcess::startDetached(qApp->arguments()[0], QStringList());
#endif
#else
    //qApp->quit();
    //QProcess::startDetached(qApp->arguments()[0], qApp->arguments());

    /*auto activity = QtAndroid::androidActivity();
    auto packageManager = activity.callObjectMethod("getPackageManager", "()Landroid/content/pm/PackageManager;");

    auto activityIntent = packageManager.callObjectMethod("getLaunchIntentForPackage",
                                                          "(Ljava/lang/String;)Landroid/content/Intent;",
                                                          activity.callObjectMethod("getPackageName",
                                                                                    "()Ljava/lang/String;").object());

    auto pendingIntent = QAndroidJniObject::callStaticObjectMethod("android/app/PendingIntent", "getActivity",
                                                                   "(Landroid/content/Context;ILandroid/content/Intent;I)Landroid/app/PendingIntent;",
                                                                   activity.object(), jint(0), activityIntent.object(),
                                                                   QAndroidJniObject::getStaticField<jint>("android/content/Intent",
                                                                                                           "FLAG_ACTIVITY_CLEAR_TOP"));

    auto alarmManager = activity.callObjectMethod("getSystemService",
                                                  "(Ljava/lang/String;)Ljava/lang/Object;",
                                                  QAndroidJniObject::getStaticObjectField("android/content/Context",
                                                                                          "ALARM_SERVICE",
                                                                                          "Ljava/lang/String;").object());

    alarmManager.callMethod<void>("set",
                                  "(IJLandroid/app/PendingIntent;)V",
                                  QAndroidJniObject::getStaticField<jint>("android/app/AlarmManager", "RTC"),
                                  jlong(QDateTime::currentMSecsSinceEpoch() + 1500), pendingIntent.object());

    qApp->quit();*/
#endif
    //emit restartingApp();
}

void UL::restartApp(QString args)
{
    qApp->quit();
    QStringList al = args.split(",");
    qDebug()<<"Restarting executable "<<qApp->applicationFilePath();
#ifdef Q_OS_LINUX
    QProcess::startDetached(qApp->applicationFilePath(), al);
#else
    QProcess::startDetached(qApp->arguments()[0], al);
#endif
}

bool UL::run(QString commandLine){
    return run(commandLine, false, 0);
}

bool UL::run(QString commandLine, bool waitingForFinished, int milliseconds)
{
#ifndef Q_OS_ANDROID
    proc = new QProcess(this);
    connect(proc, SIGNAL(readyReadStandardOutput()),this, SLOT(salidaRun()));
    connect(proc, SIGNAL(readyReadStandardError()),this, SLOT(salidaRunError()));
    proc->start(commandLine);
    //proc->start("sh",QStringList() << "-c" << "ls");
    if(waitingForFinished){
        if (!proc->waitForFinished(milliseconds)){
            qDebug() << "timeout .. ";
        }
    }
    if(proc->isOpen()){
        setRunCL(true);
        QString msg;
        msg.append("Run: ");
        msg.append(commandLine);
        setUkStd(msg);
        return true;
    }else{
        QString msg;
        msg.append("No Run: ");
        msg.append(commandLine);
        setUkStd(msg);
        setRunCL(false);
    }
#endif
    return false;
}

void UL::writeRun(QString data)
{
    proc->write(data.toUtf8());
}

bool UL::runOut(QString lineaDeComando)
{
#ifndef Q_OS_ANDROID
    proc = new QProcess(this);
    connect(proc, SIGNAL(readyReadStandardOutput()),this, SLOT(salidaRun()));
    connect(proc, SIGNAL(readyReadStandardError()),this, SLOT(salidaRunError()));
    proc->startDetached(lineaDeComando);
    if(proc->isOpen()){
        setRunCL(true);
        qInfo()<<"Ejecutando "<<lineaDeComando;
        return true;
    }else{
        qInfo()<<"No se està ejecutando "<<lineaDeComando;
        setRunCL(false);
    }
#endif
    return false;
}

void UL::salidaRun()
{
    log(proc->readAllStandardOutput());
}

void UL::salidaRunError()
{
    log(proc->readAllStandardError());
}

void UL::finalizaRun(int e)
{
    QByteArray s;
    s.append("command line finished with status ");
    s.append(QString::number(e).toUtf8());
    log(s);
    proc->close();
}

void UL::log(QByteArray d)
{
    log(d, false);
}

void UL::log(QByteArray d, bool htmlEscaped)
{
    QString d2;
    d2.append(d);
    /*if(!_engine->rootContext()->property("setInitString").toBool()){
        initStdString.append(d2);
        initStdString.append("\n");
    }*/
    setUkStd(d2, htmlEscaped);
}

void UL::sleep(int ms)
{
    QThread::sleep(ms);
}

QString UL::getPath(int path)
{
    QString r=".";
    if(path==0){//App location Name
        r="";
        r.append(qApp->applicationDirPath());
        r.append("/");
        r.append(QFileInfo(QCoreApplication::applicationFilePath()).fileName());
    }
#ifdef Q_OS_WIN
    if(path==1){//App location
        r = qApp->applicationDirPath();
    }
#endif
#ifdef Q_OS_OSX
    if(path==1){//App location
        r = qApp->applicationDirPath();
    }
#endif
#ifdef Q_OS_LINUX
    if(path==1){//App location
        //r = QDir::currentPath();
        r = qApp->applicationDirPath();
    }
#endif
    if(path==2){//Temp location
        r = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
        //qInfo()<<"getPath(2): "<<r;
    }
    if(path==3){//Doc location
#ifndef Q_OS_ANDROID
        r = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
#else
        //r="/sdcard/Documents";
        QStringList systemEnvironment = QProcess::systemEnvironment();
        bool sdcard=false;
        for (int i = 0; i < systemEnvironment.size(); ++i) {
            QString cad;
            cad.append(systemEnvironment.at(i));
            if(cad.contains("EXTERNAL_STORAGE=/sdcard")){
                sdcard=true;
            }
        }
        qInfo()<<"uap systemEnvironment: "<<systemEnvironment;
        qInfo()<<"uap sdcard: "<<sdcard;
        if(sdcard){
            r="/sdcard/Documents";
        }else{
            r="/storage/emulated/0/Documents";
        }
        QDir doc(r);
        if(!doc.exists()){
            qInfo()<<"[1] /sdcard/Documents no exists";
            doc.mkdir(".");
            /*if(!doc.exists()){
                r="/storage/emulated/0/Documents";
                doc.setCurrent(r);
                doc.mkdir(".");
                qInfo()<<"[2] /storage/emulated/0/Documents no exists";
            }else{
                qInfo()<<"[2] /storage/emulated/0/Documents exists";
            }*/
        }else{
            qInfo()<<"[1] /sdcard/Documents exists";
        }
#endif

    }
    if(path==4){//AppData location
        r = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    }
    if(path==5){//Current Dir
        r = QDir::currentPath();
        //r="X:/Users/Default/AppData/Roaming/UniKey/zoolv4/zoolv4-main";
    }
    if(path==6){//Current Desktop
        r = QStandardPaths::standardLocations(QStandardPaths::DesktopLocation).at(0);
    }
    if(path==7){//Current Home
        r = QStandardPaths::standardLocations(QStandardPaths::HomeLocation).at(0);
    }
    QDir dir(r);
    if (!dir.exists()) {
        if(debugLog){
            lba="";
            lba.append("Making folder ");
            lba.append(r.toUtf8());
            log(lba);
        }
        dir.mkpath(".");
    }else{
        if(debugLog){
            lba="";
            lba.append("Folder ");
            lba.append(r.toUtf8());
            lba.append(" exist.");
        }
    }
    return r;
}

QString UL::encData(QByteArray d, QString user, QString key)
{
    QString ret;
    QByteArray upkData;
    QByteArray r="6226";
    QByteArray r2="6226";
    QByteArray ru;
    QString cdt = QDateTime::currentDateTime().toString("z");
    if(QString(cdt.at(0))=="1"||QString(cdt.at(0))=="2"||QString(cdt.at(0))=="3"){
        //funciona
        //r="9cc9";
        r=rA1;
        //r2="1dd1";
        r2=rA2;
    }else if(QString(cdt.at(0))=="1"||QString(cdt.at(0))=="2"||QString(cdt.at(0))=="3"){
        //funciona
        //        r="9dd9";
        //        r2="1cc1";
        r=rB1;
        r2=rB2;
    }else{
        //funciona
        //        r="6dd6";
        //        r2="2cc2";
        r=rC1;
        r2=rC2;
    }
    QByteArray segUser;
    segUser.append(user.toUtf8());
    for (int i = 0; i < 40-user.size()-1; ++i) {
        segUser.append("|");
    }
    segUser.append("-");
    QByteArray segKey;
    segKey.append(key.toUtf8());
    for (int i = 0; i < 20-key.size(); ++i) {
        segKey.append("|");
    }
    QByteArray suH=segUser.toHex();
    QByteArray suHC;
    for (int i = 0; i < suH.size(); ++i) {
        QString uc0;
        uc0.append(suH.at(i));
        if(uc0.contains(r.at(0))){
            suHC.append(r.at(1));
        }else if(uc0.contains(r.at(2))){
            suHC.append(r.at(3));
        }else if(uc0.contains(r2.at(0))){
            suHC.append(r2.at(1));
        }else if(uc0.contains(r2.at(2))){
            suHC.append(r2.at(3));
        }else{
            suHC.append(uc0.toUtf8());
        }
    }

    QByteArray skH=segKey.toHex();
    QByteArray skHC;
    for (int i = 0; i < skH.size(); ++i) {
        QString uc0;
        uc0.append(skH.at(i));
        if(uc0.contains(r.at(0))){
            skHC.append(r.at(1));
        }else if(uc0.contains(r.at(2))){
            skHC.append(r.at(3));
        }else if(uc0.contains(r2.at(0))){
            skHC.append(r2.at(1));
        }else if(uc0.contains(r2.at(2))){
            skHC.append(r2.at(3));
        }else{
            skHC.append(uc0.toUtf8());
        }
    }
    ru.append(suHC);
    ru.append(skHC);
    QString nru;
    nru.append(ru);
    QString cru1 = nru;//.replace("7c7c7c7c7c7c7c7c7c7c", "783d33333b793d31307c");
    QString cru2;
    if(cru1.contains("7c7c7c7c7c7c7c7c7c7c")){
        cru2 = cru1.replace("7c7c7c7c7c7c7c7c7c7c", "783d33333b793d31307c");
    }else if(cru1.contains("7c7c7c7c7c")){
        cru2 = cru1.replace("7c7c7c7c7c", "7a3d313b7c");
    }else{
        cru2=cru1;
    }

    QByteArray ru2;
    ru2.append(cru2.toUtf8());
    QString ret0="";
    ret0.append(r);
    ret0.append(r2);
    ret0.append(ru2);
    QString c;
    c.append(d);
    QByteArray codeUtf8;
    codeUtf8.append(c.toUtf8());
    QString code;
    code.append(codeUtf8.toHex());
    QByteArray encode;
    for (int i = 0; i < code.size(); ++i) {
        QString uc0 = code.at(i);
        if(uc0.contains(r.at(0))){
            encode.append(r.at(1));
        }else if(uc0.contains(r.at(2))){
            encode.append(r.at(3));
        }else if(uc0.contains(r2.at(0))){
            encode.append(r2.at(1));
        }else if(uc0.contains(r2.at(2))){
            encode.append(r2.at(3));
        }else{
            encode.append(uc0.toUtf8());
        }
    }
    ret0.append("||||||");
    ret0.append("I");
    ret0.append(encode);
    ret0.append("O");
    ret0.append(ru);
    return compData(ret0);
}

QString UL::decData(QByteArray d0, QString user, QString key)
{
    QString ret;
    QString pd=QString(d0);
    QByteArray d;
    d.append(desCompData(pd).toUtf8());

    QByteArray arch;
    QByteArray nom;
    int tipo=0;
    QByteArray r;
    QByteArray r2;
    QString passData;
    QByteArray passDataBA;
    bool passDataWrite=false;

    for(int i = 0; i < d.size(); ++i) {
        QString l;
        l.append(d.at(i));
        QByteArray enc;
        if(l.contains(r.at(0))){
            enc.append(r.at(1));
        }else if(l.contains(r.at(2))){
            enc.append(r.at(3));
        }else if(l.contains(r2.at(0))){
            enc.append(r2.at(1));
        }else if(l.contains(r2.at(2))){
            enc.append(r2.at(3));
        }else{
            enc.append(l.toUtf8());
        }
        if(l.contains("O"))
        {
            tipo=0;
        }else if(l.contains("I")){
            tipo=1;
            if(!passDataWrite){
                QByteArray decSegUK;
                for (int i2 = 0; i2 < passDataBA.size(); ++i2) {
                    QString l2;
                    l2.append(passDataBA.at(i2));
                    if(l2.contains(r.at(0))){
                        decSegUK.append(r.at(1));
                    }else if(l2.contains(r.at(2))){
                        decSegUK.append(r.at(3));
                    }else if(l2.contains(r2.at(0))){
                        decSegUK.append(r2.at(1));
                    }else if(l2.contains(r2.at(2))){
                        decSegUK.append(r2.at(3));
                    }else{
                        decSegUK.append(l2.toUtf8());
                    }
                }
                passData.append(QByteArray::fromHex(decSegUK));
                QString pd2 = passData.replace("x=33;r=60|","|");
                QString pd3 = pd2.replace("z=6;|","|");
                QStringList m0 = pd3.split("|-");
                if(m0.size()>1){
                    QString cu = m0.at(0);
                    QString ck = m0.at(1);
                    QString nuser = cu.replace("|", "");
                    QString nkey = ck.replace("|", "");
                    if(user!=nuser||key!=nkey){
                        return "";
                    }
                }else{
                    if(debugLog){
                        lba="";
                        lba.append("Error extract! pass data not found");
                        log(lba);
                    }
                    return "";
                }
            }
            passDataWrite=true;
        }else  if(i<4){
            r.append(l.toUtf8());
        }else  if(i>=4&&i<8){
            r2.append(l.toUtf8());
        }else  if(i>=8&&i<=67+60){
            passDataBA.append(l.toUtf8());
        }else{
            if(tipo==0){
                //nom.append(enc);
            }else{
                arch.append(enc);
            }
        }
    }
    QString nRet;
    nRet.append(QByteArray::fromHex(arch));
    return nRet;
}

QQuickWindow *UL::mainWindow(int n)
{
    if(!_engine->rootObjects().isEmpty()&&_engine->rootObjects().size()>=n){
        QObject *aw0 = _engine->rootObjects().at(n);
        QQuickWindow *window = qobject_cast<QQuickWindow*>(aw0);
        return window;
    }else{
        QObject *aw0 = _engine->rootObjects().at(0);
        QQuickWindow *window2 = qobject_cast<QQuickWindow*>(aw0);
        return window2;
    }
}

void UL::setProperty(const QString name, const QVariant &value)
{
    _engine->rootContext()->setProperty(name.toUtf8().constData(), value);
}

QVariant UL::getProperty(const QString name)
{
    return _engine->rootContext()->property(name.toUtf8());
}

int UL::getEngineObjectsCount()
{
    return _engine->rootObjects().count();
}

bool UL::isRPI()
{
#ifdef __arm__
#ifndef Q_OS_ANDROID
    return true;
#else
    return false;
#endif
#else
    return false;
#endif
}

QByteArray UL::getHttpFile(QByteArray url)
{
    QEventLoop eventLoop;
    QNetworkAccessManager mgr;
    QObject::connect(&mgr, SIGNAL(finished(QNetworkReply*)), &eventLoop, SLOT(quit()));
    QNetworkRequest req(QUrl(url.constData()));

    QNetworkReply *reply = mgr.get(req);
    connect(reply,SIGNAL(downloadProgress(qint64,qint64)), this, SLOT(downloadProgress(qint64,qint64)));
    eventLoop.exec();
    QByteArray err;
    if (reply->error() == QNetworkReply::NoError) {

        return reply->readAll();
        delete reply;
    }else if (reply->error() == QNetworkReply::ContentNotFoundError) {
        err.append("Error:404");
        return err;
        delete reply;
    }else{
        if(debugLog){
            lba="";
            lba.append("Failure ");
            lba.append(reply->errorString().toUtf8());
            log(lba);
        }
        err.append(reply->errorString().toUtf8());
        return err;
        delete reply;
    }
    return "";
}

void UL::httpReadyRead()
{
    //...
}

void UL::downloadGitHubZip(const QString &urlStr, const QString &outputFileName)
{
    QUrl url(urlStr);
    if (!url.isValid()) {
        qWarning() << "UL::downloadGitHubZip: URL inválida ->" << urlStr;
        emit downloadFinished(false, "");
        return;
    }

    // Obtiene la ruta de la carpeta temporal del sistema operativo (/tmp en Linux, caché temporal en Android)
    QString tempPath = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
    QString targetFilePath = tempPath + QDir::separator() + outputFileName;

    // Si ya existe un archivo con el mismo nombre en temporal, lo borramos
    if (QFile::exists(targetFilePath)) {
        QFile::remove(targetFilePath);
    }

    QNetworkRequest request(url);
    // Opcional pero recomendado para GitHub (evita bloqueos por User-Agent vacío)
    request.setHeader(QNetworkRequest::UserAgentHeader, "Runik-App/1.0");

    // Importante para seguir redirecciones automáticas (GitHub redirige descargas a CDN)
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);

    QNetworkReply *reply = networkManager->get(request);

    // Creamos el archivo en modo escritura binaria en la ruta temporal
    QFile *file = new QFile(targetFilePath, this);
    if (!file->open(QIODevice::WriteOnly)) {
        qWarning() << "UL::downloadGitHubZip: No se pudo abrir el archivo temporal para escribir:" << targetFilePath;
        file->deleteLater();
        reply->deleteLater();
        emit downloadFinished(false, "");
        return;
    }

    // Conectamos la escritura de datos conforme llegan
    QObject::connect(reply, &QNetworkReply::readyRead, [reply, file]() {
        file->write(reply->readAll());
    });

    // Conectamos la señal de progreso nativa de QNetworkReply a nuestra propia señal para QML
    QObject::connect(reply, &QNetworkReply::downloadProgress, this, [this](qint64 bytesReceived, qint64 bytesTotal) {
        emit downloadProgress(bytesReceived, bytesTotal);
    });

    // Manejo de errores
    // Solo se informa: "finished" llega siempre después de un error y es el que
    // cierra el archivo, libera el reply y emite downloadFinished(false).
    // (Antes se liberaba aquí también y "finished" volvía a usar el archivo ya
    // liberado y emitía el error dos veces: Runik se cerraba sin internet.)
    QObject::connect(reply, &QNetworkReply::errorOccurred, [reply](QNetworkReply::NetworkError code) {
        qWarning() << "UL::downloadGitHubZip Error de red:" << reply->errorString() << "(Código:" << code << ")";
    });

    // Finalización de la descarga
    QObject::connect(reply, &QNetworkReply::finished, [this, reply, file, targetFilePath]() {
        file->close();

        bool success = (reply->error() == QNetworkReply::NoError);
        if (success) {
            qDebug() << "Descarga completada con éxito en:" << targetFilePath;
            emit downloadFinished(true, targetFilePath);
        } else {
            // Si falló, borramos el archivo parcial
            QFile::remove(targetFilePath);
            emit downloadFinished(false, "");
        }

        file->deleteLater();
        reply->deleteLater();
    });
}



bool UL::uncompressZip(const QString &zipFilePath, const QString &destinationDir)
{
    // Verificamos que el archivo ZIP exista físicamente
    if (!QFile::exists(zipFilePath)) {
        qWarning() << "UL::uncompressZip: El archivo ZIP no existe en la ruta:" << zipFilePath;
        return false;
    }

    // Aseguramos que la carpeta de destino exista (si no existe, la creamos)
    QDir dir;
    if (!dir.exists(destinationDir)) {
        if (!dir.mkpath(destinationDir)) {
            qWarning() << "UL::uncompressZip: No se pudo crear la carpeta de destino:" << destinationDir;
            return false;
        }
    }

    qDebug() << "Descomprimiendo" << zipFilePath << "en" << destinationDir << "...";

    // JlCompress extrae todo el contenido y devuelve la lista de archivos extraídos
    QStringList extractedFiles = JlCompress::extractDir(zipFilePath, destinationDir);

    if (extractedFiles.isEmpty()) {
        qWarning() << "UL::uncompressZip: Falló la descompresión o el archivo ZIP está vacío/corrupto.";
        return false;
    }

    qDebug() << "¡Descompresión exitosa! Total de archivos extraídos:" << extractedFiles.size();
    return true;
}

QString UL::encPrivateData(QByteArray d, QString user, QString key)
{
    QString ret;
    QByteArray upkData;
    QByteArray r="6226";
    QByteArray r2="6226";
    QByteArray ru;
    QString cdt = QDateTime::currentDateTime().toString("z");
    if(QString(cdt.at(0))=="1"||QString(cdt.at(0))=="2"||QString(cdt.at(0))=="3"){
        r=rpA1;
        r2=rpA2;
    }else if(QString(cdt.at(0))=="1"||QString(cdt.at(0))=="2"||QString(cdt.at(0))=="3"){
        r=rpB1;
        r2=rpB2;
    }else{
        r=rpC1;
        r2=rpC2;
    }
    QByteArray segUser;
    segUser.append(user.toUtf8());
    for (int i = 0; i < 40-user.size()-1; ++i) {
        segUser.append("|");
    }
    segUser.append("-");
    QByteArray segKey;
    segKey.append(key.toUtf8());
    for (int i = 0; i < 20-key.size(); ++i) {
        segKey.append("|");
    }
    QByteArray suH=segUser.toHex();
    QByteArray suHC;
    for (int i = 0; i < suH.size(); ++i) {
        QString uc0;
        uc0.append(suH.at(i));
        if(uc0.contains(r.at(0))){
            suHC.append(r.at(1));
        }else if(uc0.contains(r.at(2))){
            suHC.append(r.at(3));
        }else if(uc0.contains(r2.at(0))){
            suHC.append(r2.at(1));
        }else if(uc0.contains(r2.at(2))){
            suHC.append(r2.at(3));
        }else{
            suHC.append(uc0.toUtf8());
        }
    }

    QByteArray skH=segKey.toHex();
    QByteArray skHC;
    for (int i = 0; i < skH.size(); ++i) {
        QString uc0;
        uc0.append(skH.at(i));
        if(uc0.contains(r.at(0))){
            skHC.append(r.at(1));
        }else if(uc0.contains(r.at(2))){
            skHC.append(r.at(3));
        }else if(uc0.contains(r2.at(0))){
            skHC.append(r2.at(1));
        }else if(uc0.contains(r2.at(2))){
            skHC.append(r2.at(3));
        }else{
            skHC.append(uc0.toUtf8());
        }
    }
    ru.append(suHC);
    ru.append(skHC);
    QString nru;
    nru.append(ru);
    QString cru1 = nru;//.replace("7c7c7c7c7c7c7c7c7c7c", "783d33333b793d31307c");
    QString cru2;
    if(cru1.contains("7c7c7c7c7c7c7c7c7c7c")){
        cru2 = cru1.replace("7c7c7c7c7c7c7c7c7c7c", "783d33333b793d31307c");
    }else if(cru1.contains("7c7c7c7c7c")){
        cru2 = cru1.replace("7c7c7c7c7c", "7a3d313b7c");
    }else{
        cru2=cru1;
    }

    QByteArray ru2;
    ru2.append(cru2.toUtf8());

    QString ret0="";
    ret0.append(r);
    ret0.append(r2);
    ret0.append(ru2);
    QString c;
    c.append(d);
    QByteArray codeUtf8;
    codeUtf8.append(c.toUtf8());
    QString code;
    code.append(codeUtf8.toHex());
    QByteArray encode;
    for (int i = 0; i < code.size(); ++i) {
        QString uc0 = code.at(i);
        if(uc0.contains(r.at(0))){
            encode.append(r.at(1));
        }else if(uc0.contains(r.at(2))){
            encode.append(r.at(3));
        }else if(uc0.contains(r2.at(0))){
            encode.append(r2.at(1));
        }else if(uc0.contains(r2.at(2))){
            encode.append(r2.at(3));
        }else{
            encode.append(uc0.toUtf8());
        }
    }

    ret0.append("||||||");
    ret0.append("I");
    ret0.append(encode);
    ret0.append("O");
    ret0.append(ru);

    return compData(ret0);
}

QString UL::decPrivateData(QByteArray d0, QString user, QString key)
{
    QString ret;

    QString pd=QString(d0);
    QByteArray d;
    d.append(desCompData(pd).toUtf8());

    QByteArray arch;
    QByteArray nom;
    int tipo=0;
    QByteArray r;
    QByteArray r2;
    QString passData;
    QByteArray passDataBA;
    bool passDataWrite=false;

    for (int i = 0; i < d.size(); ++i) {
        QString l;
        l.append(d.at(i));
        QByteArray enc;
        if(l.contains(r.at(0))){
            enc.append(r.at(1));
        }else if(l.contains(r.at(2))){
            enc.append(r.at(3));
        }else if(l.contains(r2.at(0))){
            enc.append(r2.at(1));
        }else if(l.contains(r2.at(2))){
            enc.append(r2.at(3));
        }else{
            enc.append(l.toUtf8());
        }
        if(l.contains("O"))
        {
            tipo=0;
        }else if(l.contains("I")){
            tipo=1;
            if(!passDataWrite){
                QByteArray decSegUK;
                for (int i2 = 0; i2 < passDataBA.size(); ++i2) {
                    QString l2;
                    l2.append(passDataBA.at(i2));
                    if(l2.contains(r.at(0))){
                        decSegUK.append(r.at(1));
                    }else if(l2.contains(r.at(2))){
                        decSegUK.append(r.at(3));
                    }else if(l2.contains(r2.at(0))){
                        decSegUK.append(r2.at(1));
                    }else if(l2.contains(r2.at(2))){
                        decSegUK.append(r2.at(3));
                    }else{
                        decSegUK.append(l2.toUtf8());
                    }
                }
                passData.append(QByteArray::fromHex(decSegUK));
                QString pd2 = passData.replace("x=33;r=60|","|");
                QString pd3 = pd2.replace("z=6;|","|");
                QStringList m0 = pd3.split("|-");
                if(m0.size()>1){
                    QString cu = m0.at(0);
                    QString ck = m0.at(1);
                    QString nuser = cu.replace("|", "");
                    QString nkey = ck.replace("|", "");
                    if(user!=nuser||key!=nkey){
                        return "";
                    }
                }else{
                    if(debugLog){
                        lba="";
                        lba.append("Error extract! pass data not found.");
                        log(lba);
                    }
                    return "";
                }
            }
            passDataWrite=true;
        }else  if(i<4){
            if(l=="0"){
                r.append("d");
            }else if(l=="2"){
                r.append("9");
            }else if(l=="3"){
                r.append("9");
            }else{
                r.append(l.toUtf8());
            }
        }else  if(i>=4&&i<8){
            if(l=="4"){
                r2.append("c");
            }else if(l=="3"){
                r2.append("1");
            }else if(l=="2"){
                r2.append("1");
            }else{
                r2.append(l.toUtf8());
            }
        }else  if(i>=8&&i<=67+60){
            passDataBA.append(l.toUtf8());
        }else{
            if(tipo==0){
                //nom.append(enc);
            }else{
                arch.append(enc);
            }
        }
    }
    QString nRet;
    nRet.append(QByteArray::fromHex(arch));
    return nRet;
}

QString UL::compData(QString d)
{
    QString nd=d;
    for (int i = 0; i < lsim.size(); ++i) {
        QByteArray rs;
        rs.append(lsim.at(i).toUtf8());
        QByteArray rn;
        rn.append(lnum.at(i).toUtf8());
        QString ad = nd;
        nd=ad.replace(rn, rs);
    }
    return nd;
}

QString UL::desCompData(QString d)
{
    QString nd=d;
    for (int i = 0; i < lsim.size(); ++i) {
        QByteArray rs;
        rs.append(lsim.at(i).toUtf8());
        QByteArray rn;
        rn.append(lnum.at(i).toUtf8());
        QString ad = nd;
        nd=ad.replace(rs, rn);
    }
    return nd;
}
void UL::sendFile(QString file, QString phpReceiver)
{
    if(debugLog){
        lba="";
        lba.append("Starting sending data...");
        log(lba);
    }
    QNetworkAccessManager *am = new QNetworkAccessManager(this);
    QByteArray origen;
    origen.append(file.toUtf8());
    QStringList l = file.split("/");
    QByteArray destino;
    destino.append(l.at(l.size()-1).toUtf8());
    QStringList l2 = phpReceiver.split("/");
    if(l2.size()<2){
        return;
    }
    QString path(origen);
    QMimeDatabase dbMt;
    QMimeType type = dbMt.mimeTypeForFile(path);
    if(debugLog){
        lba="";
        lba.append("Mime type: ");
        lba.append(type.name().toUtf8());
        log(lba);
    }
    QByteArray urlReceiver;
    urlReceiver.append(phpReceiver.toUtf8());
    QNetworkRequest request(QUrl(urlReceiver.constData()));
    QString bound="margin";
    QByteArray data;
    data.append("--");
    data.append(bound.toUtf8());
    data.append("\r\n");
    data.append("Content-Disposition: form-data; name=\"action\"\r\n\r\n");
    data.append(l2.at(l2.size()-1).toUtf8());
    data.append("\r\n");
    data.append("--" + bound.toUtf8() + "\r\n");
    data.append("Content-Disposition: form-data; name=\"uploaded\"; filename=\""+destino+"\"\r\n");
    data.append("Content-Type: ");
    data.append(type.name().toUtf8());
    data.append("\r\n\r\n");
    if(debugLog){
        lba="";
        lba.append("Origen: ");
        lba.append(origen);
        lba.append(" Destino: ");
        lba.append(destino);
        lba.append(" Ruta: ");
        lba.append(path.toUtf8());
        log(lba);
    }
    QFile localFile(path);
    if (!localFile.open(QIODevice::ReadOnly)){
        if(debugLog){
            lba="";
            lba.append("Error while opening file.");
            log(lba);
        }
        return;
    }else{
        if(debugLog){
            lba="";
            lba.append("Opening file...");
            log(lba);
        }
    }
    data.append(localFile.readAll());
    data.append("\r\n");
    //data.append("--" + bound + "--\r\n");
    data.append("--");
    data.append(bound.toUtf8());
    data.append("--\r\n");
    request.setRawHeader(QString("Accept-Charset").toUtf8(), QString("ISO-8859-1,utf-8;q=0.7,*;q=0.7").toUtf8());
    request.setRawHeader(QString("Content-Type").toUtf8(),QString("multipart/form-data; boundary="+bound).toUtf8());
    request.setRawHeader(QString("Content-Length").toUtf8(), QString::number(data.length()).toUtf8());
    respuentaSendDatos  = am->post(request,data);
    //qDebug() << data.data();
    connect(respuentaSendDatos, SIGNAL(finished()), this, SLOT(sendFinished()));
    connect(respuentaSendDatos,SIGNAL(uploadProgress(qint64,qint64)), this, SLOT(uploadProgress(qint64,qint64)));
}

void UL::uploadProgress(qint64 bytesSend, qint64 bytesTotal)
{
    //double porc = (((double)bytesSend)/bytesTotal)*100;
    // int porc= (int)((bytesSend * 100) / bytesTotal);
    /*#ifdef Q_OS_LINUX

#ifdef Q_OS_ANDROID
    double porc = (((double)bytesSend)/bytesTotal)*100;
#else
    int porc= (int)((bytesSend * 100) / bytesTotal);
#endif

#endif
#ifdef Q_OS_WIN
    double porc = (((double)bytesSend)/bytesTotal)*100;
#endif
#ifdef Q_OS_OSX
    double porc = (((double)bytesSend)/bytesTotal)*100;
#endif
    QString d1;
    d1.append(QString::number(porc));
    QStringList sd1=d1.split(".");
    setPorc(QString(sd1.at(0)).toInt(), 1);*/
    double porc = (((double)bytesSend)/bytesTotal)*100;
    QString d1;
    d1.append(QString::number(porc));
    QStringList sd1=d1.split(".");
    QByteArray nl;
    nl.append("upload ");
    nl.append(uZipUrl.toUtf8());
    nl.append(" %");
    nl.append(sd1.at(0).toUtf8());
    log(nl);
}

// void UL::downloadProgress(qint64 bytesSend, qint64 bytesTotal)
// {
//     //double porc = (((double)bytesSend)/bytesTotal)*100;
//     //int porc= (int)((bytesSend * 100) / bytesTotal);
//     /*qint32 bs=qint32(bytesSend);
//     qint32 bt=qint32(bytesTotal);
// #ifdef Q_OS_LINUX
// #ifdef Q_OS_ANDROID
//     double porc = (((double)bs)/bt)*100;
// #else
//     int porc= (int)((bytesSend * 100) / bytesTotal);
// #endif
// #endif
// #ifdef Q_OS_WIN
//     double porc = (((double)bytesSend)/bytesTotal)*100;
// #endif
// #ifdef Q_OS_OSX
//     double porc = (((double)bytesSend)/bytesTotal)*100;
// #endif
//     QString d1;
//     d1.append(QString::number(porc));
//     QStringList sd1=d1.split(".");
//     setPorc(QString(sd1.at(0)).toInt(), 0);*/
//     double porc = (((double)bytesSend)/bytesTotal)*100;
//     QString d1;
//     d1.append(QString::number(porc));
//     QStringList sd1=d1.split(".");
//     QByteArray nl;
//     nl.append("download ");
//     nl.append(uZipUrl.toUtf8());
//     nl.append(" %");
//     nl.append(sd1.at(0).toUtf8());
//     log(nl);
// }

void UL::sendFinished()
{
    if(debugLog){
        lba="";
        lba.append("Sending data finished!\nResponse: ");
        lba.append(respuentaSendDatos->readAll());
        log(lba);
    }
    setUploadState(respuentaSendDatos->readAll());
}


QStringList UL::getLocalIps()
{
    //Devuelve las IPv4 locales (Wi-Fi, ethernet, punto de acceso) para usarlas con WebSocketServer.
    QStringList ips;
    const QList<QNetworkInterface> interfaces = QNetworkInterface::allInterfaces();
    for(const QNetworkInterface &iface : interfaces){
        if(!(iface.flags() & QNetworkInterface::IsUp) || !(iface.flags() & QNetworkInterface::IsRunning) || (iface.flags() & QNetworkInterface::IsLoopBack)){
            continue;
        }
        const QList<QNetworkAddressEntry> entries = iface.addressEntries();
        for(const QNetworkAddressEntry &entry : entries){
            const QHostAddress addr = entry.ip();
            if(addr.protocol() == QAbstractSocket::IPv4Protocol && !ips.contains(addr.toString())){
                ips.append(addr.toString());
            }
        }
    }
    return ips;
}
