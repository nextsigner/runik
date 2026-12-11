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

    // Abre el menú de Android "Compartir" con un archivo (ej. una captura PNG).
    // Usa el FileProvider de Qt (<paquete>.qtprovider) que ya está en el AndroidManifest.
    // La ruta tiene que estar en un lugar que cubra res/xml/qtprovider_paths.xml
    // (ej. Documents/...). Devuelve false fuera de Android o si falla.
    Q_INVOKABLE bool compartirArchivo(const QString &ruta, const QString &mime = QStringLiteral("image/png"), const QString &titulo = QString());
};

#endif