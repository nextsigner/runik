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
// Lo hace Vibrador.java (android/src/org/unikode/runik): ver su log "RunikVibrador".
static void vibrarAndroid(const QList<qint64> &patron)
{
    if (patron.isEmpty())
        return;
    QNativeInterface::QAndroidApplication::runOnAndroidMainThread([patron]() {
        QJniEnvironment env;
        QJniObject ctx = QNativeInterface::QAndroidApplication::context();
        if (!ctx.isValid()) {
            qWarning() << "[Dispositivo] vibrar: no hay contexto de Android";
            return;
        }
        jlongArray arr = env->NewLongArray(patron.size());
        QVector<jlong> datos;
        for (qint64 v : patron)
            datos.append(static_cast<jlong>(v < 0 ? 0 : v));
        env->SetLongArrayRegion(arr, 0, datos.size(), datos.constData());
        QJniObject::callStaticMethod<void>("org/unikode/runik/Vibrador", "vibrar",
                                           "(Landroid/content/Context;[J)V",
                                           ctx.object(), arr);
        if (env.checkAndClearExceptions(QJniEnvironment::OutputMode::Verbose))
            qWarning() << "[Dispositivo] vibrar: falló Vibrador.java";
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
    qDebug() << "[Dispositivo] vibrar" << ms << "ms";
#ifdef Q_OS_ANDROID
    vibrarAndroid({0, ms});
#endif
}

void Dispositivo::vibrarPatron(const QVariantList &patron)
{
    qDebug() << "[Dispositivo] vibrarPatron" << patron;
#ifdef Q_OS_ANDROID
    QList<qint64> p;
    for (const QVariant &v : patron)
        p.append(v.toLongLong());
    vibrarAndroid(p);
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
        QJniObject::callStaticMethod<void>("org/unikode/runik/Vibrador", "cancelar",
                                           "(Landroid/content/Context;)V", ctx.object());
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

// Con true, la app sigue funcionando (Timer, texto a voz, red) con la pantalla bloqueada:
// servicio en primer plano + WakeLock (SegundoPlano.java). Hay que llamarlo con la app a la
// vista, y con false cuando ya no hace falta, para no gastar batería.
void Dispositivo::segundoPlano(bool activo, const QString &texto)
{
    qDebug() << "[Dispositivo] segundoPlano" << activo << texto;
#ifdef Q_OS_ANDROID
    QNativeInterface::QAndroidApplication::runOnAndroidMainThread([activo, texto]() {
        QJniEnvironment env;
        QJniObject ctx = QNativeInterface::QAndroidApplication::context();
        if (!ctx.isValid())
            return;
        if (activo) {
            QJniObject jTexto = QJniObject::fromString(texto);
            QJniObject::callStaticMethod<void>("org/unikode/runik/SegundoPlano", "iniciar",
                                               "(Landroid/content/Context;Ljava/lang/String;)V",
                                               ctx.object(), jTexto.object());
        } else {
            QJniObject::callStaticMethod<void>("org/unikode/runik/SegundoPlano", "detener",
                                               "(Landroid/content/Context;)V", ctx.object());
        }
        if (env.checkAndClearExceptions(QJniEnvironment::OutputMode::Verbose))
            qWarning() << "[Dispositivo] segundoPlano: falló SegundoPlano.java";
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

// Limita los cuadros por segundo: le pide a Android que la pantalla funcione a "fps" Hz
// (ej. 60 en un celular de 120 Hz). Qt dibuja al ritmo de la pantalla (vsync), así que con la
// pantalla a 60 Hz las apps QML quedan en 60 cuadros por segundo, más parejos y con menos
// calor. Busca el modo de pantalla de la misma resolución con la frecuencia más cercana y lo
// pone como preferido de esta ventana (preferredDisplayModeId), además de preferredRefreshRate.
// fps <= 0 lo deja libre otra vez (lo que elija Android). Si el usuario forzó la frecuencia
// máxima en los ajustes del teléfono, Android puede no hacer caso.
void Dispositivo::limitarFps(int fps)
{
    if (fps < 0)
        fps = 0;
    if (fps != m_fpsLimite) {
        m_fpsLimite = fps;
        emit fpsLimiteChanged();
    }
    qDebug() << "[Dispositivo] limitarFps" << fps;
#ifdef Q_OS_ANDROID
    QNativeInterface::QAndroidApplication::runOnAndroidMainThread([fps]() {
        QJniEnvironment env;
        QJniObject win = ventanaAndroid(env);
        if (!win.isValid())
            return;
        QJniObject lp = win.callObjectMethod("getAttributes", "()Landroid/view/WindowManager$LayoutParams;");
        if (env.checkAndClearExceptions() || !lp.isValid())
            return;
        jint modoId = 0;
        if (fps > 0) {
            QJniObject wm = win.callObjectMethod("getWindowManager", "()Landroid/view/WindowManager;");
            QJniObject disp = wm.isValid() ? wm.callObjectMethod("getDefaultDisplay", "()Landroid/view/Display;") : QJniObject();
            if (env.checkAndClearExceptions())
                disp = QJniObject();
            if (disp.isValid()) {
                QJniObject actual = disp.callObjectMethod("getMode", "()Landroid/view/Display$Mode;");
                QJniObject modos = disp.callObjectMethod("getSupportedModes", "()[Landroid/view/Display$Mode;");
                if (!env.checkAndClearExceptions() && actual.isValid() && modos.isValid()) {
                    const jint ancho = actual.callMethod<jint>("getPhysicalWidth");
                    const jint alto = actual.callMethod<jint>("getPhysicalHeight");
                    jobjectArray arr = static_cast<jobjectArray>(modos.object());
                    const jsize n = env->GetArrayLength(arr);
                    float mejorDif = 1e9f;
                    for (jsize i = 0; i < n; ++i) {
                        QJniObject m = QJniObject::fromLocalRef(env->GetObjectArrayElement(arr, i));
                        if (m.callMethod<jint>("getPhysicalWidth") != ancho || m.callMethod<jint>("getPhysicalHeight") != alto)
                            continue;
                        const float hz = m.callMethod<jfloat>("getRefreshRate");
                        qDebug() << "[Dispositivo] modo de pantalla" << m.callMethod<jint>("getModeId") << hz << "Hz";
                        const float dif = qAbs(hz - fps);
                        if (dif < mejorDif) {
                            mejorDif = dif;
                            modoId = m.callMethod<jint>("getModeId");
                        }
                    }
                    env.checkAndClearExceptions();
                }
            }
        }
        lp.setField<jint>("preferredDisplayModeId", modoId);
        lp.setField<jfloat>("preferredRefreshRate", static_cast<jfloat>(fps));
        win.callMethod<void>("setAttributes", "(Landroid/view/WindowManager$LayoutParams;)V", lp.object());
        if (env.checkAndClearExceptions(QJniEnvironment::OutputMode::Verbose))
            qWarning() << "[Dispositivo] limitarFps: Android no aceptó el cambio";
        else
            qDebug() << "[Dispositivo] limitarFps: modo de pantalla preferido" << modoId;
    });
#endif
}

// Deja la pantalla fija, o la libera. Vale para esta ventana de Runik.
void Dispositivo::orientacion(const QString &modo)
{
    // Constantes de android.content.pm.ActivityInfo
    int valor = -1;                          // SCREEN_ORIENTATION_UNSPECIFIED
    if (modo == QLatin1String("vertical"))
        valor = 1;                           // SCREEN_ORIENTATION_PORTRAIT
    else if (modo == QLatin1String("horizontal"))
        valor = 0;                           // SCREEN_ORIENTATION_LANDSCAPE
    else if (modo != QLatin1String("libre"))
        qWarning() << "[Dispositivo] orientacion: no existe" << modo << "(se usa libre)";
    qDebug() << "[Dispositivo] orientacion" << modo;
#ifdef Q_OS_ANDROID
    QNativeInterface::QAndroidApplication::runOnAndroidMainThread([valor]() {
        QJniEnvironment env;
        QJniObject actividad = QNativeInterface::QAndroidApplication::context();
        if (!actividad.isValid() || !QNativeInterface::QAndroidApplication::isActivityContext())
            return;
        actividad.callMethod<void>("setRequestedOrientation", "(I)V", jint(valor));
        if (env.checkAndClearExceptions(QJniEnvironment::OutputMode::Verbose))
            qWarning() << "[Dispositivo] orientacion: Android no aceptó el cambio";
    });
#else
    Q_UNUSED(valor)
#endif
}
