#include "androidshare.h"
#include <QGuiApplication>
#include <QFileInfo>
#include <QUrl>

#ifdef Q_OS_ANDROID
#include <QJniObject>
#include <QJniEnvironment>
#endif

void AndroidShare::shareToGemini(const QString &text) {
#ifdef Q_OS_ANDROID
    QJniObject jText = QJniObject::fromString(text);

    // 1. Crear el Intent: Intent intent = new Intent(Intent.ACTION_SEND);
    QJniObject intent("android/content/Intent");
    QJniObject actionSend = QJniObject::getStaticObjectField("android/content/Intent", "ACTION_SEND", "Ljava/lang/String;");
    intent.callObjectMethod("setAction", "(Ljava/lang/String;)Landroid/content/Intent;", actionSend.object());

    // 2. Añadir el texto: intent.putExtra(Intent.EXTRA_TEXT, text);
    QJniObject extraText = QJniObject::getStaticObjectField("android/content/Intent", "EXTRA_TEXT", "Ljava/lang/String;");
    intent.callObjectMethod("putExtra", "(Ljava/lang/String;Ljava/lang/String;)Landroid/content/Intent;",
                            extraText.object(), jText.object());

    // 3. Definir el tipo MIME: intent.setType("text/plain");
    QJniObject mimeType = QJniObject::fromString("text/plain");
    intent.callObjectMethod("setType", "(Ljava/lang/String;)Landroid/content/Intent;", mimeType.object());

    // 4. (Opcional) Intentar forzar la App de Gemini si conoces su nombre de paquete
    // intent.setPackage("com.google.android.apps.bard");

    // 5. Iniciar la actividad
    QJniObject activity = QNativeInterface::QAndroidApplication::context();
    activity.callMethod<void>("startActivity", "(Landroid/content/Intent;)V", intent.object());
#else
    qDebug() << "Compartir solo funciona en Android: " << text;
#endif
}

bool AndroidShare::compartirTexto(const QString &texto, const QString &titulo) {
#ifdef Q_OS_ANDROID
    QJniObject intent("android/content/Intent");
    QJniObject actionSend = QJniObject::getStaticObjectField("android/content/Intent", "ACTION_SEND", "Ljava/lang/String;");
    intent.callObjectMethod("setAction", "(Ljava/lang/String;)Landroid/content/Intent;", actionSend.object());
    QJniObject extraText = QJniObject::getStaticObjectField("android/content/Intent", "EXTRA_TEXT", "Ljava/lang/String;");
    intent.callObjectMethod("putExtra", "(Ljava/lang/String;Ljava/lang/String;)Landroid/content/Intent;",
                            extraText.object(), QJniObject::fromString(texto).object());
    intent.callObjectMethod("setType", "(Ljava/lang/String;)Landroid/content/Intent;",
                            QJniObject::fromString("text/plain").object());

    // Menú "Compartir con..." de Android
    QJniObject chooser = QJniObject::callStaticObjectMethod("android/content/Intent", "createChooser",
        "(Landroid/content/Intent;Ljava/lang/CharSequence;)Landroid/content/Intent;",
        intent.object(), QJniObject::fromString(titulo.isEmpty() ? QStringLiteral("Compartir") : titulo).object());

    QJniObject activity = QNativeInterface::QAndroidApplication::context();
    activity.callMethod<void>("startActivity", "(Landroid/content/Intent;)V", chooser.object());
    QJniEnvironment env;
    if (env.checkAndClearExceptions()) return false;
    return true;
#else
    Q_UNUSED(texto)
    Q_UNUSED(titulo)
    return false;
#endif
}

bool AndroidShare::compartirArchivo(const QString &ruta, const QString &mime, const QString &titulo) {
#ifdef Q_OS_ANDROID
    QString r = ruta;
    if (r.startsWith(QStringLiteral("file:"))) r = QUrl(r).toLocalFile();
    if (!QFileInfo::exists(r)) return false;

    QJniEnvironment env;
    QJniObject context = QNativeInterface::QAndroidApplication::context();

    // Uri content:// del archivo, con el FileProvider de Qt
    QJniObject archivo("java/io/File", "(Ljava/lang/String;)V", QJniObject::fromString(r).object<jstring>());
    QJniObject paquete = context.callObjectMethod("getPackageName", "()Ljava/lang/String;");
    QJniObject autoridad = QJniObject::fromString(paquete.toString() + QStringLiteral(".qtprovider"));
    QJniObject uri = QJniObject::callStaticObjectMethod("androidx/core/content/FileProvider", "getUriForFile",
        "(Landroid/content/Context;Ljava/lang/String;Ljava/io/File;)Landroid/net/Uri;",
        context.object(), autoridad.object<jstring>(), archivo.object());
    if (env.checkAndClearExceptions() || !uri.isValid()) return false;

    QJniObject intent("android/content/Intent");
    QJniObject actionSend = QJniObject::getStaticObjectField("android/content/Intent", "ACTION_SEND", "Ljava/lang/String;");
    intent.callObjectMethod("setAction", "(Ljava/lang/String;)Landroid/content/Intent;", actionSend.object());
    intent.callObjectMethod("setType", "(Ljava/lang/String;)Landroid/content/Intent;",
                            QJniObject::fromString(mime.isEmpty() ? QStringLiteral("image/png") : mime).object());
    QJniObject extraStream = QJniObject::getStaticObjectField("android/content/Intent", "EXTRA_STREAM", "Ljava/lang/String;");
    intent.callObjectMethod("putExtra", "(Ljava/lang/String;Landroid/os/Parcelable;)Landroid/content/Intent;",
                            extraStream.object(), uri.object());
    // FLAG_GRANT_READ_URI_PERMISSION = 1: la app elegida puede leer el archivo
    intent.callObjectMethod("addFlags", "(I)Landroid/content/Intent;", jint(1));
    QJniObject clip = QJniObject::callStaticObjectMethod("android/content/ClipData", "newRawUri",
        "(Ljava/lang/CharSequence;Landroid/net/Uri;)Landroid/content/ClipData;",
        QJniObject::fromString(QString()).object(), uri.object());
    if (clip.isValid())
        intent.callMethod<void>("setClipData", "(Landroid/content/ClipData;)V", clip.object());

    QJniObject chooser = QJniObject::callStaticObjectMethod("android/content/Intent", "createChooser",
        "(Landroid/content/Intent;Ljava/lang/CharSequence;)Landroid/content/Intent;",
        intent.object(), QJniObject::fromString(titulo.isEmpty() ? QStringLiteral("Compartir") : titulo).object());
    chooser.callObjectMethod("addFlags", "(I)Landroid/content/Intent;", jint(1));

    context.callMethod<void>("startActivity", "(Landroid/content/Intent;)V", chooser.object());
    if (env.checkAndClearExceptions()) return false;
    return true;
#else
    Q_UNUSED(ruta)
    Q_UNUSED(mime)
    Q_UNUSED(titulo)
    return false;
#endif
}
