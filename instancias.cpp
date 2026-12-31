#include "instancias.h"

#include <QCoreApplication>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileSystemWatcher>
#include <QProcess>
#include <QTimer>
#include <QGuiApplication>
#include <QScreen>
#include <QWindow>
#include <QVariantMap>

#if defined(Q_OS_LINUX) && !defined(Q_OS_ANDROID)
#include <signal.h>
#endif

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
        if (a.startsWith(QStringLiteral("-pantalla="))) {
            bool ok = false;
            int n = a.mid(10).toInt(&ok);
            if (ok && n >= 0)
                m_pantallaInicio = n;
        }
        if (a.startsWith(QStringLiteral("-instancia="))) {
            bool ok = false;
            int n = a.mid(11).toInt(&ok);
            if (ok && n > 0)
                m_numero = n;
        }
    }
#endif
#if defined(Q_OS_LINUX) && !defined(Q_OS_ANDROID)
    // Runik Linux reparte el ancho entre las instancias. Antes de mover las ventanas escribe este archivo:
    // una ventana en pantalla completa no se puede mover
    const QString reparto = qEnvironmentVariable("XDG_RUNTIME_DIR") + QStringLiteral("/mosaico");
    if (QFile::exists(reparto)) {
        auto *v = new QFileSystemWatcher({reparto}, this);
        connect(v, &QFileSystemWatcher::fileChanged, this, []() {
            const QWindowList ventanas = QGuiApplication::topLevelWindows();
            for (QWindow *w : ventanas)
                if (w->isVisible() && w->visibility() == QWindow::FullScreen)
                    w->setVisibility(QWindow::Windowed);
        });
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
    // En escritorio cada ranura es un proceso: la primera libre, y la 1 al final (es la pantalla de Runik)
    for (int n : {2, 3, 4, 1})
        if (n != m_numero && pidDeRanura(n) <= 0)
            return n;
    qWarning() << "[Instancias] Ya hay 4 ventanas abiertas";
    return 0;
#endif
}

int Instancias::abrir(const QString &param, int ranura)
{
    return abrirEnPantalla(param, -1, ranura);
}

// Pantallas conectadas: [{id, nombre, ancho, alto}]. En Android "id" es el
// número de pantalla de Android; en escritorio, la posición en la lista de Qt.
QVariantList Instancias::pantallas()
{
    QVariantList r;
#ifdef Q_OS_ANDROID
    QJniEnvironment env;
    QJniObject ctx = QNativeInterface::QAndroidApplication::context();
    if (!ctx.isValid())
        return r;
    QJniObject t = QJniObject::callStaticObjectMethod(
        "org/unikode/runik/RunikPantallas", "listar",
        "(Landroid/content/Context;)Ljava/lang/String;", ctx.object());
    if (env.checkAndClearExceptions() || !t.isValid())
        return r;
    const QStringList lineas = t.toString().split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    for (const QString &l : lineas) {
        const QStringList c = l.split(QLatin1Char('\t'));
        if (c.size() < 4)
            continue;
        QVariantMap m;
        m.insert(QStringLiteral("id"), c.at(0).toInt());
        m.insert(QStringLiteral("nombre"), c.at(1));
        m.insert(QStringLiteral("ancho"), c.at(2).toInt());
        m.insert(QStringLiteral("alto"), c.at(3).toInt());
        r.append(m);
    }
#else
    const QList<QScreen *> ps = QGuiApplication::screens();
    for (int i = 0; i < ps.size(); ++i) {
        QVariantMap m;
        m.insert(QStringLiteral("id"), i);
        QString n = ps.at(i)->name();
        if (!ps.at(i)->model().isEmpty())
            n += QStringLiteral(" (") + ps.at(i)->model() + QStringLiteral(")");
        m.insert(QStringLiteral("nombre"), n);
        m.insert(QStringLiteral("ancho"), ps.at(i)->size().width());
        m.insert(QStringLiteral("alto"), ps.at(i)->size().height());
        r.append(m);
    }
#endif
    return r;
}

void Instancias::ubicarVentana(QObject *obj)
{
#ifndef Q_OS_ANDROID
    if (m_pantallaInicio < 0)
        return;
    QWindow *w = qobject_cast<QWindow *>(obj);
    const QList<QScreen *> ps = QGuiApplication::screens();
    if (!w || m_pantallaInicio >= ps.size())
        return;
    QScreen *s = ps.at(m_pantallaInicio);
    w->setScreen(s);
    const QRect g = s->availableGeometry();
    w->setPosition(g.x() + qMax(0, (g.width() - w->width()) / 2),
                   g.y() + qMax(0, (g.height() - w->height()) / 2));
#else
    Q_UNUSED(obj);
#endif
}

