#include "actualizador.h"

#include <QCryptographicHash>
#include <QDate>
#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QStandardPaths>
#include <QUrl>
#include <QVersionNumber>

#ifdef Q_OS_ANDROID
#include <QCoreApplication>
#include <QJniEnvironment>
#include <QJniObject>
#endif

static const char URL_RELEASES[] = "https://api.github.com/repos/nextsigner/runik/releases?per_page=15";

// Final del nombre del APK de esta arquitectura (los nombres los pone deploy_to_release.sh).
// Es la arquitectura con la que se compiló el Runik que está corriendo: la misma que tiene
// instalada el equipo, y la única que se puede instalar encima (cada una tiene su firma).
static QString finalApk()
{
#if defined(Q_OS_ANDROID) && defined(__aarch64__)
    return QStringLiteral("_arm64-v8a.apk");
#elif defined(Q_OS_ANDROID) && defined(__arm__)
    return QStringLiteral("_armeabi-v7a.apk");
#else
    return QString();   // en la PC no hay APK para instalar
#endif
}

// "v1.12.18.0" -> 1.12.18 (sin ceros al final, así v1.12.18 y v1.12.18.0 son iguales).
// Nulo si no tiene la forma de una versión de Runik (ej. el release "qml").
static QVersionNumber numero(const QString &v)
{
    if (!v.startsWith(QLatin1Char('v')))
        return QVersionNumber();
    qsizetype fin = 0;
    const QVersionNumber n = QVersionNumber::fromString(v.mid(1), &fin);
    if (fin != v.size() - 1 || n.segmentCount() < 3)
        return QVersionNumber();
    return n.normalized();
}

static QString versionInstalada()
{
#ifdef Q_OS_ANDROID
    QJniEnvironment env;
    QJniObject ctx = QNativeInterface::QAndroidApplication::context();
    if (ctx.isValid()) {
        const QJniObject v = QJniObject::callStaticObjectMethod(
            "org/unikode/runik/InstaladorApk", "version",
            "(Landroid/content/Context;)Ljava/lang/String;", ctx.object());
        if (!env.checkAndClearExceptions() && v.isValid() && !v.toString().isEmpty())
            return v.toString();
    }
#endif
    QFile f(QStringLiteral(":/VERSION"));
    if (f.open(QIODevice::ReadOnly))
        return QString::fromUtf8(f.readAll()).trimmed();
    return QString();
}

Actualizador::Actualizador(QObject *parent) : QObject(parent), m_version(versionInstalada())
{
    m_ajustes.beginGroup(QStringLiteral("actualizador"));
    // Lo que se encontró la última vez: el ítem del menú aparece aunque no haya internet
    const QString v = m_ajustes.value(QStringLiteral("disponible")).toString();
    if (!finalApk().isEmpty() && numero(v) > numero(m_version)) {
        m_disponible = v;
        m_url = m_ajustes.value(QStringLiteral("url")).toString();
        m_bytes = m_ajustes.value(QStringLiteral("bytes")).toLongLong();
        m_sha256 = m_ajustes.value(QStringLiteral("sha256")).toString();
    } else if (!v.isEmpty()) {
        // Ya se actualizó: se borra el APK descargado
        ponerDisponible(QString(), QString(), 0, QString());
        QDir(carpeta()).removeRecursively();
    }
    qDebug() << "[Actualizador] Runik" << m_version << "- disponible:" << m_disponible;
}

void Actualizador::ponerDisponible(const QString &version, const QString &url, qint64 bytes, const QString &sha256)
{
    const bool cambio = version != m_disponible;
    m_disponible = version;
    m_url = url;
    m_bytes = bytes;
    m_sha256 = sha256;
    m_ajustes.setValue(QStringLiteral("disponible"), version);
    m_ajustes.setValue(QStringLiteral("url"), url);
    m_ajustes.setValue(QStringLiteral("bytes"), bytes);
    m_ajustes.setValue(QStringLiteral("sha256"), sha256);
    if (cambio)
        emit disponibleChanged();
}

