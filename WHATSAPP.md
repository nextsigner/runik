# WhatsApp en Runik (wabot)

Runik trae **wabot**, un programa chico que conecta las apps QML con WhatsApp. Sirve para
que una app lea y escriba en un chat o grupo: mandar mensajes, mandar encuestas y recibir
los mensajes y los votos de la gente.

- Va dentro del APK como `libwabot.so` (en `android/libs/arm64-v8a/` y, para 32 bits, en `android/libs/armeabi-v7a/`). No es una librería
  de verdad: es un ejecutable. Se llama así porque Android solo deja ejecutar programas
  que vienen en la carpeta de librerías de la app.
- Se vincula a una cuenta de WhatsApp como **dispositivo vinculado** (igual que WhatsApp Web).
  Conviene usar **un número aparte**, solo para el bot: no es la API oficial de WhatsApp y
  WhatsApp podría bloquear el número.
- La app QML lo arranca y le habla por HTTP en `http://127.0.0.1:8081`, que solo se puede
  usar desde el propio celular.
- Si Runik se cierra, wabot también se cierra solo.
- La sesión queda guardada en la carpeta que se le pasa con `-datos`. Con la misma carpeta,
  no hay que volver a vincular.

El código está en `wabot/` (Go, con la librería [whatsmeow](https://github.com/tulir/whatsmeow)).
Para recompilarlo: instalar Go 1.26 o más nuevo y correr `sh wabot/compilar.sh` (compila 64 y
32 bits; `sh wabot/compilar.sh 64` o `32` para uno solo). El de 64 bits no necesita el NDK; el de
32 bits sí (Go no compila Android de 32 bits sin él).

## Arrancarlo desde QML

```qml
import unik.UnikQProcess 1.0

UnikQProcess { id: proceso }

function arrancarWhatsApp() {
    // si ya hay uno corriendo (otra app o una carga anterior), se usa ese
    let x = new XMLHttpRequest()
    x.onreadystatechange = function() {
        if (x.readyState !== XMLHttpRequest.DONE) return
        if (x.status === 200) return            // ya está corriendo
        let exe = unik.getPath(1) + "/libwabot.so"       // carpeta de librerías del APK
        let datos = unik.getPath(4) + "/wabot"           // carpeta privada de Runik
        if (!proceso.iniciar(exe, ["-datos", datos])) console.log("wabot no arrancó")
    }
    x.open("GET", "http://127.0.0.1:8081/estado")
    x.send()
}
```

En la PC (Linux) se puede probar compilándolo con `go build` en `wabot/` y corriéndolo a mano.

## API (todo en JSON)

| Ruta | Qué hace |
|---|---|
| `GET /estado` | `{estado, hayQr, numero, nombre, error, ultimo, version}`. `estado`: `iniciando`, `sin_vincular` (mostrar el QR), `conectando`, `conectado`, `desconectado` (reintenta solo cada 5 s) o `error`. |
| `GET /qr.png` | El QR para vincular (512×512), mientras `hayQr` sea `true`. Cambia cada 20 segundos más o menos: recargarlo seguido. |
| `POST /vincular` `{"telefono":"5491122334455"}` | Otra forma de vincular: devuelve `{"codigo":"ABCD-EFGH"}` para escribir en WhatsApp > Dispositivos vinculados > Vincular con el número de teléfono. |
| `GET /grupos` | `{grupos:[{id, nombre}]}`: los grupos de la cuenta. |
| `POST /enviar` `{"chat":"...@g.us","texto":"Hola"}` | Manda un mensaje. `chat` es el `id` de un grupo o de una persona. Devuelve `{ok, id}`. |
| `POST /encuesta` `{"chat":"...","pregunta":"¿Cuál?","opciones":["A","B"],"maximo":1}` | Manda una encuesta (de 2 a 12 opciones; `maximo`: cuántas se pueden marcar). Con `"ocultar":true` (wabot 1.4, solo en grupos) WhatsApp muestra cuántos votos tiene cada opción, pero no de quién son; a la app deberían seguir llegándole con el nombre en `/eventos` (falta probarlo con votos reales). Devuelve `{ok, id}`. |
| `POST /borrar` `{"chat":"...","id":"...","de":"..."}` | Borra para todos un mensaje. Sin `de`: uno que mandó el bot (`id` es el que devolvió `/enviar` o `/encuesta`). Con `de` (el `de` de un evento): el mensaje de otra persona; en un grupo, solo si el bot es administrador. WhatsApp deja borrar hasta unos 2 días después. |
| `GET /eventos?desde=N` | Lo que llegó después del evento `N`: `{ultimo, eventos:[...]}`. Guarda los últimos 1000. |
| `GET /foto?de=...` | Foto de perfil (JPG chico) de una persona; `de` es el de un evento (wabot 1.3). 404 si no tiene foto o la oculta por privacidad. Queda guardada 30 minutos. |
| `POST /salir` | Cierra la sesión de WhatsApp (desvincula el dispositivo). |
| `POST /terminar` | Cierra wabot. |

Si WhatsApp no está conectado, `/enviar`, `/encuesta` y `/grupos` responden 503 con `{ok:false, error}`.

### Eventos

```json
{"n": 12, "tipo": "mensaje", "id": "3EB0C4...", "chat": "1203...@g.us", "de": "5491122334455@s.whatsapp.net",
 "nombre": "Nico", "texto": "hola", "hora": 1765000000000}
{"n": 14, "tipo": "otro", "id": "3EB0D9...", "chat": "1203...@g.us", "de": "1234567@lid", "nombre": "Nico", "hora": 1765000002000}
{"n": 13, "tipo": "voto", "chat": "1203...@g.us", "de": "1234567@lid", "nombre": "Nico",
 "encuesta": "3EB0A1...", "opciones": ["3 Tordillo"], "hora": 1765000001000}
```

- `de` identifica a la persona (puede venir como número `@s.whatsapp.net` o como `@lid`,
  según el grupo). `nombre` es el nombre que la persona puso en su WhatsApp.
- En un voto, `opciones` son las que tiene marcadas **ahora** (si cambia el voto llega otro
  evento; si lo saca, llega con la lista vacía). Solo llegan votos de encuestas mandadas por wabot.
- `tipo: "otro"`: foto, video, audio, sticker, documento… (sin texto). Con su `id` y `de` se
  puede borrar con `/borrar`.
- `deMi: true` marca lo que mandó la propia cuenta del bot desde otro dispositivo (por
  ejemplo, si el bot está vinculado a tu propia cuenta y votás desde tu celular). En ese caso
  `nombre` es el nombre de la cuenta.

La app pregunta `/eventos?desde=<último n que vio>` cada medio segundo, más o menos.
