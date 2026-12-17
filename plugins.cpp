#include "plugins.h"
#include "ul.h"

#include <QCryptographicHash>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QPluginLoader>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QSysInfo>

// Un plugin es código nativo, con los mismos permisos que Runik: solo se
// descargan los de esta cuenta de GitHub.
static const char kCuenta[] = "https://github.com/nextsigner/";
static const char kInterfaz[] = "org.unikode.runik.Plugin/1.0";

Plugins::Plugins(UL *unik, QObject *parent)
    : QObject(parent), m_unik(unik)
{
}

QString Plugins::abi() const
{
    const QString cpu = QSysInfo::buildCpuArchitecture();
#ifdef Q_OS_ANDROID
    if (cpu == QLatin1String("arm64"))
        return QStringLiteral("arm64-v8a");
    if (cpu.startsWith(QLatin1String("arm")))
        return QStringLiteral("armeabi-v7a");
    return cpu == QLatin1String("i386") ? QStringLiteral("x86") : cpu;
#else
    return QSysInfo::kernelType() + QLatin1Char('-') + cpu;   // ej.: linux-x86_64
#endif
}

bool Plugins::nombreValido(const QString &nombre)
{
    static const QRegularExpression re(QStringLiteral("\\A[A-Za-z0-9][A-Za-z0-9_-]*\\z"));
    return re.match(nombre).hasMatch();
}

// La misma carpeta donde Runik descarga las apps
QString Plugins::raiz() const
{
#ifdef Q_OS_ANDROID
    return m_unik->getPath(3) + QStringLiteral("/runik");
#else
    return m_unik->getPath(4) + QStringLiteral("/runik");
#endif
}

QString Plugins::carpeta(const QString &nombre) const
{
    return nombreValido(nombre) ? raiz() + QLatin1Char('/') + nombre + QStringLiteral("-main") : QString();
}

QString Plugins::buscarLibreria(const QString &nombre) const
{
    if (!nombreValido(nombre))
        return QString();
    const QDir dir(carpeta(nombre) + QStringLiteral("/lib/") + abi());
    const QStringList libs = dir.entryList({QStringLiteral("*.so")}, QDir::Files, QDir::Name);
    return libs.isEmpty() ? QString() : dir.filePath(libs.first());
}

bool Plugins::cargado(const QString &nombre) const
{
    return m_cargados.contains(nombre);
}

bool Plugins::descargado(const QString &nombre) const
{
    return !buscarLibreria(nombre).isEmpty();
}

QString Plugins::version(const QString &nombre) const
{
    return m_cargados.value(nombre).datos.value(QStringLiteral("version")).toString();
}

bool Plugins::fallar(const QString &e)
{
    qWarning() << "Plugins:" << e;
    if (e != m_error) {
        m_error = e;
        emit errorChanged();
    }
    return false;
}

// Devuelve la ruta de la copia privada, o vacío (con el error ya puesto)
QString Plugins::copiarAPrivado(const QString &nombre, const QString &origen, QString *huella)
{
    QFile f(origen);
    if (!f.open(QIODevice::ReadOnly)) {
        fallar(QStringLiteral("No se pudo leer ") + origen);
        return QString();
    }
    const QByteArray datos = f.readAll();
    *huella = QString::fromLatin1(QCryptographicHash::hash(datos, QCryptographicHash::Sha256).toHex().left(16));

    QDir dir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
             + QStringLiteral("/plugins/") + nombre);
    if (!dir.mkpath(QStringLiteral("."))) {
        fallar(QStringLiteral("No se pudo crear ") + dir.path());
        return QString();
    }
    const QString archivo = *huella + QStringLiteral(".so");
    const QString destino = dir.filePath(archivo);
    if (!QFile::exists(destino)) {
        // Primero con otro nombre: si hay varias instancias de Runik, ninguna ve una copia a medias
        const QString temporal = destino + QStringLiteral(".%1.tmp").arg(QCoreApplication::applicationPid());
        QFile t(temporal);
        bool ok = t.open(QIODevice::WriteOnly) && t.write(datos) == datos.size();
        t.close();
        ok = ok && t.error() == QFileDevice::NoError;
        // Solo lectura: Android lo pide para el código cargado en tiempo de ejecución
        ok = ok && t.setPermissions(QFileDevice::ReadOwner | QFileDevice::ExeOwner);
        if (ok && !QFile::rename(temporal, destino))
            ok = QFile::exists(destino);   // la copió otra instancia
        QFile::remove(temporal);
        if (!ok) {
            fallar(QStringLiteral("No se pudo copiar el plugin a ") + destino);
            return QString();
        }
    }
    // Versiones anteriores del mismo plugin
    const QStringList viejas = dir.entryList({QStringLiteral("*.so")}, QDir::Files);
    for (const QString &v : viejas) {
        if (v != archivo)
            dir.remove(v);
    }
    return destino;
}

