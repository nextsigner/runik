# Accesibilidad (TalkBack) en apps QML para Runik

Runik usa la accesibilidad nativa de Qt 6 en Android: cuando TalkBack está activo, Qt
le pasa a Android el árbol de elementos de la app QML. Para que TalkBack pueda
leerlos y usarlos, cada elemento tiene que tener las propiedades `Accessible.*`.

## Lo que cambia con TalkBack activo
Con TalkBack prendido, **los toques y deslizamientos con un dedo NO le llegan a la app**:
los usa TalkBack para moverse entre elementos. La app recibe *acciones*:

| Gesto con TalkBack | Lo que recibe la app QML |
|---|---|
| Tocar o arrastrar un dedo | TalkBack lee el elemento (`Accessible.name`, `role`, `description`) |
| Deslizar a derecha / izquierda | TalkBack pasa al elemento siguiente / anterior |
| **Doble toque** | `Accessible.onPressAction` |
| Deslizar arriba/abajo en un `Slider`/`SpinBox` | `Accessible.onIncreaseAction` / `onDecreaseAction` |
| Arrastrar con **dos dedos** | Le llega a la app como arrastre normal (sirve para `Flickable`, `ListView`) |

Por eso un `MouseArea { onClicked: ... }` solo no alcanza: hay que repetir la acción
en `Accessible.onPressAction`.

## Ejemplo: botón accesible
```qml
Rectangle {
    id: boton
    signal click()
    Accessible.role: Accessible.Button
    Accessible.name: "Cambiar de cámara"
    Accessible.description: "Pasa de la cámara frontal a la trasera"
    Accessible.focusable: true
    Accessible.onPressAction: boton.click()      // doble toque de TalkBack
    MouseArea { anchors.fill: parent; onClicked: boton.click() }  // toque normal
}
```

## Ejemplo: valor que se ajusta
```qml
Item {
    property int valor: 5
    Accessible.role: Accessible.Slider
    Accessible.name: "Volumen " + valor
    Accessible.onIncreaseAction: valor++
    Accessible.onDecreaseAction: valor--
}
```

## Otros detalles
- Texto que solo decora: `Accessible.ignored: true`.
- `Text` ya es accesible (lee su texto); para cambiar lo que se dice, usar `Accessible.name`.
- Los controles de `QtQuick.Controls` (`Button`, `Slider`, `Switch`, …) ya traen rol y acciones.

## Objeto global `accesibilidad` (lo agrega Runik)
| Miembro | Para qué |
|---|---|
| `accesibilidad.talkback` | `true` si TalkBack está activo. Se actualiza solo (cada 1,5 s). |
| `accesibilidad.activo` | `true` si la accesibilidad de Qt está encendida. |
| `accesibilidad.anunciar(texto)` | TalkBack dice el texto (ej.: "Foto guardada"). |
| `accesibilidad.abrirAjustes()` | Abre Ajustes → Accesibilidad de Android. |
| `accesibilidad.decir(texto)` | Lo dice en voz alta con la voz de Android (TextToSpeech), **aunque TalkBack esté apagado**. Corta lo que se estaba diciendo. |
| `accesibilidad.callar()` | Corta la voz. |

Para que la app también funcione fuera de Runik, conviene preguntar antes si existe:
```qml
function decir(t) {
    if (typeof accesibilidad !== "undefined") accesibilidad.anunciar(t)
}
property bool hayTalkback: typeof accesibilidad !== "undefined" && accesibilidad.talkback
```

`anunciar()` solo suena con TalkBack prendido; `decir()` suena siempre. Sirve para que la app
hable sola, por ejemplo al pasar el dedo o el mouse por encima de un elemento
(ver la prueba en [runik-ejemplo](https://github.com/nextsigner/runik-ejemplo)).

Con `hayTalkback` la app puede cambiar su interfaz: por ejemplo, mostrar botones
grandes en lugar de gestos de deslizar, que TalkBack no deja pasar.

## Ventanita flotante sobre otras apps (objeto global `ventana`)
Runik soporta el modo **Imagen en imagen** de Android (el manifiesto tiene
`android:supportsPictureInPicture="true"`). Android dibuja la ventanita y deja moverla,
cambiarle el tamaño y cerrarla.

| Miembro | Para qué |
|---|---|
| `ventana.pipDisponible` | `true` si el equipo lo soporta. |
| `ventana.pip` | `true` mientras Runik está en la ventanita (la app puede ocultar sus botones). |
| `ventana.entrarPiP(ancho, alto)` | Pasa a la ventanita con esa proporción (ej. `3, 4`). |
| `ventana.autoPiP(true, ancho, alto)` | Al tocar Inicio, Runik pasa sola a la ventanita. `autoPiP(false)` lo apaga. |
