#include "instancias.h"

#include <QCoreApplication>
#include <QDebug>
#include <QFile>
#include <QProcess>
#include <QTimer>

#ifdef Q_OS_ANDROID
#include <QJniObject>
#include <QJniEnvironment>
#include <unistd.h>
#include <signal.h>

// Banderas de android.content.Intent
static const jint FLAG_ACTIVITY_NEW_TASK        = 0x10000000;
static const jint FLAG_ACTIVITY_CLEAR_TASK      = 0x00008000;
static const jint FLAG_ACTIVITY_LAUNCH_ADJACENT = 0x00001000;

// Nombre del proceso actual, por ejemplo "org.unikode.runik:inst2"
static QString nombreProceso()
{
    QFile f(QStringLiteral("/proc/self/cmdline"));
    if (!f.open(QIODevice::ReadOnly))
        return QString();
    QByteArray b = f.readAll();
    int fin = b.indexOf('\0');
    if (fin >= 0)
        b.truncate(fin);
    return QString::fromUtf8(b);
}
#endif

Instancias::Instancias(QObject *parent) : QObject(parent)
{
#ifdef Q_OS_ANDROID
    const QString p = nombreProceso();
    for (int n = 2; n <= maximo(); ++n) {
        if (p.endsWith(QStringLiteral(":inst%1").arg(n)))
            m_numero = n;
    }
#else
    const QStringList args = QCoreApplication::arguments();
    for (const QString &a : args) {
        if (a.startsWith(QStringLiteral("-instancia="))) {
            bool ok = false;
            int n = a.mid(11).toInt(&ok);
            if (ok && n > 0)
                m_numero = n;
        }
    }
#endif
    qDebug() << "[Instancias] Runik instancia número" << m_numero;
}

bool Instancias::disponible() const
{
    return true;
}

int Instancias::abrirGit(const QString &url, int ranura)
{
    return abrir(QStringLiteral("git=") + url.trimmed(), ranura);
}

int Instancias::abrirCarpeta(const QString &carpeta, int ranura)
{
    QString c = carpeta.trimmed();
    if (c.startsWith(QStringLiteral("file://")))
        c.remove(0, 7);
    while (c.length() > 1 && c.endsWith(QLatin1Char('/')))
        c.chop(1);
    return abrir(QStringLiteral("folder=") + c, ranura);
}

int Instancias::elegirRanura()
{
#ifdef Q_OS_ANDROID
    for (int n = 2; n <= maximo(); ++n) {
        if (n != m_numero && pidDeRanura(n) <= 0)
            return n;
    }
    // Todas ocupadas: se reemplaza la 2 (o la 3 si estamos en la 2)
    return m_numero == 2 ? 3 : 2;
#else
    // En escritorio no hay ranuras fijas: cada pedido es un proceso nuevo
    static int siguiente = 1;
    ++siguiente;
    if (siguiente == m_numero)
        ++siguiente;
    return siguiente;
#endif
}

int Instancias::abrir(const QString &param, int ranura)
{
    if (!param.startsWith(QStringLiteral("folder=")) && !param.startsWith(QStringLiteral("git="))) {
        qWarning() << "[Instancias] Parámetro no válido (usar folder=... o git=...):" << param;
        return 0;
    }
    if (ranura == 0)
        ranura = elegirRanura();
#ifdef Q_OS_ANDROID
    if (ranura < 2 || ranura > maximo()) {
        qWarning() << "[Instancias] Ranura no válida:" << ranura << "(usar 2 a" << maximo() << ")";
        return 0;
    }
    if (ranura == m_numero) {
        qWarning() << "[Instancias] No se puede reemplazar la instancia actual (" << ranura << ")";
        return 0;
    }
    // Si la ranura ya tiene una app, se cierra su proceso para arrancar limpio
    const int pid = pidDeRanura(ranura);
    if (pid > 0) {
        qDebug() << "[Instancias] Cerrando la ranura" << ranura << "(pid" << pid << ")";
        ::kill(pid, SIGKILL);
        QTimer::singleShot(500, this, [this, param, ranura]() { lanzar(param, ranura); });
        return ranura;
    }
#endif
    lanzar(param, ranura);
    return ranura;
}