// Dónde está esta ventana. x, y, w y h son la parte útil de la pantalla, sin la barra de tareas
QVariantMap Instancias::pantallaActual()
{
    QVariantMap m;
#ifdef Q_OS_ANDROID
    QJniEnvironment env;
    QJniObject ctx = QNativeInterface::QAndroidApplication::context();
    if (!ctx.isValid())
        return m;
    QJniObject t = QJniObject::callStaticObjectMethod(
        "org/unikode/runik/RunikPantallas", "actual",
        "(Landroid/content/Context;)Ljava/lang/String;", ctx.object());
    if (env.checkAndClearExceptions() || !t.isValid())
        return m;
    const QStringList c = t.toString().split(QLatin1Char('\t'));
    if (c.size() < 8)
        return m;
    const char *claves[] = {"id", "ancho", "alto", "x", "y", "w", "h"};
    for (int i = 0; i < 7; ++i)
        m.insert(QLatin1String(claves[i]), c.at(i).toInt());
    m.insert(QStringLiteral("escritorio"), c.at(7) == QLatin1String("1"));
#else
    QWindow *v = QGuiApplication::focusWindow();
    QScreen *s = v ? v->screen() : QGuiApplication::primaryScreen();
    if (!s)
        return m;
    const QRect g = s->availableGeometry();
    m.insert(QStringLiteral("id"), int(QGuiApplication::screens().indexOf(s)));
    m.insert(QStringLiteral("ancho"), s->size().width());
    m.insert(QStringLiteral("alto"), s->size().height());
    m.insert(QStringLiteral("x"), g.x());
    m.insert(QStringLiteral("y"), g.y());
    m.insert(QStringLiteral("w"), g.width());
    m.insert(QStringLiteral("h"), g.height());
    m.insert(QStringLiteral("escritorio"), true);
#endif
    return m;
}

int Instancias::abrirEnPantalla(const QString &param, int pantalla, int ranura)
{
    return abrirVentana(param, pantalla, ranura, QRect());
}

// En Android, para escritorios con ventanas libres. En GNU/Linux el lugar lo pone la propia app con x, y, width y height.
int Instancias::abrirEnArea(const QString &param, int pantalla, int x, int y, int ancho, int alto, int ranura)
{
    return abrirVentana(param, pantalla, ranura, QRect(x, y, ancho, alto));
}

int Instancias::abrirVentana(const QString &param, int pantalla, int ranura, const QRect &area)
{
    if (!param.startsWith(QStringLiteral("folder=")) && !param.startsWith(QStringLiteral("git="))) {
        qWarning() << "[Instancias] Parámetro no válido (usar folder=... o git=...):" << param;
        return 0;
    }
    if (ranura == 0)
        ranura = elegirRanura();
    if (ranura <= 0)
        return 0;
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
        QTimer::singleShot(500, this, [this, param, ranura, pantalla, area]() { lanzar(param, ranura, pantalla, area); });
        return ranura;
    }
#endif
    lanzar(param, ranura, pantalla, area);
    return ranura;
}

void Instancias::lanzar(const QString &param, int ranura, int pantalla, const QRect &area)
{
    qDebug() << "[Instancias] Abriendo en la ranura" << ranura << "pantalla" << pantalla << ":" << param;
#ifdef Q_OS_ANDROID
    QNativeInterface::QAndroidApplication::runOnAndroidMainThread([param, ranura, pantalla, area]() {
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
        // En otra pantalla no hace falta "al lado" (pantalla dividida)
        jint banderas = FLAG_ACTIVITY_NEW_TASK | FLAG_ACTIVITY_CLEAR_TASK;
        if (pantalla < 0 && area.isEmpty())
            banderas |= FLAG_ACTIVITY_LAUNCH_ADJACENT;
        intent.callObjectMethod("addFlags", "(I)Landroid/content/Intent;", banderas);
        jboolean enPantalla;
        if (area.isEmpty())
            enPantalla = QJniObject::callStaticMethod<jboolean>(
                "org/unikode/runik/RunikPantallas", "iniciar",
                "(Landroid/content/Context;Landroid/content/Intent;I)Z",
                ctx.object(), intent.object(), jint(pantalla));
        else
            enPantalla = QJniObject::callStaticMethod<jboolean>(
                "org/unikode/runik/RunikPantallas", "iniciarEnArea",
                "(Landroid/content/Context;Landroid/content/Intent;IIIII)Z",
                ctx.object(), intent.object(), jint(pantalla), jint(area.x()), jint(area.y()),
                jint(area.width()), jint(area.height()));
        if (pantalla >= 0 && !enPantalla)
            qWarning() << "[Instancias] La pantalla" << pantalla << "no aceptó la ventana: se abrió en la normal";
        if (env.checkAndClearExceptions())
            qWarning() << "[Instancias] No se pudo abrir la ranura" << ranura;
    });
#else
    Q_UNUSED(area)
    QStringList a { QStringLiteral("-runik_param=") + param,
                    QStringLiteral("-instancia=%1").arg(ranura) };
    if (pantalla >= 0)
        a << QStringLiteral("-pantalla=%1").arg(pantalla);
    const bool ok = QProcess::startDetached(QCoreApplication::applicationFilePath(), a);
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
#elif defined(Q_OS_LINUX)
    const QByteArray programa = QCoreApplication::applicationFilePath().toUtf8();
    const QByteArray marca = "-instancia=" + QByteArray::number(ranura);
    const QStringList procesos = QDir(QStringLiteral("/proc")).entryList(QDir::Dirs);
    for (const QString &p : procesos) {
        bool ok = false;
        const int pid = p.toInt(&ok);
        QFile f(QStringLiteral("/proc/%1/cmdline").arg(p));
        if (!ok || pid == QCoreApplication::applicationPid() || !f.open(QIODevice::ReadOnly))
            continue;
        const QList<QByteArray> args = f.readAll().split('\0');
        if (args.first() != programa)
            continue;
        bool numerada = false;
        for (const QByteArray &a : args)
            numerada = numerada || a.startsWith("-instancia=");
        if (args.contains(marca) || (ranura == 1 && !numerada))
            return pid;
    }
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
#elif defined(Q_OS_LINUX)
    if (ranura == m_numero) {
        QCoreApplication::quit();
        return;
    }
    const int pid = pidDeRanura(ranura);
    if (pid > 0)
        ::kill(pid, SIGTERM);
#else
    Q_UNUSED(ranura)
#endif
}
