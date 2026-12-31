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
| `accesibilidad.decir(texto)` | Lo dice en voz alta con la voz de Android (TextToSpeech), **aunque TalkBack esté apagado**. En escritorio usa la voz del sistema (en Runik Linux, una en español que no necesita internet). Corta lo que se estaba diciendo. |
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

## Modo exploración propio con TalkBack (`accesibilidad.exploracionPropia`)
Con TalkBack prendido, Android no le pasa el dedo a la app: lo convierte en eventos que
Qt usa solo para su árbol de accesibilidad, y QML no se entera de dónde está el dedo. Si
una app tiene su propio modo exploración (dice qué hay bajo el dedo y activa con doble
toque, como [hegel](https://github.com/nextsigner/hegel)), puede pedirle a Runik que le
pase el dedo de TalkBack:

```qml
Component.onCompleted: if (typeof accesibilidad !== "undefined" && typeof accesibilidad.exploracionPropia !== "undefined")
                           accesibilidad.exploracionPropia = true
Component.onDestruction: if (typeof accesibilidad !== "undefined" && typeof accesibilidad.exploracionPropia !== "undefined")
                             accesibilidad.exploracionPropia = false
Connections {
    target: typeof accesibilidad !== "undefined" ? accesibilidad : null
    ignoreUnknownSignals: true
    function onExplorado(x, y, fase) { let p = miItem.mapFromGlobal(x, y); /* decir qué hay en p */ }
    function onDobleToque() { /* activar lo último que se dijo */ }
    function onAjustado(direccion) { /* +1 subir, -1 bajar */ }
}
```

Con `exploracionPropia = true` **y** TalkBack prendido, Runik pone encima de la app una capa
transparente (`android/src/org/unikode/runik/CapaExploracion.java`):

| Gesto con TalkBack | Lo que recibe la app |
|---|---|
| Apoyar / arrastrar un dedo | `onExplorado(x, y, fase)`: posición global de Qt (usar `mapFromGlobal`). `fase`: 0 apoyó, 1 movió, 2 levantó |
| Doble toque | `onDobleToque()` (ya no suena el rebote de "nada para activar") |
| Deslizar arriba / abajo | Nada (la capa no se presenta como control deslizante, así TalkBack no sugiere "deslizar para ajustar" en todos lados). `onAjustado` queda reservada. Para cambiar valores, gestos propios con dos dedos |
| Dos dedos | Llegan a la app como siempre (la capa no toma los toques) |

La capa no tiene nombre: al apoyar el dedo TalkBack no dice nada propio (antes decía "Exploración").
Para hablar, la app sigue usando `accesibilidad.anunciar()` (con TalkBack) o `decir()`.
Sin TalkBack la capa no existe y nada cambia.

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

## Pregunta de primer inicio: `apps.noVidente`
La primera vez que se abre Runik, antes de los términos y condiciones, aparece una pantalla
negra con la pregunta *"¿Activar la accesibilidad para personas no videntes en Runik?"* y
dos botones grandes, **SÍ** y **NO**. Funciona en modo exploración:

| Con TalkBack | Sin TalkBack |
|---|---|
| Tocar o arrastrar un dedo: TalkBack lee la pregunta o el botón (`Accessible.name`) | Tocar o arrastrar un dedo: Runik dice en voz alta lo que hay debajo (`accesibilidad.decir`) |
| Doble toque sobre un botón: lo elige (`Accessible.onPressAction`) | Doble toque sobre un botón: lo elige |

Los dos toques pueden tener hasta **1200 ms** entre uno y otro, igual que en paula-fitness (componente
`ToqueNV` de Main.qml). No usar `onDoubleClicked`: toma el tiempo del sistema, que es muy corto.

Un toque simple nunca elige. La respuesta se guarda en el `Settings` de id `apps` como
`noVidente` (`true`/`false`) y en `legal.preguntaNoVidenteHecha` que ya se preguntó
(no se vuelve a preguntar). Atrás/Esc no hace nada en esa pantalla: hay que elegir.

## La GUI de Runik para no videntes (`guiNV`)
Con `apps.noVidente` en `true`, Main.qml muestra otra GUI: fondo negro, el texto arriba y hasta 7 opciones
grandes de lado a lado. "Volver" es siempre la última, abajo de todo.

| Gesto | Qué hace |
|---|---|
| Pasar un dedo | Dice lo que hay debajo y lo resalta |
| Doble toque (hasta 1200 ms) | Lo elige |
| Atrás | Vuelve. En el inicio, dos veces cierra Runik |
| Flechas y Enter | Lo mismo con teclado |

Con TalkBack se usa igual, por `accesibilidad.exploracionPropia`. Cubre también los términos, las descargas, los
errores y la elección de pantalla. Se desactiva en *Más opciones → Ajustes* y se activa en *Ajustes*.

Para agregar una pantalla: un caso en `guiNV.armar()` que devuelva `{texto, opciones: [{t, f}], volver}`.
