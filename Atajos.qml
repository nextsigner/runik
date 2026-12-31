import QtQuick

// Cartel de Escape (cerrar la app) y F5 (actualizarla). Lo crea atajos.cpp sobre cada app: ver ATAJOS.md
Item {
    id: r
    property var app: null               // la ventana de la app
    property string archivo: ""          // su main.qml
    readonly property string carpeta: archivo.substring(0, archivo.lastIndexOf("/"))
    readonly property string nombre: carpeta.substring(carpeta.lastIndexOf("/") + 1).replace(/-main$/, "")
    readonly property string url: atajos.repositorio(nombre) || "https://github.com/nextsigner/" + nombre
    property bool abierto: false
    property string modo: ""             // salir, buscando, actualizar, aviso
    property string texto: ""
    property string detalle: ""
    property bool eligeSi: true
    property int pedido: 0
    readonly property bool pregunta: modo === "salir" || modo === "actualizar"
    readonly property real fs: Math.max(13, Math.min(width / 34, height / 26, 26))

    anchors.fill: parent
    z: 1000000
    visible: abierto

    // Va después del onClosing de la app: si la app volvió un paso atrás, ya rechazó el cierre
    Connections {
        target: r.app
        function onClosing(c) {
            if (c.accepted && atajos.porEscape()) {
                c.accepted = false
                r.preguntarSalir()
            }
        }
    }

    function atras() { app.close() }
    function preguntarSalir() { mostrar("salir", "¿Cerrar " + nombre + "?", "") }
    function mostrar(m, t, d) {
        modo = m
        texto = t
        detalle = d
        eligeSi = true
        abierto = true
        decir(t + (pregunta ? " Enter, sí. Escape, no." : ""))
    }
    function cerrar() {
        pedido++
        abierto = false
    }
    function aceptar() {
        if (modo === "buscando") return
        if (modo === "aviso" || !eligeSi) { cerrar(); return }
        if (modo === "salir") { abierto = false; atajos.salir(); return }
        modo = "buscando"
        texto = "Actualizando " + nombre + "…"
        detalle = ""
        decir(texto)
        unik.reiniciar("git=" + url)
    }
    function tecla(k) {
        if (k === Qt.Key_Return || k === Qt.Key_Enter) aceptar()
        else if (k === Qt.Key_Escape || k === Qt.Key_Back) { if (texto.indexOf("Actualizando") !== 0) cerrar() }
        else if (!pregunta) return
        else if (k === Qt.Key_S) eligeSi = true
        else if (k === Qt.Key_N) eligeSi = false
        else if ([Qt.Key_Left, Qt.Key_Right, Qt.Key_Up, Qt.Key_Down, Qt.Key_Tab, Qt.Key_Backtab].indexOf(k) >= 0) {
            eligeSi = !eligeSi
            decir(eligeSi ? "Sí" : "No")
        }
    }
    function decir(t) {
        if (typeof accesibilidad === "undefined") return
        if (Qt.platform.os !== "android" && typeof accesibilidad.decir === "function") accesibilidad.decir(t)
        else accesibilidad.anunciar(t)
    }

    // ---------- F5 ----------
    function buscarCambios() {
        let n = ++pedido
        mostrar("buscando", "Buscando cambios de " + nombre + "…", "")
        let x = new XMLHttpRequest()
        x.onreadystatechange = function () {
            if (x.readyState !== XMLHttpRequest.DONE || n !== r.pedido) return
            tEspera.stop()
            r.comparar(x.status === 200 ? x.responseText : "", x.status)
        }
        x.open("GET", "https://api.github.com/repos/" + url.split("/").slice(3, 5).join("/") + "/commits?sha=main&per_page=30&r=" + Date.now())
        x.send()
        tEspera.restart()
    }
    Timer { id: tEspera; interval: 15000; onTriggered: { r.pedido++; r.comparar("", 0) } }
    function comparar(datos, estado) {
        let lista = null
        try { lista = JSON.parse(datos) } catch (e) { }
        if (!lista || !lista.length) {
            mostrar("aviso", estado === 404 ? "No encontré " + nombre + " en GitHub." : "No se pudo comprobar si hay cambios.",
                    estado === 404 ? url : estado === 403 ? "GitHub no deja hacer más consultas por ahora. Probá en un rato." : "Revisá la conexión a internet y volvé a apretar F5.")
            return
        }
        let i = lista.findIndex(function (c) { return c.sha === atajos.version(r.nombre) })
        if (i === 0) { mostrar("aviso", nombre + " está actualizada.", "Ya tenés la última versión."); return }
        let l = lista.slice(0, i > 0 ? i : 3).slice(0, 5).map(function (c) { return "• " + c.commit.message.split("\n")[0].substring(0, 110) })
        if (i > 5) l.push("Y " + (i - 5) + " más.")
        mostrar("actualizar", i > 0 ? "Hay una versión nueva de " + nombre + ". ¿Actualizar ahora?" : "No sé qué versión de " + nombre + " tenés. ¿Descargar la última?",
                (i > 0 ? "" : "Últimos cambios:\n") + l.join("\n") + "\n\nLa aplicación se cierra y se vuelve a abrir. Guardá antes lo que estés haciendo.")
    }

    // ---------- Cartel ----------
    Rectangle { anchors.fill: parent; color: "#d0000000" }
    MouseArea { anchors.fill: parent; hoverEnabled: true; acceptedButtons: Qt.AllButtons; onWheel: function (w) { w.accepted = true } }

    component Opcion: Rectangle {
        id: o
        property string rotulo: ""
        property bool elegida: false
        signal tocada()
        height: r.fs * 2.8
        radius: r.fs * 0.4
        color: elegida ? "white" : "black"
        border.width: 2
        border.color: "white"
        Accessible.role: Accessible.Button
        Accessible.name: rotulo + (elegida ? ", elegido" : "")
        Accessible.onPressAction: o.tocada()
        Text { anchors.centerIn: parent; text: o.rotulo; color: o.elegida ? "black" : "white"; font.bold: true; font.pixelSize: r.fs * 1.2; Accessible.ignored: true }
        MouseArea { anchors.fill: parent; onClicked: o.tocada() }
    }
    Rectangle {
        anchors.centerIn: parent
        width: Math.min(parent.width * 0.92, r.fs * 28)
        height: col.height + r.fs * 2.4
        radius: r.fs * 0.5
        color: "black"
        border.width: 2
        border.color: "white"
        Column {
            id: col
            anchors.centerIn: parent
            width: parent.width - r.fs * 2.4
            spacing: r.fs
            Text {
                width: parent.width
                text: r.texto
                color: "white"
                font.bold: true
                font.pixelSize: r.fs * 1.3
                wrapMode: Text.WordWrap
                horizontalAlignment: Text.AlignHCenter
                Accessible.role: Accessible.StaticText
                Accessible.name: text
            }
            Text {
                width: parent.width
                visible: text !== ""
                text: r.detalle
                textFormat: Text.PlainText
                color: "#dddddd"
                font.pixelSize: r.fs * 0.9
                wrapMode: Text.Wrap
                Accessible.role: Accessible.StaticText
                Accessible.name: text
            }
            Row {
                visible: r.pregunta
                width: parent.width
                spacing: r.fs
                Opcion { width: (parent.width - parent.spacing) / 2; rotulo: "Sí"; elegida: r.eligeSi; onTocada: { r.eligeSi = true; r.aceptar() } }
                Opcion { width: (parent.width - parent.spacing) / 2; rotulo: "No"; elegida: !r.eligeSi; onTocada: { r.eligeSi = false; r.aceptar() } }
            }
            Opcion { visible: r.modo === "aviso"; width: parent.width; rotulo: "Aceptar"; elegida: true; onTocada: r.cerrar() }
        }
    }
}
