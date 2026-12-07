#include "dispositivo.h"

#include <QCoreApplication>
#include <QGuiApplication>
#include <QPermissions>
#include <QDebug>

#ifdef RUNIK_GPS
// Usar Qt Positioning desde C++ obliga a enlazarlo, así androiddeployqt
// mete en el APK la librería y el plugin de GPS de Android.
#include <QGeoPositionInfoSource>
#endif

#ifdef Q_OS_ANDROID
#include <QJniObject>
#include <QJniEnvironment>

// Vibra con el patrón de Android: [espera, vibra, espera, vibra, ...] en ms.
static void vibrarAndroid(const QList<qint64> &patron)
{
    if (patron.isEmpty())
        return;
    QNativeInterface::QAndroidApplication::runOnAndroidMainThread([patron]() {
        QJniEnvironment env;
        QJniObject ctx = QNativeInterface::QAndroidApplication::context();
        if (!ctx.isValid())
            return;
        QJniObject vib = ctx.callObjectMethod("getSystemService",
                                              "(Ljava/lang/String;)Ljava/lang/Object;",
                                              QJniObject::fromString(QStringLiteral("vibrator")).object<jstring>());
        if (env.checkAndClearExceptions() || !vib.isValid())
            return;

        jlongArray arr = env->NewLongArray(patron.size());
        QVector<jlong> datos;
        for (qint64 v : patron)
            datos.append(static_cast<jlong>(v < 0 ? 0 : v));
        env->SetLongArrayRegion(arr, 0, datos.size(), datos.constData());

        const int sdk = QNativeInterface::QAndroidApplication::sdkVersion();
        if (sdk >= 26) {
            // VibrationEffect.createWaveform(patron, -1) + AudioAttributes de alarma
            QJniObject efecto = QJniObject::callStaticObjectMethod(
                "android/os/VibrationEffect", "createWaveform",
                "([JI)Landroid/os/VibrationEffect;", arr, jint(-1));
            QJniObject builder("android/media/AudioAttributes$Builder");
            QJniObject b2 = builder.callObjectMethod("setUsage",
                                                     "(I)Landroid/media/AudioAttributes$Builder;",
                                                     jint(4)); // USAGE_ALARM
            QJniObject attrs = b2.isValid()
                ? b2.callObjectMethod("build", "()Landroid/media/AudioAttributes;")
                : QJniObject();
            if (efecto.isValid() && attrs.isValid()) {
                vib.callMethod<void>("vibrate",
                                     "(Landroid/os/VibrationEffect;Landroid/media/AudioAttributes;)V",
                                     efecto.object(), attrs.object());
            } else if (efecto.isValid()) {
                vib.callMethod<void>("vibrate", "(Landroid/os/VibrationEffect;)V", efecto.object());
            }
        } else {
            vib.callMethod<void>("vibrate", "([JI)V", arr, jint(-1));
        }
        env.checkAndClearExceptions();
        env->DeleteLocalRef(arr);
    });
}

static QJniObject ventanaAndroid(QJniEnvironment &env)
{
    QJniObject ctx = QNativeInterface::QAndroidApplication::context();
    if (!ctx.isValid())
        return QJniObject();
    QJniObject win = ctx.callObjectMethod("getWindow", "()Landroid/view/Window;");
    if (env.checkAndClearExceptions())
        return QJniObject();
    return win;
}
#endif

Dispositivo::Dispositivo(QObject *parent) : QObject(parent)
{
    revisarUbicacion();
    qDebug() << "[Dispositivo] fuentes de GPS:" << fuentesGps();
}

static QLocationPermission permisoUbicacion()
{
    QLocationPermission p;
    p.setAccuracy(QLocationPermission::Precise);
    p.setAvailability(QLocationPermission::WhenInUse);
    return p;
}

QStringList Dispositivo::fuentesGps() const
{
#ifdef RUNIK_GPS
    return QGeoPositionInfoSource::availableSources();
#else
    return QStringList();
#endif
}

