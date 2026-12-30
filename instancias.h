#ifndef INSTANCIAS_H
#define INSTANCIAS_H

#include <QObject>
#include <QRect>
#include <QString>
#include <QVariant>

// Varias instancias de Runik a la vez (por ejemplo sistema-solar en una
// ventana y zoolar en otra). Se expone en QML como el objeto global "instancias".
//
//   instancias.numero                  -> 1 en el Runik principal, 2 o 3 en las otras ranuras
//   instancias.maximo                  -> cantidad total de ranuras (3)
//   instancias.disponible              -> true si se pueden abrir otras instancias
//   instancias.abrirGit(url)           -> abre el repo de GitHub en otra instancia
//   instancias.abrirCarpeta(carpeta)   -> abre una carpeta ya descargada (con main.qml)
//   instancias.abrir("folder=..." | "git=...", ranura) -> forma general
//   instancias.estaAbierta(ranura)     -> true si esa ranura está corriendo
//   instancias.cerrar(ranura)          -> cierra esa ranura
//   instancias.pantallas()             -> [{id, nombre, ancho, alto}] pantallas conectadas
//   instancias.abrirEnPantalla(param, pantalla, ranura) -> como abrir, en esa pantalla (id)
//   instancias.pantallaActual()        -> {id, ancho, alto, x, y, w, h, escritorio}: dónde está esta ventana
//   instancias.abrirEnArea(param, pantalla, x, y, ancho, alto, ranura) -> con ese lugar y tamaño (en un escritorio)
//
// Las funciones abrir... devuelven el número de ranura usada (0 si falló).
// Con ranura = 0 (por defecto) se usa la primera libre; si están todas
// ocupadas se reemplaza la app de la ranura 2 (o la 3 si se pide desde la 2).
//
// En Android cada ranura es una actividad en su propio proceso (":inst2",
// ":inst3"); se abre al lado de la actual (pantalla dividida) si el equipo lo
// permite. En escritorio se lanza otro proceso de Runik con -runik_param=...

class Instancias : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int numero READ numero CONSTANT)
    Q_PROPERTY(int maximo READ maximo CONSTANT)
    Q_PROPERTY(bool disponible READ disponible CONSTANT)

public:
    explicit Instancias(QObject *parent = nullptr);

    int numero() const { return m_numero; }
    int maximo() const { return 3; }
    bool disponible() const;

    Q_INVOKABLE int abrir(const QString &param, int ranura = 0);
    Q_INVOKABLE int abrirEnPantalla(const QString &param, int pantalla, int ranura = 0);
    Q_INVOKABLE int abrirEnArea(const QString &param, int pantalla, int x, int y, int ancho, int alto, int ranura = 0);
    Q_INVOKABLE QVariantList pantallas();
    Q_INVOKABLE QVariantMap pantallaActual();
    // Escritorio: pone las ventanas de esta instancia en la pantalla pedida con -pantalla=N
    void ubicarVentana(QObject *obj);
    Q_INVOKABLE int abrirGit(const QString &url, int ranura = 0);
    Q_INVOKABLE int abrirCarpeta(const QString &carpeta, int ranura = 0);
    Q_INVOKABLE bool estaAbierta(int ranura);
    Q_INVOKABLE void cerrar(int ranura);

private:
    int elegirRanura();
    int pidDeRanura(int ranura);
    int abrirVentana(const QString &param, int pantalla, int ranura, const QRect &area);
    void lanzar(const QString &param, int ranura, int pantalla, const QRect &area);
    int m_numero = 1;
    int m_pantallaInicio = -1;
};

#endif // INSTANCIAS_H
