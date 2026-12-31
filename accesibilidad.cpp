#include "accesibilidad.h"

#include <QAccessible>
#include <QGuiApplication>
#include <QWindow>
#include <QScreen>
#include <QDebug>

#ifdef Q_OS_ANDROID
#include <QJniObject>
#include <QJniEnvironment>
#include <QCoreApplication>
#else
#include <QTextToSpeech>
#endif

#ifndef Q_OS_ANDROID
// En escritorio, la voz del sistema (QTextToSpeech). En Runik Linux es la de vozd. Se crea la primera vez que hace falta
static QTextToSpeech *voz(bool crear)
{
    static QTextToSpeech *v = nullptr;
    if (!v && crear && QTextToSpeech::availableEngines().size() > 0)
        v = new QTextToSpeech(qApp);
    return v;
}
#endif

#ifdef Q_OS_ANDROID
// Voz de Android (android.speech.tts.TextToSpeech). Se crea una sola vez,
// siempre desde el hilo principal de Android.
static QJniObject s_voz;

static void crearVoz()
{
    if (s_voz.isValid())
        return;
    QJniEnvironment env;
    QJniObject ctx = QNativeInterface::QAndroidApplication::context();
    if (!ctx.isValid())
        return;
    s_voz = QJniObject("android/speech/tts/TextToSpeech",
                       "(Landroid/content/Context;Landroid/speech/tts/TextToSpeech$OnInitListener;)V",
                       ctx.object(), static_cast<jobject>(nullptr));
    if (env.checkAndClearExceptions())
        s_voz = QJniObject();
}

// Devuelve false si la voz todavía no terminó de iniciar.
static bool hablarVoz(const QString &texto)
{
    crearVoz();
    if (!s_voz.isValid())
        return false;
    QJniEnvironment env;
    jint r = s_voz.callMethod<jint>("speak",
                                    "(Ljava/lang/CharSequence;ILandroid/os/Bundle;Ljava/lang/String;)I",
                                    QJniObject::fromString(texto).object<jstring>(),
                                    jint(0), // QUEUE_FLUSH: corta lo anterior
                                    static_cast<jobject>(nullptr),
                                    QJniObject::fromString(QStringLiteral("runik")).object<jstring>());
    if (env.checkAndClearExceptions())
        return false;
    return r == 0; // TextToSpeech.SUCCESS
}

// ---------- Capa de exploración (CapaExploracion.java) ----------
// Java llama a estas funciones desde el hilo de Android; las señales se emiten
// en el hilo de Qt.
static Accesibilidad *s_accesibilidad = nullptr;

static qreal escalaPantalla()
{
    QScreen *pantalla = QGuiApplication::primaryScreen();
    return (pantalla && pantalla->devicePixelRatio() > 0) ? pantalla->devicePixelRatio() : 1.0;
}

static void JNICALL jniExplorado(JNIEnv *, jclass, jfloat x, jfloat y, jint fase)
{
    Accesibilidad *a = s_accesibilidad;
    if (!a)
        return;
    QMetaObject::invokeMethod(a, [a, x, y, fase]() {
        // píxeles de pantalla -> coordenadas globales de Qt
        const qreal e = escalaPantalla();
        emit a->explorado(x / e, y / e, int(fase));
    }, Qt::QueuedConnection);
}

static void JNICALL jniDobleToque(JNIEnv *, jclass)
{
    Accesibilidad *a = s_accesibilidad;
    if (a)
        QMetaObject::invokeMethod(a, [a]() { emit a->dobleToque(); }, Qt::QueuedConnection);
}

static void JNICALL jniAjustado(JNIEnv *, jclass, jint direccion)
{
    Accesibilidad *a = s_accesibilidad;
    if (a)
        QMetaObject::invokeMethod(a, [a, direccion]() { emit a->ajustado(int(direccion)); }, Qt::QueuedConnection);
}

static void registrarCapa()
{
    static bool hecho = false;
    if (hecho)
        return;
    static const JNINativeMethod metodos[] = {
        { "explorado", "(FFI)V", reinterpret_cast<void *>(jniExplorado) },
        { "dobleToque", "()V", reinterpret_cast<void *>(jniDobleToque) },
        { "ajustado", "(I)V", reinterpret_cast<void *>(jniAjustado) },
    };
    QJniEnvironment env;
    hecho = env.registerNativeMethods("org/unikode/runik/CapaExploracion", metodos, 3);
    if (!hecho)
        qWarning() << "[Accesibilidad] No se pudo registrar CapaExploracion";
}
#endif

Accesibilidad::Accesibilidad(QObject *parent) : QObject(parent)
{
#ifdef Q_OS_ANDROID
    s_accesibilidad = this;
    registrarCapa();
    // La voz tarda un momento en iniciar: se crea desde ya.
    QNativeInterface::QAndroidApplication::runOnAndroidMainThread([]() { crearVoz(); });
#endif
    // TalkBack se puede prender o apagar con la app abierta: se revisa cada 1,5 s.
    m_timer.setInterval(1500);
    connect(&m_timer, &QTimer::timeout, this, &Accesibilidad::actualizar);
    m_timer.start();
    actualizar();
}

Accesibilidad::~Accesibilidad()
{
#ifdef Q_OS_ANDROID
    if (s_accesibilidad == this)
        s_accesibilidad = nullptr;
#endif
}

void Accesibilidad::setExploracionPropia(bool v)
{
    if (v == m_exploracionPropia)
        return;
    m_exploracionPropia = v;
    emit exploracionPropiaChanged();
    aplicarCapa();
}

