#include "servidorhttp.h"

#include <QHttpServer>
#include <QHttpServerRequest>
#include <QHttpServerResponder>
#include <QHttpHeaders>
#include <QTcpServer>
#include <QJSEngine>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QUrl>
#include <QUrlQuery>
#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QMimeDatabase>
#include <QNetworkInterface>
#include <QDebug>
#include <algorithm>

ServidorHttp::ServidorHttp(QObject *parent) : QObject(parent) {}

ServidorHttp::~ServidorHttp()
{
    detener();
}

void ServidorHttp::setPuerto(int p)
{
    if (p == m_puerto) return;
    m_puerto = p;
    emit puertoChanged();
    if (m_escuchando) { detener(); escuchar(); }
}

void ServidorHttp::setCarpeta(const QString &c)
{
    // Acepta rutas locales, file:///... (Qt.resolvedUrl) y qrc:/...
    QString ruta = c;
    if (ruta.startsWith(QStringLiteral("file:"))) ruta = QUrl(ruta).toLocalFile();
    else if (ruta.startsWith(QStringLiteral("qrc:"))) ruta = QStringLiteral(":") + QUrl(ruta).path();
    while (ruta.length() > 1 && ruta.endsWith(QLatin1Char('/'))) ruta.chop(1);
    if (ruta == m_carpeta) return;
    m_carpeta = ruta;
    emit carpetaChanged();
}

void ServidorHttp::setManejador(const QJSValue &f)
{
    m_manejador = f;
    emit manejadorChanged();
}

void ServidorHttp::ponerError(const QString &e)
{
    if (m_error == e) return;
    m_error = e;
    emit errorChanged();
    if (!e.isEmpty()) qWarning() << "ServidorHttp:" << e;
}

bool ServidorHttp::escuchar()
{
    detener();
    m_server = new QHttpServer(this);
    // Sin rutas registradas: todas las peticiones pasan por atender().
    m_server->setMissingHandler(this, [this](const QHttpServerRequest &req, QHttpServerResponder &resp) {
        atender(req, resp);
    });

    m_tcp = new QTcpServer(m_server);   // hijo del QHttpServer: se borra con él
    if (!m_tcp->listen(QHostAddress::Any, static_cast<quint16>(m_puerto))) {
        ponerError(QStringLiteral("No se pudo escuchar en el puerto %1: %2").arg(m_puerto).arg(m_tcp->errorString()));
        delete m_server; m_server = nullptr; m_tcp = nullptr;
        return false;
    }
    if (!m_server->bind(m_tcp)) {
        ponerError(QStringLiteral("No se pudo iniciar el servidor HTTP en el puerto %1").arg(m_puerto));
        delete m_server; m_server = nullptr; m_tcp = nullptr;
        return false;
    }
    ponerError(QString());
    m_escuchando = true;
    emit escuchandoChanged();
    emit direccionesChanged();
    for (const QString &d : direcciones()) qDebug() << "ServidorHttp escuchando en" << d;
    return true;
}

void ServidorHttp::detener()
{
    if (m_server) {
        delete m_server;          // borra también el QTcpServer que tiene vinculado
        m_server = nullptr;
        m_tcp = nullptr;
    }
    if (m_escuchando) {
        m_escuchando = false;
        emit escuchandoChanged();
        emit direccionesChanged();
    }
}

void ServidorHttp::ponerArchivo(const QString &ruta, const QString &contenido, const QString &tipo)
{
    QString r = ruta.startsWith(QLatin1Char('/')) ? ruta : QStringLiteral("/") + ruta;
    QByteArray t = tipo.toUtf8();
    if (t.isEmpty()) {
        t = QMimeDatabase().mimeTypeForFile(r, QMimeDatabase::MatchExtension).name().toUtf8();
        if (t.startsWith("text/") || t.contains("javascript") || t.contains("json")) t += "; charset=utf-8";
    }
    m_memoria.insert(r, qMakePair(t, contenido.toUtf8()));
}

void ServidorHttp::quitarArchivo(const QString &ruta)
{
    m_memoria.remove(ruta.startsWith(QLatin1Char('/')) ? ruta : QStringLiteral("/") + ruta);
}

// Prioridad de la interfaz: primero Wi-Fi / punto de acceso / ethernet (la red de la casa),
// después lo desconocido y al final datos móviles y VPN (no sirven para los de la casa).
static int prioridadInterfaz(const QString &nombreIface)
{
    const QString n = nombreIface.toLower();
    static const char *red[] = {"wlan", "swlan", "ap", "softap", "wl", "eth", "en", "wifi"};
    static const char *movil[] = {"rmnet", "ccmni", "rev_rmnet", "v4-", "pdp", "wwan", "ccemni", "seth", "clat"};
    static const char *vpn[] = {"tun", "ppp", "ipsec", "wg", "tap"};
    for (const char *p : red) if (n.startsWith(QLatin1String(p))) return 0;
    for (const char *p : movil) if (n.startsWith(QLatin1String(p))) return 2;
    for (const char *p : vpn) if (n.startsWith(QLatin1String(p))) return 3;
    return 1;
}

