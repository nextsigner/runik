#ifndef VENTANA_H
#define VENTANA_H

#include <QObject>
#include <QTimer>

// Modo "Imagen en imagen" (Picture-in-Picture) de Android para las apps QML de Runik.
// Se expone en QML como el objeto global "ventana".
//
//   ventana.pipDisponible            -> true si el equipo soporta imagen en imagen
//   ventana.pip                      -> true mientras Runik está en la ventanita flotante
//   ventana.entrarPiP(ancho, alto)   -> pasa a la ventanita flotante (proporción ancho:alto)
//   ventana.autoPiP(true, ancho, alto) -> al tocar Inicio, Runik pasa sola a la ventanita
//
// En la ventanita, Android deja moverla, cambiarle el tamaño y cerrarla.
// Proporción permitida por Android: entre 1:2,39 y 2,39:1.

class Ventana : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool pip READ pip NOTIFY pipChanged)
    Q_PROPERTY(bool pipDisponible READ pipDisponible CONSTANT)

public:
    explicit Ventana(QObject *parent = nullptr);

    bool pip() const { return m_pip; }
    bool pipDisponible() const { return m_disponible; }

    Q_INVOKABLE void entrarPiP(int ancho = 9, int alto = 16);
    Q_INVOKABLE void autoPiP(bool activar, int ancho = 9, int alto = 16);

signals:
    void pipChanged();

private:
    void revisar();
    QTimer m_timer;
    bool m_pip = false;
    bool m_disponible = false;
};

#endif // VENTANA_H
