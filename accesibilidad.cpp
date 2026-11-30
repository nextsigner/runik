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

Accesibilidad::Accesibilidad(QObject *parent) : QObject(parent)
{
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
