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
//   ventana.ancho / ventana.alto     -> tamaño real de la ventana (en la ventanita, el de la ventanita)
//
// En la ventanita, Android deja moverla, cambiarle el tamaño y cerrarla.
// Proporción permitida por Android: entre 1:2,39 y 2,39:1.

class Ventana : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool pip READ pip NOTIFY pipChanged)
    Q_PROPERTY(bool pipDisponible READ pipDisponible CONSTANT)
    // Tamaño real de la ventana de Android (en píxeles lógicos de QML).
    // En imagen en imagen es el tamaño de la ventanita.
    Q_PROPERTY(int ancho READ ancho NOTIFY tamanioChanged)
    Q_PROPERTY(int alto READ alto NOTIFY tamanioChanged)

public:
    explicit Ventana(QObject *parent = nullptr);

    bool pip() const { return m_pip; }
    bool pipDisponible() const { return m_disponible; }
    int ancho() const { return m_ancho; }
    int alto() const { return m_alto; }

    Q_INVOKABLE void entrarPiP(int ancho = 9, int alto = 16);
    Q_INVOKABLE void autoPiP(bool activar, int ancho = 9, int alto = 16);

signals:
    void pipChanged();
    void tamanioChanged();

private:
    void revisar();
    QTimer m_timer;
    bool m_pip = false;
    bool m_disponible = false;
    int m_ancho = 0;
    int m_alto = 0;
};

#endif // VENTANA_H
