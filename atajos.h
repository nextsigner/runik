#ifndef ATAJOS_H
#define ATAJOS_H

#include <QElapsedTimer>
#include <QObject>
#include <QPointer>
#include <QString>

class QQmlApplicationEngine;
class QQuickWindow;

// Escape y F5 para todas las apps QML, sin que cada una los programe: ver ATAJOS.md
//   Escape (escritorio): vuelve un paso atrás y, al final, pregunta si cerrar la app.
//   F5: busca cambios de la app en GitHub y, si hay, ofrece actualizarla.
// Primero decide la app: solo se actúa si no usó la tecla. El cartel es Atajos.qml.
class Atajos : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool escapeActivo READ escapeActivo CONSTANT)
public:
    explicit Atajos(QQmlApplicationEngine *engine);

    bool escapeActivo() const;
    // true si lo que está pasando ahora lo causó la tecla Escape
    Q_INVOKABLE bool porEscape() const;
    // Versión (commit) y repositorio que Runik anotó al descargar la app. "" si no se sabe
    Q_INVOKABLE QString version(const QString &nombre) const;
    Q_INVOKABLE QString repositorio(const QString &nombre) const;
    Q_INVOKABLE void salir();

protected:
    bool eventFilter(QObject *o, QEvent *e) override;

private:
    void alCrear(QObject *obj, const QString &archivo);
    void alPedirSalir();
    bool abierto() const;
    QQmlApplicationEngine *m_engine;
    QPointer<QQuickWindow> m_ventana;
    QPointer<QObject> m_cartel;
    QElapsedTimer m_escape;
    bool m_reenviando = false;
};

#endif // ATAJOS_H
