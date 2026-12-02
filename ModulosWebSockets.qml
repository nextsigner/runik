import QtQuick
import QtWebSockets

// Este archivo no se muestra nunca. Está en qml.qrc solo para que
// androiddeployqt detecte "import QtWebSockets" y meta el plugin QML
// de WebSockets en el APK, así las apps QML descargadas de GitHub
// pueden usar WebSocket (cliente) y WebSocketServer (servidor).
Item {
    WebSocket { active: false }
    WebSocketServer { listen: false }
}
