# Enlaces runik:// y reinicio con parámetros

## Enlaces

```
runik://git=https://github.com/nextsigner/movete
```

- **Compartir** (por ejemplo desde WhatsApp): mantener apretado el mensaje con el
  enlace → Compartir → **Abrir en Runik**. WhatsApp no deja tocar enlaces que no
  sean http/https, por eso se usa Compartir.
- **Tocar** el enlace desde una app o página que sí lo permita.

### Urls con `?param=`

| Url recibida | Qué hace |
|---|---|
| `https://github.com/nextsigner/movete?param=git` | Actualiza movete y la abre |
| `file:///storage/emulated/0/Documents/runik/movete-main?param=folder` | Abre el `main.qml` de esa carpeta |
| `https://github.com/nextsigner/movete?param=window` | Actualiza movete y la abre en otra ventana |
| `file:///sdcard/Documents/runik/movete-main?param=window` | Abre el `main.qml` de esa carpeta en otra ventana |

- Se reciben igual que los enlaces runik://: compartiendo el mensaje con Runik
  (también sirven con `runik://` adelante).
- Con `folder`, si la carpeta no tiene `main.qml` se prueba la misma con `-main`
  (las apps descargadas quedan como `movete-main`). Si no hay `main.qml`, avisa.
- Con `window`, si no hay otra ventana disponible se abre en la misma.

Runik se abre (o pasa al frente), descarga la versión nueva del repositorio y abre la app.
Si la descarga falla, muestra el cartel de actualización fallida.
Por seguridad, de internet solo se aceptan repositorios de `https://github.com/`.

Funciona aunque Runik esté cerrado: `RunikEnlace.java` guarda el pedido y el Timer
de `Main.qml` lo toma con `unikObj.tomarEnlace()`.

### Datos para la app

Además de `param`, el enlace puede llevar otros datos `clave=valor`. Runik se los entrega a la
app que abre en `unik.getProperty("parametros")` (un objeto; `{}` si se abrió sin datos):

```
https://github.com/nextsigner/juegos?param=git&juego=truco&servidor=192.168.1.12:8765&mesa=1
runik://git=https://github.com/nextsigner/juegos|juego=truco|servidor=192.168.1.12:8765
```

```qml
let p = unik.getProperty("parametros")   // {juego: "truco", servidor: "192.168.1.12:8765", mesa: "1"}
```

Con `param=window` los datos viajan a la otra ventana. La pantalla de Runik (runik-start) no los usa.

## Reinicio con parámetros

Desde cualquier app QML (con el objeto global `unik`) o desde `Main.qml` (`unikObj`):

```qml
unik.reiniciar("git=https://github.com/nextsigner/movete")   // reinicia y abre movete
unik.reiniciar("folder=/ruta/a/la/app|dev")                    // varios pedidos con "|"
unik.reiniciar("")                                             // reinicio normal
```

Al volver a iniciar, el parámetro llega igual que el de un acceso directo
(`getRunikLaunchParameter()`) y lo procesa `procParams()` de `Main.qml`:

| Pedido | Qué hace |
|---|---|
| `git=url` | Actualiza la app de ese repositorio y la abre |
| `folder=carpeta` | Abre la app que ya está en esa carpeta |
| `dev` | Activa el modo desarrollador (`app.dev`) |
| `clave=valor` | Dato para la app: lo recibe en `unik.getProperty("parametros")` |

Para sumar otros modos, se agregan en `procParams()`.

En Android, Qt no puede volver a arrancar dentro del mismo proceso: `RunikFenix.java`
(en el proceso `:fenix`) cierra el proceso de Runik y lo vuelve a abrir con el parámetro.
Se espera 0,8 s antes de cerrar para que se guarden los Settings.

`restart(args, carpeta)`, `restartApp()` y `restartApp("a,b")` siguen existiendo y
ahora llaman a `reiniciar()`.
