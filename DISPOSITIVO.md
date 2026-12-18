# Objeto `dispositivo` y GPS en apps QML para Runik

Runik agrega el objeto global `dispositivo` y mete en el APK el módulo
`QtPositioning` (GPS), para apps como **ubi** (avisos de bajada en el colectivo).

## Objeto global `dispositivo`
| Miembro | Para qué |
|---|---|
| `dispositivo.vibrar(ms)` | Vibra `ms` milisegundos (500 si no se indica). |
| `dispositivo.vibrarPatron([0, 800, 300, 800])` | Patrón: espera, vibra, espera, vibra… (en ms). |
| `dispositivo.cancelarVibracion()` | Corta la vibración. |
| `dispositivo.pantallaEncendida = true` | La pantalla no se apaga sola mientras la app está abierta. |
| `dispositivo.segundoPlano(true, "Movete")` | La app sigue funcionando (Timer, texto a voz, red) con la pantalla bloqueada. Ver abajo. |
| `dispositivo.brillo(0.05)` | Brillo de la ventana, de 0 a 1. `-1` vuelve al brillo del sistema. |
| `dispositivo.pedirUbicacion()` | Pide el permiso de ubicación precisa (GPS). |
| `dispositivo.ubicacion` | `0` sin pedir, `1` permitida, `2` negada. |
| `dispositivo.limitarFps(60)` | Pide a Android que la pantalla vaya a 60 Hz: la app queda en 60 cuadros por segundo, más parejos (en celulares de 90/120 Hz). `0` = sin límite. |
| `dispositivo.orientacion("vertical")` | Deja la pantalla fija aunque se gire el celular: `"vertical"`, `"horizontal"` o `"libre"` (como siempre). |
| `dispositivo.fpsLimite` | El último límite pedido (`0` = sin límite). |
| `dispositivo.fuentesGps` | Fuentes de GPS que trae el APK (ej. `["android"]`). Vacío = Runik sin Qt Positioning. |

La vibración se manda como **alarma**: Android la deja pasar con el teléfono en silencio.

## Seguir con la pantalla bloqueada
Al bloquear la pantalla, Android duerme el procesador: los `Timer` de QML se frenan y una app
que habla se queda callada. Con `dispositivo.segundoPlano(true, "texto")` Runik arranca un
servicio en primer plano (con una notificación que muestra el texto, si Runik tiene permiso de
notificaciones) y no deja dormir el procesador.

- Llamarlo con la app **a la vista** (por ejemplo al tocar Empezar).
- Apagarlo con `dispositivo.segundoPlano(false)` al pausar o terminar: gasta batería.
- Preguntar antes si existe, por las APK viejas: `typeof dispositivo.segundoPlano === "function"`.

```qml
onEnMarchaChanged: dispositivo.segundoPlano(enMarcha, "Rutina en marcha")
Component.onDestruction: dispositivo.segundoPlano(false)
```

## GPS
```qml
import QtPositioning

PositionSource {
    active: dispositivo.ubicacion === 1
    updateInterval: 2000
    preferredPositioningMethods: PositionSource.SatellitePositioningMethods
    onPositionChanged: {
        let c = position.coordinate
        console.log(c.latitude, c.longitude, position.horizontalAccuracy)
        // distancia en metros a otro punto:
        let d = c.distanceTo(QtPositioning.coordinate(-34.6037, -58.3816))
    }
}
Component.onCompleted: dispositivo.pedirUbicacion()
```

**Importante:** Android frena el GPS de las apps que no están a la vista. Para seguir
un viaje, la app debe quedar abierta: usar `dispositivo.pantallaEncendida = true`
y, para ahorrar batería, `dispositivo.brillo(0.02)`.