void Actualizador::ponerEstado(const QString &estado, const QString &error)
{
    m_estado = estado;
    m_error = error;
    if (!error.isEmpty())
        qWarning() << "[Actualizador]" << error;
    emit estadoChanged();
}

// Una sola consulta por día. Si falla (sin internet) no cuenta: se prueba la próxima vez.
// Siempre termina con la señal revisado(preguntar).
void Actualizador::revisarDelDia()
{
    const QString hoy = QDate::currentDate().toString(Qt::ISODate);
    if (finalApk().isEmpty() || m_ajustes.value(QStringLiteral("dia")).toString() == hoy) {
        QMetaObject::invokeMethod(this, [this]() { emit revisado(false); }, Qt::QueuedConnection);
        return;
    }
    QNetworkRequest pedido{QUrl(QString::fromLatin1(URL_RELEASES))};
    pedido.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("Runik"));
    pedido.setRawHeader("Accept", "application/vnd.github+json");
    pedido.setTransferTimeout(6000);   // Runik espera esta respuesta para seguir
    QNetworkReply *r = m_red.get(pedido);
    connect(r, &QNetworkReply::finished, this, [this, r, hoy]() {
        r->deleteLater();
        bool preguntar = false;
        if (r->error() != QNetworkReply::NoError) {
            qWarning() << "[Actualizador] no se pudo consultar:" << r->errorString();
        } else if (procesarReleases(r->readAll())) {
            m_ajustes.setValue(QStringLiteral("dia"), hoy);
            preguntar = !m_disponible.isEmpty()
                        && m_ajustes.value(QStringLiteral("noAvisar")).toString() != m_disponible;
        }
        emit revisado(preguntar);
    });
}

// Busca la versión más nueva que tenga APK para esta arquitectura. false si la respuesta no sirve.
bool Actualizador::procesarReleases(const QByteArray &json)
{
    const QJsonDocument doc = QJsonDocument::fromJson(json);
    if (!doc.isArray())
        return false;
    QVersionNumber mejor = numero(m_version);
    QString version, url, sha;
    qint64 bytes = 0;
    const QJsonArray releases = doc.array();
    for (const QJsonValue &vr : releases) {
        const QJsonObject rel = vr.toObject();
        if (rel.value(QLatin1String("draft")).toBool() || rel.value(QLatin1String("prerelease")).toBool())
            continue;
        const QString tag = rel.value(QLatin1String("tag_name")).toString();
        const QVersionNumber n = numero(tag);
        if (n.isNull() || n <= mejor)
            continue;
        const QJsonArray archivos = rel.value(QLatin1String("assets")).toArray();
        for (const QJsonValue &va : archivos) {
            const QJsonObject a = va.toObject();
            if (!a.value(QLatin1String("name")).toString().endsWith(finalApk()))
                continue;
            mejor = n;
            version = tag;
            url = a.value(QLatin1String("browser_download_url")).toString();
            bytes = a.value(QLatin1String("size")).toInteger();
            sha = a.value(QLatin1String("digest")).toString();   // "sha256:..."
            sha = sha.startsWith(QLatin1String("sha256:")) ? sha.mid(7) : QString();
            break;
        }
    }
    ponerDisponible(version, url, bytes, sha);
    return true;
}

void Actualizador::noAvisarMas()
{
    m_ajustes.setValue(QStringLiteral("noAvisar"), m_disponible);
}

// Carpeta privada de Runik: el instalador de Android la lee por el FileProvider
QString Actualizador::carpeta() const
{
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/actualizacion");
}

QString Actualizador::rutaApk() const
{
    return carpeta() + QStringLiteral("/runik_") + m_disponible + finalApk();
}

bool Actualizador::apkCorrecto(const QString &ruta) const
{
    QFile f(ruta);
    if (!f.exists() || (m_bytes > 0 && f.size() != m_bytes))
        return false;
    if (m_sha256.isEmpty())
        return true;
    if (!f.open(QIODevice::ReadOnly))
        return false;
    QCryptographicHash h(QCryptographicHash::Sha256);
    return h.addData(&f) && h.result().toHex() == m_sha256.toLatin1().toLower();
}

