# Servidor HTTP en Runik

Runik trae **Qt HTTP Server**, así que una app QML puede servir una página web
que se abre desde **cualquier navegador** de la red (otro celular, una PC, la TV):
`http://IP-del-celular:8080`.

## Qué se agregó

- `runik.pro`: `QT += httpserver`.
- `servidorhttp.h` / `servidorhttp.cpp`: clase `ServidorHttp`, registrada en
  `main.cpp` como tipo QML `import runik.ServidorHttp 1.0`.
- Como es un tipo C++ compilado dentro de Runik, no hace falta ningún
  `Modulos*.qml` para que entre en el APK (`androiddeployqt` copia
  `libQt6HttpServer.so` solo, porque Runik la enlaza).

Para compilar hace falta el componente **Qt HTTP Server** instalado en el Qt que
se usa (en el Maintenance Tool: Qt 6.11.1 → Additional Libraries → Qt HTTP Server,
para Android y para escritorio).

## Uso

```qml
import QtQuick
import runik.ServidorHttp 1.0

Item {
    ServidorHttp {
        id: http
        puerto: 8080
        carpeta: Qt.resolvedUrl("web")      // sirve web/index.html, .js, .css, imágenes
        manejador: function(p) {
            // p.metodo "GET"/"POST"..., p.ruta "/api/hola", p.consulta {clave: valor},
            // p.cuerpo (texto), p.json (si el cuerpo es JSON), p.ip, p.cabeceras {...}
            if (p.ruta === "/api/hola")
                return { cuerpo: { mensaje: "Hola " + p.ip } }       // -> JSON
            if (p.ruta === "/api/sumar" && p.metodo === "POST")
                return { cuerpo: { total: p.json.a + p.json.b } }
            return undefined                                        // -> archivos de "carpeta"
        }
        onErrorChanged: if (error !== "") console.log(error)
        Component.onCompleted: {
            escuchar()
            console.log("Abrí en el navegador:", direcciones.join(" "))
        }
    }
}
```

### Propiedades

| Propiedad | Qué es |
|---|---|
| `puerto` | Puerto TCP (por defecto 8080). Cambiarlo con el servidor andando lo reinicia. |
| `carpeta` | Carpeta de archivos estáticos. Acepta ruta local, `file:///…` (`Qt.resolvedUrl`) o `qrc:/…`. `/` sirve `index.html`. No deja salir de la carpeta con `../`. |
| `manejador` | Función JS opcional que atiende cada petición antes que los archivos. |
| `escuchando` | `true` si está escuchando. |
| `error` | Texto del último error (vacío si no hay). |
| `direcciones` | Lista de URLs para abrir, ej. `["http://192.168.1.40:8080"]`. |
| `peticiones` | Cantidad de peticiones atendidas. |

### Métodos y señales

- `escuchar()` → `true` si pudo abrir el puerto (escucha en todas las interfaces).
- `detener()`.
- `ponerArchivo(ruta, contenido, tipo)` / `quitarArchivo(ruta)`: archivos en
  memoria, por ejemplo una página armada como texto en QML. Tienen prioridad
  sobre `carpeta`.
- `ipsLocales()` → IPv4 del equipo, la mejor primero (Wi-Fi, punto de acceso o
  ethernet antes que datos móviles o VPN). `direcciones` sigue el mismo orden.
- `onPeticionAtendida(metodo, ruta, ip, estado)`: aviso de cada petición.

### Qué puede devolver el manejador

| Devuelve | Respuesta |
|---|---|
| `undefined` o `null` | Sigue con los archivos (o 404). |
| `"texto"` | 200 `text/plain`. |
| `{ cuerpo: {…} }`, `[…]` u otro objeto | 200 `application/json`. |
| `{ estado: 404, tipo: "text/html; charset=utf-8", cuerpo: "<h1>…</h1>" }` | Lo que indiques. |

Si el manejador tira un error, responde 500 con el mensaje y lo deja en el log.
Todas las respuestas llevan `Access-Control-Allow-Origin: *` y `Cache-Control: no-store`.

## Tiempo real

Para que la página se actualice sola hay dos caminos:

- **Consultar cada medio segundo** (`fetch("/api/estado")`), lo más simple.
- **WebSocket**: la página se sirve por HTTP y después se conecta a un
  `WebSocketServer` de la misma app (ver `WEBSOCKETS.md`), en otro puerto:
  `new WebSocket("ws://" + location.hostname + ":12345")`.

## Red

- En la misma red Wi-Fi funciona directo con la IP local del celular.
- Si el celular hace de punto de acceso, los demás se conectan a su red.
- Para entrar desde afuera de la casa hay que abrir el puerto en el router o
  usar un túnel (Cloudflare Tunnel, ngrok…).
- Conviene fijar la IP del celular en el router para que no cambie.
