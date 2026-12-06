#ifndef SERVIDORHTTP_H
#define SERVIDORHTTP_H

#include <QObject>
#include <QJSValue>
#include <QHash>
#include <QPair>
#include <QStringList>

class QHttpServer;
class QTcpServer;
class QHttpServerRequest;
class QHttpServerResponder;

// Servidor HTTP para las apps QML que corre Runik (Qt HTTP Server).
// Sirve una página a cualquier navegador de la red: http://IP-del-celular:puerto
//
//   import runik.ServidorHttp 1.0
//
//   ServidorHttp {
//       id: http
//       puerto: 8080
//       carpeta: Qt.resolvedUrl("web")          // archivos estáticos (index.html, .js, .css, imágenes)
//       manejador: function(p) {                // opcional: rutas propias (API)
//           // p = { metodo, ruta, consulta: {clave: valor}, cuerpo, json, ip, cabeceras: {...} }
//           if (p.ruta === "/api/hola")
//               return { cuerpo: { mensaje: "hola " + p.ip } }   // objeto -> JSON automático
//           return undefined                     // undefined -> busca el archivo en "carpeta"
//       }
//       Component.onCompleted: escuchar()
//   }
//
// Respuesta del manejador:
//   undefined / null          -> sigue con los archivos estáticos (o 404)
//   "texto"                   -> 200 text/plain
//   { estado: 200, tipo: "text/html; charset=utf-8", cuerpo: "..." }
//   { cuerpo: {..} } o [..]   -> 200 application/json
//
// Ver HTTP.md.

class ServidorHttp : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int puerto READ puerto WRITE setPuerto NOTIFY puertoChanged)
    Q_PROPERTY(QString carpeta READ carpeta WRITE setCarpeta NOTIFY carpetaChanged)
    Q_PROPERTY(QJSValue manejador READ manejador WRITE setManejador NOTIFY manejadorChanged)
    Q_PROPERTY(bool escuchando READ escuchando NOTIFY escuchandoChanged)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)
    Q_PROPERTY(QStringList direcciones READ direcciones NOTIFY direccionesChanged)
    Q_PROPERTY(int peticiones READ peticiones NOTIFY peticionesChanged)

public:
    explicit ServidorHttp(QObject *parent = nullptr);
    ~ServidorHttp() override;

    int puerto() const { return m_puerto; }
    void setPuerto(int p);
    QString carpeta() const { return m_carpeta; }
    void setCarpeta(const QString &c);
    QJSValue manejador() const { return m_manejador; }
    void setManejador(const QJSValue &f);
    bool escuchando() const { return m_escuchando; }
    QString error() const { return m_error; }
    QStringList direcciones() const;
    int peticiones() const { return m_peticiones; }

    // Empieza a escuchar en todas las interfaces (0.0.0.0) en "puerto". Devuelve true si pudo.
    Q_INVOKABLE bool escuchar();
    Q_INVOKABLE void detener();
    // Archivo en memoria (tiene prioridad sobre "carpeta"). ruta: "/index.html", "/app.js"...
    Q_INVOKABLE void ponerArchivo(const QString &ruta, const QString &contenido, const QString &tipo = QString());
    Q_INVOKABLE void quitarArchivo(const QString &ruta);
    // IPv4 locales del equipo, la mejor primero: Wi-Fi / punto de acceso / ethernet,
    // y al final datos móviles y VPN (ver prioridadInterfaz en el .cpp)
    Q_INVOKABLE QStringList ipsLocales() const;

signals:
    void puertoChanged();
    void carpetaChanged();
    void manejadorChanged();
    void escuchandoChanged();
    void errorChanged();
    void direccionesChanged();
    void peticionesChanged();
    // Aviso de cada petición atendida (solo informativo)
    void peticionAtendida(const QString &metodo, const QString &ruta, const QString &ip, int estado);

private:
    void atender(const QHttpServerRequest &req, QHttpServerResponder &responder);
    void responder(QHttpServerResponder &responder, int estado, const QByteArray &tipo, const QByteArray &cuerpo);
    bool servirArchivo(const QString &ruta, QHttpServerResponder &responder, int &estado);
    void ponerError(const QString &e);

    QHttpServer *m_server = nullptr;
    QTcpServer *m_tcp = nullptr;
    int m_puerto = 8080;
    QString m_carpeta;
    QJSValue m_manejador;
    bool m_escuchando = false;
    QString m_error;
    int m_peticiones = 0;
    QHash<QString, QPair<QByteArray, QByteArray>> m_memoria; // ruta -> (tipo, contenido)
};

#endif // SERVIDORHTTP_H
