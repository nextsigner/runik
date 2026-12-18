#ifndef ACTUALIZADOR_H
#define ACTUALIZADOR_H

#include <QObject>
#include <QNetworkAccessManager>
#include <QPointer>
#include <QSettings>
#include <QString>

class QNetworkReply;
class QFile;

// Actualización de Runik desde los Releases de nextsigner/runik. Ver ACTUALIZAR.md
// Se expone en QML como el objeto global "actualizador":
//
//   actualizador.version            -> versión instalada, ej. "v1.12.18.0"
//   actualizador.disponible         -> versión nueva para este equipo, o ""
//   actualizador.revisarDelDia()    -> consulta GitHub una vez por día; contesta con revisado(preguntar)
//   actualizador.noAvisarMas()      -> no pregunta más por la versión disponible
//   actualizador.actualizar()       -> descarga el APK de esta arquitectura y abre el instalador
//   actualizador.cancelar()         -> corta la descarga
//   actualizador.estado             -> "", "descargando", "instalar" o "error"
//   actualizador.recibido / total   -> bytes de la descarga
//   actualizador.error              -> texto del último error
class Actualizador : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString version READ version CONSTANT)
    Q_PROPERTY(QString disponible READ disponible NOTIFY disponibleChanged)
    Q_PROPERTY(QString estado READ estado NOTIFY estadoChanged)
    Q_PROPERTY(QString error READ error NOTIFY estadoChanged)
    Q_PROPERTY(qreal recibido READ recibido NOTIFY progresoChanged)
    Q_PROPERTY(qreal total READ total NOTIFY progresoChanged)

public:
    explicit Actualizador(QObject *parent = nullptr);

    QString version() const { return m_version; }
    QString disponible() const { return m_disponible; }
    QString estado() const { return m_estado; }
    QString error() const { return m_error; }
    qreal recibido() const { return qreal(m_recibido); }
    qreal total() const { return qreal(m_total); }

    Q_INVOKABLE void revisarDelDia();
    Q_INVOKABLE void noAvisarMas();
    Q_INVOKABLE void actualizar();
    Q_INVOKABLE void cancelar();

signals:
    void revisado(bool preguntar);
    void disponibleChanged();
    void estadoChanged();
    void progresoChanged();

private:
    bool procesarReleases(const QByteArray &json);
    void ponerDisponible(const QString &version, const QString &url, qint64 bytes, const QString &sha256);
    void ponerEstado(const QString &estado, const QString &error = QString());
    QString carpeta() const;
    QString rutaApk() const;
    bool apkCorrecto(const QString &ruta) const;
    void terminarDescarga();
    void instalar();

    QNetworkAccessManager m_red;
    QSettings m_ajustes;
    QPointer<QNetworkReply> m_descarga;
    QFile *m_archivo = nullptr;
    QString m_version;
    QString m_disponible;
    QString m_url;
    QString m_sha256;
    qint64 m_bytes = 0;
    QString m_estado;
    QString m_error;
    qint64 m_recibido = 0;
    qint64 m_total = 0;
};

#endif // ACTUALIZADOR_H
