#ifndef ACCESIBILIDAD_H
#define ACCESIBILIDAD_H

#include <QObject>
#include <QTimer>

// Puente de accesibilidad para las apps QML que corre Runik.
// Se expone en QML como el objeto global "accesibilidad".
//
//   accesibilidad.talkback        -> true si TalkBack (exploración táctil) está activo
//   accesibilidad.activo          -> true si Qt tiene la accesibilidad encendida
//   accesibilidad.anunciar(texto) -> TalkBack lee el texto en voz alta
//   accesibilidad.abrirAjustes()  -> abre Ajustes > Accesibilidad de Android
//   accesibilidad.decir(texto)    -> lo dice en voz alta con la voz de Android
//                                    (TextToSpeech), aunque TalkBack esté apagado
//   accesibilidad.callar()        -> corta lo que se esté diciendo
//
//   Modo exploración propio con TalkBack (Android):
//   accesibilidad.exploracionPropia = true -> con TalkBack prendido, Runik pone
//        una capa encima de la app que le pasa el dedo de TalkBack (ver CapaExploracion.java):
//   onExplorado(x, y, fase) -> posición del dedo en coordenadas globales de Qt
//                              (usar mapFromGlobal). fase: 0 apoyó, 1 movió, 2 levantó
//   onDobleToque()          -> doble toque de TalkBack
//   onAjustado(direccion)   -> deslizar arriba (+1) / abajo (-1) de TalkBack
//
// Ver ACCESIBILIDAD.md para cómo hacer que una app QML responda a los gestos de TalkBack.

class Accesibilidad : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool talkback READ talkback NOTIFY talkbackChanged)
    Q_PROPERTY(bool activo READ activo NOTIFY activoChanged)
    Q_PROPERTY(bool exploracionPropia READ exploracionPropia WRITE setExploracionPropia NOTIFY exploracionPropiaChanged)

public:
    explicit Accesibilidad(QObject *parent = nullptr);
    ~Accesibilidad() override;

    bool talkback() const { return m_talkback; }
    bool activo() const { return m_activo; }
    bool exploracionPropia() const { return m_exploracionPropia; }
    void setExploracionPropia(bool v);

    // asertivo=true interrumpe lo que TalkBack esté leyendo (solo escritorio, Qt 6.8+).
    Q_INVOKABLE void anunciar(const QString &texto, bool asertivo = false);
    Q_INVOKABLE void abrirAjustes();
    // Voz propia (TextToSpeech de Android). No depende de TalkBack.
    Q_INVOKABLE void decir(const QString &texto);
    Q_INVOKABLE void callar();
    Q_INVOKABLE void actualizar();

signals:
    void talkbackChanged();
    void activoChanged();
    void exploracionPropiaChanged();
    // Capa de exploración (solo con TalkBack y exploracionPropia)
    void explorado(qreal x, qreal y, int fase);
    void dobleToque();
    void ajustado(int direccion);

private:
    bool leerTalkback() const;
    void aplicarCapa();
    QTimer m_timer;
    bool m_talkback = false;
    bool m_activo = false;
    bool m_exploracionPropia = false;
    bool m_capaPuesta = false;
};

#endif // ACCESIBILIDAD_H
