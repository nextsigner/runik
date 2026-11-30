#include "ventana.h"

#include <QDebug>
#include <QGuiApplication>
#include <QScreen>

#ifdef Q_OS_ANDROID
#include <QCoreApplication>
#include <QJniObject>
#include <QJniEnvironment>

// Arma PictureInPictureParams con la proporción pedida (Android 8+).
static QJniObject armarParams(int ancho, int alto, bool cambiarAuto, bool autoEntrar)
{
    // Android rechaza proporciones fuera de 1:2,39 .. 2,39:1
    double p = double(ancho) / double(alto);
    if (p > 2.39) { ancho = 239; alto = 100; }
    if (p < 1.0 / 2.39) { ancho = 100; alto = 239; }

    QJniObject proporcion("android/util/Rational", "(II)V", jint(ancho), jint(alto));
    QJniObject b("android/app/PictureInPictureParams$Builder");
    if (!b.isValid())
        return QJniObject();
    b.callObjectMethod("setAspectRatio",
                       "(Landroid/util/Rational;)Landroid/app/PictureInPictureParams$Builder;",
                       proporcion.object());
    if (cambiarAuto && QNativeInterface::QAndroidApplication::sdkVersion() >= 31) {
        b.callObjectMethod("setAutoEnterEnabled",
                           "(Z)Landroid/app/PictureInPictureParams$Builder;",
                           jboolean(autoEntrar));
    }
    return b.callObjectMethod("build", "()Landroid/app/PictureInPictureParams;");
}
#endif

Ventana::Ventana(QObject *parent) : QObject(parent)
{
#ifdef Q_OS_ANDROID
    if (QNativeInterface::QAndroidApplication::sdkVersion() >= 26) {
        QJniObject ctx = QNativeInterface::QAndroidApplication::context();
        QJniObject pm = ctx.callObjectMethod("getPackageManager", "()Landroid/content/pm/PackageManager;");
        if (pm.isValid()) {
            m_disponible = pm.callMethod<jboolean>("hasSystemFeature", "(Ljava/lang/String;)Z",
                                                   QJniObject::fromString("android.software.picture_in_picture").object<jstring>());
        }
        QJniEnvironment env;
        env.checkAndClearExceptions();
    }
    m_timer.setInterval(400);
    connect(&m_timer, &QTimer::timeout, this, &Ventana::revisar);
    m_timer.start();
#endif
}

void Ventana::revisar()
{
#ifdef Q_OS_ANDROID
    QJniObject act = QNativeInterface::QAndroidApplication::context();
    if (!act.isValid())
        return;
    bool r = act.callMethod<jboolean>("isInPictureInPictureMode", "()Z");
    QJniEnvironment env;
    env.checkAndClearExceptions();

    // Tamaño real de la vista de Android (píxeles físicos -> lógicos)
    int a = 0, h = 0;
    QJniObject win = act.callObjectMethod("getWindow", "()Landroid/view/Window;");
    if (!env.checkAndClearExceptions() && win.isValid()) {
        QJniObject vista = win.callObjectMethod("getDecorView", "()Landroid/view/View;");
        if (!env.checkAndClearExceptions() && vista.isValid()) {
            qreal dpr = QGuiApplication::primaryScreen() ? QGuiApplication::primaryScreen()->devicePixelRatio() : 1.0;
            if (dpr <= 0) dpr = 1.0;
            a = qRound(vista.callMethod<jint>("getWidth", "()I") / dpr);
            h = qRound(vista.callMethod<jint>("getHeight", "()I") / dpr);
            env.checkAndClearExceptions();
        }
    }
    if (a > 0 && h > 0 && (a != m_ancho || h != m_alto)) {
        m_ancho = a;
        m_alto = h;
        qDebug() << "[Ventana] tamaño:" << a << "x" << h;
        emit tamanioChanged();
    }

    if (r != m_pip) {
        m_pip = r;
        qDebug() << "[Ventana] PiP:" << r;
        emit pipChanged();
    }
#endif
}

void Ventana::entrarPiP(int ancho, int alto)
{
#ifdef Q_OS_ANDROID
    if (!m_disponible || ancho <= 0 || alto <= 0)
        return;
    QNativeInterface::QAndroidApplication::runOnAndroidMainThread([ancho, alto]() {
        QJniEnvironment env;
        QJniObject act = QNativeInterface::QAndroidApplication::context();
        QJniObject params = armarParams(ancho, alto, false, false);
        if (!act.isValid() || !params.isValid()) {
            env.checkAndClearExceptions();
            return;
        }
        act.callMethod<jboolean>("enterPictureInPictureMode",
                                 "(Landroid/app/PictureInPictureParams;)Z", params.object());
        if (env.checkAndClearExceptions())
            qWarning() << "[Ventana] No se pudo entrar en imagen en imagen";
    });
    QTimer::singleShot(800, this, &Ventana::revisar);
#else
    Q_UNUSED(ancho) Q_UNUSED(alto)
#endif
}

void Ventana::autoPiP(bool activar, int ancho, int alto)
{
#ifdef Q_OS_ANDROID
    if (!m_disponible || ancho <= 0 || alto <= 0)
        return;
    QNativeInterface::QAndroidApplication::runOnAndroidMainThread([activar, ancho, alto]() {
        QJniEnvironment env;
        QJniObject act = QNativeInterface::QAndroidApplication::context();
        QJniObject params = armarParams(ancho, alto, true, activar);
        if (act.isValid() && params.isValid())
            act.callMethod<void>("setPictureInPictureParams",
                                 "(Landroid/app/PictureInPictureParams;)V", params.object());
        env.checkAndClearExceptions();
    });
#else
    Q_UNUSED(activar) Q_UNUSED(ancho) Q_UNUSED(alto)
#endif
}
