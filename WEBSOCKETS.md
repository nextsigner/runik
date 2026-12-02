# WebSockets en Runik

Runik trae el módulo **QtWebSockets**, así que cualquier app QML que corra en
Runik puede ser **cliente** (`WebSocket`), **servidor** (`WebSocketServer`) o
las dos cosas a la vez.

## Qué se agregó

- `runik.pro`: `QT += websockets`.
- `ModulosWebSockets.qml` (en `qml.qrc`): no se usa en pantalla. Existe solo
  para que `androiddeployqt` vea `import QtWebSockets` y meta el plugin QML en
  el APK (las apps que vienen de GitHub no las escanea al compilar). Igual que
  `Escena3D.qml` con QtQuick3D.
- `unik.getLocalIps()`: devuelve la lista de IPv4 locales del equipo
  (por ejemplo `["192.168.0.50"]`) para saber a qué dirección conectarse.

En Linux de escritorio hace falta tener instalado el módulo (por ejemplo
`qt6-websockets-dev` o el componente "Qt WebSockets" del instalador de Qt).

## Servidor

```qml
import QtQuick
import QtWebSockets

Item {
    property var clientes: []

    WebSocketServer {
        id: server
        host: "0.0.0.0"      // escucha en todas las interfaces
        port: 12345
        listen: true
        accept: true
        onClientConnected: (ws) => {
            clientes.push(ws)
            ws.textMessageReceived.connect((msg) => {
                console.log("Recibido:", msg)
                ws.sendTextMessage(JSON.stringify({tipo: "eco", texto: msg}))
            })
            ws.statusChanged.connect(() => {
                if (ws.status === WebSocket.Closed || ws.status === WebSocket.Error)
                    clientes = clientes.filter(c => c !== ws)
            })
        }
        onErrorStringChanged: console.log("Server error:", errorString)
    }

    function enviarATodos(obj) {
        const txt = JSON.stringify(obj)
        for (const c of clientes) c.sendTextMessage(txt)
    }

    Component.onCompleted: {
        for (const ip of unik.getLocalIps())
            console.log("Conectarse a ws://" + ip + ":" + server.port)
    }
}
```

## Cliente

```qml
import QtQuick
import QtWebSockets

WebSocket {
    id: ws
    url: "ws://192.168.0.50:12345"   // o ws://127.0.0.1:12345 en el mismo celular
    active: true
    onStatusChanged: {
        if (status === WebSocket.Open)
            sendTextMessage(JSON.stringify({tipo: "hola", desde: "cliente"}))
        else if (status === WebSocket.Error)
            console.log("Error:", errorString)
    }
    onTextMessageReceived: (msg) => {
        const d = JSON.parse(msg)
        console.log("Llegó:", d.tipo, d.texto)
    }
}
```

Para reconectar: `ws.active = false; ws.active = true`.

## Escenarios

- **Mismo celular, dos ventanas** (ver `INSTANCIAS.md`): una app es servidor y
  la otra se conecta a `ws://127.0.0.1:PUERTO`. Cada ranura corre en su propio
  proceso, así que funcionan las dos a la vez en pantalla dividida.
- **Dos dispositivos en la misma Wi-Fi**: el cliente usa la IP que muestra
  `unik.getLocalIps()` en el servidor. También sirve con el celular como punto
  de acceso.
- **Redes distintas**: hace falta un servidor WebSocket público que haga de
  relé (las dos apps son clientes de ese servidor).

## Notas

- Usar puertos mayores a 1024 (por ejemplo 12345).
- `ws://` va sin cifrar; está bien en red local. Para `wss://` contra un
  servidor externo se usa el OpenSSL que ya incluye Runik.
- Si Android duerme la app que está en segundo plano, la conexión se puede
  cortar: conviene reconectar cuando `status` pase a `Closed`.
