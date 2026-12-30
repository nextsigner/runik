# WhatsApp en Runik (wabot)

**wabot** es un programa chico que conecta las apps QML con WhatsApp. Sirve para que una app lea y
escriba en un chat o grupo: mandar mensajes, mandar encuestas y recibir los mensajes y los votos.

- Desde la **v1.12.30.2 no va más dentro del APK**: es
  [runik-wabot-plugin](https://github.com/nextsigner/runik-wabot-plugin), que se descarga aparte. Ahí
  están el código, cómo compilarlo y cómo arrancarlo desde QML. `unik.getPath(1) + "/libwabot.so"` ya no existe.
- Se vincula a una cuenta de WhatsApp como **dispositivo vinculado** (igual que WhatsApp Web).
  Conviene usar **un número aparte**, solo para el bot: no es la API oficial de WhatsApp y
  WhatsApp podría bloquear el número.
- La app QML le habla por HTTP en `http://127.0.0.1:8081`, que solo se puede usar desde el propio celular.
- La sesión queda guardada en la carpeta de datos. Con la misma que usaba el wabot del APK
  (`unik.getPath(4) + "/wabot"`), no hay que volver a vincular.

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