// Dentro de la misma prioridad: 192.168.x.x, después 10.x.x.x, después 172.16-31.x.x, después el resto.
static int prioridadIp(const QHostAddress &a)
{
    const quint32 v = a.toIPv4Address();
    if ((v >> 16) == 0xC0A8) return 0;                       // 192.168.0.0/16
    if ((v >> 24) == 10) return 1;                            // 10.0.0.0/8
    if ((v >> 20) == (0xAC10 >> 4)) return 2;                 // 172.16.0.0/12
    return 3;
}

QStringList ServidorHttp::ipsLocales() const
{
    struct Ip { QString ip; int pIface; int pIp; };
    QList<Ip> lista;
    const QList<QNetworkInterface> interfaces = QNetworkInterface::allInterfaces();
    for (const QNetworkInterface &iface : interfaces) {
        if (!(iface.flags() & QNetworkInterface::IsUp) || !(iface.flags() & QNetworkInterface::IsRunning)
            || (iface.flags() & QNetworkInterface::IsLoopBack))
            continue;
        for (const QNetworkAddressEntry &entry : iface.addressEntries()) {
            const QHostAddress a = entry.ip();
            if (a.protocol() != QAbstractSocket::IPv4Protocol) continue;
            bool repetida = false;
            for (const Ip &x : lista) if (x.ip == a.toString()) repetida = true;
            if (!repetida) lista.append({a.toString(), prioridadInterfaz(iface.name()), prioridadIp(a)});
        }
    }
    std::stable_sort(lista.begin(), lista.end(), [](const Ip &x, const Ip &y) {
        return x.pIface != y.pIface ? x.pIface < y.pIface : x.pIp < y.pIp;
    });
    QStringList ips;
    for (const Ip &x : lista) ips.append(x.ip);
    return ips;
}

QStringList ServidorHttp::direcciones() const
{
    QStringList l;
    if (!m_escuchando) return l;
    for (const QString &ip : ipsLocales())
        l.append(QStringLiteral("http://%1:%2").arg(ip).arg(m_puerto));
    return l;
}

static QString nombreMetodo(QHttpServerRequest::Method m)
{
    switch (m) {
    case QHttpServerRequest::Method::Get: return QStringLiteral("GET");
    case QHttpServerRequest::Method::Post: return QStringLiteral("POST");
    case QHttpServerRequest::Method::Put: return QStringLiteral("PUT");
    case QHttpServerRequest::Method::Delete: return QStringLiteral("DELETE");
    case QHttpServerRequest::Method::Patch: return QStringLiteral("PATCH");
    case QHttpServerRequest::Method::Head: return QStringLiteral("HEAD");
    case QHttpServerRequest::Method::Options: return QStringLiteral("OPTIONS");
    default: return QStringLiteral("OTRO");
    }
}

void ServidorHttp::responder(QHttpServerResponder &resp, int estado, const QByteArray &tipo, const QByteArray &cuerpo)
{
    QHttpHeaders h;
    if (!tipo.isEmpty()) h.append(QHttpHeaders::WellKnownHeader::ContentType, tipo);
    h.append(QHttpHeaders::WellKnownHeader::CacheControl, "no-store");
    h.append(QHttpHeaders::WellKnownHeader::AccessControlAllowOrigin, "*");
    resp.write(cuerpo, h, static_cast<QHttpServerResponder::StatusCode>(estado));
}

