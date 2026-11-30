#include "accesibilidad.h"

#include <QAccessible>
#include <QGuiApplication>
#include <QWindow>
#include <QDebug>

#ifdef Q_OS_ANDROID
#include <QJniObject>
#include <QJniEnvironment>
#include <QCoreApplication>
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
#endif

Accesibilidad::Accesibilidad(QObject *parent) : QObject(parent)
{
#ifdef Q_OS_ANDROID
    // La voz tarda un momento en iniciar: se crea desde ya.
    QNativeInterface::QAndroidApplication::runOnAndroidMainThread([]() { crearVoz(); });
#endif
    // TalkBack se puede prender o apagar con la app abierta: se revisa cada 1,5 s.
    m_timer.setInterval(1500);
    connect(&m_timer, &QTimer::timeout, this, &Accesibilidad::actualizar);
    m_timer.start();
    actualizar();
}

void Accesibilidad::actualizar()
{
    bool tb = leerTalkback();
    if (tb != m_talkback) {
        m_talkback = tb;
        qDebug() << "[Accesibilidad] TalkBack:" << tb;
        emit talkbackChanged();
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
    qDebug() << "[Accesibilidad] decir:" << texto;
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