bool Plugins::cargar(const QString &nombre)
{
    if (!nombreValido(nombre))
        return fallar(QStringLiteral("Nombre de plugin no válido: ") + nombre);

    const QString origen = buscarLibreria(nombre);
    if (m_cargados.contains(nombre)) {
        // Una librería ya cargada no se puede cambiar por otra sin reiniciar
        QFile f(origen);
        if (!origen.isEmpty() && f.open(QIODevice::ReadOnly)) {
            const QString h = QString::fromLatin1(
                QCryptographicHash::hash(f.readAll(), QCryptographicHash::Sha256).toHex().left(16));
            if (h != m_cargados.value(nombre).huella)
                qWarning() << "Plugins: hay otra versión de" << nombre
                           << "descargada: se usa al cerrar y volver a abrir Runik";
        }
        return true;
    }
    if (origen.isEmpty()) {
        if (!QDir(carpeta(nombre)).exists())
            return fallar(QStringLiteral("El plugin ") + nombre + QStringLiteral(" no está descargado"));
        return fallar(QStringLiteral("El plugin ") + nombre
                      + QStringLiteral(" no está compilado para este equipo (") + abi() + QLatin1Char(')'));
    }

    QString huella;
    const QString archivo = copiarAPrivado(nombre, origen, &huella);
    if (archivo.isEmpty())
        return false;

    QPluginLoader cargador(archivo);
    const QJsonObject meta = cargador.metaData();
    if (!meta.isEmpty() && meta.value(QStringLiteral("IID")).toString() != QLatin1String(kInterfaz))
        return fallar(nombre + QStringLiteral(" no es un plugin de Runik"));
    QObject *p = cargador.instance();
    if (!p)
        return fallar(QStringLiteral("No se pudo cargar ") + nombre + QStringLiteral(": ") + cargador.errorString());

    bool ok = false;
    if (!QMetaObject::invokeMethod(p, "registrar", Qt::DirectConnection, Q_RETURN_ARG(bool, ok)) || !ok)
        return fallar(nombre + QStringLiteral(" no pudo registrar su módulo QML"));

    m_cargados.insert(nombre, {huella, meta.value(QStringLiteral("MetaData")).toObject()});
    qInfo() << "Plugins: cargado" << nombre << version(nombre);
    if (!m_error.isEmpty()) {
        m_error.clear();
        emit errorChanged();
    }
    return true;
}

void Plugins::terminarInstalacion(const QString &nombre, bool ok)
{
    m_instalando.clear();
    emit instalandoChanged();
    emit instalado(nombre, ok, ok ? QString() : m_error);
}

void Plugins::instalar(const QString &nombre)
{
    if (!nombreValido(nombre)) {
        fallar(QStringLiteral("Nombre de plugin no válido: ") + nombre);
        emit instalado(nombre, false, m_error);
        return;
    }
    if (!m_instalando.isEmpty()) {
        if (m_instalando != nombre) {
            fallar(QStringLiteral("Ya se está instalando ") + m_instalando);
            emit instalado(nombre, false, m_error);
        }
        return;   // el mismo: avisa cuando termine
    }
    m_instalando = nombre;
    emit instalandoChanged();

    if (!m_red)
        m_red = new QNetworkAccessManager(this);
    QNetworkRequest pedido(QUrl(QLatin1String(kCuenta) + nombre
                                + QStringLiteral("/archive/refs/heads/main.zip")));
    pedido.setHeader(QNetworkRequest::UserAgentHeader, "Runik-App/1.0");
    pedido.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    QNetworkReply *r = m_red->get(pedido);
    connect(r, &QNetworkReply::downloadProgress, this, [this, nombre](qint64 recibido, qint64 total) {
        emit progreso(nombre, qreal(recibido), qreal(total));   // total = -1 si no se sabe
    });
    connect(r, &QNetworkReply::finished, this, [this, r, nombre]() {
        r->deleteLater();
        if (r->error() != QNetworkReply::NoError) {
            fallar(QStringLiteral("No se pudo descargar ") + nombre + QStringLiteral(": ") + r->errorString());
            terminarInstalacion(nombre, false);
            return;
        }
        const QString zip = QStandardPaths::writableLocation(QStandardPaths::TempLocation)
                            + QLatin1Char('/') + nombre + QStringLiteral("_plugin.zip");
        const QByteArray datos = r->readAll();
        QFile f(zip);
        bool ok = f.open(QIODevice::WriteOnly) && f.write(datos) == datos.size();
        f.close();
        ok = ok && m_unik->uncompressZip(zip, raiz());   // crea <nombre>-main
        QFile::remove(zip);
        if (!ok) {
            fallar(QStringLiteral("No se pudo descomprimir ") + nombre);
            terminarInstalacion(nombre, false);
            return;
        }
        terminarInstalacion(nombre, cargar(nombre));
    });
}
