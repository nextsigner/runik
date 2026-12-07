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
//   dispositivo.brillo(0.05)               -> brillo de esta ventana (0 a 1, -1 = el del sistema)
//   dispositivo.pedirUbicacion()           -> pide el permiso de ubicación (GPS)
//   dispositivo.ubicacion                  -> 0 sin pedir, 1 permitida, 2 negada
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

public:
    explicit Dispositivo(QObject *parent = nullptr);

    bool pantallaEncendida() const { return m_pantallaEncendida; }
    void setPantallaEncendida(bool v);
    int ubicacion() const { return m_ubicacion; }
    QStringList fuentesGps() const;

    Q_INVOKABLE void vibrar(int ms = 500);
    Q_INVOKABLE void vibrarPatron(const QVariantList &patron);
    Q_INVOKABLE void cancelarVibracion();
    Q_INVOKABLE void brillo(qreal valor);
    Q_INVOKABLE void pedirUbicacion();

signals:
    void pantallaEncendidaChanged();
    void ubicacionChanged();

private:
    void revisarUbicacion();
    bool m_pantallaEncendida = false;
    int m_ubicacion = 0;
};

#endif // DISPOSITIVO_H
