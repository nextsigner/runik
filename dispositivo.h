#ifndef DISPOSITIVO_H
#define DISPOSITIVO_H

#include <QObject>
#include <QVariantList>
#include <QStringList>

// Cosas del teléfono para las apps QML de Runik.
// Se expone en QML como el objeto global "dispositivo". Ver DISPOSITIVO.md
//
//   dispositivo.vibrar(ms)                 -> vibra ms milisegundos (500 si no se indica)
//   dispositivo.vibrarPatron([0,800,300,800]) -> espera, vibra, espera, vibra... (en ms)
//   dispositivo.cancelarVibracion()        -> corta la vibración
//   dispositivo.pantallaEncendida = true   -> la pantalla no se apaga sola
//   dispositivo.segundoPlano(true, "texto") -> la app sigue andando con la pantalla bloqueada
//   dispositivo.brillo(0.05)               -> brillo de esta ventana (0 a 1, -1 = el del sistema)
//   dispositivo.pedirUbicacion()           -> pide el permiso de ubicación (GPS)
//   dispositivo.ubicacion                  -> 0 sin pedir, 1 permitida, 2 negada
//   dispositivo.limitarFps(60)             -> pide a Android que la pantalla vaya a 60 Hz (0 = sin límite)
//   dispositivo.orientacion("vertical")    -> no gira la pantalla: "vertical", "horizontal" o "libre"
//   dispositivo.fpsLimite                  -> el último límite pedido (0 = sin límite)
//
// La vibración se manda como "alarma", así Android la deja pasar aunque
// el teléfono esté en silencio o la app esté detrás de otra.

class Dispositivo : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool pantallaEncendida READ pantallaEncendida WRITE setPantallaEncendida NOTIFY pantallaEncendidaChanged)
    Q_PROPERTY(int ubicacion READ ubicacion NOTIFY ubicacionChanged)
    // Fuentes de GPS que trae el APK (vacío = Runik compilado sin Qt Positioning)
    Q_PROPERTY(QStringList fuentesGps READ fuentesGps CONSTANT)
    // Límite de cuadros por segundo pedido con limitarFps() (0 = sin límite)
    Q_PROPERTY(int fpsLimite READ fpsLimite NOTIFY fpsLimiteChanged)

public:
    explicit Dispositivo(QObject *parent = nullptr);

    bool pantallaEncendida() const { return m_pantallaEncendida; }
    void setPantallaEncendida(bool v);
    int ubicacion() const { return m_ubicacion; }
    QStringList fuentesGps() const;
    int fpsLimite() const { return m_fpsLimite; }

    Q_INVOKABLE void vibrar(int ms = 500);
    Q_INVOKABLE void vibrarPatron(const QVariantList &patron);
    Q_INVOKABLE void cancelarVibracion();
    Q_INVOKABLE void segundoPlano(bool activo, const QString &texto = QString());
    Q_INVOKABLE void brillo(qreal valor);
    Q_INVOKABLE void pedirUbicacion();
    Q_INVOKABLE void limitarFps(int fps);
    Q_INVOKABLE void orientacion(const QString &modo);

signals:
    void pantallaEncendidaChanged();
    void ubicacionChanged();
    void fpsLimiteChanged();

private:
    void revisarUbicacion();
    bool m_pantallaEncendida = false;
    int m_ubicacion = 0;
    int m_fpsLimite = 0;
};

#endif // DISPOSITIVO_H
