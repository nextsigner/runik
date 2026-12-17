#ifndef PLUGINS_H
#define PLUGINS_H

#include <QHash>
#include <QJsonObject>
#include <QObject>
#include <QString>

class QNetworkAccessManager;
class UL;

// Plugins en C++ que Runik carga en tiempo de ejecución.
// Se expone en QML como el objeto global "plugins". Ver PLUGINS.md
//
//   plugins.cargar("runik-fluidsynth-plugin")   -> true si quedó cargado; si no, ver plugins.error
//   plugins.instalar("runik-fluidsynth-plugin") -> lo descarga de GitHub y lo carga;
//                                                  avisa con la señal instalado(nombre, ok, error)
//   plugins.cargado(nombre), plugins.descargado(nombre), plugins.version(nombre)
//   plugins.carpeta(nombre)  -> carpeta donde está el repositorio del plugin
//   plugins.abi              -> "arm64-v8a", "armeabi-v7a"...
//
// Un plugin es un repositorio de github.com/nextsigner con la librería compilada en
// lib/<abi>/*.so. Android no deja cargar librerías desde Documents: por eso se
// copia a la carpeta privada de Runik y se carga desde ahí.
class Plugins : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)
    Q_PROPERTY(QString abi READ abi CONSTANT)
    Q_PROPERTY(bool instalando READ instalando NOTIFY instalandoChanged)

public:
    explicit Plugins(UL *unik, QObject *parent = nullptr);

    QString error() const { return m_error; }
    QString abi() const;
    bool instalando() const { return !m_instalando.isEmpty(); }

    Q_INVOKABLE bool cargar(const QString &nombre);
    Q_INVOKABLE void instalar(const QString &nombre);
    Q_INVOKABLE bool cargado(const QString &nombre) const;
    Q_INVOKABLE bool descargado(const QString &nombre) const;
    Q_INVOKABLE QString version(const QString &nombre) const;
    Q_INVOKABLE QString carpeta(const QString &nombre) const;

signals:
    void errorChanged();
    void instalandoChanged();
    void progreso(const QString &nombre, qreal recibido, qreal total);
    void instalado(const QString &nombre, bool ok, const QString &error);

private:
    struct Cargado {
        QString huella;       // para saber si la descargada es otra versión
        QJsonObject datos;    // plugin.json que trae la librería
    };
    static bool nombreValido(const QString &nombre);
    QString raiz() const;
    QString buscarLibreria(const QString &nombre) const;
    QString copiarAPrivado(const QString &nombre, const QString &origen, QString *huella);
    bool fallar(const QString &e);
    void terminarInstalacion(const QString &nombre, bool ok);

    UL *m_unik;
    QNetworkAccessManager *m_red = nullptr;
    QHash<QString, Cargado> m_cargados;
    QString m_instalando;
    QString m_error;
};

#endif // PLUGINS_H
