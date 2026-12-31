# Escape y F5 en todas las apps

Desde la v1.12.31.1 Runik atiende estas teclas en cualquier app QML, sin que la app tenga que hacer nada.
Siempre decide primero la app: Runik solo actúa si ella no usó la tecla (con `Shortcut` o con `Keys`).

## Escape (GNU/Linux)

1. Si la app usa Escape, hace lo suyo.
2. Si no, Runik pide cerrar la ventana, igual que el botón Atrás de Android. Si `onClosing` rechaza el
   cierre (`close.accepted = false`) es que la app volvió un paso atrás.
3. Si nadie lo rechaza, o si la app llamó a `Qt.quit()` o a `close()` por Escape, Runik pregunta
   "¿Cerrar la app?". Enter: sí. Escape: no.

Una app nueva solo necesita su paso atrás. Sirve para Atrás en Android y para Escape en Runik Linux:

```qml
Window {
    onClosing: (c) => { if (atras()) c.accepted = false }
    // Cierra lo que esté abierto adelante. false si ya está en la pantalla principal
    function atras() {
        if (menu.visible) { menu.visible = false; return true }
        return false
    }
}
```

## F5

Compara la versión descargada con la última de GitHub. Si hay cambios los muestra y ofrece actualizar:
Runik se reinicia, descarga la app y la vuelve a abrir en la misma ventana. El repositorio lo anota Runik al
descargar; si no lo sabe, supone `https://github.com/nextsigner/<carpeta sin -main>`.

Una app con su propio F5 (Judo, Zoolink) lo conserva.

## Cómo está hecho

`atajos.cpp` filtra las teclas de la ventana de la app y `Atajos.qml` es el cartel. La pantalla de Runik
(runik-start) no pasa por acá: tiene sus propios Escape y F5.