void ServidorHttp::atender(const QHttpServerRequest &req, QHttpServerResponder &resp)
{
    const QString metodo = nombreMetodo(req.method());
    const QString ruta = req.url().path().isEmpty() ? QStringLiteral("/") : req.url().path();
    QString ip = req.remoteAddress().toString();
    if (ip.startsWith(QStringLiteral("::ffff:"))) ip = ip.mid(7);
    int estado = 200;

    m_peticiones++;
    emit peticionesChanged();

    // Pre-chequeo CORS de los navegadores
    if (metodo == QLatin1String("OPTIONS")) {
        QHttpHeaders h;
        h.append(QHttpHeaders::WellKnownHeader::AccessControlAllowOrigin, "*");
        h.append(QHttpHeaders::WellKnownHeader::AccessControlAllowMethods, "GET, POST, PUT, DELETE, OPTIONS");
        h.append(QHttpHeaders::WellKnownHeader::AccessControlAllowHeaders, "Content-Type");
        resp.write(QByteArray(), h, QHttpServerResponder::StatusCode::NoContent);
        emit peticionAtendida(metodo, ruta, ip, 204);
        return;
    }

    // 1) Manejador de la app QML
    if (m_manejador.isCallable()) {
        QJSEngine *eng = qjsEngine(this);
        if (eng) {
            QJSValue p = eng->newObject();
            p.setProperty(QStringLiteral("metodo"), metodo);
            p.setProperty(QStringLiteral("ruta"), ruta);
            p.setProperty(QStringLiteral("ip"), ip);
            QJSValue consulta = eng->newObject();
            const auto items = QUrlQuery(req.url()).queryItems(QUrl::FullyDecoded);
            for (const auto &it : items) consulta.setProperty(it.first, it.second);
            p.setProperty(QStringLiteral("consulta"), consulta);
            QJSValue cab = eng->newObject();
            const QHttpHeaders hs = req.headers();
            for (qsizetype i = 0; i < hs.size(); ++i)
                cab.setProperty(QString(hs.nameAt(i)).toLower(), QString::fromUtf8(hs.valueAt(i)));
            p.setProperty(QStringLiteral("cabeceras"), cab);
            const QByteArray cuerpo = req.body();
            p.setProperty(QStringLiteral("cuerpo"), QString::fromUtf8(cuerpo));
            QJsonParseError pe;
            const QJsonDocument doc = QJsonDocument::fromJson(cuerpo, &pe);
            if (!cuerpo.isEmpty() && pe.error == QJsonParseError::NoError)
                p.setProperty(QStringLiteral("json"), eng->toScriptValue(doc.toVariant()));

            QJSValue r = m_manejador.call({p});
            if (r.isError()) {
                const QString msg = r.toString() + QStringLiteral(" (línea ") + r.property(QStringLiteral("lineNumber")).toString() + QStringLiteral(")");
                qWarning() << "ServidorHttp: error en el manejador:" << msg;
                responder(resp, 500, "text/plain; charset=utf-8", ("Error en el manejador: " + msg).toUtf8());
                emit peticionAtendida(metodo, ruta, ip, 500);
                return;
            }
            if (!r.isUndefined() && !r.isNull()) {
                QByteArray tipo, datos;
                if (r.isString()) {
                    tipo = "text/plain; charset=utf-8";
                    datos = r.toString().toUtf8();
                } else if (r.isObject() && !r.isArray()
                           && (r.hasProperty(QStringLiteral("cuerpo")) || r.hasProperty(QStringLiteral("estado"))
                               || r.hasProperty(QStringLiteral("tipo")))) {
                    if (r.hasProperty(QStringLiteral("estado"))) estado = r.property(QStringLiteral("estado")).toInt();
                    const QJSValue c = r.property(QStringLiteral("cuerpo"));
                    if (c.isString()) {
                        datos = c.toString().toUtf8();
                        tipo = "text/plain; charset=utf-8";
                    } else if (!c.isUndefined() && !c.isNull()) {
                        datos = QJsonDocument::fromVariant(c.toVariant()).toJson(QJsonDocument::Compact);
                        tipo = "application/json; charset=utf-8";
                    }
                    if (r.hasProperty(QStringLiteral("tipo"))) tipo = r.property(QStringLiteral("tipo")).toString().toUtf8();
                } else {
                    datos = QJsonDocument::fromVariant(r.toVariant()).toJson(QJsonDocument::Compact);
                    tipo = "application/json; charset=utf-8";
                }
                if (estado < 100 || estado > 599) estado = 200;
                responder(resp, estado, tipo, datos);
                emit peticionAtendida(metodo, ruta, ip, estado);
                return;
            }
        }
    }

    // 2) Archivos (memoria y carpeta)
    if (metodo == QLatin1String("GET") || metodo == QLatin1String("HEAD")) {
        if (servirArchivo(ruta, resp, estado)) {
            emit peticionAtendida(metodo, ruta, ip, estado);
            return;
        }
    }

    estado = 404;
    responder(resp, estado, "text/plain; charset=utf-8", "No encontrado: " + ruta.toUtf8());
    emit peticionAtendida(metodo, ruta, ip, estado);
}

bool ServidorHttp::servirArchivo(const QString &rutaPedida, QHttpServerResponder &resp, int &estado)
{
    QString ruta = rutaPedida;
    if (ruta.endsWith(QLatin1Char('/'))) ruta += QStringLiteral("index.html");

    auto it = m_memoria.constFind(ruta);
    if (it != m_memoria.constEnd()) {
        estado = 200;
        responder(resp, estado, it->first, it->second);
        return true;
    }

    if (m_carpeta.isEmpty()) return false;
    const QString raiz = QFileInfo(m_carpeta).canonicalFilePath();
    if (raiz.isEmpty()) return false;
    QFileInfo fi(raiz + QDir::cleanPath(QStringLiteral("/") + ruta));
    const QString real = fi.canonicalFilePath();
    // No dejar salir de la carpeta (../)
    if (real.isEmpty() || !(real == raiz || real.startsWith(raiz + QLatin1Char('/')))) return false;
    if (fi.isDir()) {
        fi = QFileInfo(real + QStringLiteral("/index.html"));
        if (!fi.exists()) return false;
    }
    QFile f(fi.canonicalFilePath());
    if (!f.open(QIODevice::ReadOnly)) return false;
    QByteArray tipo = QMimeDatabase().mimeTypeForFile(fi, QMimeDatabase::MatchExtension).name().toUtf8();
    if (tipo.startsWith("text/") || tipo.contains("javascript") || tipo.contains("json")) tipo += "; charset=utf-8";
    estado = 200;
    responder(resp, estado, tipo, f.readAll());
    return true;
}