// La capa se muestra solo si la app la pidió Y TalkBack está prendido.
void Accesibilidad::aplicarCapa()
{
    const bool poner = m_exploracionPropia && m_talkback;
    if (poner == m_capaPuesta)
        return;
    m_capaPuesta = poner;
#ifdef Q_OS_ANDROID
    QJniObject ctx = QNativeInterface::QAndroidApplication::context();
    if (!ctx.isValid())
        return;
    QJniObject::callStaticMethod<void>("org/unikode/runik/CapaExploracion", "poner",
                                       "(Landroid/content/Context;Z)V",
                                       ctx.object(), jboolean(poner));
    QJniEnvironment env;
    env.checkAndClearExceptions();
#endif
}

void Accesibilidad::actualizar()
{
    bool tb = leerTalkback();
    if (tb != m_talkback) {
        m_talkback = tb;
        qDebug() << "[Accesibilidad] TalkBack:" << tb;
        emit talkbackChanged();
        aplicarCapa();
    }
    bool ac = QAccessible::isActive();
    if (ac != m_activo) {
        m_activo = ac;
        emit activoChanged();
    }
}

bool Accesibilidad::leerTalkback() const
{
#ifdef Q_OS_ANDROID
    QJniObject ctx = QNativeInterface::QAndroidApplication::context();
    if (!ctx.isValid())
        return false;
    QJniObject am = ctx.callObjectMethod("getSystemService",
                                         "(Ljava/lang/String;)Ljava/lang/Object;",
                                         QJniObject::fromString("accessibility").object<jstring>());
    QJniEnvironment env;
    if (env.checkAndClearExceptions() || !am.isValid())
        return false;
    bool r = am.callMethod<jboolean>("isEnabled", "()Z")
          && am.callMethod<jboolean>("isTouchExplorationEnabled", "()Z");
    env.checkAndClearExceptions();
    return r;
#else
    return QAccessible::isActive();
#endif
}

void Accesibilidad::anunciar(const QString &texto, bool asertivo)
{
    if (texto.trimmed().isEmpty())
        return;
#ifdef Q_OS_ANDROID
    Q_UNUSED(asertivo)
    // View.announceForAccessibility() en la vista principal, desde el hilo de Android.
    QNativeInterface::QAndroidApplication::runOnAndroidMainThread([texto]() {
        QJniEnvironment env;
        QJniObject ctx = QNativeInterface::QAndroidApplication::context();
        if (!ctx.isValid())
            return;
        QJniObject win = ctx.callObjectMethod("getWindow", "()Landroid/view/Window;");
        if (env.checkAndClearExceptions() || !win.isValid())
            return;
        QJniObject vista = win.callObjectMethod("getDecorView", "()Landroid/view/View;");
        if (env.checkAndClearExceptions() || !vista.isValid())
            return;
        vista.callMethod<void>("announceForAccessibility",
                               "(Ljava/lang/CharSequence;)V",
                               QJniObject::fromString(texto).object<jstring>());
        env.checkAndClearExceptions();
    });
#else
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
    QWindow *w = QGuiApplication::focusWindow();
    if (!w && !QGuiApplication::topLevelWindows().isEmpty())
        w = QGuiApplication::topLevelWindows().first();
    if (!w)
        return;
    QAccessibleAnnouncementEvent ev(w, texto);
    ev.setPoliteness(asertivo ? QAccessible::AnnouncementPoliteness::Assertive
                              : QAccessible::AnnouncementPoliteness::Polite);
    QAccessible::updateAccessibility(&ev);
#else
    Q_UNUSED(asertivo)
#endif
#endif
}

void Accesibilidad::decir(const QString &texto)
{
    if (texto.trimmed().isEmpty())
        return;
#ifdef Q_OS_ANDROID
    QNativeInterface::QAndroidApplication::runOnAndroidMainThread([this, texto]() {
        if (!hablarVoz(texto)) {
            // Si la voz todavía estaba iniciando, se reintenta una vez.
            // (el temporizador se arma en el hilo de Qt, no en el de Android)
            QMetaObject::invokeMethod(this, [this, texto]() {
                QTimer::singleShot(700, this, [texto]() {
                    QNativeInterface::QAndroidApplication::runOnAndroidMainThread([texto]() { hablarVoz(texto); });
                });
            }, Qt::QueuedConnection);
        }
    });
#else
    if (QTextToSpeech *v = voz(true)) {
        v->stop();
        v->say(texto);
    } else {
        qDebug() << "[Accesibilidad] No hay voz para decir:" << texto;
    }
#endif
}

void Accesibilidad::callar()
{
#ifdef Q_OS_ANDROID
    QNativeInterface::QAndroidApplication::runOnAndroidMainThread([]() {
        if (!s_voz.isValid())
            return;
        QJniEnvironment env;
        s_voz.callMethod<jint>("stop", "()I");
        env.checkAndClearExceptions();
    });
#else
    if (QTextToSpeech *v = voz(false))
        v->stop();
#endif
}

void Accesibilidad::abrirAjustes()
{
#ifdef Q_OS_ANDROID
    QNativeInterface::QAndroidApplication::runOnAndroidMainThread([]() {
        QJniEnvironment env;
        QJniObject ctx = QNativeInterface::QAndroidApplication::context();
        if (!ctx.isValid())
            return;
        QJniObject intent("android/content/Intent", "(Ljava/lang/String;)V",
                          QJniObject::fromString("android.settings.ACCESSIBILITY_SETTINGS").object<jstring>());
        intent.callObjectMethod("addFlags", "(I)Landroid/content/Intent;", jint(0x10000000)); // FLAG_ACTIVITY_NEW_TASK
        ctx.callMethod<void>("startActivity", "(Landroid/content/Intent;)V", intent.object());
        env.checkAndClearExceptions();
    });
#endif
}
