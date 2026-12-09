#ifndef ANDROIDSHARE_H
#define ANDROIDSHARE_H

#include <QObject>

class AndroidShare : public QObject {
    Q_OBJECT
public:
    explicit AndroidShare(QObject *parent = nullptr) : QObject(parent) {}

    // Esta es la función que llamaremos desde QML
    Q_INVOKABLE void shareToGemini(const QString &text);

    // Abre el menú de Android "Compartir" (WhatsApp, Gmail, etc.) con un texto.
    // Devuelve false fuera de Android (ahí no hay menú para compartir).
    Q_INVOKABLE bool compartirTexto(const QString &texto, const QString &titulo = QString());
};

#endif