void Dispositivo::revisarUbicacion()
{
    int nuevo = 0;
    switch (qApp->checkPermission(permisoUbicacion())) {
    case Qt::PermissionStatus::Granted: nuevo = 1; break;
    case Qt::PermissionStatus::Denied: nuevo = 2; break;
    default: nuevo = 0; break;
    }
    if (nuevo != m_ubicacion) {
        m_ubicacion = nuevo;
        emit ubicacionChanged();
    }
}

void Dispositivo::pedirUbicacion()
{
    revisarUbicacion();
    if (m_ubicacion == 1)
        return;
    qApp->requestPermission(permisoUbicacion(), this, [this](const QPermission &p) {
        Q_UNUSED(p)
        revisarUbicacion();
    });
}

void Dispositivo::vibrar(int ms)
{
    if (ms <= 0)
        ms = 500;
#ifdef Q_OS_ANDROID
    vibrarAndroid({0, ms});
#else
    qDebug() << "[Dispositivo] vibrar" << ms << "ms";
#endif
}

void Dispositivo::vibrarPatron(const QVariantList &patron)
{
#ifdef Q_OS_ANDROID
    QList<qint64> p;
    for (const QVariant &v : patron)
        p.append(v.toLongLong());
    vibrarAndroid(p);
#else
    qDebug() << "[Dispositivo] vibrarPatron" << patron;
#endif
}

void Dispositivo::cancelarVibracion()
{
#ifdef Q_OS_ANDROID
    QNativeInterface::QAndroidApplication::runOnAndroidMainThread([]() {
        QJniEnvironment env;
        QJniObject ctx = QNativeInterface::QAndroidApplication::context();
        if (!ctx.isValid())
            return;
        QJniObject vib = ctx.callObjectMethod("getSystemService",
                                              "(Ljava/lang/String;)Ljava/lang/Object;",
                                              QJniObject::fromString(QStringLiteral("vibrator")).object<jstring>());
        if (!env.checkAndClearExceptions() && vib.isValid())
            vib.callMethod<void>("cancel");
        env.checkAndClearExceptions();
    });
#endif
}

void Dispositivo::setPantallaEncendida(bool v)
{
    if (v == m_pantallaEncendida)
        return;
    m_pantallaEncendida = v;
    emit pantallaEncendidaChanged();
#ifdef Q_OS_ANDROID
    QNativeInterface::QAndroidApplication::runOnAndroidMainThread([v]() {
        QJniEnvironment env;
        QJniObject win = ventanaAndroid(env);
        if (!win.isValid())
            return;
        const jint FLAG_KEEP_SCREEN_ON = 0x00000080;
        if (v)
            win.callMethod<void>("addFlags", "(I)V", FLAG_KEEP_SCREEN_ON);
        else
            win.callMethod<void>("clearFlags", "(I)V", FLAG_KEEP_SCREEN_ON);
        env.checkAndClearExceptions();
    });
#endif
}

void Dispositivo::brillo(qreal valor)
{
    if (valor > 1.0)
        valor = 1.0;
    if (valor < 0.0)
        valor = -1.0; // el brillo del sistema
#ifdef Q_OS_ANDROID
    const float b = static_cast<float>(valor);
    QNativeInterface::QAndroidApplication::runOnAndroidMainThread([b]() {
        QJniEnvironment env;
        QJniObject win = ventanaAndroid(env);
        if (!win.isValid())
            return;
        QJniObject lp = win.callObjectMethod("getAttributes", "()Landroid/view/WindowManager$LayoutParams;");
        if (env.checkAndClearExceptions() || !lp.isValid())
            return;
        lp.setField<jfloat>("screenBrightness", b);
        win.callMethod<void>("setAttributes", "(Landroid/view/WindowManager$LayoutParams;)V", lp.object());
        env.checkAndClearExceptions();
    });
#else
    qDebug() << "[Dispositivo] brillo" << valor;
#endif
}
