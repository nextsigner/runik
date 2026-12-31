#include "atajos.h"

#include <QCoreApplication>
#include <QDebug>
#include <QKeyEvent>
#include <QQmlApplicationEngine>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickWindow>
#include <QSettings>
#include <QUrl>

Atajos::Atajos(QQmlApplicationEngine *engine) : QObject(engine), m_engine(engine)
{
    connect(engine, &QQmlApplicationEngine::objectCreated, this, [this](QObject *obj, const QUrl &url) {
        if (obj && url.isLocalFile())
            alCrear(obj, url.toLocalFile());
    });
    // Qt.quit() pasa por acá: si lo pidió la app al apretar Escape, antes se pregunta
    disconnect(engine, &QQmlEngine::quit, QCoreApplication::instance(), nullptr);
    connect(engine, &QQmlEngine::quit, this, &Atajos::alPedirSalir);
}

bool Atajos::escapeActivo() const
{
#ifdef Q_OS_ANDROID
    return false;
#else
    return true;
#endif
}

bool Atajos::porEscape() const
{
    return escapeActivo() && m_escape.isValid() && m_escape.elapsed() < 400;
}

QString Atajos::version(const QString &nombre) const
{
    return QSettings(QStringLiteral("Unikode.org"), QStringLiteral("Runik"))
        .value(QStringLiteral("versiones-apps/") + nombre).toString();
}

QString Atajos::repositorio(const QString &nombre) const
{
    return QSettings(QStringLiteral("Unikode.org"), QStringLiteral("Runik"))
        .value(QStringLiteral("urls-apps/") + nombre).toString();
}

void Atajos::salir()
{
    m_escape.invalidate();
    // Como si se cerrara la ventana: la app puede guardar lo suyo en onClosing
    if (m_ventana)
        m_ventana->close();
    QMetaObject::invokeMethod(QCoreApplication::instance(), [] { QCoreApplication::exit(0); }, Qt::QueuedConnection);
}

void Atajos::alPedirSalir()
{
    if (porEscape() && m_cartel) {
        QMetaObject::invokeMethod(m_cartel, "preguntarSalir");
        return;
    }
    QMetaObject::invokeMethod(QCoreApplication::instance(), &QCoreApplication::quit, Qt::QueuedConnection);
}

void Atajos::alCrear(QObject *obj, const QString &archivo)
{
    QQuickWindow *w = qobject_cast<QQuickWindow *>(obj);
    // La pantalla de Runik (runik-start) tiene sus propios Escape y F5
    if (!w || archivo.contains(QStringLiteral("/runik-start")))
        return;
    QQmlComponent c(m_engine, QUrl(QStringLiteral("qrc:/Atajos.qml")));
    QObject *o = c.createWithInitialProperties({{QStringLiteral("app"), QVariant::fromValue(w)},
                                                {QStringLiteral("archivo"), archivo}},
                                               m_engine->rootContext());
    QQuickItem *i = qobject_cast<QQuickItem *>(o);
    if (!i) {
        qWarning() << "[Atajos]" << c.errorString();
        delete o;
        return;
    }
    i->setParent(w);
    i->setParentItem(w->contentItem());
    if (m_ventana)
        m_ventana->removeEventFilter(this);
    m_ventana = w;
    m_cartel = i;
    w->installEventFilter(this);
}

bool Atajos::abierto() const
{
    return m_cartel && m_cartel->property("abierto").toBool();
}

bool Atajos::eventFilter(QObject *o, QEvent *e)
{
    const QEvent::Type t = e->type();
    if (o != m_ventana || m_reenviando || !m_cartel
        || (t != QEvent::KeyPress && t != QEvent::KeyRelease && t != QEvent::ShortcutOverride))
        return QObject::eventFilter(o, e);
    QKeyEvent *k = static_cast<QKeyEvent *>(e);

    // Con el cartel abierto todas las teclas son suyas: los atajos de la app no se enteran
    if (abierto()) {
        k->accept();
        if (t == QEvent::KeyPress && !k->isAutoRepeat())
            QMetaObject::invokeMethod(m_cartel, "tecla", Q_ARG(QVariant, k->key()));
        return true;
    }
    if (t == QEvent::KeyRelease)
        return false;
    // Los Shortcut de la app se activan después del ShortcutOverride, sin KeyPress
    if (k->key() == Qt::Key_Escape)
        m_escape.start();
    else
        m_escape.invalidate();
    const bool escape = k->key() == Qt::Key_Escape && escapeActivo();
    if (t != QEvent::KeyPress || !(escape || k->key() == Qt::Key_F5) || k->modifiers() != Qt::NoModifier)
        return false;

    m_reenviando = true;
    k->ignore();
    QCoreApplication::sendEvent(o, k);
    m_reenviando = false;
    if (!k->isAccepted() && !k->isAutoRepeat() && m_cartel && !abierto())
        QMetaObject::invokeMethod(m_cartel, escape ? "atras" : "buscarCambios");
    k->accept();
    return true;
}