void Actualizador::actualizar()
{
    if (m_disponible.isEmpty() || m_descarga)
        return;
    if (apkCorrecto(rutaApk())) {   // ya estaba descargado
        instalar();
        return;
    }
    QDir(carpeta()).removeRecursively();
    QDir().mkpath(carpeta());
    m_archivo = new QFile(rutaApk() + QStringLiteral(".parte"), this);
    if (!m_archivo->open(QIODevice::WriteOnly)) {
        const QString e = m_archivo->errorString();
        delete m_archivo;
        m_archivo = nullptr;
        ponerEstado(QStringLiteral("error"), QStringLiteral("No se pudo guardar el APK: ") + e);
        return;
    }
    m_recibido = 0;
    m_total = m_bytes;
    emit progresoChanged();
    ponerEstado(QStringLiteral("descargando"));

    QNetworkRequest pedido{QUrl(m_url)};
    pedido.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("Runik"));
    pedido.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    pedido.setTransferTimeout(30000);   // 30 s sin recibir nada
    m_descarga = m_red.get(pedido);
    connect(m_descarga, &QNetworkReply::readyRead, this, [this]() {
        if (m_archivo && m_descarga)
            m_archivo->write(m_descarga->readAll());
    });
    connect(m_descarga, &QNetworkReply::downloadProgress, this, [this](qint64 r, qint64 t) {
        m_recibido = r;
        if (t > 0)
            m_total = t;
        emit progresoChanged();
    });
    connect(m_descarga, &QNetworkReply::finished, this, &Actualizador::terminarDescarga);
}

void Actualizador::cancelar()
{
    if (m_descarga)
        m_descarga->abort();   // llama a terminarDescarga()
    else
        ponerEstado(QString());
}

void Actualizador::terminarDescarga()
{
    QNetworkReply *r = m_descarga;
    QFile *f = m_archivo;
    m_descarga = nullptr;
    m_archivo = nullptr;
    if (!r || !f)
        return;
    const QNetworkReply::NetworkError e = r->error();
    const QString textoError = r->errorString();
    if (e == QNetworkReply::NoError)
        f->write(r->readAll());
    const bool escrito = f->flush() && f->error() == QFileDevice::NoError;
    f->close();
    r->deleteLater();
    const QString parte = f->fileName();
    f->deleteLater();

    if (e == QNetworkReply::NoError && escrito && apkCorrecto(parte) && QFile::rename(parte, rutaApk())) {
        instalar();
        return;
    }
    QFile::remove(parte);
    if (e == QNetworkReply::OperationCanceledError)
        ponerEstado(QString());
    else if (e != QNetworkReply::NoError)
        ponerEstado(QStringLiteral("error"), QStringLiteral("Falló la descarga: ") + textoError);
    else if (!escrito)
        ponerEstado(QStringLiteral("error"), QStringLiteral("No se pudo guardar el APK. Puede faltar espacio."));
    else
        ponerEstado(QStringLiteral("error"), QStringLiteral("El APK llegó incompleto o dañado."));
}

// Abre el instalador de Android. Él pide la confirmación y, la primera vez, el permiso
// para que Runik instale aplicaciones.
void Actualizador::instalar()
{
#ifdef Q_OS_ANDROID
    QJniEnvironment env;
    QJniObject ctx = QNativeInterface::QAndroidApplication::context();
    QJniObject ruta = QJniObject::fromString(rutaApk());
    const QJniObject r = QJniObject::callStaticObjectMethod(
        "org/unikode/runik/InstaladorApk", "instalar",
        "(Landroid/content/Context;Ljava/lang/String;)Ljava/lang/String;", ctx.object(), ruta.object());
    if (env.checkAndClearExceptions() || !r.isValid())
        ponerEstado(QStringLiteral("error"), QStringLiteral("No se pudo abrir el instalador de Android."));
    else if (!r.toString().isEmpty())
        ponerEstado(QStringLiteral("error"), r.toString());
    else
        ponerEstado(QStringLiteral("instalar"));
#endif
}