void Instancias::lanzar(const QString &param, int ranura)
{
    qDebug() << "[Instancias] Abriendo en la ranura" << ranura << ":" << param;
#ifdef Q_OS_ANDROID
    QNativeInterface::QAndroidApplication::runOnAndroidMainThread([param, ranura]() {
        QJniEnvironment env;
        QJniObject ctx = QNativeInterface::QAndroidApplication::context();
        if (!ctx.isValid())
            return;
        QJniObject clase = QJniObject::fromString(QStringLiteral("org.unikode.runik.RunikInstancia%1").arg(ranura));
        QJniObject comp("android/content/ComponentName",
                        "(Landroid/content/Context;Ljava/lang/String;)V",
                        ctx.object(), clase.object<jstring>());
        QJniObject intent("android/content/Intent");
        intent.callObjectMethod("setComponent",
                                "(Landroid/content/ComponentName;)Landroid/content/Intent;",
                                comp.object());
        intent.callObjectMethod("putExtra",
                                "(Ljava/lang/String;Ljava/lang/String;)Landroid/content/Intent;",
                                QJniObject::fromString(QStringLiteral("runik_param")).object<jstring>(),
                                QJniObject::fromString(param).object<jstring>());
        intent.callObjectMethod("addFlags", "(I)Landroid/content/Intent;",
                                jint(FLAG_ACTIVITY_NEW_TASK | FLAG_ACTIVITY_CLEAR_TASK | FLAG_ACTIVITY_LAUNCH_ADJACENT));
        ctx.callMethod<void>("startActivity", "(Landroid/content/Intent;)V", intent.object());
        if (env.checkAndClearExceptions())
            qWarning() << "[Instancias] No se pudo abrir la ranura" << ranura;
    });
#else
    const bool ok = QProcess::startDetached(QCoreApplication::applicationFilePath(),
                                            { QStringLiteral("-runik_param=") + param,
                                              QStringLiteral("-instancia=%1").arg(ranura) });
    if (!ok)
        qWarning() << "[Instancias] No se pudo lanzar otro proceso de Runik";
#endif
}

int Instancias::pidDeRanura(int ranura)
{
#ifdef Q_OS_ANDROID
    QJniEnvironment env;
    QJniObject ctx = QNativeInterface::QAndroidApplication::context();
    if (!ctx.isValid())
        return 0;
    const QString buscado = ctx.callObjectMethod("getPackageName", "()Ljava/lang/String;").toString()
                            + QStringLiteral(":inst%1").arg(ranura);
    QJniObject am = ctx.callObjectMethod("getSystemService", "(Ljava/lang/String;)Ljava/lang/Object;",
                                         QJniObject::fromString(QStringLiteral("activity")).object<jstring>());
    if (env.checkAndClearExceptions() || !am.isValid())
        return 0;
    QJniObject lista = am.callObjectMethod("getRunningAppProcesses", "()Ljava/util/List;");
    if (env.checkAndClearExceptions() || !lista.isValid())
        return 0;
    const jint total = lista.callMethod<jint>("size", "()I");
    for (jint i = 0; i < total; ++i) {
        QJniObject info = lista.callObjectMethod("get", "(I)Ljava/lang/Object;", i);
        if (!info.isValid())
            continue;
        const QString nombre = info.getObjectField<jstring>("processName").toString();
        if (nombre == buscado)
            return info.getField<jint>("pid");
    }
    env.checkAndClearExceptions();
#else
    Q_UNUSED(ranura)
#endif
    return 0;
}

bool Instancias::estaAbierta(int ranura)
{
    if (ranura == m_numero)
        return true;
#ifdef Q_OS_ANDROID
    if (ranura == 1)
        return true; // el Runik principal es el que abre las demás
#endif
    return pidDeRanura(ranura) > 0;
}

void Instancias::cerrar(int ranura)
{
#ifdef Q_OS_ANDROID
    if (ranura < 2 || ranura > maximo())
        return;
    if (ranura == m_numero) {
        QCoreApplication::quit();
        return;
    }
    const int pid = pidDeRanura(ranura);
    if (pid > 0)
        ::kill(pid, SIGKILL);
#else
    Q_UNUSED(ranura)
#endif
}
