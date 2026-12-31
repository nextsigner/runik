import QtQuick
import QtQuick.Controls
//import Qt.labs.settings
import QtCore
import unik.Unik 1.0
import QtMultimedia

//import Qt.labs.calendar
import Qt.labs.folderlistmodel
import Qt.labs.platform
//import Qt.labs.settings

/*
import Qt.WebSockets

import Qt3D.Animation
import Qt3D.Core
import Qt3D.Extras
import Qt3D.Input
import Qt3D.Logic
import Qt3D.Render
import Qt3D.Scene2D
*/

Window {
    id: app
    width: Qt.platform.os==='android'?640:608
    height: Qt.platform.os==='android'?480:1080
    visible: true
    title: !isRunikStart?"Runik":"Runik!"
    color: app.cFondo
    // Versión de esta GUI: la de la APK (Main.qml) o la del archivo "version" (runik-start)
    readonly property string versionGui: leerVersionGui()
    // Modo para no videntes: guiNV reemplaza a todas las pantallas comunes
    readonly property bool nv: apps.noVidente && !xNoVidente.visible
    // Doble toque para no videntes: tiempo máximo entre los dos toques, igual que en paula-fitness
    readonly property int msDobleToque: 1200
    property string uParams: ''
    property bool dev: false
    // Tamaño base de letras y componentes. Con la pantalla acostada (por
    // ejemplo el celular en la TV con Roku/Smart Connect) se achica a la mitad.
    property real escalaApaisado: 0.5
    property bool apaisado: width>height
    property int fs: (apaisado?width*0.035*escalaApaisado:width*0.035)*apps.escalaTexto
    property var uAppsList: []
    // Lo leído de apps.json y de ejemplos.json: [{id, nombre, url, descripcion, grupo}]. Ver getAppsList()
    property var uAppsJson: []
    property var uEjemplos: []
    // Texto de los términos y condiciones
    property string textoTerminos: '<b>TÉRMINOS Y CONDICIONES DE USO DE RUNIK</b><br>'
        +'Última actualización: 30 de noviembre de 2026<br><br>'
        +'<b>1. Aceptación.</b> Runik es una aplicación desarrollada y firmada por <b>Ricardo Martín Pizarro</b> (en adelante, el Desarrollador). '
        +'Al tocar Acepto declarás que leíste y aceptás estos términos. Si no los aceptás, no podés usar Runik.<br><br>'
        +'<b>2. Qué es Runik.</b> Runik es una herramienta que descarga y ejecuta aplicaciones escritas en QML (en adelante, aplicaciones internas) '
        +'publicadas en repositorios de terceros, por ejemplo GitHub. Cada aplicación interna es creada, publicada y mantenida por su propio autor.<br><br>'
        +'<b>3. Uso bajo tu propio riesgo.</b> Runik se ofrece en forma gratuita, tal cual y según disponibilidad, sin garantías de ningún tipo, '
        +'expresas o implícitas: ni de funcionamiento, compatibilidad, disponibilidad, seguridad o exactitud, ni de que esté libre de errores. '
        +'El uso de Runik y de cualquier aplicación interna es a exclusivo riesgo y responsabilidad de quien lo hace.<br><br>'
        +'<b>4. Aplicaciones internas de terceros.</b> El Desarrollador no revisa, no controla, no aprueba ni se hace responsable de las aplicaciones internas '
        +'que se ejecuten dentro de Runik, ni de su código, contenido, funcionamiento, datos que recolecten o usos que hagan de los permisos del equipo. '
        +'La responsabilidad por cada aplicación interna es exclusiva de su autor. Ejecutá solo aplicaciones de fuentes en las que confíes.<br><br>'
        +'<b>5. Permisos del equipo.</b> Para que las aplicaciones internas funcionen, Runik puede pedir acceso a internet, almacenamiento, cámara, micrófono '
        +'y ubicación. Esos permisos quedan disponibles para las aplicaciones internas que decidas ejecutar. Podés quitarlos en cualquier momento desde los ajustes de Android.<br><br>'
        +'<b>6. Responsabilidad de los programadores.</b> Quien publique o distribuya aplicaciones para Runik es el único responsable de ellas y se compromete a: '
        +'cumplir las leyes vigentes, incluida la Ley 25.326 de Protección de Datos Personales; respetar los derechos de terceros, como la propiedad intelectual y la privacidad; '
        +'no usar Runik para distribuir software malicioso, engañar a usuarios, obtener datos sin consentimiento ni cometer actos ilícitos; '
        +'y mantener indemne al Desarrollador frente a cualquier reclamo, daño o gasto que se derive de sus aplicaciones o de su uso de Runik.<br><br>'
        +'<b>7. Limitación de responsabilidad.</b> En la máxima medida permitida por la ley, el Desarrollador no será responsable por daños directos o indirectos, '
        +'lucro cesante, pérdida de datos, daños a equipos o cualquier otro perjuicio derivado del uso, del mal uso o de la imposibilidad de usar Runik '
        +'o las aplicaciones internas, ya sea por parte del usuario, de otros programadores o de terceros.<br><br>'
        +'<b>8. Información de las aplicaciones.</b> Los resultados que muestren las aplicaciones internas, por ejemplo cálculos astronómicos o astrológicos, '
        +'tienen fines informativos y de entretenimiento, y no reemplazan el asesoramiento de un profesional.<br><br>'
        +'<b>9. Licencias de software libre.</b> Runik usa componentes de software libre, detallados en Acerca de. '
        +'Estos términos no limitan los derechos que te otorgan esas licencias.<br><br>'
        +'<b>10. Cambios.</b> El Desarrollador puede modificar estos términos. La versión vigente estará siempre disponible en el menú de Runik.<br><br>'
        +'<b>11. Ley aplicable.</b> Estos términos se rigen por las leyes de la República Argentina. Si alguna cláusula fuera considerada inválida, '
        +'las demás seguirán vigentes. Nada de lo aquí escrito limita los derechos que la ley reconoce al usuario y que no pueden renunciarse.<br><br>'
        +'<b>12. Contacto.</b> Ricardo Martín Pizarro: '
        +'<a href="mailto:nextsigner@gmail.com">nextsigner@gmail.com</a> · WhatsApp '
        +'<a href="https://wa.me/5491138024370">+54 9 11 3802-4370</a>'
    // Tema oscuro: fondo negro, verde Matrix y botones verdes con letras negras
    property color cFondo: '#000000'
    property color cVerde: '#00ff41'
    property color cTexto: cVerde
    property color cTextoBoton: '#000000'
    // Varias instancias de Runik (ver INSTANCIAS.md en el repo runik).
    // En una APK vieja sin el objeto "instancias" queda en 1 y sin botón.
    property bool hayInstancias: typeof instancias!=='undefined'
    property int nInstancia: hayInstancias?instancias.numero:1
    // Se da cuenta sola: true si este archivo no es el Main.qml interno de la
    // APK (o sea, no se llama Main.qml y no está dentro de qrc:/)
    property bool isRunikStart: esRunikStart()
    // Botón del tema: verde Matrix con letras negras
    component BotonVerde: Button{
        id: bv
        activeFocusOnTab: true
        Keys.onPressed: (e) => { if(app.esElegir(e))clicked() }
                font.pixelSize: app.fs
        contentItem: Text{
            text: bv.text
            font: bv.font
            color: app.cTextoBoton
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            elide: Text.ElideRight
        }
        background: Rectangle{
            implicitWidth: app.fs*4
            implicitHeight: app.fs*2
            radius: app.fs*0.3
            color: bv.down?Qt.darker(app.cVerde, 1.5):(bv.hovered?Qt.lighter(app.cVerde, 1.2):app.cVerde)
            opacity: bv.enabled?1.0:0.4
        }
    }
    // Botón redondo verde con ícono dibujado y cartel (tip) al pasar el mouse.
    // "dibujar" es una función (ctx, ancho, alto) que pinta el ícono en negro.
    component BotonRedondo: Rectangle{
        id: br
        activeFocusOnTab: true
        Keys.onPressed: (e) => { if(app.esElegir(e))br.pulsado() }
                property string tip: ''
        property var dibujar: function(ctx, w, h){}
        signal pulsado()
        width: app.fs*2.72
        height: width
        radius: width*0.5
        color: maBr.pressed?Qt.darker(app.cVerde, 1.5):(maBr.containsMouse?Qt.lighter(app.cVerde, 1.2):app.cVerde)
        Accessible.role: Accessible.Button
        Accessible.name: br.tip
        Accessible.onPressAction: br.pulsado()
        Canvas{
            id: cvBr
            anchors.fill: parent
            anchors.margins: parent.width*0.22
            onWidthChanged: requestPaint()
            onHeightChanged: requestPaint()
            onPaint: {
                let ctx=getContext('2d')
                ctx.reset()
                ctx.strokeStyle=app.cTextoBoton
                ctx.fillStyle=app.cTextoBoton
                ctx.lineWidth=Math.max(2, width*0.13)
                ctx.lineCap='round'
                ctx.lineJoin='round'
                br.dibujar(ctx, width, height)
            }
        }
        MouseArea{
            id: maBr
            anchors.fill: parent
            hoverEnabled: true
            onClicked: br.pulsado()
        }
        Timer{
            id: tTip
            interval: 450
            running: maBr.containsMouse && !maBr.pressed && br.tip!==''
        }
        // Cartel a la izquierda del botón
        Rectangle{
            visible: maBr.containsMouse && !tTip.running && br.tip!=='' && !maBr.pressed
            z: 50
            width: txtTip.contentWidth+app.fs
            height: txtTip.contentHeight+app.fs*0.6
            radius: app.fs*0.25
            color: app.cFondo
            border.width: 1
            border.color: app.cVerde
            anchors.right: parent.left
            anchors.rightMargin: app.fs*0.5
            anchors.verticalCenter: parent.verticalCenter
            Text{
                id: txtTip
                text: br.tip
                font.pixelSize: app.fs*0.9
                color: app.cVerde
                anchors.centerIn: parent
            }
        }
    }
    // Exploración con un dedo y doble toque lento, sin TalkBack. La misma lógica que Exploracion.qml
    // de paula-fitness (el doble clic de Qt usa el tiempo del sistema, que es muy corto).
    //   queHay(x, y): número de lo que hay en ese punto, -1 si no hay nada
    //   tocado(n): el dedo llegó a n. elegido(n): doble toque en n.
    component ToqueNV: MouseArea{
        id: tnv
        property var queHay: function(x, y){ return -1 }
        signal tocado(int n)
        signal elegido(int n)
        property int actual: -1
        property real x0: 0
        property real y0: 0
        property double t0: 0
        property double tAnterior: 0     // hora en que se soltó el primer toque
        property real xAnterior: 0
        property real yAnterior: 0
        property int nAnterior: -1
        property bool segundo: false
        readonly property real lado: Math.min(width, height)
        function distancia(x1, y1, x2, y2){ return Math.abs(x1-x2)+Math.abs(y1-y2) }
        function pasar(x, y){
            let n=queHay(x, y)
            if(n===actual)return
            actual=n
            if(n>=0)tocado(n)
        }
        onPressed: (m) => {
            x0=m.x; y0=m.y; t0=Date.now()
            segundo=t0-tAnterior<=app.msDobleToque
                    && (distancia(m.x, m.y, xAnterior, yAnterior)<lado*0.15 || queHay(m.x, m.y)===nAnterior)
            if(segundo)return
            actual=-1
            pasar(m.x, m.y)
        }
        onPositionChanged: (m) => {
            if(segundo){
                if(distancia(m.x, m.y, x0, y0)<lado*0.08)return
                segundo=false            // se movió: está explorando
            }
            pasar(m.x, m.y)
        }
        onReleased: (m) => {
            let toque=distancia(m.x, m.y, x0, y0)<lado*0.08 && Date.now()-t0<900
            let fueSegundo=segundo
            let n=nAnterior
            segundo=false
            tAnterior=0
            actual=-1
            if(!toque)return
            if(fueSegundo){
                if(n>=0)elegido(n)
                return
            }
            tAnterior=Date.now()
            xAnterior=m.x; yAnterior=m.y
            nAnterior=queHay(m.x, m.y)
        }
        onCanceled: { segundo=false; tAnterior=0; actual=-1 }
    }
    // Ventana de información (Acerca de, Contacto)
    component PanelInfo: Rectangle{
        id: pi
        property string titulo: ''
        property string texto: ''
        default property alias botones: filaBotones.data
        visible: false
        z: 30
        color: app.cFondo
        border.width: 2
        border.color: app.cVerde
        radius: app.fs*0.5
        anchors.fill: parent
        anchors.topMargin: app.fs+areaSegura.arriba
        anchors.bottomMargin: app.fs+areaSegura.abajo
        anchors.leftMargin: app.fs+areaSegura.izquierda
        anchors.rightMargin: app.fs+areaSegura.derecha
        MouseArea{anchors.fill: parent}
        Text{
            id: tituloPanel
            text: pi.titulo
            font.pixelSize: app.fs*2
            font.bold: true
            color: app.cVerde
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: parent.top
            anchors.topMargin: app.fs
        }
        Flickable{
            id: flPanel
            anchors.top: tituloPanel.bottom
            anchors.topMargin: app.fs
            anchors.bottom: filaBotones.top
            anchors.bottomMargin: app.fs
            anchors.left: parent.left
            anchors.leftMargin: app.fs
            anchors.right: parent.right
            anchors.rightMargin: app.fs
            contentWidth: width
            contentHeight: txtPanel.contentHeight
            clip: true
            Text{
                id: txtPanel
                width: flPanel.width
                text: pi.texto
                textFormat: Text.RichText
                wrapMode: Text.WordWrap
                font.pixelSize: app.fs*1.1
                color: app.cTexto
                linkColor: '#ffffff'
                onLinkActivated: function(link){ Qt.openUrlExternally(link) }
            }
        }
        Row{
            id: filaBotones
            spacing: app.fs*0.5
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
            anchors.bottomMargin: app.fs
            BotonVerde{
                text: 'Cerrar'
                onClicked: pi.visible=false
            }
        }
    }
    Settings{
        id: apps
        //fileName: unikObj.getPath(4)+'/runik.cfg'
        // Cada instancia extra (ranuras 2 y 3) guarda su propia configuración
        category: app.nInstancia>1?'instancia'+app.nInstancia:''
        property color backgroundColor: 'black'
        property color fontColor: 'white'
        property string uIdApp: ''
        property bool autoLoad: true
        // Ajustes: tamaño del texto de la GUI (1.0 = normal)
        property real escalaTexto: 1.0
        // Accesibilidad: true si la persona es no vidente (se pregunta al primer inicio)
        property bool noVidente: false
    }
    // Términos y condiciones: se aceptan una sola vez para todas las
    // ventanas de Runik (sin category, a diferencia de "apps")
    Settings{
        id: legal
        // false hasta que el usuario los acepta
        property bool terminosAceptados: false
        property string fechaTerminos: ''
        // true cuando ya se preguntó (al primer inicio) si activar la accesibilidad para no videntes
        property bool preguntaNoVidenteHecha: false
    }
    Connections{
        target: qmlErrorLogger
        // (antes leía qmlErrorLogger.messages en cada aviso: copiaba todo el log cada vez)
        function onNuevoMensaje(msg){
            if(!app.dev)return
            l(msg)
        }
    }

    Rectangle{
        id: xApp
        color: 'transparent'
        //anchors.fill: parent
        width: parent.width-app.fs*4
        height: parent.height-app.fs*6
        anchors.centerIn: parent
        visible: !app.nv
        MouseArea{
            id: maFondo
            anchors.fill: parent
            property int v: 0
            onClicked: {
                if(maFondo.v>=3){
                    app.dev=true
                    maFondo.v=0
                    return
                }
                app.dev=false
                maFondo.v++

            }
            onDoubleClicked: app.isRunikStart=!app.isRunikStart
        }
        Column{
            spacing: app.fs*0.5
            width: xApp.width*0.5
            anchors.centerIn: parent
            // El aviso de abajo crece sin mover lo demás
            anchors.verticalCenterOffset: txtEstadoApp.visible?(txtEstadoApp.height+spacing)*0.5:0
            Text{
                id: labelAppId
                text: "Ingresar nombre, url o código de la aplicación:"
                font.pixelSize: app.fs*0.8
                color: app.cTexto
                anchors.left: xMarcoUrl.left
            }
            // Marco del campo de texto: ancho de la ventana menos 2 caracteres
            Rectangle{
                id: xMarcoUrl
                width: app.width-app.fs*2
                height: tiAppId.height+app.fs*0.8
                radius: app.fs*0.25
                color: '#00150a'
                border.width: Math.max(1, app.fs*0.08)
                border.color: tiAppId.activeFocus?'#ffffff':app.cVerde
                anchors.horizontalCenter: parent.horizontalCenter
                MouseArea{
                    anchors.fill: parent
                    onClicked: tiAppId.forceActiveFocus()
                }
                TextInput{
                    id: tiAppId
                    activeFocusOnTab: true
                    // Al entrar queda todo elegido. Espera un poco: el toque pone el cursor después de dar el foco
                    onActiveFocusChanged: if(activeFocus)tElegirTexto.restart()
                    Timer{ id: tElegirTexto; interval: 60; onTriggered: if(tiAppId.activeFocus)tiAppId.selectAll() }
                    text: apps.uIdApp//'https://github.com/nextsigner/semitimes-m1'
                    width: xMarcoUrl.width-app.fs*0.8
                    // Las url largas pasan a la línea siguiente y el marco crece
                    wrapMode: TextInput.WrapAnywhere
                    height: Math.max(app.fs*1.2, contentHeight)
                    clip: true
                    font.pixelSize: app.fs
                    color: app.cTexto
                    selectionColor: app.cVerde
                    selectedTextColor: app.cTextoBoton
                    inputMethodHints: Qt.ImhUrlCharactersOnly | Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText
                    anchors.centerIn: parent
                    Accessible.name: 'Url o código de la aplicación'
                    // Enter / Return (o "Listo" del teclado de Android)
                    onAccepted: {
                        if(app.idEscrito()==='')return
                        Qt.inputMethod.hide()
                        app.usarEscrita()
                    }
                }
            }
            Row{
                spacing: app.fs
                Text{
                    text: 'Auto cargar ultima app:'
                    color: app.cTexto
                    font.pixelSize: app.fs
                    anchors.verticalCenter: parent.verticalCenter
                }
                CheckBox{
                    activeFocusOnTab: true
                    Keys.onPressed: (e) => { if(app.esElegir(e))toggle() }
                                        checked: apps.autoLoad
                    onCheckedChanged: apps.autoLoad=checked
                    anchors.verticalCenter: parent.verticalCenter
                    Rectangle{
                        color: 'transparent'
                        border.width: 1
                        border.color: app.cVerde
                        anchors.fill: parent
                    }
                }
            }
            Row{
                spacing: app.fs*0.5
                anchors.horizontalCenter: parent.horizontalCenter
                BotonVerde{
                    id: btnCargar
                    text: 'Cargar'
                    enabled: app.appEscrita.existe      // sin carpeta no hay nada para cargar
                    font.pixelSize: app.fs
                    onClicked: {
                        app.idEscrito()
                        let a=app.datosDeApp(tiAppId.text)
                        let msg=''
                        if(a.existe){
                            unikObj.cProject=a.nombre
                            if(unikObj.folderExist(a.carpeta+'/modules')){
                                unik.addImportPath(a.carpeta+'/modules')
                            }
                            unikObj.cd(a.carpeta)
                            entregarParametros(a.carpeta+'/main.qml')
                            app.abrirQml(a.carpeta+'/main.qml')
                            if(tiAppId.text!=='0')setHistorial(tiAppId.text)
                            if(tiAppId.text!=='0' && app.isRunikStart){
                                apps.uIdApp=tiAppId.text
                            }
                            app.close()
                        }else{
                            msg='Esa aplicación no está descargada en este equipo.'
                            l(msg)
                        }
                        console.log(msg);
                        statusText.text=msg
                    }
                }
                BotonVerde{
                    id: btnOtraVentana
                    text: 'Otra ventana'
                    font.pixelSize: app.fs
                    visible: app.hayInstancias && instancias.disponible
                    onClicked: {
                        let param=paramOtraVentana()
                        if(param===''){
                            l('Escribí la url o el código de una app para abrirla en otra ventana.')
                            return
                        }
                        app.abrirOtraVentana(param)
                    }
                }
                BotonVerde{
                    id: btnActualizar
                    text: app.appEscrita.existe?'Actualizar':'Descargar'
                    font.pixelSize: app.fs
                    onClicked: run()
                    function run(){
                        console.log('btnActualizar.run()...')
                        app.idEscrito()
                        let a=app.datosDeApp(tiAppId.text)
                        if(a.url===''){
                            l(tiAppId.text===''?'Escribí la dirección o el código de una aplicación.':app.textoDesconocida)
                            return
                        }
                        setHistorial(tiAppId.text)
                        unikObj.cProject=a.nombre
                        unikObj.uUrl=a.url
                        app.anotarBajada(a)
                        xDescarga.iniciar(a.nombre, a.existe)
                        if(unikObj.downloadGitHubZip(getGitHubZipUrl(a.url), a.nombre+'_main.zip')){
                            apps.uIdApp=tiAppId.text==='0'?a.url:tiAppId.text
                        }
                    }
                }
            }
            BotonVerde{
                id: btnApps
                text: 'Apps disponibles'
                font.bold: true
                anchors.horizontalCenter: parent.horizontalCenter
                onClicked: xApps.abrir()
            }
            // La app escrita: si está en el equipo, si es la última versión y, si no, qué cambió
            Text{
                id: txtEstadoApp
                visible: text!==''
                text: app.textoEstado()
                width: app.width-app.fs*2
                anchors.horizontalCenter: parent.horizontalCenter
                textFormat: Text.PlainText
                wrapMode: Text.WordWrap
                maximumLineCount: app.apaisado?5:14
                elide: Text.ElideRight
                horizontalAlignment: app.estadoApp.cambios.length>0?Text.AlignLeft:Text.AlignHCenter
                font.pixelSize: app.fs*1.2
                font.bold: true
                color: '#ffffff'
                Accessible.role: Accessible.StaticText
                Accessible.name: text
            }
            Row{
                spacing: app.fs*0.5
                anchors.horizontalCenter: parent.horizontalCenter
                BotonVerde{
                    id: btnEliminarCache
                    text: "Eliminar Cache"
                    visible: false
                    font.pixelSize: app.fs
                    onClicked: {
                        let folder='???'
                        let url='???'
                        let m0
                        if(tiAppId.text.indexOf('https')===0){
                            m0=tiAppId.text.split('/')
                            folder=unikObj.getPath(3)+'/runik/'+m0[m0.length-1]+'-main'
                        }
                        l('Existe carpeta: '+(unikObj.folderExist(folder)?'SI':'NO'))
                        l('Eliminando carpeta: '+folder)
                        let archivos=unikObj.getFileList(folder, '*')
                        l('Archivos pre existentes: '+(''+archivos).split(',').join('\n'))
                        l('Carpeta eliminada: '+(unikObj.deleteFolder(folder)?'SI':'NO'))
                        l('Archivos existentes: '+unikObj.getFileList(folder, '*'))
                        app.revDisco++
                    }
                }
            }
            Row{
                spacing: app.fs*0.5
                anchors.horizontalCenter: parent.horizontalCenter
                BotonVerde{
                    id: btnCrearIcono
                    text: "Crear Icono"
                    visible: false
                    font.pixelSize: app.fs
                    onClicked: {
                        if(tiAppId.text===''){
                            l('No se ha creado el ícono porque no hay ningúna app en el campo de texto.')
                            return
                        }
                        let dateMs = new Date(Date.now())
                        let ms=dateMs.getTime()
                        let m0=tiAppId.text.split('/')
                        let idSubApp=''+m0[m0.length-1]

                        let pathIcon1=unikObj.getPath(3)+'/runik/'+idSubApp+'-main/logo.png'
                        if(app.dev)l('Copiando archivo '+pathIcon1)
                        if(app.dev)l('Existe: '+unikObj.fileExist(pathIcon1))
                        let pathIcon2=unikObj.getPath(4)+'/logo_'+idSubApp+'.png'
                        if(app.dev)l('Copiando archivo destino: '+pathIcon2)
                        if(app.dev)l('Existe destino: '+unikObj.fileExist(pathIcon2))
                        let iconoCopiado=unikObj.cpFile(pathIcon1, pathIcon2)
                        if(iconoCopiado){
                            //iconApp.source='file://'+pathIcon2
                            if(app.dev)l('Icono copiado!\n'+pathIcon2)
                            //console.log('Icono copiado!\n'+pathIcon2)
                        }

                        /*
                        let c='import QtQuick\n'
                        c+='Item{\n'
                        c+='    Image{\n'
                        c+='       width:300\n'
                        c+='       height:300\n'
                        c+='       source:"file://'+pathIcon2+'"\n'
                        c+='    }\n'
                        c+='}\n'
                        let obj=Qt.createQmlObject(c, xLog, 'codigo1000')
                        */

                        tMkIcon.v=3
                        tMkIcon.iconPath=pathIcon2
                        tMkIcon.idIcon='runik_'+idSubApp+'_'+ms
                        tMkIcon.label=idSubApp
                        let label=idSubApp
                        tMkIcon.label2 = label.charAt(0).toUpperCase() + label.slice(1);
                        tMkIcon.params='folder='+unikObj.getPath(3)+'/runik/'+label+'-main'
                        tMkIcon.start()
                        return
                        /*let iconPath
                        if(unikObj.fileExist(pathIcon2)){
                            iconPath=pathIcon2
                        }else{
                            iconPath=unikObj.getPath(3)+'/runik/logo.png'
                        }
                        l('Icono final: '+iconPath)

                        let idIcon='runik_'+idSubApp+'_'+ms
                        let label=idSubApp
                        let label2 = label.charAt(0).toUpperCase() + label.slice(1);
                        let params='folder='+unikObj.getPath(3)+'/runik/'+label+'-main'
                        unikObj.createRunikDesktopShortcut(idIcon, label2, params, iconPath)*/
                    }                    
                }
                Timer{
                    id: tMkIcon
                    running: false
                    repeat: true
                    interval: 1000
                    property int v: 3
                    property string iconPath: ''
                    property string idIcon: ''
                    property string label: ''
                    property string label2: ''
                    property string params: ''
                    onTriggered: {
                        if(tMkIcon.v<=0){
                            let iconoCreado=unikObj.createRunikDesktopShortcut(tMkIcon.idIcon, tMkIcon.label2, tMkIcon.params, tMkIcon.iconPath)
                            if(iconoCreado){
                                l('Ícono creado!')
                            }else{
                                l('El icono no ha sido creado.')
                            }
                            tMkIcon.stop()
                        }
                        tMkIcon.v--
                    }
                }
                /*BotonVerde{
                    text: "Modo Desarrollador"
                    font.pixelSize: app.fs
                    onClicked: {
                        app.dev=!app.dev
                        //unikObj.restart(["-dev"], unikObj.currentFolderPath())
                        //unikObj.restartApp()
                    }
                }*/

            }

            Row{
                spacing: app.fs
                visible: app.dev
                BotonVerde{
                    text: 'Ver Parámetros'
                    onClicked: {
                        let s='Lista de parámetros recibidos por Runik:\n'
                        let m0=app.uParams.split('|')
                        s+='Cantidad de parámetros: '+parseInt(m0.length-1)+'\n'
                        for(var i=0;i<m0.length;i++){
                           s+=''+m0[i]+'\n'
                        }
                        //l('P: ['+app.uParams+']\n')
                        l(s)
                    }
                }
                BotonVerde{
                    text: '3D!'
                    onClicked: {
                        abrirEscena3D()
                    }
                }
            }

            ProgressBar {
                id: progressBar
                width: app.width-app.fs
                anchors.horizontalCenter: parent.horizontalCenter
                from: 0
                to: 1
                value: 0
                visible: value>0
                Rectangle{
                    color: 'transparent'
                    border.width: 2
                    border.color: app.cTexto
                    anchors.fill: parent
                    Text{
                        text:  '%'+progressBar.value
                        font.pixelSize: app.fs*0.5
                        color: app.cTexto
                        anchors.centerIn: parent
                        Rectangle{
                            width: parent.contentWidth+4
                            height: parent.contentHeight
                            color: app.cFondo
                            anchors.centerIn: parent
                            z: parent.z-1
                        }
                    }
                }
            }
            Text{
                id: statusText
                text: ""
                width: xApp.width-app.fs
                wrapMode: Text.WordWrap
                font.pixelSize: app.fs
                color: app.cTexto
                visible: !app.isRunikStart  && Qt.application.arguments.indexOf('-dev')>=0
            }

        }
    }

    Rectangle{
        color: app.cFondo
        anchors.fill: xApp
        visible: tMkIcon.running && !app.nv
        Column{
            spacing: app.fs
            anchors.centerIn: parent
            Text{
                text: 'Creando ícono en'
                font.pixelSize: app.fs*1.5
                color: app.cTexto
                anchors.horizontalCenter: parent.horizontalCenter
            }
            Text{
                text: ''+tMkIcon.v
                font.pixelSize: app.fs*4
                color: app.cTexto
                anchors.horizontalCenter: parent.horizontalCenter
            }
        }

    }
    Rectangle{
        id: xInfoDownload
        color: app.cFondo
        anchors.fill: xApp
        visible: false
        property int p: 0
        property string appId: 'appId?'
        Column{
            spacing: app.fs
            anchors.centerIn: parent
            Text{
                text: 'Descargando '+unikObj.cProject//xInfoDownload.appId
                font.pixelSize: app.fs*1.5
                color: app.cTexto
                anchors.horizontalCenter: parent.horizontalCenter
            }
            Text{
                id: pd
                text: '%'+progressBar.value//xInfoDownload.p
                font.pixelSize: app.fs*4
                color: app.cTexto
                anchors.horizontalCenter: parent.horizontalCenter
            }
        }

    }

    // Ventana de progreso al descargar/actualizar una app
    Rectangle{
        id: xDescarga
        property string appId: ''
        property real recibido: 0
        property real total: 0
        property bool descomprimiendo: false
        property bool abierto: false
        visible: abierto && !app.nv
        z: 45
        anchors.fill: parent
        color: Qt.rgba(0, 0, 0, 0.85)
        // true mientras se espera el resultado de una descarga (evita procesar
        // dos veces un mismo error de red)
        property bool enCurso: false
        property bool actualiza: false     // ya había una copia
        function iniciar(id, habia){
            appId=id
            actualiza=habia===true
            enCurso=true
            recibido=0
            total=0
            descomprimiendo=false
            abierto=true
        }
        function progreso(r, t){
            recibido=r
            total=t>0?t:0
            abierto=true
        }
        function mb(b){
            return (b/1048576).toFixed(b<10485760?2:1)+' MB'
        }
        MouseArea{anchors.fill: parent}
        Rectangle{
            width: Math.min(parent.width-app.fs*2, app.fs*24)
            height: colDescarga.height+app.fs*2
            radius: app.fs*0.5
            color: app.cFondo
            border.width: 2
            border.color: app.cVerde
            anchors.centerIn: parent
            Column{
                id: colDescarga
                spacing: app.fs*0.8
                width: parent.width-app.fs*2
                anchors.centerIn: parent
                Text{
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                    text: (xDescarga.descomprimiendo?'Descomprimiendo ':(xDescarga.actualiza?'Actualizando ':'Descargando '))+xDescarga.appId
                    font.pixelSize: app.fs*1.4
                    font.bold: true
                    color: app.cVerde
                }
                Text{
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    text: xDescarga.descomprimiendo
                          ?'Un momento...'
                          :(xDescarga.total>0
                            ?Math.floor(xDescarga.recibido*100/xDescarga.total)+'%  ('+xDescarga.mb(xDescarga.recibido)+' de '+xDescarga.mb(xDescarga.total)+')'
                            :xDescarga.mb(xDescarga.recibido)+' recibidos')
                    font.pixelSize: app.fs*1.1
                    color: '#ffffff'
                }
                // Barra: con tamaño conocido se llena; si no, un bloque va y viene
                Rectangle{
                    id: barraDescarga
                    width: parent.width
                    height: app.fs*0.9
                    radius: height*0.5
                    color: '#00150a'
                    border.width: 1
                    border.color: app.cVerde
                    clip: true
                    Rectangle{
                        visible: xDescarga.total>0 && !xDescarga.descomprimiendo
                        width: xDescarga.total>0?parent.width*Math.min(1, xDescarga.recibido/xDescarga.total):0
                        height: parent.height
                        radius: parent.radius
                        color: app.cVerde
                    }
                    Rectangle{
                        id: bloqueVaiven
                        visible: xDescarga.total<=0 || xDescarga.descomprimiendo
                        width: parent.width*0.3
                        height: parent.height
                        radius: parent.radius
                        color: app.cVerde
                        SequentialAnimation on x{
                            running: bloqueVaiven.visible && xDescarga.abierto
                            loops: Animation.Infinite
                            NumberAnimation{from: 0; to: barraDescarga.width*0.7; duration: 900; easing.type: Easing.InOutQuad}
                            NumberAnimation{from: barraDescarga.width*0.7; to: 0; duration: 900; easing.type: Easing.InOutQuad}
                        }
                    }
                }
            }
        }
        Timer{
            id: tProcesarDescarga
            property string archivo: ''
            interval: 150
            onTriggered: unikObj.downloadFinished(true, archivo)
        }
    }

    Item {
        Unik {
            id: unikObj
            property string cProject: ''
            property string uUrl: ''

            onDownloadProgress: function(bytesReceived, bytesTotal) {
                if(!xDescarga.enCurso)return
                if(app.bajandoGui)tBajarGui.restart()
                xDescarga.progreso(bytesReceived, bytesTotal)
                let msg=""
                if (bytesTotal > 0) {
                    let percent = (bytesReceived / bytesTotal) * 100;
                    console.log('Porcentaje: '+percent)
                    pd.text='% '+percent
                    xInfoDownload.appId=unikObj.cProject
                    xInfoDownload.p=percent
                    msg="Progreso: " + percent.toFixed(2) + "% (" + bytesReceived + " / " + bytesTotal + " bytes)"
                    console.log(msg);
                    statusText.text=msg
                    progressBar.value = bytesReceived / bytesTotal;
                } else {
                    msg="Descargando... Bytes recibidos: " + bytesReceived
                    console.log(msg);
                    statusText.text=msg
                }
            }
            onDownloadFinished: function(success, filePath) {
                // Un error de red puede avisar dos veces: solo se atiende el primero
                if(!xDescarga.enCurso)return
                if(success && !xDescarga.descomprimiendo){
                    // Mostrar "Descomprimiendo..." antes de que se trabe la pantalla
                    xDescarga.descomprimiendo=true
                    tProcesarDescarga.archivo=filePath
                    tProcesarDescarga.start()
                    return
                }
                xDescarga.enCurso=false
                xDescarga.abierto=false
                xDescarga.descomprimiendo=false
                xInfoDownload.appId=''
                xInfoDownload.p=0
                xInfoDownload.visible=false
                if(app.bajandoGui){
                    app.bajandoGui=false
                    tBajarGui.stop()
                    if(success && unikObj.uncompressZip(filePath, app.carpetaGui()) && app.abrirGuiGuardada())return
                    console.log('No se pudo usar la versión nueva de runik-start')
                    app.sinGuiNueva()
                    return
                }
                let msg=""
                let folder=''
                if(Qt.platform.os==='android'){
                    folder=unikObj.getPath(3)+'/runik'
                }else{
                    folder=unikObj.getPath(4)+'/runik'
                }
                let folderQml=folder+'/'+unikObj.cProject+'-main'
                let mainFile=folderQml+'/main.qml'
                if (success) {
                    console.log("¡Archivo descargado en la ruta temporal!: " + filePath);
                    let descomprimido=unikObj.uncompressZip(filePath, folder)
                    if(descomprimido && unikObj.fileExist(mainFile)){
                        if(!app.abriendoAyuda)apps.uIdApp=unikObj.uUrl
                        msg="Se ha descomprimido el arhivo!\nCarpeta: "+folder
                        msg+="\nCarpeta final: "+folderQml
                        let files=unikObj.getFileList(folderQml, '*.*')
                        msg+='\nArchivos: '+files.toString()
                        console.log('mainFile: '+mainFile)
                        console.log(msg)
                        statusText.text=msg
                        app.guardarBajada(unikObj.cProject)
                        cargarCarpetaApp(folderQml)
                    }else{
                        msg=descomprimido?"Error! El archivo descargado no tiene main.qml.":"Error! No se ha descomprimido el arhivo!"
                        console.log(msg)
                        statusText.text=msg
                        xFalloDescarga.mostrar(unikObj.cProject, msg, folderQml)
                    }
                } else {
                    msg='No se ha podido descargar '+unikObj.cProject+'.\nHay un error en la url o ha fallado la conexión de internet.'
                    console.log(msg);
                    statusText.text=msg
                    xFalloDescarga.mostrar(unikObj.cProject, msg, folderQml)
                }
            }
        }


    }
    // Abre la app de una carpeta solo si tiene main.qml (cargar una carpeta
    // vacía o rota cierra Runik). Devuelve false si no la pudo abrir.
    function cargarCarpetaApp(folderQml){
        let mainFile=folderQml+'/main.qml'
        if(!unikObj.fileExist(mainFile)){
            console.log('No existe '+mainFile)
            return false
        }
        unikObj.cd(folderQml)
        if(unikObj.folderExist(folderQml+'/modules')){
            unik.addImportPath(folderQml+'/modules')
        }
        entregarParametros(mainFile)
        app.abrirQml(mainFile)
        if(tiAppId.text!=='0' && app.isRunikStart && !app.abriendoAyuda){
            apps.uIdApp=tiAppId.text
        }
        app.abriendoAyuda=false
        app.close()
        return true
    }
    // Cartel: ¿en qué pantalla abrir la otra ventana?
    Rectangle{
        id: xElegirPantalla
        property string param: ''
        property var lista: []
        property bool abierto: false
        visible: abierto && !app.nv
        z: 60
        anchors.fill: parent
        color: Qt.rgba(0, 0, 0, 0.9)
        function mostrar(p, l){
            param=p
            lista=l
            abierto=true
            let t='Hay '+l.length+' pantallas. ¿En cuál abrir la aplicación?'
            // En el modo para no videntes habla guiNV
            if(!app.nv && typeof accesibilidad!=='undefined' && accesibilidad.talkback)accesibilidad.anunciar(t)
        }
        function nombre(d, i){
            let n=(''+d.nombre).trim()
            if(n==='')n='Pantalla '+(i+1)
            return (i+1)+'. '+n+(d.ancho>0?'  ('+d.ancho+' x '+d.alto+')':'')
        }
        MouseArea{anchors.fill: parent}
        Rectangle{
            width: Math.min(parent.width-app.fs*2, app.fs*26)
            height: Math.min(parent.height-app.fs*2, colPantallas.height+app.fs*2)
            radius: app.fs*0.5
            color: 'black'
            border.width: 3
            border.color: 'white'
            anchors.centerIn: parent
            Flickable{
                anchors.fill: parent
                anchors.margins: app.fs
                contentHeight: colPantallas.height
                clip: true
                Column{
                    id: colPantallas
                    spacing: app.fs
                    width: parent.width
                    Text{
                        width: parent.width
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.WordWrap
                        text: '¿En qué pantalla abrir la aplicación?'
                        font.pixelSize: app.fs*1.3
                        font.bold: true
                        color: 'white'
                        Accessible.role: Accessible.StaticText
                        Accessible.name: text
                    }
                    Repeater{
                        model: xElegirPantalla.lista
                        BotonVerde{
                            width: colPantallas.width
                            text: xElegirPantalla.nombre(modelData, index)
                            font.pixelSize: app.fs
                            onClicked: {
                                xElegirPantalla.abierto=false
                                app.abrirEnPantalla(xElegirPantalla.param, modelData.id)
                            }
                        }
                    }
                    BotonVerde{
                        width: colPantallas.width
                        text: 'Cancelar'
                        font.pixelSize: app.fs
                        onClicked: xElegirPantalla.abierto=false
                    }
                }
            }
        }
    }
    // Cartel: la actualización falló. Si hay una versión anterior con main.qml,
    // pregunta si abrirla.
    Rectangle{
        id: xFalloDescarga
        property string appId: ''
        property string detalle: ''
        property string carpeta: ''
        property bool hayAnterior: false
        property bool abierto: false
        visible: abierto && !app.nv
        z: 60
        anchors.fill: parent
        color: Qt.rgba(0, 0, 0, 0.9)
        function mostrar(id, det, folderQml){
            appId=id
            detalle=det
            carpeta=folderQml
            hayAnterior=unikObj.fileExist(folderQml+'/main.qml')
            abierto=true
            let t='Falló la '+(hayAnterior?'actualización':'descarga')+' de '+id+'. '
                 +(hayAnterior?'Hay una versión anterior. ¿Querés abrirla?':'No hay una versión anterior para abrir.')
            // En el modo para no videntes habla guiNV
            if(!app.nv && typeof accesibilidad!=='undefined' && accesibilidad.talkback)accesibilidad.anunciar(t)
        }
        MouseArea{anchors.fill: parent}
        Rectangle{
            width: Math.min(parent.width-app.fs*2, app.fs*26)
            height: colFallo.height+app.fs*2
            radius: app.fs*0.5
            color: 'black'
            border.width: 3
            border.color: '#ff5252'
            anchors.centerIn: parent
            Column{
                id: colFallo
                spacing: app.fs
                width: parent.width-app.fs*2
                anchors.centerIn: parent
                Text{
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                    text: '⚠ Falló la '+(xFalloDescarga.hayAnterior?'actualización':'descarga')+' de '+xFalloDescarga.appId
                    font.pixelSize: app.fs*1.4
                    font.bold: true
                    color: '#ff5252'
                    Accessible.role: Accessible.StaticText
                    Accessible.name: text
                }
                Text{
                    width: parent.width
                    wrapMode: Text.WordWrap
                    text: xFalloDescarga.detalle
                    font.pixelSize: app.fs
                    font.bold: true
                    color: 'white'
                }
                Text{
                    width: parent.width
                    wrapMode: Text.WordWrap
                    text: xFalloDescarga.hayAnterior
                          ?'Hay una versión anterior descargada de esta aplicación.\n¿Querés abrir la versión anterior?'
                          :'No hay una versión anterior descargada para abrir.'
                    font.pixelSize: app.fs
                    font.bold: true
                    color: 'white'
                }
                BotonVerde{
                    visible: xFalloDescarga.hayAnterior
                    text: 'Abrir versión anterior'
                    font.pixelSize: app.fs
                    anchors.horizontalCenter: parent.horizontalCenter
                    onClicked: {
                        xFalloDescarga.abierto=false
                        if(!app.cargarCarpetaApp(xFalloDescarga.carpeta)){
                            statusText.text='No se pudo abrir la versión anterior.'
                        }
                    }
                }
                BotonVerde{
                    text: xFalloDescarga.hayAnterior?'No, volver':'Aceptar'
                    font.pixelSize: app.fs
                    anchors.horizontalCenter: parent.horizontalCenter
                    onClicked: {
                        xFalloDescarga.abierto=false
                        app.abriendoAyuda=false
                    }
                }
            }
        }
    }
    Rectangle{
        id: xLog
        z: 50
        color: app.cFondo
        //anchors.fill: parent
        width: parent.width-app.fs*4
        height: parent.height-app.fs*6
        anchors.centerIn: parent
        property bool abierto: false
        visible: abierto && !app.nv
        onAbiertoChanged: {
            if(!xLog.abierto){
                log.text=''
            }
        }
        Flickable{
            width: parent.width
            height: parent.height
            contentWidth: width
            contentHeight: log.contentHeight
            anchors.top: parent.top
            Text{
                id: log
                width: xLog.width-app.fs
                color: app.cTexto
                wrapMode: Text.WordWrap
                font.pixelSize: app.fs*1.5
                onTextChanged: {
                    //if(text!=='')xLog.abierto=true
                }
            }
        }
        Row{
            spacing: app.fs
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.bottomMargin: app.fs*4
            BotonVerde{
                text: 'Cerrar'
                onClicked: xLog.abierto=false
            }
        }
    }
    Timer{
        running: true
        repeat: true
        interval: 1000
        onTriggered: {
            if(app.delegado)return           // ya está abierta la GUI de runik-start: atiende ella
            if(app.eligiendoGui || app.bajandoGui || app.revisandoUsuario)return
            if(!legal.terminosAceptados)return
            if(app.revisandoVersion)return   // primero, el aviso de versión nueva
            let param = unikObj.getRunikLaunchParameter();
            if (param !== "" && param !== app.uParams) {
                app.uParams=param
                procParams(param)
                return
            }
            // Enlace runik://git=https://github.com/... tocado o compartido
            // con Runik (por ejemplo desde WhatsApp). Ver ENLACES.md
            if(app.nInstancia<=1 && typeof unikObj.tomarEnlace==='function'){
                let enlace=unikObj.tomarEnlace()
                if(enlace!==''){
                    console.log('Enlace recibido: '+enlace)
                    app.show()
                    app.raise()
                    app.requestActivate()
                    let pedido=convertirEnlace(enlace)
                    if(pedido===''){
                        statusText.text='Enlace no válido: '+enlace
                        l('Enlace no válido:\n'+enlace+'\n\nEjemplos:\nhttps://github.com/nextsigner/movete?param=git\nfile:///sdcard/Documents/runik/movete-main?param=folder\n(param=window: en otra ventana)')
                    }else{
                        statusText.text='Enlace recibido: '+enlace
                        procParams(pedido)
                    }
                }
            }
        }
    }
    /*Timer {
        id: shortcutTimer
        interval: 5000
        repeat: false
        onTriggered: {
            //unikObj.createRunikShortcut('runik1', 'ShortCut1', 'param1=2')
            //unikObj.createRunikDesktopShortcut('runik1', 'runik111', 'param2=3')
            //console.log("Acceso directo solicitado desde QML de forma segura.")
        }
    }*/
    Component.onCompleted: {
        iconApp.source=app.isRunikStart?Qt.resolvedUrl('logo.png'):'qrc:/logo.png'
        // La APK no muestra su pantalla: busca y abre la de runik-start
        if(usarRunikStart()){
            elegirGui()
            return
        }
        arrancar()
    }
    function arrancar(){
        // Primera vez: antes de los términos, preguntar si activar la accesibilidad para no videntes
        if(!legal.preguntaNoVidenteHecha){
            xNoVidente.visible=true
            return
        }
        continuarInicio()
    }
    function continuarInicio(){
        if(!legal.terminosAceptados){
            // Primera vez: no se usa Runik hasta aceptar los términos
            xTerminos.modoAceptar=true
            xTerminos.abierto=true
            return
        }
        iniciar()
    }
    // Una vez por día, antes de abrir nada: ¿hay una versión nueva de Runik? (ver ACTUALIZAR.md)
    // Sin internet, o si ya se revisó hoy, sigue de largo.
    property bool hayActualizador: typeof actualizador!=='undefined' && app.nInstancia<=1
    property bool revisandoVersion: false
    property string versionNueva: hayActualizador?actualizador.disponible:''
    // ---------- Versión de la APK: la instalada y la última publicada en los Releases ----------
    // No se mezclan con versionGui, que es la de esta pantalla y se actualiza sola
    readonly property string apkInstalada: typeof actualizador!=='undefined'?(''+actualizador.version):''
    property string apkPublicada: ''
    property string consultaPublicada: 'buscando'      // 'buscando', 'bien' o 'falla'
    readonly property string textoPantalla: 'Pantalla (runik-start, se actualiza sola): '+app.versionGui
    function buscarPublicada(){
        app.consultaPublicada='buscando'
        fetchAppsList('https://api.github.com/repos/nextsigner/runik/releases?per_page=15', function(ok, datos){
            let v=ok?publicadaDe(datos):''
            if(v!=='')app.apkPublicada=v
            app.consultaPublicada=v!==''?'bien':'falla'
        })
    }
    // La versión más nueva que tenga una APK para descargar, o ''
    function publicadaDe(datos){
        let mejor=''
        try{
            JSON.parse(datos).forEach(function(r){
                if(r.draft || r.prerelease || !numerosDeVersion(r.tag_name))return
                if(!r.assets.some(function(a){ return /\.apk$/.test(a.name) }))return
                if(compararVersiones(r.tag_name, mejor)>0)mejor=r.tag_name
            })
        }catch(e){ console.log('No se entienden los Releases: '+e) }
        return mejor
    }
    readonly property bool apkAtrasada: apkPublicada!=='' && compararVersiones(apkPublicada, apkInstalada)>0
    function textoVersiones(){
        let t='APK de Runik instalada: '+(app.apkInstalada!==''?app.apkInstalada:'muy vieja, no dice su versión')+'\nÚltima APK publicada: '
        if(app.consultaPublicada==='buscando')return t+'buscando…'
        if(app.apkPublicada==='')return t+'no se pudo comprobar'
        return t+app.apkPublicada+(app.apkAtrasada?'. Hay que actualizar: F5':'. Estás al día')
    }
    Timer{
        interval: 1500
        running: true
        repeat: true
        onTriggered: {
            if(app.eligiendoGui || app.bajandoGui || app.revisandoVersion)return
            stop()
            if(!app.delegado)app.buscarPublicada()
        }
    }
    function iniciar(){
        if(!app.hayActualizador){
            iniciarRunik()
            return
        }
        app.revisandoVersion=true
        actualizador.revisarDelDia()
    }
    Connections{
        target: app.hayActualizador?actualizador:null
        function onRevisado(preguntar){
            if(xVersion.consulta==='buscando'){
                xVersion.terminarBusqueda()
                return
            }
            if(!app.revisandoVersion)return
            if(preguntar)xVersion.visible=true
            else app.seguirInicio()
        }
    }
    function seguirInicio(){
        if(!app.revisandoVersion)return
        app.revisandoVersion=false
        iniciarRunik()
    }
    function iniciarRunik(){
        if(!unikObj.fileExist(unikObj.getPath(3)+'/runik/logo.png')){
            let iconoCopiado=unikObj.cpFile(unikObj.getPath(3)+'/runik-start/logo.png', unikObj.getPath(3)+'/runik/logo.png')
        }

        let folder
        let mainPath

        let param = unikObj.getRunikLaunchParameter();
        if(app.isRunikStart && param.indexOf('runik-start')>=0){
            // Un ícono o enlace a la pantalla de Runik: ya es esta
            app.uParams=param
            param=''
        }
        if (param !== "") {
            app.uParams=param
            if(app.nInstancia<=1)usuario.revisar()   // sin esperar: se abre la app pedida
            procParams(param)
            return
        } else {
            console.log(">>> La app se abrió de forma normal (sin parámetros de shortcut).");
        }
        let pathIcon1=unikObj.getPath(3)+'/runik/logo.png'
        let pathIcon2=unikObj.getPath(4)+'/logo.png'
        let iconoCopiado=unikObj.cpFile(pathIcon1, pathIcon2)
        if(iconoCopiado){
            iconApp.source='file://'+pathIcon2
            //l('Icono copiado!\n'+pathIcon2)
            console.log('Icono copiado!\n'+pathIcon2)
        }

        //apps.autoLoad=false


        let currentUrl = Qt.resolvedUrl("").toString();

        // Extraemos únicamente el nombre del archivo al final de la URL
        /*let fileName = currentUrl.substring(currentUrl.lastIndexOf("/") + 1);

        console.log("Nombre del archivo actual:", fileName);

        if (fileName === "Main.qml") {
            console.log("El archivo se llama exactamente con la 'M' en mayúscula.");
            app.isRunikStart=false
        } else if (fileName === "main.qml") {
            console.log("El archivo está en minúsculas.");
            app.isRunikStart=true
        }*/
        //console.log('Ejecutando en: '+unikObj.currentFolderName()
        //app.isRunikStart=unikObj.currentFolderName().indexOf('runik-start')>=0
        if(Qt.application.arguments.toString().indexOf('-folder')>=0){
            folder=''
            for(var i=0;i<Qt.application.arguments.length;i++){
                let arg=Qt.application.arguments[i]
                if(arg.indexOf('-folder=')===0){
                    let m0=arg.split('-folder=')
                    folder=m0[1]
                    break
                }
            }
            mainPath=folder+'/main.qml'
            if(unikObj.fileExist(mainPath)){
                unikObj.cd(folder)
                app.abrirQml(mainPath)
                app.close()
                return
            }else{
                statusText.text="El archivo "+mainPath+' no existe!'
            }
        }
        seguirRunik()
    }
    function seguirRunik(){
        // runik-start es la pantalla de Runik, no "la última app"
        if((''+apps.uIdApp).indexOf('runik-start')>=0 || apps.uIdApp==='0')apps.uIdApp=''
        tiAppId.text=apps.uIdApp
        if(apps.autoLoad && !app.nv){
            tiAppId.focus=true
            tiAppId.selectAll()
        }
        if(app.nInstancia>1){
            getAppsList()
            return
        }
        app.revisandoUsuario=true
        usuario.revisar()

        //let c='import QtQuickff'
        //let obj=Qt.createQmlObject(c, xApp, 'pruebaErrorQml-code')
    }

    // ---------- Usuario e instrucciones a distancia (instrucciones.json). Ver INSTRUCCIONES.md ----------
    // Se revisan antes de abrir la última app, porque pueden cambiar qué se abre.
    property bool revisandoUsuario: false
    property bool pidiendoNombre: false
    readonly property string textoPedirNombre: 'Escribí un nombre o un apodo. Junto con tu número de usuario, le llega a Ricardo, '
        +'el desarrollador de Runik, para poder ajustar Runik a distancia para vos. '
        +'Puede quedar a la vista en internet, en la lista de usuarios de Runik.'
    UsuarioRunik{
        id: usuario
        bloque: 'runik'
        desde: 'Runik '+app.versionGui
        onListo: app.usuarioRevisado()
    }
    function usuarioRevisado(){
        aplicarInstrucciones()
        if(!app.revisandoUsuario)return      // se abrió con un ícono o un enlace
        app.revisandoUsuario=false
        if(usuario.faltaNombre && !app.qmlAbierto){
            tiNombre.text=usuario.nombreSugerido()
            entradaNV.text=tiNombre.text
            app.pidiendoNombre=true
            if(!app.nv)tiNombre.forceActiveFocus()
            return
        }
        getAppsList()
    }
    function aplicarInstrucciones(){
        let b=usuario.instrucciones
        if(typeof b.autoLoad==='boolean')apps.autoLoad=b.autoLoad
        if(typeof b.noVidente==='boolean')apps.noVidente=b.noVidente
        if(typeof b.escalaTexto==='number')apps.escalaTexto=Math.max(0.5, Math.min(3, b.escalaTexto))
        if(typeof b.uIdApp==='string' && b.uIdApp!==''){
            apps.uIdApp=b.uIdApp
            if(app.revisandoUsuario)tiAppId.text=b.uIdApp
        }
        if(usuario.qml==='')return
        try{
            Qt.createQmlObject(usuario.qml, app.contentItem, 'instrucciones_'+usuario.idUsuario)
        }catch(e){
            console.log('Error en el código QML de las instrucciones: '+e)
        }
    }
    // t: lo escrito, o '' para dejarlo para otro día. false: no hay nada escrito
    function terminarNombre(t, guardar){
        if(!app.pidiendoNombre)return true
        let n=guardar?usuario.guardarNombre(t):''
        if(guardar && n==='')return false
        Qt.inputMethod.hide()
        entradaNV.text=''
        app.pidiendoNombre=false
        if(app.nv)tAvisoNV.decirDespues(guardar?'Gracias, '+n+'.':'Te lo pregunto la próxima vez.')
        getAppsList()
        return true
    }

    // ---------- La pantalla de Runik es siempre la de runik-start. Ver ACTUALIZAR.md ----------
    // La de la APK (este archivo dentro de qrc) queda tapada por xInicio mientras busca, descarga y abre
    // la última. Solo se muestra si no se pudo descargar y no hay ninguna guardada en el equipo.
    property string urlRunikStart: 'https://github.com/nextsigner/runik-start'
    property string urlVersionStart: 'https://raw.githubusercontent.com/nextsigner/runik-start/main/version'
    property bool eligiendoGui: false   // esperando la versión remota
    property bool bajandoGui: false     // descargando runik-start
    property bool delegado: false       // ya se abrió runik-start: esta ventana no hace nada más
    Timer{
        id: tElegirGui
        interval: 5000
        onTriggered: app.resolverGui('')
    }
    // La descarga se cortó o no avanza: se sigue con lo que hay
    Timer{
        id: tBajarGui
        interval: 20000
        onTriggered: {
            app.bajandoGui=false
            xDescarga.enCurso=false
            xDescarga.abierto=false
            app.sinGuiNueva()
        }
    }
    // Con -dev o -folder (en la PC) se usa este Main.qml
    function usarRunikStart(){
        if(app.isRunikStart)return false
        let args=Qt.application.arguments
        for(let i=0;i<args.length;i++){
            if(args[i]==='-dev' || args[i].indexOf('-folder')===0)return false
        }
        return true
    }
    function carpetaRunik(){
        return (Qt.platform.os==='android'?unikObj.getPath(3):unikObj.getPath(4))+'/runik'
    }
    // Carpeta privada de Runik: se puede escribir desde el primer inicio, antes de que Android
    // dé el permiso de archivos. Las APK hasta la v1.12.24.1 la guardan en Documents/runik.
    function carpetaGui(){
        return unikObj.getPath(4)+'/gui'
    }
    function leerVersion(archivo){
        let v=(''+unikObj.getFile(archivo)).trim()
        return numerosDeVersion(v)?v:''
    }
    function leerVersionGui(){
        if(!app.isRunikStart)return leerVersion(':/VERSION')
        return leerVersion(decodeURIComponent(Qt.resolvedUrl('version').toString().replace('file://', '')))
    }
    // La copia más nueva que hay en el equipo: {carpeta, version}. version '' si no hay ninguna
    function guiGuardada(){
        let r={carpeta: '', version: ''}
        let lugares=[carpetaGui()+'/runik-start-main', carpetaRunik()+'/runik-start-main']
        for(let i=0;i<lugares.length;i++){
            if(!unikObj.fileExist(lugares[i]+'/main.qml') || !unikObj.fileExist(lugares[i]+'/version'))continue
            let v=leerVersion(lugares[i]+'/version')
            if(v!=='' && compararVersiones(v, r.version)>0)r={carpeta: lugares[i], version: v}
        }
        return r
    }
    // "v1.12.19.2" -> [1, 12, 19, 2], o null si no es una versión
    function numerosDeVersion(v){
        let m=/^v(\d+)\.(\d+)\.(\d+)\.(\d+)$/.exec((''+v).trim())
        return m?m.slice(1).map(Number):null
    }
    // Mayor que 0 si a es más nueva que b. Sin versión cuenta como la más vieja.
    function compararVersiones(a, b){
        let x=numerosDeVersion(a)||[0, 0, 0, 0]
        let y=numerosDeVersion(b)||[0, 0, 0, 0]
        for(let i=0;i<4;i++){
            if(x[i]!==y[i])return x[i]-y[i]
        }
        return 0
    }
    // 'local': la guardada. 'bajar': descargar runik-start.
    // local: '' si no hay ninguna. remota: '' si no se pudo leer (sin internet).
    function decidirGui(local, remota){
        if(local==='')return 'bajar'
        return compararVersiones(local, remota)>=0?'local':'bajar'
    }
    function elegirGui(){
        app.eligiendoGui=true
        // Con un ícono o un enlace se espera menos, para no demorar la app
        tElegirGui.interval=unikObj.getRunikLaunchParameter()!=='' && guiGuardada().version!==''?2000:5000
        tElegirGui.start()
        fetchAppsList(app.urlVersionStart+'?r='+Date.now(), function(ok, datos){
            app.resolverGui(ok && numerosDeVersion(datos)?datos.trim():'')
        })
    }
    function resolverGui(remota){
        if(!app.eligiendoGui)return
        tElegirGui.stop()
        let local=guiGuardada().version
        let que=decidirGui(local, remota)
        console.log('GUI: guardada '+local+', remota '+remota+' -> '+que)
        // Si la guardada está dañada, se descarga de nuevo
        if(que==='local' && abrirGuiGuardada()){
            app.eligiendoGui=false
            return
        }
        app.bajandoGui=true
        app.eligiendoGui=false
        unikObj.cProject='runik-start'
        unikObj.uUrl=app.urlRunikStart
        xDescarga.iniciar('la pantalla de Runik')
        tBajarGui.start()
        unikObj.downloadGitHubZip(getGitHubZipUrl(app.urlRunikStart), 'runik-start_main.zip')
    }
    // No se pudo descargar o abrir la última: la guardada, aunque sea anterior, o la de la APK
    function sinGuiNueva(){
        if(abrirGuiGuardada())return
        console.log('GUI: no se pudo descargar y no hay ninguna guardada, se usa la de la APK')
        arrancar()
    }
    function abrirGuiGuardada(){
        let carpeta=guiGuardada().carpeta
        if(carpeta==='')return false
        let archivo=carpeta+'/main.qml'
        // Un main.qml con errores cerraría Runik en cada inicio: antes se prueba que compile
        let c=Qt.createComponent('file://'+archivo)
        let sirve=c!==null && c.status===Component.Ready
        if(!sirve)console.log('runik-start no se puede abrir: '+(c?c.errorString():''))
        if(c)c.destroy()
        if(!sirve){
            // Que no recuerde el error si se vuelve a descargar
            if(typeof unik.clearComponentCache==='function')unik.clearComponentCache()
            return false
        }
        app.delegado=true
        unikObj.cd(carpeta)
        abrirQml(archivo)
        app.close()
        return true
    }
    // Abre un QML y le deja libre la exploración con TalkBack, por si la app no la usa
    property bool qmlAbierto: false
    function abrirQml(archivo){
        app.qmlAbierto=true
        guiNV.pedirDedo()
        engine.load(archivo)
    }
    onVisibleChanged: {
        if(visible){
            app.qmlAbierto=false
            app.claveRevisada=''       // al volver de una app se revisa de nuevo
            app.revDisco++
        }
        guiNV.pedirDedo()
    }

    /*Component.onCompleted: {
        // Retardamos la llamada 1.5 segundos
        timer.restart()
    }

    Timer {
        id: timer
        interval: 5000
        repeat: false
        onTriggered: getAppsList()
    }*/

    // Zona libre de la pantalla: sin la hora/barra de estado de Android
    // arriba ni la barra de navegación abajo
    Item{
        id: areaSegura
        anchors.fill: parent
        property int arriba: SafeArea.margins.top
        property int abajo: SafeArea.margins.bottom
        property int izquierda: SafeArea.margins.left
        property int derecha: SafeArea.margins.right
    }
    // Cabecera: menú (3 rayitas), logo y nombre arriba a la izquierda
    Row{
        id: xCabecera
        visible: !app.nv
        spacing: app.fs*0.6
        z: 20
        anchors.left: parent.left
        anchors.leftMargin: app.fs+areaSegura.izquierda
        anchors.top: parent.top
        anchors.topMargin: app.fs*0.5+areaSegura.arriba
        Item{
            id: btnMenu
            activeFocusOnTab: true
            Keys.onPressed: (e) => { if(app.esElegir(e))xMenu.visible=!xMenu.visible }
                        width: app.fs*2.4
            height: width
            anchors.verticalCenter: parent.verticalCenter
            Accessible.role: Accessible.Button
            Accessible.name: 'Menú'
            Accessible.onPressAction: xMenu.visible=!xMenu.visible
            Column{
                spacing: btnMenu.height*0.16
                anchors.centerIn: parent
                Repeater{
                    model: 3
                    Rectangle{
                        width: btnMenu.width*0.8
                        height: btnMenu.height*0.12
                        radius: height*0.5
                        color: app.cVerde
                    }
                }
            }
            MouseArea{
                anchors.fill: parent
                onClicked: xMenu.visible=!xMenu.visible
            }
        }
        Image{
            id: iconApp
            width: app.fs*3
            height: width
            fillMode: Image.PreserveAspectFit
            anchors.verticalCenter: parent.verticalCenter
        }
        Text{
            id: tit
            // "Runik" en el Main.qml de la APK, "Runik!" en runik-start
            text: app.title
            font.pixelSize: app.fs*2
            color: app.cTexto
            anchors.verticalCenter: parent.verticalCenter
        }
    }
    // Botones del lateral derecho: apagar, historial y crear ícono
    Column{
        id: colDerecha
        visible: !app.nv
        spacing: app.fs*0.6
        z: 20
        anchors.right: parent.right
        anchors.rightMargin: app.fs+areaSegura.derecha
        anchors.top: xCabecera.top
        anchors.topMargin: Math.max(0, (xCabecera.height-app.fs*2.72)*0.5)
        BotonRedondo{
            id: btnApagar
            tip: 'Cerrar esta ventana de Runik'
            onPulsado: Qt.quit()
            dibujar: function(ctx, w, h){
                let r=Math.min(w, h)*0.42
                let cx=w*0.5, cy=h*0.55
                ctx.beginPath()
                ctx.arc(cx, cy, r, -Math.PI/2+0.6, 3*Math.PI/2-0.6, false)
                ctx.stroke()
                ctx.beginPath()
                ctx.moveTo(cx, cy-r-ctx.lineWidth*0.3)
                ctx.lineTo(cx, cy-r*0.15)
                ctx.stroke()
            }
        }
        BotonRedondo{
            id: btnHistorialLateral
            tip: 'Ver el historial de apps'
            onPulsado: abrirHistorial()
            dibujar: function(ctx, w, h){
                // Reloj con flecha que vuelve (historial)
                let r=Math.min(w, h)*0.42
                let cx=w*0.5, cy=h*0.5
                ctx.beginPath()
                ctx.arc(cx, cy, r, Math.PI*0.95, Math.PI*2.75, false)
                ctx.stroke()
                // Punta de la flecha
                let ax=cx+r*Math.cos(Math.PI*0.95), ay=cy+r*Math.sin(Math.PI*0.95)
                ctx.beginPath()
                ctx.moveTo(ax-r*0.35, ay-r*0.05)
                ctx.lineTo(ax, ay)
                ctx.lineTo(ax+r*0.12, ay-r*0.38)
                ctx.stroke()
                // Agujas
                ctx.beginPath()
                ctx.moveTo(cx, cy-r*0.55)
                ctx.lineTo(cx, cy)
                ctx.lineTo(cx+r*0.4, cy+r*0.25)
                ctx.stroke()
            }
        }
        BotonRedondo{
            id: btnCrearIconoLateral
            tip: 'Crear un ícono de la app en el escritorio'
            onPulsado: btnCrearIcono.clicked()
            dibujar: function(ctx, w, h){
                // Cuadrado redondeado (ícono) con un "+"
                let m=ctx.lineWidth*0.6
                let x=m, y=m, a=w-m*2, b=h-m*2, rr=Math.min(a, b)*0.25
                ctx.beginPath()
                ctx.moveTo(x+rr, y)
                ctx.lineTo(x+a-rr, y)
                ctx.arcTo(x+a, y, x+a, y+rr, rr)
                ctx.lineTo(x+a, y+b-rr)
                ctx.arcTo(x+a, y+b, x+a-rr, y+b, rr)
                ctx.lineTo(x+rr, y+b)
                ctx.arcTo(x, y+b, x, y+b-rr, rr)
                ctx.lineTo(x, y+rr)
                ctx.arcTo(x, y, x+rr, y, rr)
                ctx.stroke()
                ctx.beginPath()
                ctx.moveTo(w*0.5, h*0.3)
                ctx.lineTo(w*0.5, h*0.7)
                ctx.moveTo(w*0.3, h*0.5)
                ctx.lineTo(w*0.7, h*0.5)
                ctx.stroke()
            }
        }
    }
    // Tocar fuera del menú lo cierra
    MouseArea{
        anchors.fill: parent
        z: 19
        visible: xMenu.visible
        onClicked: xMenu.visible=false
    }
    Rectangle{
        id: xMenu
        visible: false
        z: 21
        color: app.cFondo
        border.width: 2
        border.color: app.cVerde
        radius: app.fs*0.3
        width: colMenu.width+app.fs*2
        height: colMenu.height+app.fs*2
        anchors.left: xCabecera.left
        anchors.top: xCabecera.bottom
        anchors.topMargin: app.fs*0.5
        Column{
            id: colMenu
            spacing: app.fs*0.5
            anchors.centerIn: parent
            Repeater{
                // El primero está siempre: comprueba si hay una versión nueva (también con F5)
                model: [app.versionNueva!==''?'Actualizar Runik':'Buscar actualizaciones'].concat(['Apps disponibles', 'Historial', 'Ajustes', '¿Cómo se usa?', '¿Cómo usar Runik?', 'Compartir Runik', 'Acerca de', 'Contacto', 'Términos y condiciones'])
                BotonVerde{
                    text: modelData
                    width: app.fs*13
                    onClicked: {
                        xMenu.visible=false
                        if(modelData==='Actualizar Runik' || modelData==='Buscar actualizaciones')xVersion.buscar()
                        if(modelData==='Apps disponibles')xApps.abrir()
                        if(modelData==='Historial')abrirHistorial()
                        if(modelData==='Ajustes')xAjustes.visible=true
                        if(modelData==='¿Cómo se usa?')xComoSeUsa.visible=true
                        if(modelData==='¿Cómo usar Runik?')abrirAyuda()
                        if(modelData==='Acerca de')xAcercaDe.visible=true
                        if(modelData==='Contacto')xContacto.visible=true
                        if(modelData==='Compartir Runik')compartirRunik()
                        if(modelData==='Términos y condiciones'){
                            xTerminos.modoAceptar=false
                            xTerminos.abierto=true
                        }
                    }
                }
            }
        }
    }
    // Ayuda: descarga la última versión de runik-help y la abre (menú "¿Cómo usar Runik?").
    // No queda guardada como la última app (para "Auto cargar última app").
    property string urlAyuda: 'https://github.com/nextsigner/runik-help'
    property bool abriendoAyuda: false
    function abrirAyuda(){
        app.abriendoAyuda=true
        unikObj.cProject='runik-help'
        unikObj.uUrl=app.urlAyuda
        xDescarga.iniciar('Ayuda de Runik')
        unikObj.downloadGitHubZip(getGitHubZipUrl(app.urlAyuda), 'runik-help_main.zip')
    }
    // Compartir el enlace de descarga de Runik (página de Releases de GitHub).
    // En Android abre el menú "Compartir"; en la PC copia el enlace al portapapeles.
    property string urlReleasesRunik: 'https://github.com/nextsigner/runik/releases'
    function compartirRunik(){
        let texto='Descargá Runik: '+urlReleasesRunik
        if(!AndroidShare.compartirTexto(texto, 'Compartir Runik')){
            clipboard.setText(urlReleasesRunik)
            console.log('Enlace de Runik copiado al portapapeles: '+urlReleasesRunik)
        }
    }
    // Pregunta al presionar Enter en el campo de texto: ¿Cargar o Actualizar?
    // Se elige tocando, con el mouse o con las flechas izquierda/derecha + Enter.
    Rectangle{
        id: xCargarActualizar
        property int opcion: 1   // 0 = Cargar, 1 = Actualizar
        visible: false
        z: 44
        anchors.fill: parent
        color: Qt.rgba(0, 0, 0, 0.8)
        focus: visible
        property bool movida: false      // ya eligió con las flechas o el mouse
        function abrir(){
            movida=false
            sugerir()
            visible=true
            forceActiveFocus()
            app.revisarEscrita()
        }
        // Si ya es la última versión propone Cargar; si no, Actualizar
        function sugerir(){ if(!movida)opcion=app.estadoApp.que==='aldia'?0:1 }
        function marcar(n){
            movida=true
            opcion=n
            forceActiveFocus()
        }
        function cerrar(){
            visible=false
            tiAppId.forceActiveFocus()
        }
        function elegir(n){
            visible=false
            if(n===0){
                btnCargar.clicked()
            }else{
                btnActualizar.run()
            }
        }
        Keys.onLeftPressed: marcar(0)
        Keys.onRightPressed: marcar(1)
        Keys.onReturnPressed: elegir(opcion)
        Keys.onEnterPressed: elegir(opcion)
        MouseArea{
            anchors.fill: parent
            onClicked: xCargarActualizar.cerrar()
        }
        Rectangle{
            width: colPregunta.width+app.fs*3
            height: colPregunta.height+app.fs*2.4
            radius: app.fs*0.5
            color: app.cFondo
            border.width: 2
            border.color: app.cVerde
            anchors.centerIn: parent
            MouseArea{anchors.fill: parent}
            Column{
                id: colPregunta
                spacing: app.fs
                anchors.centerIn: parent
                Text{
                    text: '¿Cargar o Actualizar?'
                    font.pixelSize: app.fs*1.5
                    font.bold: true
                    color: app.cVerde
                    anchors.horizontalCenter: parent.horizontalCenter
                }
                Text{
                    width: Math.min(implicitWidth, app.width-app.fs*6)
                    text: tiAppId.text
                    elide: Text.ElideMiddle
                    font.pixelSize: app.fs*0.9
                    color: '#ffffff'
                    anchors.horizontalCenter: parent.horizontalCenter
                }
                Row{
                    spacing: app.fs
                    anchors.horizontalCenter: parent.horizontalCenter
                    Repeater{
                        model: ['Cargar', 'Actualizar']
                        // Marco blanco alrededor de la opción elegida
                        Rectangle{
                            width: bOpcion.width+app.fs*0.5
                            height: bOpcion.height+app.fs*0.5
                            radius: app.fs*0.45
                            color: 'transparent'
                            border.width: xCargarActualizar.opcion===index?Math.max(2, app.fs*0.15):0
                            border.color: '#ffffff'
                            BotonVerde{
                                id: bOpcion
                                text: modelData
                                width: app.fs*7
                                anchors.centerIn: parent
                                onHoveredChanged: if(hovered){ xCargarActualizar.movida=true; xCargarActualizar.opcion=index }
                                onActiveFocusChanged: if(activeFocus){ xCargarActualizar.movida=true; xCargarActualizar.opcion=index }
                                onClicked: xCargarActualizar.elegir(index)
                            }
                        }
                    }
                }
                Text{
                    visible: text!==''
                    text: app.textoEstado()
                    width: app.width-app.fs*6
                    textFormat: Text.PlainText
                    wrapMode: Text.WordWrap
                    maximumLineCount: app.apaisado?8:16
                    elide: Text.ElideRight
                    horizontalAlignment: app.estadoApp.cambios.length>0?Text.AlignLeft:Text.AlignHCenter
                    font.pixelSize: app.fs*1.2
                    font.bold: true
                    color: '#ffffff'
                    anchors.horizontalCenter: parent.horizontalCenter
                }
                Text{
                    text: 'Cargar: abre la copia descargada.  Actualizar: la baja de nuevo de GitHub.'
                    width: Math.min(implicitWidth, app.width-app.fs*6)
                    wrapMode: Text.WordWrap
                    horizontalAlignment: Text.AlignHCenter
                    font.pixelSize: app.fs*0.75
                    color: app.cVerde
                    opacity: 0.7
                    anchors.horizontalCenter: parent.horizontalCenter
                }
            }
        }
    }
    // Ajustes
    Rectangle{
        id: xAjustes
        visible: false
        z: 30
        color: app.cFondo
        border.width: 2
        border.color: app.cVerde
        radius: app.fs*0.5
        anchors.fill: parent
        anchors.topMargin: app.fs+areaSegura.arriba
        anchors.bottomMargin: app.fs+areaSegura.abajo
        anchors.leftMargin: app.fs+areaSegura.izquierda
        anchors.rightMargin: app.fs+areaSegura.derecha
        MouseArea{anchors.fill: parent}
        Text{
            id: tituloAjustes
            text: 'Ajustes'
            font.pixelSize: app.fs*2
            font.bold: true
            color: app.cVerde
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: parent.top
            anchors.topMargin: app.fs
        }
        Flickable{
            id: flAjustes
            anchors.top: tituloAjustes.bottom
            anchors.topMargin: app.fs
            anchors.bottom: btnCerrarAjustes.top
            anchors.bottomMargin: app.fs
            anchors.left: parent.left
            anchors.leftMargin: app.fs
            anchors.right: parent.right
            anchors.rightMargin: app.fs
            contentWidth: width
            contentHeight: colAjustes.height
            clip: true
            Column{
                id: colAjustes
                width: flAjustes.width
                spacing: app.fs*1.2
                // --- Tamaño de texto
                Rectangle{
                    width: parent.width
                    height: colTexto.height+app.fs*1.6
                    radius: app.fs*0.4
                    color: '#00150a'
                    border.width: 1
                    border.color: Qt.rgba(0, 1, 0.25, 0.45)
                    Column{
                        id: colTexto
                        width: parent.width-app.fs*1.6
                        spacing: app.fs*0.6
                        anchors.centerIn: parent
                        Text{
                            text: 'Tamaño de texto de la GUI'
                            font.pixelSize: app.fs*1.2
                            font.bold: true
                            color: app.cVerde
                        }
                        Text{
                            text: Math.round(apps.escalaTexto*100)+'%'
                            font.pixelSize: app.fs
                            color: '#ffffff'
                        }
                        Slider{
                            id: sliderTexto
                            width: parent.width
                            from: 0.6
                            to: 1.6
                            stepSize: 0.05
                            snapMode: Slider.SnapAlways
                            value: apps.escalaTexto
                            // Se aplica al soltar, para que la pantalla no salte mientras se arrastra
                            onPressedChanged: if(!pressed)apps.escalaTexto=value
                            // Teclado o TalkBack: se aplica enseguida
                            onMoved: if(!pressed)apps.escalaTexto=value
                            Accessible.name: 'Tamaño de texto'
                            background: Rectangle{
                                x: sliderTexto.leftPadding
                                y: sliderTexto.topPadding+sliderTexto.availableHeight*0.5-height*0.5
                                width: sliderTexto.availableWidth
                                height: app.fs*0.35
                                radius: height*0.5
                                color: '#003d12'
                                Rectangle{
                                    width: sliderTexto.visualPosition*parent.width
                                    height: parent.height
                                    radius: parent.radius
                                    color: app.cVerde
                                }
                            }
                            handle: Rectangle{
                                x: sliderTexto.leftPadding+sliderTexto.visualPosition*(sliderTexto.availableWidth-width)
                                y: sliderTexto.topPadding+sliderTexto.availableHeight*0.5-height*0.5
                                width: app.fs*1.4
                                height: width
                                radius: width*0.5
                                color: sliderTexto.pressed?Qt.darker(app.cVerde, 1.3):app.cVerde
                            }
                        }
                        Text{
                            width: parent.width
                            text: 'Vista previa: '+Math.round(sliderTexto.value*100)+'%'
                            font.pixelSize: (app.fs/apps.escalaTexto)*sliderTexto.value
                            color: app.cTexto
                            elide: Text.ElideRight
                        }
                        BotonVerde{
                            text: 'Restablecer (100%)'
                            onClicked: {
                                apps.escalaTexto=1.0
                                sliderTexto.value=1.0
                            }
                        }
                    }
                }
                // --- Modo para no videntes
                Rectangle{
                    width: parent.width
                    height: colNoVidente.height+app.fs*1.6
                    radius: app.fs*0.4
                    color: '#00150a'
                    border.width: 1
                    border.color: Qt.rgba(0, 1, 0.25, 0.45)
                    Column{
                        id: colNoVidente
                        width: parent.width-app.fs*1.6
                        spacing: app.fs*0.6
                        anchors.centerIn: parent
                        Text{
                            text: 'Modo para no videntes'
                            font.pixelSize: app.fs*1.2
                            font.bold: true
                            color: app.cVerde
                        }
                        Text{
                            width: parent.width
                            wrapMode: Text.WordWrap
                            text: 'Runik habla: al pasar un dedo dice lo que hay y se elige con doble toque. Se desactiva desde Más opciones, Ajustes.'
                            font.pixelSize: app.fs
                            color: '#ffffff'
                        }
                        BotonVerde{
                            text: 'Activar'
                            onClicked: {
                                xAjustes.visible=false
                                guiNV.pagina='inicio'
                                apps.noVidente=true
                            }
                        }
                    }
                }
                // --- Caché de apps
                Rectangle{
                    width: parent.width
                    height: colCache.height+app.fs*1.6
                    radius: app.fs*0.4
                    color: '#00150a'
                    border.width: 1
                    border.color: Qt.rgba(0, 1, 0.25, 0.45)
                    Column{
                        id: colCache
                        width: parent.width-app.fs*1.6
                        spacing: app.fs*0.6
                        anchors.centerIn: parent
                        Text{
                            text: 'Caché de la app'
                            font.pixelSize: app.fs*1.2
                            font.bold: true
                            color: app.cVerde
                        }
                        Text{
                            width: parent.width
                            wrapMode: Text.WordWrap
                            text: tiAppId.text.indexOf('https')===0
                                  ?'Borra la carpeta descargada de '+tiAppId.text+'. La próxima vez se descarga de nuevo.'
                                  :'Escribí la url de GitHub de una app en la pantalla principal para poder borrar su caché.'
                            font.pixelSize: app.fs
                            color: '#ffffff'
                        }
                        BotonVerde{
                            text: 'Eliminar caché'
                            enabled: tiAppId.text.indexOf('https')===0
                            onClicked: btnEliminarCache.clicked()
                        }
                    }
                }
            }
        }
        BotonVerde{
            id: btnCerrarAjustes
            text: 'Cerrar'
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
            anchors.bottomMargin: app.fs
            onClicked: xAjustes.visible=false
        }
    }
    // Apps disponibles: las de ejemplos.json y las de apps.json, con títulos
    Rectangle{
        id: xApps
        visible: false
        z: 30
        color: app.cFondo
        border.width: 2
        border.color: app.cVerde
        radius: app.fs*0.5
        anchors.fill: parent
        anchors.topMargin: app.fs+areaSegura.arriba
        anchors.bottomMargin: app.fs+areaSegura.abajo
        anchors.leftMargin: app.fs+areaSegura.izquierda
        anchors.rightMargin: app.fs+areaSegura.derecha
        // Renglones: {titulo} o {nombre, descripcion, url}
        readonly property var renglones: app.renglonesApps()
        function abrir(){
            Qt.inputMethod.hide()
            if(app.uAppsJson.length===0 || app.uEjemplos.length===0)getAppsList()      // no se pudo leer al iniciar
            visible=true
            lvApps.positionViewAtBeginning()
        }
        // Si ya está en el teléfono pregunta ¿Cargar o Actualizar?; si no, la descarga y la abre
        function elegir(url){
            visible=false
            tiAppId.text=url
            app.usarEscrita()
        }
        MouseArea{anchors.fill: parent}
        Text{
            id: tituloApps
            text: 'Apps disponibles'
            font.pixelSize: app.fs*2
            font.bold: true
            color: app.cVerde
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: parent.top
            anchors.topMargin: app.fs
        }
        Text{
            visible: xApps.renglones.length===0
            width: parent.width-app.fs*4
            wrapMode: Text.WordWrap
            horizontalAlignment: Text.AlignHCenter
            text: app.leyendoListas?'Buscando la lista de apps...':'No se pudo leer la lista de apps. Revisá la conexión a internet y volvé a entrar.'
            font.pixelSize: app.fs*1.3
            font.bold: true
            color: '#ffffff'
            anchors.centerIn: parent
        }
        ListView{
            id: lvApps
            spacing: app.fs*0.5
            clip: true
            model: xApps.renglones
            anchors.top: tituloApps.bottom
            anchors.topMargin: app.fs
            anchors.bottom: btnCerrarApps.top
            anchors.bottomMargin: app.fs
            anchors.left: parent.left
            anchors.leftMargin: app.fs
            anchors.right: parent.right
            anchors.rightMargin: app.fs
            delegate: Rectangle{
                id: xItemApp
                activeFocusOnTab: !esTitulo
                Keys.onPressed: (e) => { if(app.esElegir(e))xApps.elegir(modelData.url) }
                required property var modelData
                readonly property bool esTitulo: modelData.titulo!==undefined
                width: lvApps.width
                height: colItemApp.height+app.fs*1.2
                radius: app.fs*0.4
                color: esTitulo?'transparent':(maItemApp.pressed?'#003d12':'#00150a')
                border.width: esTitulo?0:1
                border.color: Qt.rgba(0, 1, 0.25, 0.45)
                Accessible.role: esTitulo?Accessible.Heading:Accessible.Button
                Accessible.name: esTitulo?modelData.titulo:'Abrir '+modelData.nombre+'. '+modelData.descripcion
                Accessible.onPressAction: if(!esTitulo)xApps.elegir(modelData.url)
                MouseArea{
                    id: maItemApp
                    anchors.fill: parent
                    enabled: !xItemApp.esTitulo
                    onClicked: xApps.elegir(xItemApp.modelData.url)
                }
                Rectangle{
                    visible: !xItemApp.esTitulo
                    width: app.fs*0.3
                    height: parent.height-app.fs*1.2
                    radius: width*0.5
                    color: app.cVerde
                    anchors.left: parent.left
                    anchors.leftMargin: app.fs*0.5
                    anchors.verticalCenter: parent.verticalCenter
                }
                Column{
                    id: colItemApp
                    spacing: app.fs*0.15
                    anchors.left: parent.left
                    anchors.leftMargin: xItemApp.esTitulo?0:app.fs*1.4
                    anchors.right: parent.right
                    anchors.rightMargin: app.fs*0.6
                    anchors.verticalCenter: parent.verticalCenter
                    Text{
                        width: parent.width
                        wrapMode: Text.WordWrap
                        text: xItemApp.esTitulo?xItemApp.modelData.titulo:xItemApp.modelData.nombre
                        font.pixelSize: app.fs*(xItemApp.esTitulo?1.5:1.35)
                        font.bold: true
                        color: xItemApp.esTitulo?app.cVerde:'#ffffff'
                    }
                    Text{
                        visible: text!==''
                        width: parent.width
                        wrapMode: Text.WordWrap
                        text: xItemApp.esTitulo?'':xItemApp.modelData.descripcion
                        font.pixelSize: app.fs
                        color: '#9dffb8'
                    }
                }
            }
        }
        BotonVerde{
            id: btnCerrarApps
            text: 'Cerrar'
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
            anchors.bottomMargin: app.fs
            onClicked: xApps.visible=false
        }
    }
    // Historial: tarjetas con el nombre de la app y su dirección. La última usada, primera.
    Rectangle{
        id: xHistorial
        visible: false
        z: 30
        color: app.cFondo
        border.width: 2
        border.color: app.cVerde
        radius: app.fs*0.5
        anchors.fill: parent
        anchors.topMargin: app.fs+areaSegura.arriba
        anchors.bottomMargin: app.fs+areaSegura.abajo
        anchors.leftMargin: app.fs+areaSegura.izquierda
        anchors.rightMargin: app.fs+areaSegura.derecha
        MouseArea{anchors.fill: parent}
        Text{
            id: tituloHistorial
            text: 'Historial'
            font.pixelSize: app.fs*2
            font.bold: true
            color: app.cVerde
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: parent.top
            anchors.topMargin: app.fs
        }
        Text{
            text: lm.count===1?'1 app':lm.count+' apps'
            font.pixelSize: app.fs*0.9
            color: app.cVerde
            opacity: 0.6
            anchors.verticalCenter: tituloHistorial.verticalCenter
            anchors.right: parent.right
            anchors.rightMargin: app.fs
        }
        ListView{
            id: lv
            spacing: app.fs*0.5
            clip: true
            model: lm
            delegate: compLv
            anchors.top: tituloHistorial.bottom
            anchors.topMargin: app.fs
            anchors.bottom: btnCerrarHistorial.top
            anchors.bottomMargin: app.fs
            anchors.left: parent.left
            anchors.leftMargin: app.fs
            anchors.right: parent.right
            anchors.rightMargin: app.fs
            ListModel{
                id: lm
                function addItem(d){
                    return{
                        dato: d
                    }
                }
            }
        }
        BotonVerde{
            id: btnCerrarHistorial
            text: 'Cerrar'
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
            anchors.bottomMargin: app.fs
            onClicked: xHistorial.visible=false
        }
        Component{
            id: compLv
            Rectangle{
                id: xItemLv
                activeFocusOnTab: true
                Keys.onPressed: (e) => { if(app.esElegir(e))xItemLv.elegir() }
                                // Nombre corto: lo último de la url (o el código de la app)
                property string nombre: {
                    let d=(''+dato).trim()
                    if(d.endsWith('/'))d=d.slice(0, -1)
                    if(d.indexOf('/')<0)return 'App '+d
                    return d.substring(d.lastIndexOf('/')+1)
                }
                width: lv.width
                height: app.fs*3.4
                radius: app.fs*0.4
                color: maItem.pressed?'#003d12':'#00150a'
                border.width: 1
                border.color: Qt.rgba(0, 1, 0.25, 0.45)
                Accessible.role: Accessible.Button
                Accessible.name: 'Abrir '+nombre
                Accessible.onPressAction: elegir()
                function elegir(){
                    tiAppId.text=dato
                    xHistorial.visible=false
                }
                MouseArea{
                    id: maItem
                    anchors.fill: parent
                    onClicked: xItemLv.elegir()
                }
                // Barrita verde a la izquierda
                Rectangle{
                    width: app.fs*0.3
                    height: parent.height-app.fs*1.2
                    radius: width*0.5
                    color: app.cVerde
                    anchors.left: parent.left
                    anchors.leftMargin: app.fs*0.5
                    anchors.verticalCenter: parent.verticalCenter
                }
                Column{
                    spacing: app.fs*0.15
                    anchors.left: parent.left
                    anchors.leftMargin: app.fs*1.4
                    anchors.right: btnBorrar.left
                    anchors.rightMargin: app.fs*0.5
                    anchors.verticalCenter: parent.verticalCenter
                    Text{
                        width: parent.width
                        text: xItemLv.nombre
                        font.pixelSize: app.fs*1.25
                        font.bold: true
                        color: app.cVerde
                        elide: Text.ElideRight
                    }
                    Text{
                        width: parent.width
                        text: dato
                        font.pixelSize: app.fs*0.8
                        color: '#9dffb8'
                        opacity: 0.75
                        elide: Text.ElideMiddle
                    }
                }
                // Botón para borrar del historial
                Rectangle{
                    id: btnBorrar
                    activeFocusOnTab: true
                    Keys.onPressed: (e) => { if(app.esElegir(e))delHistorial(dato) }
                                        width: app.fs*2
                    height: width
                    radius: width*0.5
                    color: maBorrar.pressed?Qt.darker(app.cVerde, 1.5):app.cVerde
                    anchors.right: parent.right
                    anchors.rightMargin: app.fs*0.6
                    anchors.verticalCenter: parent.verticalCenter
                    Accessible.role: Accessible.Button
                    Accessible.name: 'Borrar '+xItemLv.nombre+' del historial'
                    Accessible.onPressAction: delHistorial(dato)
                    Text{
                        text: '✕'
                        font.pixelSize: parent.width*0.55
                        font.bold: true
                        color: app.cTextoBoton
                        anchors.centerIn: parent
                    }
                    MouseArea{
                        id: maBorrar
                        anchors.fill: parent
                        anchors.margins: -app.fs*0.4
                        onClicked: delHistorial(dato)
                    }
                }
            }
        }
    }
    PanelInfo{
        id: xAcercaDe
        titulo: 'Acerca de Runik'
        texto: '<b>Runik</b> '+'<br>'
               +app.textoVersiones().replace(/\n/g, '<br>')+'<br>'
               +(app.isRunikStart?app.textoPantalla:'Pantalla: la que trae la APK')+'<br>'
               +'Tu número de usuario: '+usuario.idUsuario.split('').join(' ')+'<br><br>'
               +'Desarrollador: <b>Ricardo Martín Pizarro</b><br><br>'
               +'Runik fue creado con <b>Qt 6.11.0 Open Source</b> del Qt Project.<br><br>'
               +'<b>Licencias</b><br>'
               +'Qt es Copyright (C) The Qt Company Ltd. y otros colaboradores. '
               +'Runik usa Qt bajo la licencia GNU LGPL versión 3: '
               +'<a href="https://www.gnu.org/licenses/lgpl-3.0.html">gnu.org/licenses/lgpl-3.0.html</a>. '
               +'Las bibliotecas de Qt se pueden reemplazar por otras versiones compatibles. '
               +'El código fuente de Qt está disponible en '
               +'<a href="https://download.qt.io">download.qt.io</a> y '
               +'<a href="https://code.qt.io">code.qt.io</a>, y el de Runik en su repositorio.<br><br>'
               +'Qt Quick 3D se usa bajo la licencia GNU GPL versión 3. '
               +'QuaZip se usa bajo la licencia GNU LGPL versión 2.1. '
               +'Las apps de astronomía y astrología usan Swiss Ephemeris, que se descarga aparte (runik-swe-plugin). '
               +'Es Copyright (C) Astrodienst AG y se usa bajo la licencia GNU AGPL versión 3.<br><br>'
               +'Runik no está afiliado a The Qt Company ni al Qt Project. '
               +'Qt es una marca registrada de The Qt Company Ltd.<br><br>'
               +'<b>Repositorio</b><br>'
               +'<a href="https://github.com/nextsigner/runik">github.com/nextsigner/runik</a><br><br>'
               +'<b>Donaciones</b><br>'
               +'PayPal: <a href="https://www.paypal.me/lucentrica">PayPal.me/lucentrica</a><br>'
               +'MercadoPago (alias): Astrologo.mp'
    }
    PanelInfo{
        id: xComoSeUsa
        titulo: '¿Cómo se usa?'
        texto: 'Runik descarga y abre aplicaciones hechas en QML que están publicadas en GitHub.<br><br>'
               +'<b>1. Elegir una app</b><br>'
               +'En el campo de texto de la pantalla principal escribí la dirección de un repositorio de GitHub, '
               +'por ejemplo <i>https://github.com/nextsigner/zoolar</i>, o el código de una app de la lista de Runik. '
               +'También podés tocar <b>Apps disponibles</b> y elegir una de la lista: si no está en el teléfono, se descarga y se abre.<br><br>'
               +'<b>2. Abrirla</b><br>'
               +'• <b>Descargar</b>: aparece si la app todavía no está en el equipo. La baja de GitHub y la abre.<br>'
               +'• <b>Actualizar</b>: descarga la última versión desde GitHub y la abre. Mientras descarga se ve una ventana con el progreso.<br>'
               +'• <b>Cargar</b>: abre la copia que ya está descargada en el teléfono, sin usar internet.<br>'
               +'• <b>Otra ventana</b>: abre la app en otra ventana de Runik, para tener hasta 3 apps a la vez. '
               +'Si el teléfono no las pone una al lado de la otra, usá el botón de apps recientes de Android para dividir la pantalla.<br>'
               +'Si la app ya está en el equipo, debajo de los botones dice si es la última versión y, si no, cuáles son los cambios.<br><br>'
               +'<b>3. Botones de la derecha</b><br>'
               +'• <b>Apagar</b>: cierra esta ventana de Runik. Las otras ventanas siguen abiertas.<br>'
               +'• <b>Historial</b> (el reloj): muestra las apps que usaste, la última primero. Tocá una para elegirla, o la ✕ para borrarla de la lista.<br>'
               +'• <b>Crear ícono</b> (el cuadrado con +): pone un ícono de la app elegida en la pantalla de inicio, para abrirla directo.<br><br>'
               +'<b>4. Menú</b> (las 3 rayitas)<br>'
               +'• <b>Buscar actualizaciones</b>: comprueba si hay una versión nueva de Runik. También con la tecla F5.<br>'
               +'• <b>Ajustes</b>: cambiar el tamaño del texto y borrar la copia descargada (caché) de una app.<br>'
               +'• <b>¿Cómo usar Runik?</b>: abre la ayuda completa (modo básico, modo avanzado y novedades).<br>'
               +'• <b>Acerca de</b>, <b>Contacto</b> y <b>Términos y condiciones</b>.<br><br>'
               +'<b>Con teclado</b><br>'
               +'<b>Tab</b> pasa de un componente al otro y <b>Shift+Tab</b> vuelve. <b>Enter</b> elige. <b>Escape</b> sale del campo de texto, o pregunta si querés cerrar Runik.<br><br>'
               +'<b>5. En la TV</b><br>'
               +'Con el celular espejado en la TV (por ejemplo con Roku y Smart Connect), acostá el teléfono: '
               +'Runik achica los componentes para que entren bien en la pantalla grande.<br><br>'
               +'<b>6. Para programadores</b><br>'
               +'La app tiene que tener un archivo <i>main.qml</i> en la raíz de la rama <i>main</i> del repositorio. '
               +'Si usa módulos propios, van en una carpeta <i>modules</i>. '
               +'Desde el QML están disponibles los objetos <i>unik</i>, <i>instancias</i>, <i>ventana</i>, <i>accesibilidad</i> y <i>plugins</i>. '
               +'Los cálculos astronómicos y astrológicos (Swiss Ephemeris) están en el plugin <i>runik-swe-plugin</i>. '
               +'Más información en <a href="https://github.com/nextsigner/runik">github.com/nextsigner/runik</a>.'
    }
    PanelInfo{
        id: xContacto
        titulo: 'Contacto'
        texto: 'WhatsApp: <a href="https://wa.me/5491138024370">+54 9 11 3802-4370</a><br><br>'
               +'Email: <a href="mailto:nextsigner@gmail.com">nextsigner@gmail.com</a>'
        BotonVerde{
            text: 'WhatsApp'
            onClicked: Qt.openUrlExternally('https://wa.me/5491138024370')
        }
        BotonVerde{
            text: 'Email'
            onClicked: Qt.openUrlExternally('mailto:nextsigner@gmail.com')
        }
    }

    // Términos y condiciones: al primer inicio (aceptar o salir) y desde el menú
    Rectangle{
        id: xTerminos
        property bool modoAceptar: false
        function aceptar(){
            legal.terminosAceptados=true
            legal.fechaTerminos=Qt.formatDateTime(new Date(), 'dd/MM/yyyy hh:mm')
            modoAceptar=false
            abierto=false
            iniciar()
        }
        property bool abierto: false
        visible: abierto && !app.nv
        z: 40
        color: app.cFondo
        border.width: 2
        border.color: app.cVerde
        radius: app.fs*0.5
        anchors.fill: parent
        anchors.topMargin: app.fs+areaSegura.arriba
        anchors.bottomMargin: app.fs+areaSegura.abajo
        anchors.leftMargin: app.fs+areaSegura.izquierda
        anchors.rightMargin: app.fs+areaSegura.derecha
        MouseArea{anchors.fill: parent}
        Text{
            id: tituloTerminos
            text: 'Términos y condiciones'
            font.pixelSize: app.fs*1.8
            font.bold: true
            color: app.cVerde
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: parent.top
            anchors.topMargin: app.fs
        }
        Flickable{
            id: flTerminos
            anchors.top: tituloTerminos.bottom
            anchors.topMargin: app.fs
            anchors.bottom: xPieTerminos.top
            anchors.bottomMargin: app.fs
            anchors.left: parent.left
            anchors.leftMargin: app.fs
            anchors.right: parent.right
            anchors.rightMargin: app.fs
            contentWidth: width
            contentHeight: txtTerminos.contentHeight
            clip: true
            Text{
                id: txtTerminos
                width: flTerminos.width
                text: app.textoTerminos
                textFormat: Text.RichText
                wrapMode: Text.WordWrap
                font.pixelSize: app.fs*1.05
                color: app.cTexto
                linkColor: '#ffffff'
                onLinkActivated: function(link){ Qt.openUrlExternally(link) }
            }
        }
        Column{
            id: xPieTerminos
            spacing: app.fs*0.6
            width: parent.width-app.fs*2
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
            anchors.bottomMargin: app.fs
            Text{
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                font.pixelSize: app.fs
                color: '#ffffff'
                text: xTerminos.modoAceptar
                      ?'Para usar Runik tenés que leer y aceptar estos términos.'
                      :'✓ Ya aceptaste estos términos y condiciones'+(legal.fechaTerminos!==''?' el '+legal.fechaTerminos:'')+'.'
            }
            Row{
                spacing: app.fs
                anchors.horizontalCenter: parent.horizontalCenter
                BotonVerde{
                    text: 'No acepto'
                    visible: xTerminos.modoAceptar
                    onClicked: Qt.quit()
                }
                BotonVerde{
                    text: 'Acepto'
                    visible: xTerminos.modoAceptar
                    onClicked: xTerminos.aceptar()
                }
                BotonVerde{
                    text: 'Cerrar'
                    visible: !xTerminos.modoAceptar
                    onClicked: xTerminos.abierto=false
                }
            }
        }
    }

    // Primer inicio: ¿activar la accesibilidad para personas no videntes?
    // Se usa en modo exploración: tocar o arrastrar un dedo lee lo que hay debajo y
    // el doble toque en un botón lo elige.
    //  - Con TalkBack: lo hace TalkBack con las propiedades Accessible (doble toque = onPressAction).
    //  - Sin TalkBack: el MouseArea dice el nombre con accesibilidad.decir() y el doble toque elige.
    // Un toque simple nunca elige, para no responder sin querer.
    Rectangle{
        id: xNoVidente
        visible: false
        z: 50
        color: 'black'
        anchors.fill: parent
        readonly property bool hayTalkback: typeof accesibilidad!=='undefined' && accesibilidad.talkback
        readonly property string pregunta: '¿Activar la accesibilidad para personas no videntes en Runik?'
        readonly property string ayuda: 'Deslizá un dedo por la pantalla para escuchar las opciones y tocá dos veces sobre Sí o No para elegir.'
        function hablar(t){
            if(typeof accesibilidad==='undefined')return
            if(hayTalkback)accesibilidad.anunciar(t)
            else accesibilidad.decir(t)
        }
        function elegir(noVidente){
            apps.noVidente=noVidente
            legal.preguntaNoVidenteHecha=true
            xNoVidente.visible=false
            if(!noVidente)hablar('Accesibilidad para personas no videntes desactivada.')
            app.continuarInicio()
        }
        onVisibleChanged: if(visible)tNoVidenteAnunciar.restart()
        Timer{
            id: tNoVidenteAnunciar
            interval: 900
            onTriggered: xNoVidente.hablar(xNoVidente.pregunta+' '+xNoVidente.ayuda)
        }
        // Exploración con un dedo sin TalkBack (con TalkBack los toques no llegan acá)
        ToqueNV{
            anchors.fill: parent
            readonly property var lista: [txtNoVidentePregunta, btnNoVidenteSi, btnNoVidenteNo]
            queHay: function(x, y){
                for(let i=0;i<lista.length;i++){
                    if(lista[i].contains(lista[i].mapFromItem(xNoVidente, x, y)))return i
                }
                return -1
            }
            onTocado: (n) => xNoVidente.hablar(lista[n].Accessible.name)
            onElegido: (n) => {
                if(n===1)xNoVidente.elegir(true)
                if(n===2)xNoVidente.elegir(false)
            }
        }
        Column{
            anchors.fill: parent
            anchors.margins: app.fs
            spacing: app.fs
            Text{
                id: txtNoVidentePregunta
                width: parent.width
                text: xNoVidente.pregunta+'\nTocá dos veces para elegir'
                color: 'white'
                font.pixelSize: app.fs*1.8
                font.bold: true
                wrapMode: Text.WordWrap
                horizontalAlignment: Text.AlignHCenter
                Accessible.role: Accessible.StaticText
                Accessible.name: xNoVidente.pregunta+' '+xNoVidente.ayuda
            }
            Rectangle{
                id: btnNoVidenteSi
                activeFocusOnTab: true
                Keys.onPressed: (e) => { if(app.esElegir(e))xNoVidente.elegir(true) }
                onActiveFocusChanged: if(activeFocus)xNoVidente.hablar(Accessible.name)
                                width: parent.width
                height: (parent.height-txtNoVidentePregunta.height-parent.spacing*2)/2
                color: 'black'
                border.width: app.fs*0.2
                border.color: 'white'
                radius: app.fs*0.5
                Accessible.role: Accessible.Button
                Accessible.name: 'Sí, activar la accesibilidad para personas no videntes'
                Accessible.description: 'Tocá dos veces para elegir'
                Accessible.focusable: true
                Accessible.onPressAction: xNoVidente.elegir(true)
                Text{
                    anchors.centerIn: parent
                    text: 'SÍ'
                    color: 'white'
                    font.pixelSize: app.fs*4
                    font.bold: true
                    Accessible.ignored: true
                }
            }
            Rectangle{
                id: btnNoVidenteNo
                activeFocusOnTab: true
                Keys.onPressed: (e) => { if(app.esElegir(e))xNoVidente.elegir(false) }
                onActiveFocusChanged: if(activeFocus)xNoVidente.hablar(Accessible.name)
                                width: parent.width
                height: btnNoVidenteSi.height
                color: 'black'
                border.width: app.fs*0.2
                border.color: 'white'
                radius: app.fs*0.5
                Accessible.role: Accessible.Button
                Accessible.name: 'No, usar Runik sin la accesibilidad para personas no videntes'
                Accessible.description: 'Tocá dos veces para elegir'
                Accessible.focusable: true
                Accessible.onPressAction: xNoVidente.elegir(false)
                Text{
                    anchors.centerIn: parent
                    text: 'NO'
                    color: 'white'
                    font.pixelSize: app.fs*4
                    font.bold: true
                    Accessible.ignored: true
                }
            }
        }
    }

    // Tapa la pantalla de la APK mientras se busca, descarga y abre la de runik-start
    Rectangle{
        id: xInicio
        visible: app.eligiendoGui || app.bajandoGui || app.delegado
        z: 70
        color: 'black'
        anchors.fill: parent
        MouseArea{anchors.fill: parent}
        Column{
            anchors.centerIn: parent
            width: parent.width-app.fs*2
            spacing: app.fs*2
            Image{
                source: app.isRunikStart?'':'qrc:/logo.png'
                width: app.fs*8
                height: width
                fillMode: Image.PreserveAspectFit
                anchors.horizontalCenter: parent.horizontalCenter
                Accessible.ignored: true
            }
            Text{
                width: parent.width
                text: !app.bajandoGui?'Iniciando Runik'
                      :'Actualizando Runik'+(xDescarga.total>0 && !xDescarga.descomprimiendo?'\n'+Math.floor(xDescarga.recibido*100/xDescarga.total)+' %':'')
                color: 'white'
                font.pixelSize: app.fs*2.4
                font.bold: true
                wrapMode: Text.WordWrap
                horizontalAlignment: Text.AlignHCenter
                Accessible.role: Accessible.StaticText
                Accessible.name: text
            }
        }
    }

    // "Auto cargar última app": avisa 3 segundos antes, con un botón para cancelar por esta vez
    // (en guiNV es la vista "autoabrir")
    Rectangle{
        id: xAutoAbrir
        property bool abierto: false
        property int faltan: 3
        property string nombre: ''
        visible: abierto && !app.nv
        z: 43
        color: 'black'
        anchors.fill: parent
        function empezar(){
            nombre=guiNV.nombreDe(guiNV.ultima())
            if(nombre==='')return
            Qt.inputMethod.hide()
            faltan=3
            abierto=true
            btnCancelarAuto.forceActiveFocus()
        }
        function cancelar(){
            abierto=false
        }
        Timer{
            interval: 1000
            repeat: true
            running: xAutoAbrir.visible && app.visible
            onTriggered: {
                // Mientras tanto se abrió un ícono o un enlace
                if(app.qmlAbierto || xDescarga.enCurso){
                    xAutoAbrir.cancelar()
                    return
                }
                xAutoAbrir.faltan--
                if(xAutoAbrir.faltan>0)return
                xAutoAbrir.abierto=false
                btnActualizar.run()
            }
        }
        MouseArea{anchors.fill: parent}
        Column{
            anchors.centerIn: parent
            width: parent.width-app.fs*2-areaSegura.izquierda-areaSegura.derecha
            spacing: app.fs
            Text{
                width: parent.width
                text: 'Se abre '+xAutoAbrir.nombre+' en'
                color: 'white'
                font.pixelSize: app.fs*2.4
                font.bold: true
                wrapMode: Text.WordWrap
                horizontalAlignment: Text.AlignHCenter
            }
            Text{
                width: parent.width
                text: xAutoAbrir.faltan
                color: 'white'
                font.pixelSize: app.fs*8
                font.bold: true
                horizontalAlignment: Text.AlignHCenter
            }
            Rectangle{
                id: btnCancelarAuto
                activeFocusOnTab: true
                width: parent.width
                height: app.fs*6
                color: maCancelarAuto.pressed?'#303030':'black'
                border.width: app.fs*0.25
                border.color: 'white'
                radius: app.fs*0.5
                Keys.onReturnPressed: xAutoAbrir.cancelar()
                Keys.onEnterPressed: xAutoAbrir.cancelar()
                Accessible.role: Accessible.Button
                Accessible.name: 'Cancelar, no abrir '+xAutoAbrir.nombre
                Accessible.focusable: true
                Accessible.onPressAction: xAutoAbrir.cancelar()
                Text{
                    anchors.centerIn: parent
                    text: 'CANCELAR'
                    color: 'white'
                    font.pixelSize: app.fs*3
                    font.bold: true
                    Accessible.ignored: true
                }
                MouseArea{
                    id: maCancelarAuto
                    anchors.fill: parent
                    onClicked: xAutoAbrir.cancelar()
                }
            }
        }
    }

    // Usuario nuevo: ¿cómo te llamás? (en guiNV es la vista "usuario"). Ver INSTRUCCIONES.md
    // Arriba de todo, para que el teclado no lo tape
    Rectangle{
        id: xNombreUsuario
        visible: app.pidiendoNombre && !app.nv
        z: 43
        color: 'black'
        anchors.fill: parent
        property bool vacio: false
        function guardar(){
            Qt.inputMethod.commit()
            vacio=!app.terminarNombre(tiNombre.text, true)
        }
        MouseArea{anchors.fill: parent}
        Column{
            anchors.top: parent.top
            anchors.topMargin: app.fs+areaSegura.arriba
            anchors.horizontalCenter: parent.horizontalCenter
            width: parent.width-app.fs*2-areaSegura.izquierda-areaSegura.derecha
            spacing: app.fs
            Text{
                width: parent.width
                text: '¿Cómo te llamás?'
                color: 'white'
                font.pixelSize: app.fs*2.4
                font.bold: true
                wrapMode: Text.WordWrap
            }
            Rectangle{
                width: parent.width
                height: tiNombre.implicitHeight+app.fs*1.4
                color: 'black'
                border.width: app.fs*0.2
                border.color: 'white'
                radius: app.fs*0.5
                TextInput{
                    id: tiNombre
                    activeFocusOnTab: true
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.margins: app.fs*0.7
                    anchors.verticalCenter: parent.verticalCenter
                    maximumLength: 20
                    clip: true
                    color: 'white'
                    font.pixelSize: app.fs*2.2
                    font.bold: true
                    inputMethodHints: Qt.ImhNoPredictiveText
                    Accessible.role: Accessible.EditableText
                    Accessible.name: 'Tu nombre'
                    onTextEdited: xNombreUsuario.vacio=false
                    onAccepted: xNombreUsuario.guardar()
                }
            }
            Text{
                visible: xNombreUsuario.vacio
                text: 'Escribí un nombre antes de guardar'
                color: '#ff6b6b'
                font.pixelSize: app.fs*1.4
                font.bold: true
            }
            Repeater{
                model: ['GUARDAR', 'Ahora no']
                Rectangle{
                    id: btnNombre
                    activeFocusOnTab: true
                    Keys.onPressed: (e) => { if(app.esElegir(e))btnNombre.elegir() }
                                        function elegir(){
                        if(index===0)xNombreUsuario.guardar()
                        else app.terminarNombre('', false)
                    }
                    width: parent.width
                    height: app.fs*(index===0?4:3)
                    color: maNombre.pressed?'#303030':'black'
                    border.width: app.fs*(index===0?0.2:0.1)
                    border.color: 'white'
                    radius: app.fs*0.5
                    Accessible.role: Accessible.Button
                    Accessible.name: modelData
                    Accessible.onPressAction: btnNombre.elegir()
                    Text{
                        anchors.centerIn: parent
                        text: modelData
                        color: 'white'
                        font.pixelSize: app.fs*(index===0?2:1.5)
                        font.bold: true
                        Accessible.ignored: true
                    }
                    MouseArea{
                        id: maNombre
                        anchors.fill: parent
                        onClicked: btnNombre.elegir()
                    }
                }
            }
            Text{
                width: parent.width
                text: app.textoPedirNombre+'\n\nTu número de usuario: '+usuario.idUsuario
                color: 'white'
                font.pixelSize: app.fs*1.4
                font.bold: true
                wrapMode: Text.WordWrap
            }
        }
    }

    // Versión nueva de Runik: pregunta, descarga e instalación (ver ACTUALIZAR.md).
    // Se abre al iniciar (una vez por día), o con F5 o desde el menú, que consultan en el momento: buscar().
    //  - Videntes y TalkBack: un toque elige (el doble toque de TalkBack llega como onPressAction).
    //  - No videntes sin TalkBack: al pasar el dedo dice lo que hay y el doble toque elige.
    Rectangle{
        id: xVersion
        visible: false
        z: 55
        color: 'black'
        anchors.fill: parent
        readonly property string estado: app.hayActualizador?actualizador.estado:''
        readonly property string nueva: app.versionNueva
        readonly property int porc: app.hayActualizador && actualizador.total>0?Math.floor(actualizador.recibido*100/actualizador.total):0
        readonly property bool hayTalkback: typeof accesibilidad!=='undefined' && accesibilidad.talkback
        readonly property bool explorar: apps.noVidente && !hayTalkback
        // Lo pedido con F5 o desde el menú: 'buscando', 'aldia', 'falla' o 'no' (esta ventana no puede). '' = hay una nueva
        property string consulta: ''
        // Los Settings de actualizador.cpp. Sin "dia", vuelve a consultar aunque ya lo haya hecho hoy
        Settings{ id: cfgActualizador; category: 'actualizador' }
        function buscar(){
            if(visible)return
            if(xAutoAbrir.abierto)xAutoAbrir.cancelar()
            app.buscarPublicada()
            // Una descarga ya empezada, o lista para instalar
            if(estado!==''){
                visible=true
                return
            }
            consulta=app.hayActualizador && Qt.platform.os==='android'?'buscando':'no'
            visible=true
            if(consulta==='no')return
            cfgActualizador.setValue('dia', '')
            cfgActualizador.sync()
            tTopeBusqueda.restart()
            actualizador.revisarDelDia()
        }
        // "dia" queda puesto solo si GitHub contestó bien
        function terminarBusqueda(){
            tTopeBusqueda.stop()
            cfgActualizador.sync()
            if(app.versionNueva!=='')consulta=''
            else consulta=(''+cfgActualizador.value('dia', ''))!==''?'aldia':'falla'
        }
        Timer{ id: tTopeBusqueda; interval: 12000; onTriggered: if(xVersion.consulta==='buscando')xVersion.terminarBusqueda() }
        onConsultaChanged: if(visible)tDecirVersion.restart()
        readonly property string titulo: {
            if(estado===''){
                if(consulta==='buscando')return 'Buscando una versión nueva de Runik…'
                if(consulta==='aldia')return (app.apkAtrasada?'Hay una APK de Runik más nueva, pero esta no la pudo encontrar sola. Descargala desde la página.':'La APK de Runik está actualizada.')+'\n'+app.textoVersiones()
                if(consulta==='falla')return 'No se pudo comprobar si hay una APK nueva. Revisá la conexión a internet.\n'+app.textoVersiones()
                if(consulta==='no')return app.nInstancia>1?'Esta es otra ventana de Runik. Las actualizaciones se buscan desde la ventana principal.':'Esta versión de Runik no puede buscar actualizaciones sola. La última está en la página de descargas.\n'+app.textoVersiones()
            }
            if(estado==='descargando')return 'Descargando Runik '+nueva
            if(estado==='instalar')return 'Runik '+nueva+' ya está descargado. Tocá Instalar en el cartel de Android. Si te pide permiso para instalar aplicaciones, activalo para Runik, volvé acá y elegí Instalar. Al terminar, abrí Runik de nuevo.'
            if(estado==='error')return 'No se pudo actualizar Runik. '+actualizador.error
            return 'Hay una APK nueva de Runik: '+nueva+'. Tenés instalada la '+app.apkInstalada+'. ¿Querés actualizar?'
        }
        readonly property var opciones: {
            if(estado===''){
                if(consulta==='buscando')return ['Cancelar']
                if(consulta==='aldia')return app.apkAtrasada?['Página de descargas', 'Cerrar']:['Listo']
                if(consulta==='falla')return ['Probar de nuevo', 'Cerrar']
                if(consulta==='no')return ['Página de descargas', 'Cerrar']
            }
            if(estado==='descargando')return ['Cancelar']
            if(estado==='instalar')return ['Instalar', 'Seguir sin actualizar']
            if(estado==='error')return ['Reintentar', 'Seguir sin actualizar']
            return ['Actualizar ahora', 'Ahora no', 'No volver a avisar']
        }
        readonly property string opcionAtras: estado==='' && consulta!==''?opciones[opciones.length-1]:estado==='descargando'?'Cancelar':(estado===''?'Ahora no':'Seguir sin actualizar')
        function hablar(t){
            if(typeof accesibilidad==='undefined')return
            if(hayTalkback)accesibilidad.anunciar(t)
            else if(apps.noVidente)accesibilidad.decir(t)
        }
        function abrirDesdeMenu(){
            visible=true
        }
        function cerrar(){
            visible=false
            app.seguirInicio()
        }
        function elegir(o){
            if(estado==='' && consulta!==''){
                tTopeBusqueda.stop()
                visible=false
                consulta=''
                app.seguirInicio()     // si F5 llegó mientras Runik arrancaba
                if(o==='Página de descargas')Qt.openUrlExternally(app.urlReleasesRunik+'/latest')
                if(o==='Probar de nuevo')buscar()
                return
            }
            if(o==='Actualizar ahora' || o==='Reintentar' || o==='Instalar'){
                actualizador.actualizar()
                return
            }
            if(o==='No volver a avisar')actualizador.noAvisarMas()
            actualizador.cancelar()
            // Al cancelar la descarga vuelve a la pregunta
            if(o!=='Cancelar')cerrar()
        }
        function decirTodo(){
            let ayuda=hayTalkback?'':' Deslizá un dedo para escuchar las opciones y tocá dos veces para elegir.'
            hablar(titulo+' '+(estado==='descargando' || consulta==='buscando'?'':'Opciones: '+opciones.join(', ')+'.'+ayuda))
        }
        onVisibleChanged: if(visible)tDecirVersion.restart()
        onEstadoChanged: {
            // La pantalla no se apaga mientras descarga
            if(typeof dispositivo!=='undefined')dispositivo.pantallaEncendida=(estado==='descargando')
            if(visible)tDecirVersion.restart()
        }
        readonly property int cuarto: Math.floor(porc/25)
        onCuartoChanged: if(visible && estado==='descargando' && cuarto>0 && cuarto<4)hablar((cuarto*25)+' por ciento')
        Timer{
            id: tDecirVersion
            interval: 700
            onTriggered: xVersion.decirTodo()
        }
        MouseArea{anchors.fill: parent}   // no deja tocar lo que está detrás
        Column{
            id: colVersion
            anchors.fill: parent
            anchors.topMargin: app.fs+areaSegura.arriba
            anchors.bottomMargin: app.fs+areaSegura.abajo
            anchors.leftMargin: app.fs+areaSegura.izquierda
            anchors.rightMargin: app.fs+areaSegura.derecha
            spacing: app.fs
            Text{
                id: txtVersion
                width: parent.width
                height: parent.height*0.4
                text: xVersion.titulo+(xVersion.estado==='descargando'?'\n'+xVersion.porc+' %':'')
                color: 'white'
                font.pixelSize: app.fs*2
                fontSizeMode: Text.Fit
                minimumPixelSize: 10
                font.bold: true
                wrapMode: Text.WordWrap
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                Accessible.role: Accessible.StaticText
                Accessible.name: text
            }
            Repeater{
                id: repVersion
                model: xVersion.opciones
                Rectangle{
                    property string nombre: modelData
                    activeFocusOnTab: true
                    Keys.onPressed: (e) => { if(app.esElegir(e))xVersion.elegir(nombre) }
                    onActiveFocusChanged: if(activeFocus && xVersion.explorar)xVersion.hablar(nombre)
                    width: colVersion.width
                    height: (colVersion.height*0.6-colVersion.spacing*repVersion.count)/Math.max(2, repVersion.count)
                    color: 'black'
                    border.width: app.fs*0.2
                    border.color: 'white'
                    radius: app.fs*0.5
                    Accessible.role: Accessible.Button
                    Accessible.name: nombre
                    Accessible.focusable: true
                    Accessible.onPressAction: xVersion.elegir(nombre)
                    MouseArea{
                        anchors.fill: parent
                        enabled: !xVersion.explorar
                        onClicked: xVersion.elegir(parent.nombre)
                    }
                    Text{
                        anchors.fill: parent
                        anchors.margins: app.fs*0.5
                        text: nombre
                        color: 'white'
                        font.pixelSize: app.fs*2.4
                        fontSizeMode: Text.Fit
                        minimumPixelSize: 10
                        font.bold: true
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        Accessible.ignored: true
                    }
                }
            }
        }
        // Exploración con un dedo, sin TalkBack: 0 es el texto y después las opciones
        ToqueNV{
            anchors.fill: parent
            enabled: xVersion.explorar
            visible: enabled
            queHay: function(x, y){
                if(txtVersion.contains(txtVersion.mapFromItem(xVersion, x, y)))return 0
                for(let i=0;i<repVersion.count;i++){
                    let b=repVersion.itemAt(i)
                    if(b && b.contains(b.mapFromItem(xVersion, x, y)))return i+1
                }
                return -1
            }
            onTocado: (n) => xVersion.hablar(n===0?txtVersion.text:xVersion.opciones[n-1])
            onElegido: (n) => { if(n>0)xVersion.elegir(xVersion.opciones[n-1]) }
        }
    }

    // ================== GUI PARA NO VIDENTES (apps.noVidente) ==================
    // Reemplaza a todas las pantallas comunes. Una sola forma de usarla en todos lados:
    //  - arriba, el título o el texto; abajo, hasta 7 opciones de lado a lado, "Volver" siempre última
    //  - al pasar un dedo dice lo que hay debajo; doble toque (1,2 s) lo elige
    //  - con TalkBack, Runik le pasa el dedo (accesibilidad.exploracionPropia): se usa igual
    //  - teclado: flechas, Enter y Esc (Atrás)
    Rectangle{
        id: guiNV
        readonly property bool activa: app.nv && !xVersion.visible
        visible: activa
        z: 61
        color: 'black'
        anchors.fill: parent
        focus: activa
        property string pagina: 'inicio'
        property int hoja: 0              // si las opciones no entran en una pantalla
        property int parte: 0             // en los textos largos
        property int marcada: -1          // lo último que se dijo: 0 el texto, 1 en adelante las opciones
        property string url: ''           // la app elegida
        property string origen: 'apps'    // desde dónde se eligió
        property string grupo: ''         // el grupo de apps abierto (ej. "Demos de plugins")
        property string tituloTexto: ''
        property var partesTexto: []
        property bool dedoPedido: false
        property bool yaExplico: false
        property bool atrasUnaVez: false
        readonly property bool hayTalkback: typeof accesibilidad!=='undefined' && accesibilidad.talkback

        // Qué se muestra: primero lo que pide respuesta, si no la página elegida
        readonly property string vista: {
            if(app.eligiendoGui || app.revisandoVersion || app.revisandoUsuario)return 'espera'
            if(xDescarga.abierto)return 'descarga'
            if(xElegirPantalla.abierto)return 'pantallas'
            if(xFalloDescarga.abierto)return 'fallo'
            if(xTerminos.abierto)return 'terminos'
            if(tMkIcon.running)return 'icono'
            if(xLog.abierto)return 'mensaje'
            if(app.pidiendoNombre)return 'usuario'
            return pagina
        }
        onVistaChanged: {
            hoja=0
            parte=0
            marcada=-1
            if(activa)tDecirNV.restart()
        }
        onActivaChanged: {
            pedirDedo()
            marcada=-1
            if(activa){
                forceActiveFocus()
                tDecirNV.restart()
            }
        }
        Component.onCompleted: {
            pedirDedo()
            if(activa)tDecirNV.restart()
        }
        function pedirDedo(){
            if(typeof accesibilidad==='undefined' || typeof accesibilidad.exploracionPropia==='undefined')return
            // Solo se toca si cambia lo que pide esta ventana: la app que se abrió pudo pedirla para ella
            let pedir=activa && app.visible && !app.qmlAbierto
            if(pedir===dedoPedido)return
            dedoPedido=pedir
            accesibilidad.exploracionPropia=pedir
        }
        function hablar(t){
            if(typeof accesibilidad==='undefined' || !app.visible || app.qmlAbierto || t==='')return
            if(hayTalkback)accesibilidad.anunciar(t)
            else accesibilidad.decir(t)
        }

        // ---------- Datos ----------
        function nombreDe(u){
            u=limpiar(u)
            let todas=app.uAppsJson.concat(app.uEjemplos)
            for(let i=0;i<todas.length;i++){
                if(todas[i].url.toLowerCase()===u.toLowerCase())return todas[i].nombre
            }
            return u.substring(u.lastIndexOf('/')+1).replace(/[-_]/g, ' ')
        }
        function limpiar(u){
            u=app.sinEspacios(u)
            while(u.endsWith('/'))u=u.slice(0, -1)
            return u
        }
        // Dirección de GitHub a partir de una dirección o un código; '' si no sirve
        function aUrl(t){
            t=limpiar(t)
            if(getGitHubZipUrl(t)!=='')return t
            return t===''?'':urlDeCodigo(t)
        }
        function ultima(){
            let u=''+apps.uIdApp
            if(u.indexOf('runik-start')>=0 || u.indexOf('runik-help')>=0)return ''
            return aUrl(u)
        }
        function historial(){
            let archivo=unikObj.getPath(4)+'/historial.txt'
            if(!unikObj.fileExist(archivo))return []
            let r=[]
            let lineas=unikObj.getFile(archivo).split('\n')
            for(let i=lineas.length-1;i>=0;i--){      // lo más reciente primero
                let u=aUrl(lineas[i])
                if(u!=='' && u.indexOf('runik-start')<0 && r.indexOf(u)<0)r.push(u)
            }
            return r
        }
        function carpetaDe(u){
            u=limpiar(u)
            return app.carpetaRunik()+'/'+u.substring(u.lastIndexOf('/')+1)+'-main'
        }
        function partesDe(html){
            return html.split('<br><br>').map(function(x){
                return x.replace(/<br>/g, ' ').replace(/<[^>]*>/g, '').replace(/&nbsp;/g, ' ').trim()
            }).filter(function(x){ return x!=='' })
        }

        // ---------- Acciones ----------
        function ir(p){
            atrasUnaVez=false
            if(p===pagina)decirTodo()
            else pagina=p
        }
        function elegirApp(u, desde){
            url=u
            origen=desde
            tiAppId.text=limpiar(u)      // así se revisa si hay una versión nueva
            ir('app')
        }
        function abrirActualizando(u){
            tiAppId.text=limpiar(u)
            pagina='inicio'
            btnActualizar.run()
        }
        function abrirCopia(u){
            tiAppId.text=limpiar(u)
            unikObj.cProject=tiAppId.text.substring(tiAppId.text.lastIndexOf('/')+1)
            apps.uIdApp=tiAppId.text
            hablar('Abriendo '+nombreDe(u))
            if(app.cargarCarpetaApp(carpetaDe(u)))setHistorial(tiAppId.text)
            else hablar('No se pudo abrir')
        }
        function abrirTexto(titulo, html){
            tituloTexto=titulo
            partesTexto=partesDe(html)
            parte=0
            ir('texto')
        }
        function mostrarPartes(n, total){
            let i=parte+n
            if(i<0 || i>=total){
                hablar(n>0?'Es la última parte':'Es la primera parte')
                return
            }
            parte=i
            hablar(contenido.texto)
        }
        function aceptarNombre(){
            Qt.inputMethod.commit()
            if(!app.terminarNombre(entradaNV.text, true))hablar('Escribí un nombre antes de guardar')
        }
        function aceptarEntrada(){
            if(vista==='usuario')aceptarNombre()
            else aceptarEscrito(entradaNV.text, 'escrito')
        }
        function aceptarEscrito(t, deDonde){
            let u=aUrl(t)
            if(u===''){
                hablar(t.trim()===''?'No hay nada '+deDonde:'Lo '+deDonde+' no es una dirección de GitHub ni un código de Runik: '+t.trim().substring(0, 80))
                return
            }
            Qt.inputMethod.hide()
            forceActiveFocus()
            elegirApp(u, 'direccion')
        }
        // "Abrir la última aplicación al iniciar": da unos segundos para quedarse en Runik
        function ofrecerUltima(){
            autoFrenado=false
            if(vista==='inicio' && ultima()!=='')ir('autoabrir')
        }
        // Tocar la pantalla en cualquier lado, o una tecla, frena la cuenta
        property bool autoFrenado: false
        function frenarAuto(){ if(vista==='autoabrir')autoFrenado=true }
        Timer{
            id: tAutoAbrir
            interval: 6500          // lo que tarda la voz en decir el aviso, más 3 segundos
            running: guiNV.vista==='autoabrir' && !guiNV.autoFrenado && guiNV.activa && app.visible
            onTriggered: guiNV.abrirActualizando(guiNV.ultima())
        }
        function atras(){
            if(vista==='espera' || vista==='descarga' || vista==='icono'){
                hablar(contenido.texto)
                return
            }
            if(vista==='inicio' && !atrasUnaVez){
                atrasUnaVez=true
                tAtrasNV.restart()
                hablar('Para cerrar Runik, hacé Atrás otra vez')
                return
            }
            let f=contenido.volver
            if(f)f()
        }
        Timer{ id: tAtrasNV; interval: 3000; onTriggered: guiNV.atrasUnaVez=false }

        // ---------- Pantallas: {texto, opciones: [{t: lo que se ve y se dice, f: qué hace}], volver, tVolver} ----------
        readonly property var contenido: armar()
        function armar(){
            let o=[]
            let mas=function(t, f){ o.push({t: t, f: f}) }
            let a=function(p){ return function(){ ir(p) } }
            if(vista==='espera')return {texto: 'Iniciando Runik. Un momento.', opciones: o}
            if(vista==='descarga'){
                let p=xDescarga.total>0?Math.floor(xDescarga.recibido*100/xDescarga.total)+' por ciento':''
                return {texto: (xDescarga.descomprimiendo?'Preparando ':(xDescarga.actualiza?'Actualizando ':'Descargando '))+xDescarga.appId+'. '+(p===''?'Un momento.':p), opciones: o}
            }
            if(vista==='icono')return {texto: 'Creando el ícono. Un momento.', opciones: o}
            if(vista==='pantallas'){
                for(let i=0;i<xElegirPantalla.lista.length;i++){
                    let d=xElegirPantalla.lista[i]
                    mas(xElegirPantalla.nombre(d, i), function(){
                        xElegirPantalla.abierto=false
                        app.abrirEnPantalla(xElegirPantalla.param, d.id)
                    })
                }
                return {texto: '¿En qué pantalla abrir la aplicación?', opciones: o, tVolver: 'Cancelar', volver: function(){ xElegirPantalla.abierto=false }}
            }
            if(vista==='fallo'){
                if(xFalloDescarga.hayAnterior)mas('Abrir la versión anterior', function(){
                    xFalloDescarga.abierto=false
                    if(!app.cargarCarpetaApp(xFalloDescarga.carpeta))hablar('No se pudo abrir la versión anterior')
                })
                return {texto: 'Falló la descarga de '+xFalloDescarga.appId+'. Revisá la conexión a internet.'
                               +(xFalloDescarga.hayAnterior?' Hay una versión anterior en el teléfono.':''),
                        opciones: o, volver: function(){ xFalloDescarga.abierto=false; app.abriendoAyuda=false }}
            }
            if(vista==='mensaje')return {texto: log.text.trim(), opciones: o, tVolver: 'Cerrar el mensaje', volver: function(){ xLog.abierto=false }}
            if(vista==='terminos' || vista==='texto'){
                let t=vista==='terminos'
                let partes=t?partesDe(app.textoTerminos).slice(1):partesTexto
                mas('Siguiente parte', function(){ mostrarPartes(1, partes.length) })
                mas('Parte anterior', function(){ mostrarPartes(-1, partes.length) })
                let aceptar=t && xTerminos.modoAceptar
                if(aceptar)mas('Acepto los términos', function(){ xTerminos.aceptar() })
                return {texto: (parte===0?(t?'Términos y condiciones de uso de Runik. '+(aceptar?'Para usar Runik tenés que aceptarlos. ':''):tituloTexto+'. '):'')
                               +'Parte '+(parte+1)+' de '+partes.length+'. '+(partes[parte]||''),
                        largo: true, opciones: o,
                        tVolver: aceptar?'No acepto, cerrar Runik':'Volver',
                        volver: function(){ if(aceptar)Qt.quit(); else if(t)xTerminos.abierto=false; else ir('mas') }}
            }
            if(vista==='usuario'){
                mas('Guardar mi nombre', function(){ aceptarNombre() })
                mas('Escuchar lo que escribí', function(){ Qt.inputMethod.commit(); hablar(entradaNV.text.trim()===''?'No escribiste nada':'Dice: '+entradaNV.text) })
                mas('Borrar y escribir de nuevo', function(){ entradaNV.text=''; entradaNV.escribir() })
                return {texto: '¿Cómo te llamás? '+app.textoPedirNombre+' Para terminar, Enter.', largo: true,
                        opciones: o, tVolver: 'Ahora no', volver: function(){ app.terminarNombre('', false) }}
            }
            if(vista==='autoabrir'){
                let u=ultima()
                mas('Abrir ahora', function(){ abrirActualizando(u) })
                return {texto: autoFrenado?'Apertura automática frenada. ¿Abrir '+nombreDe(u)+'?'
                                          :'Se abre '+nombreDe(u)+'. Para cancelar, tocá la pantalla.',
                        opciones: o, tVolver: 'Cancelar y quedarme en Runik', volver: a('inicio')}
            }
            if(vista==='apps'){
                app.uAppsJson.forEach(function(x){ mas(x.nombre, function(){ elegirApp(x.url, 'apps') }) })
                app.gruposDeEjemplos().forEach(function(g){ mas(g, function(){ grupo=g; ir('grupo') }) })
                return {texto: 'Aplicaciones', opciones: o, volver: a('inicio')}
            }
            if(vista==='grupo'){
                app.ejemplosDeGrupo(grupo).forEach(function(x){ mas(x.nombre, function(){ elegirApp(x.url, 'grupo') }) })
                return {texto: grupo, opciones: o, volver: a('apps')}
            }
            if(vista==='historial'){
                let h=historial()
                h.forEach(function(u){ mas(nombreDe(u), function(){ elegirApp(u, 'historial') }) })
                return {texto: h.length>0?'Historial: las aplicaciones que usaste':'El historial está vacío', opciones: o, volver: a('inicio')}
            }
            if(vista==='app'){
                let copia=unikObj.fileExist(carpetaDe(url)+'/main.qml')
                let u=url
                mas(copia?'Actualizar y abrir':'Descargar y abrir', function(){ abrirActualizando(u) })
                if(copia){
                    mas('Abrir sin actualizar, no usa internet', function(){ abrirCopia(u) })
                    if(app.hayInstancias && instancias.disponible)mas('Abrir en otra ventana', function(){ app.abrirOtraVentana('folder='+carpetaDe(u)) })
                    mas('Crear un ícono en la pantalla de inicio', function(){ tiAppId.text=limpiar(u); btnCrearIcono.clicked() })
                    mas('Borrar la copia del teléfono', a('borrar'))
                }
                if(origen==='historial')mas('Quitar del historial', function(){ quitarDelHistorial(u) })
                let estado=app.estadoApp.que==='nueva' || app.estadoApp.que==='aldia'?'. '+app.textoEstado():''
                return {texto: nombreDe(u)+estado, opciones: o, volver: a(origen)}
            }
            if(vista==='borrar'){
                let u=url
                mas('Sí, borrar', function(){
                    let ok=unikObj.deleteFolder(carpetaDe(u))
                    app.revDisco++
                    pagina='inicio'
                    tAvisoNV.decirDespues(ok?'Copia borrada.':'No se pudo borrar.')
                })
                return {texto: '¿Borrar la copia de '+nombreDe(u)+'? También se borra lo que la aplicación haya guardado en su carpeta.', opciones: o, tVolver: 'No, volver', volver: a('app')}
            }
            if(vista==='direccion'){
                mas('Pegar lo que copiaste', function(){ aceptarEscrito(''+clipboard.getText(), 'copiado') })
                mas('Escribir con el teclado', function(){ ir('escribir') })
                return {texto: 'Abrir otra aplicación, con su dirección de GitHub o su código', opciones: o, volver: a('inicio')}
            }
            if(vista==='escribir'){
                mas('Aceptar lo escrito', function(){ aceptarEscrito(entradaNV.text, 'escrito') })
                mas('Borrar y escribir de nuevo', function(){ entradaNV.text=''; entradaNV.escribir() })
                return {texto: 'Escribí la dirección o el código. Para terminar, Enter.', opciones: o, volver: a('direccion')}
            }
            if(vista==='mas'){
                mas('Ayuda de Runik', function(){ abrirAyuda() })
                mas('Buscar actualizaciones de Runik', function(){ xVersion.buscar() })
                mas('Ajustes', a('ajustes'))
                mas('Compartir Runik', function(){ compartirRunik() })
                mas('Contacto', a('contacto'))
                mas('Términos y condiciones', function(){ xTerminos.modoAceptar=false; xTerminos.abierto=true })
                mas('Acerca de Runik', function(){ abrirTexto('Acerca de Runik', xAcercaDe.texto) })
                return {texto: 'Más opciones', opciones: o, volver: a('inicio')}
            }
            if(vista==='ajustes'){
                mas('Abrir la última aplicación al iniciar: '+(apps.autoLoad?'sí':'no'), function(){
                    apps.autoLoad=!apps.autoLoad
                    hablar(apps.autoLoad?'Sí. Al iniciar se abre la última aplicación':'No. Al iniciar queda la pantalla de Runik')
                })
                mas('Ajustes de accesibilidad de Android', function(){ accesibilidad.abrirAjustes() })
                mas('Desactivar el modo para no videntes', a('desactivar'))
                return {texto: 'Ajustes', opciones: o, volver: a('mas')}
            }
            if(vista==='desactivar'){
                mas('Sí, desactivar', function(){
                    hablar('Modo para no videntes desactivado')
                    pagina='inicio'
                    apps.noVidente=false
                })
                return {texto: '¿Desactivar el modo para no videntes? Runik deja de hablar y cambia la pantalla.', opciones: o, tVolver: 'No, volver', volver: a('ajustes')}
            }
            if(vista==='contacto'){
                mas('Escribir por WhatsApp', function(){ Qt.openUrlExternally('https://wa.me/5491138024370') })
                mas('Escribir un email', function(){ Qt.openUrlExternally('mailto:nextsigner@gmail.com') })
                return {texto: 'Contacto con Ricardo Martín Pizarro, el desarrollador', opciones: o, volver: a('mas')}
            }
            // inicio
            if(app.versionNueva!=='')mas('Actualizar Runik, hay una versión nueva', function(){ xVersion.abrirDesdeMenu() })
            let u=ultima()
            if(u!=='')mas('Abrir '+nombreDe(u)+', la última que usaste', function(){ abrirActualizando(u) })
            mas('Aplicaciones', a('apps'))
            mas('Historial', a('historial'))
            mas('Otra dirección', a('direccion'))
            mas('Más opciones', a('mas'))
            return {texto: 'Runik', opciones: o, tVolver: 'Cerrar Runik', volver: function(){ Qt.quit() }}
        }
        function quitarDelHistorial(u){
            // delHistorial() compara el renglón entero, que pudo guardarse como código o con barra
            let archivo=unikObj.getPath(4)+'/historial.txt'
            let quedan=unikObj.getFile(archivo).split('\n').filter(function(x){ return x!=='' && aUrl(x)!==u })
            unikObj.setFile(archivo, quedan.join('\n')+'\n')
            pagina='inicio'
            tAvisoNV.decirDespues('Quitada del historial.')
        }
        // Las opciones de esta hoja: si no entran en 7, de a 5 con una para pasar a las siguientes
        readonly property var filas: {
            let L=contenido.opciones
            let fin=contenido.volver?[{t: contenido.tVolver||'Volver', f: contenido.volver}]:[]
            if(L.length+fin.length<=7)return L.concat(fin)
            let total=Math.ceil(L.length/5)
            let h=hoja%total
            let sigue={t: 'Ver más. Página '+(h+1)+' de '+total, f: function(){ hoja=(h+1)%total; marcada=-1; decirTodo() }}
            return L.slice(h*5, h*5+5).concat([sigue], fin)
        }

        // ---------- Voz ----------
        function decirTodo(){
            let t=contenido.texto
            if(filas.length>0 && (vista!=='autoabrir' || autoFrenado)){     // ese aviso tiene que ser corto
                t+='. '+(filas.length===1?'Una opción':filas.length+' opciones')+'.'
                if(!yaExplico){
                    t+=' Deslizá un dedo por la pantalla para escucharlas y tocá dos veces para elegir. La última, abajo de todo, es siempre para volver o cerrar.'
                    yaExplico=true
                }
            }
            hablar(tAvisoNV.antes+t)
            tAvisoNV.antes=''
        }
        // Da tiempo a que termine de cambiar la pantalla (y a que arranque la voz)
        Timer{
            id: tDecirNV
            interval: 350
            onTriggered: if(guiNV.activa)guiNV.decirTodo()
        }
        // Un aviso que se dice junto con la pantalla siguiente
        QtObject{
            id: tAvisoNV
            property string antes: ''
            function decirDespues(t){
                antes=t+' '
                tDecirNV.restart()
            }
        }
        // Las descargas largas no quedan en silencio
        Timer{
            interval: 8000
            repeat: true
            running: guiNV.activa && guiNV.vista==='descarga' && app.visible && !app.qmlAbierto
            onTriggered: guiNV.hablar(guiNV.contenido.texto)
        }
        function tocar(n){
            frenarAuto()
            marcada=n
            if(n===0)hablar(contenido.texto)
            else if(filas[n-1])hablar(filas[n-1].t)
        }
        function elegir(n){
            if(n===0)hablar(contenido.texto)
            else if(n>0 && filas[n-1])filas[n-1].f()
        }
        function queHay(x, y){
            if(txtNV.contains(txtNV.mapFromItem(guiNV, x, y)))return 0
            for(let i=0;i<repNV.count;i++){
                let b=repNV.itemAt(i)
                if(b && b.contains(b.mapFromItem(guiNV, x, y)))return i+1
            }
            return -1
        }
        Keys.onPressed: (e) => {
            let n=filas.length
            frenarAuto()
            if(e.key===Qt.Key_Down || e.key===Qt.Key_Right){ tocar(marcada>=n?0:marcada+1); e.accepted=true }
            else if(e.key===Qt.Key_Up || e.key===Qt.Key_Left){ tocar(marcada<=0?n:marcada-1); e.accepted=true }
            else if(e.key===Qt.Key_Return || e.key===Qt.Key_Enter){ elegir(marcada); e.accepted=true }
        }

        // ---------- Lo que se ve ----------
        Column{
            id: colNV
            anchors.fill: parent
            anchors.topMargin: app.fs*0.5+areaSegura.arriba
            anchors.bottomMargin: app.fs*0.5+areaSegura.abajo
            anchors.leftMargin: app.fs*0.5+areaSegura.izquierda
            anchors.rightMargin: app.fs*0.5+areaSegura.derecha
            spacing: app.fs*0.5
            readonly property int n: repNV.count
            readonly property real altoTexto: n===0?height:height*(guiNV.contenido.largo?0.45:(n>5?0.16:0.26))
            Text{
                id: txtNV
                width: parent.width
                height: colNV.altoTexto
                text: guiNV.contenido.texto
                textFormat: Text.PlainText
                color: 'white'
                font.pixelSize: Math.min(guiNV.width, guiNV.height)*0.09
                fontSizeMode: Text.Fit
                minimumPixelSize: 12
                font.bold: true
                wrapMode: Text.WordWrap
                elide: Text.ElideRight
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                Accessible.role: Accessible.StaticText
                Accessible.name: text
            }
            TextInput{
                id: entradaNV
                readonly property bool esNombre: guiNV.vista==='usuario'
                visible: guiNV.vista==='escribir' || esNombre
                maximumLength: esNombre?20:32767
                width: parent.width
                height: visible?implicitHeight+app.fs:0
                color: 'white'
                font.pixelSize: Math.min(guiNV.width, guiNV.height)*0.07
                font.bold: true
                clip: true
                inputMethodHints: esNombre?Qt.ImhNoPredictiveText:Qt.ImhUrlCharactersOnly | Qt.ImhNoAutoUppercase | Qt.ImhNoPredictiveText
                Accessible.role: Accessible.EditableText
                Accessible.name: esNombre?'Tu nombre':'Dirección o código de la aplicación'
                onVisibleChanged: if(visible)escribir(); else if(guiNV.activa)guiNV.forceActiveFocus()
                // Por Keys y no por onAccepted: si no, el Enter sigue y elige la opción marcada
                Keys.onReturnPressed: guiNV.aceptarEntrada()
                Keys.onEnterPressed: guiNV.aceptarEntrada()
                function escribir(){
                    forceActiveFocus()
                    Qt.inputMethod.show()
                }
            }
            Repeater{
                id: repNV
                model: guiNV.filas.length
                Rectangle{
                    id: filaNV
                    readonly property string nombre: guiNV.filas[index]?guiNV.filas[index].t:''
                    readonly property bool esta: guiNV.marcada===index+1
                    width: colNV.width
                    height: Math.max(0, (colNV.height-colNV.altoTexto-entradaNV.height-colNV.spacing*(colNV.n+(entradaNV.visible?1:0)))/colNV.n)
                    color: esta?'white':'black'
                    border.width: Math.max(3, app.fs*0.2)
                    border.color: 'white'
                    radius: app.fs*0.5
                    Accessible.role: Accessible.Button
                    Accessible.name: nombre
                    Accessible.focusable: true
                    Accessible.onPressAction: guiNV.elegir(index+1)
                    Text{
                        anchors.fill: parent
                        anchors.margins: app.fs*0.5
                        text: filaNV.nombre
                        textFormat: Text.PlainText
                        color: filaNV.esta?'black':'white'
                        font.pixelSize: Math.min(guiNV.width, guiNV.height)*0.08
                        fontSizeMode: Text.Fit
                        minimumPixelSize: 12
                        font.bold: true
                        wrapMode: Text.WordWrap
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                        Accessible.ignored: true
                    }
                }
            }
        }
        // Sin TalkBack
        ToqueNV{
            id: toqueNV
            anchors.fill: parent
            enabled: !guiNV.hayTalkback
            onPressed: guiNV.frenarAuto()
            queHay: function(x, y){ return guiNV.queHay(x, y) }
            onTocado: (n) => guiNV.tocar(n)
            onElegido: (n) => guiNV.elegir(n)
        }
        // Con TalkBack (Android): el dedo llega por la capa de Runik. Ver ACCESIBILIDAD.md
        Connections{
            target: typeof accesibilidad!=='undefined'?accesibilidad:null
            enabled: guiNV.activa && app.visible && !app.qmlAbierto
            ignoreUnknownSignals: true
            function onExplorado(x, y, fase){
                if(fase===0)guiNV.frenarAuto()
                if(fase!==1)toqueNV.actual=-1
                if(fase===2)return
                let p=guiNV.mapFromGlobal(x, y)
                toqueNV.pasar(p.x, p.y)
            }
            function onDobleToque(){ guiNV.elegir(guiNV.marcada) }
        }
    }
    // F5: lo mismo que "Buscar actualizaciones" del menú. Solo en la pantalla de Runik: las apps tienen su propio F5
    Shortcut{
        sequence: 'F5'
        autoRepeat: false
        enabled: app.visible && !app.qmlAbierto && !xInicio.visible && !xDescarga.abierto && !xNoVidente.visible && !(xTerminos.abierto && xTerminos.modoAceptar)
        onActivated: {
            xMenu.visible=false
            xVersion.buscar()
        }
    }
    // ---------- Teclado: Tab y Shift+Tab pasan de un componente al otro, Enter o espacio elige ----------
    // Solo dentro de lo que está abierto (un diálogo, el menú, la pantalla principal). Entra todo lo que tenga
    // activeFocusOnTab, de arriba abajo.
    property Item itemTab: null      // al que se llegó con Tab: lleva el marco blanco
    function esElegir(e){
        if(e.key!==Qt.Key_Return && e.key!==Qt.Key_Enter && e.key!==Qt.Key_Space)return false
        e.accepted=true
        return !e.isAutoRepeat
    }
    function panelAbierto(){
        let p=[xNoVidente, xVersion, xCerrar, xElegirPantalla, xFalloDescarga, xLog, xDescarga, xCargarActualizar, xNombreUsuario,
               xAutoAbrir, xTerminos, xAjustes, xApps, xHistorial, xAcercaDe, xComoSeUsa, xContacto, xMenu]
        for(let i=0;i<p.length;i++){
            if(p[i].visible)return p[i]
        }
        return null
    }
    function enfocables(item, r){
        let h=[]
        for(let i=0;i<item.children.length;i++){
            if(item.children[i].visible && item.children[i].enabled)h.push(item.children[i])
        }
        h.sort(function(a, b){ return Math.abs(a.y-b.y)>1?a.y-b.y:a.x-b.x })
        h.forEach(function(x){
            if(x.activeFocusOnTab)r.push(x)
            enfocables(x, r)
        })
        return r
    }
    function moverFoco(n){
        if(guiNV.activa){
            if(entradaNV.activeFocus)guiNV.forceActiveFocus()
            let total=guiNV.filas.length+1
            guiNV.tocar(guiNV.marcada<0?(n>0?0:total-1):(guiNV.marcada+n+total)%total)
            return
        }
        let panel=panelAbierto()
        if(panel===xCargarActualizar){
            xCargarActualizar.marcar(1-xCargarActualizar.opcion)
            return
        }
        let L=enfocables(panel?panel:app.contentItem, [])
        if(L.length===0)return
        let i=L.indexOf(app.activeFocusItem)
        if(i>=0)enfocar(L[(i+n+L.length)%L.length])
        else if(!panel)enfocar(n>0?tiAppId:btnApps)
        else enfocar(L[n>0?0:L.length-1])
    }
    function enfocar(item){
        app.itemTab=item
        item.forceActiveFocus(Qt.TabFocusReason)
        // Si está en una lista, que quede a la vista
        for(let p=item.parent;p;p=p.parent){
            if(p.contentY===undefined || p.contentItem===undefined || p.contentHeight===undefined)continue
            let y=item.mapToItem(p.contentItem, 0, 0).y
            let c=p.contentY
            if(y+item.height>c+p.height)c=y+item.height-p.height+app.fs*0.3
            if(y<c)c=y-app.fs*0.3
            // originY: en un ListView el comienzo puede no ser 0
            let o=p.originY||0
            p.contentY=Math.max(o, Math.min(c, o+Math.max(0, p.contentHeight-p.height)))
            break
        }
    }
    function soltarFoco(){
        Qt.inputMethod.hide()
        tiAppId.deselect()
        tiAppId.focus=false
    }
    Rectangle{
        id: xFoco
        parent: app.itemTab?app.itemTab:app.contentItem
        visible: app.itemTab!==null && app.activeFocusItem===app.itemTab && app.itemTab!==tiAppId
        z: 100
        anchors.fill: parent
        anchors.margins: -app.fs*0.25
        color: 'transparent'
        border.width: Math.max(3, app.fs*0.25)
        border.color: '#ffffff'
        radius: app.fs*0.4
    }
    Shortcut{
        sequence: 'Tab'
        enabled: app.visible && !app.qmlAbierto && !xInicio.visible
        onActivated: app.moverFoco(1)
    }
    Shortcut{
        sequence: 'Shift+Tab'
        enabled: app.visible && !app.qmlAbierto && !xInicio.visible
        onActivated: app.moverFoco(-1)
    }
    // Escape en la pantalla principal (en guiNV se confirma haciendo Atrás dos veces)
    Rectangle{
        id: xCerrar
        visible: false
        z: 56
        color: 'black'
        anchors.fill: parent
        function abrir(){
            visible=true
            app.enfocar(repCerrar.itemAt(0))
            if(typeof accesibilidad!=='undefined' && accesibilidad.talkback)accesibilidad.anunciar(txtCerrar.text)
        }
        function elegir(n){
            if(n===0)Qt.quit()
            else visible=false
        }
        MouseArea{anchors.fill: parent}
        Column{
            width: parent.width-app.fs*2-areaSegura.izquierda-areaSegura.derecha
            spacing: app.fs*1.5
            anchors.centerIn: parent
            Text{
                id: txtCerrar
                width: parent.width
                text: '¿Querés cerrar Runik?'
                color: 'white'
                font.pixelSize: app.fs*2.6
                font.bold: true
                wrapMode: Text.WordWrap
                horizontalAlignment: Text.AlignHCenter
                Accessible.role: Accessible.StaticText
                Accessible.name: text
            }
            Repeater{
                id: repCerrar
                model: ['Sí, cerrar', 'No, seguir en Runik']
                Rectangle{
                    width: parent?parent.width:0
                    height: app.fs*5
                    color: activeFocus?'white':'black'
                    border.width: app.fs*0.2
                    border.color: 'white'
                    radius: app.fs*0.5
                    activeFocusOnTab: true
                    Keys.onPressed: (e) => {
                        if([Qt.Key_Up, Qt.Key_Down, Qt.Key_Left, Qt.Key_Right].indexOf(e.key)>=0){
                            e.accepted=true
                            app.moverFoco(1)
                        }else if(app.esElegir(e))xCerrar.elegir(index)
                    }
                    Accessible.role: Accessible.Button
                    Accessible.name: modelData
                    Accessible.focusable: true
                    Accessible.onPressAction: xCerrar.elegir(index)
                    Text{
                        anchors.centerIn: parent
                        text: modelData
                        color: parent.activeFocus?'black':'white'
                        font.pixelSize: app.fs*2.2
                        font.bold: true
                        Accessible.ignored: true
                    }
                    MouseArea{
                        anchors.fill: parent
                        onClicked: xCerrar.elegir(index)
                    }
                }
            }
        }
    }
    // Las versiones, siempre a la vista. La de la APK es la que dice Android, no la de esta pantalla (runik-start)
    Text{
        visible: !app.nv
        text: app.textoVersiones()+'\n'+app.textoPantalla
        color: '#ffffff'
        font.pixelSize: app.fs*1.2
        font.bold: true
        width: parent.width-app.fs*2
        wrapMode: Text.WordWrap
        horizontalAlignment: Text.AlignHCenter
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: app.fs*0.5+areaSegura.abajo
    }
    Shortcut{
        sequence: 'Esc'
        onActivated: {
            // En la pregunta de accesibilidad hay que elegir Sí o No: Atrás no hace nada
            if(xNoVidente.visible)return
            if(xVersion.visible){
                xVersion.elegir(xVersion.opcionAtras)
                return
            }
            if(xCerrar.visible){
                xCerrar.elegir(1)
                return
            }
            if(app.nv){
                guiNV.atras()
                return
            }
            if(xElegirPantalla.visible){
                xElegirPantalla.abierto=false
                return
            }
            if(xFalloDescarga.visible){
                xFalloDescarga.abierto=false
                app.abriendoAyuda=false
                return
            }
            if(app.pidiendoNombre){
                app.terminarNombre('', false)
                return
            }
            if(xAutoAbrir.visible){
                xAutoAbrir.cancelar()
                return
            }
            if(xCargarActualizar.visible){
                xCargarActualizar.cerrar()
                return
            }
            if(xTerminos.abierto){
                // Sin aceptar los términos, atrás cierra Runik
                if(xTerminos.modoAceptar)Qt.quit()
                xTerminos.abierto=false
                return
            }
            if(xMenu.visible){
                xMenu.visible=false
                return
            }
            if(xAjustes.visible){
                xAjustes.visible=false
                return
            }
            if(xComoSeUsa.visible){
                xComoSeUsa.visible=false
                return
            }
            if(xAcercaDe.visible){
                xAcercaDe.visible=false
                return
            }
            if(xContacto.visible){
                xContacto.visible=false
                return
            }
            if(xLog.abierto){
                xLog.abierto=false
                return
            }
            if(xApps.visible){
                xApps.visible=false
                return
            }
            if(xHistorial.visible){
                xHistorial.visible=false
                return
            }
            if(tiAppId.activeFocus)app.soltarFoco()
            else xCerrar.abrir()
        }
    }


    // Abre "git=..." o "folder=..." en otra ventana de Runik. Si hay 2 pantallas
    // o más (por ejemplo el celular y la TV), primero pregunta en cuál.
    function abrirOtraVentana(param){
        let lista=[]
        if(typeof instancias.pantallas==='function'){
            lista=instancias.pantallas()
        }
        if(lista.length>=2){
            xElegirPantalla.mostrar(param, lista)
            return
        }
        abrirEnPantalla(param, -1)
    }
    function abrirEnPantalla(param, pantalla){
        let r=0
        if(pantalla>=0 && typeof instancias.abrirEnPantalla==='function'){
            r=instancias.abrirEnPantalla(param, pantalla)
        }else{
            r=instancias.abrir(param)
        }
        if(r>0){
            statusText.text='Abriendo en la ventana '+r+(pantalla>=0?' (pantalla '+pantalla+')':'')+': '+param
        }else{
            l('No se pudo abrir otra ventana de Runik.')
        }
    }
    // Convierte un enlace recibido en pedidos para procParams(). Ver ENLACES.md
    //   git=https://github.com/u/app                   -> igual
    //   https://github.com/u/app?param=git             -> git=https://github.com/u/app
    //   file:///sdcard/Documents/runik/app?param=folder -> folder=/sdcard/Documents/runik/app
    //   ...?param=window                               -> lo mismo, en otra ventana ("|window")
    // Devuelve '' si el enlace no sirve.
    function convertirEnlace(e){
        e=(''+e).trim()
        if(e.indexOf('git=')===0 || e.indexOf('folder=')===0)return e
        let q=e.indexOf('?')
        if(q<0)return ''
        let base=e.substring(0, q)
        let modo=''
        let extras=''
        let pares=e.substring(q+1).split('#')[0].split('&')
        for(var i=0;i<pares.length;i++){
            let kv=pares[i].split('=')
            let valor=''
            try{ valor=decodeURIComponent(kv.slice(1).join('=').replace(/\+/g, ' ')) }catch(err){ valor=kv.slice(1).join('=') }
            if(kv[0]==='param'){
                modo=valor.trim().toLowerCase()
            }else if(/^[A-Za-z_][A-Za-z0-9_-]*$/.test(kv[0]) && kv[0]!=='git' && kv[0]!=='folder'){
                // Datos para la app (ej. juego=truco, servidor=192.168.1.12:8765)
                extras+='|'+kv[0]+'='+valor.replace(/\|/g, ' ').trim()
            }
        }
        while(base.endsWith('/'))base=base.slice(0, -1)
        let b=base.toLowerCase()
        let esGit=b.indexOf('https://github.com/')===0 && base.split('/').length>=5
        let esFile=b.indexOf('file://')===0
        let carpeta=esFile?decodeURIComponent(base.substring(7)):''
        let pedido=''
        if(esGit && (modo==='git' || modo==='window'))pedido='git='+base
        if(esFile && carpeta!=='' && (modo==='folder' || modo==='window'))pedido='folder='+carpeta
        if(pedido!=='' && modo==='window')pedido+='|window'
        if(pedido!=='')pedido+=extras
        return pedido
    }
    // Carpeta con main.qml: la indicada o, si no, la misma con "-main"
    // (así quedan las apps descargadas de GitHub). '' si no hay main.qml.
    function carpetaConMain(folder){
        while(folder.length>1 && folder.endsWith('/'))folder=folder.slice(0, -1)
        if(unikObj.fileExist(folder+'/main.qml'))return folder
        if(unikObj.fileExist(folder+'-main/main.qml'))return folder+'-main'
        return ''
    }
    // Datos para la próxima app que se abra (de un enlace o pedido). La app los lee con
    // unik.getProperty("parametros"), por ejemplo {juego: "truco", servidor: "192.168.1.12:8765"}.
    // Si se abre sin datos, recibe {} (así no le quedan datos viejos).
    property var parametrosPendientes: ({})
    function entregarParametros(mainFile){
        // La pantalla de Runik (runik-start) no consume los datos de la app
        if((''+mainFile).indexOf('runik-start')>=0)return
        try{
            if(typeof unik.setProperty==='function')unik.setProperty('parametros', app.parametrosPendientes)
        }catch(e){ console.log('No se pudieron entregar los parámetros: '+e) }
        app.parametrosPendientes={}
    }
    function procParams(param){
        if(app.isRunikStart && param.indexOf('runik-start')>=0)return
        // Pedidos separados con "|": "git=url", "folder=carpeta", "dev"
        // (ver ENLACES.md; llegan de accesos directos, enlaces o unik.reiniciar)
        let m00=param.split('|')
        for(var i1=0; i1 < m00.length; i1++){
            if(m00[i1].trim()==='dev')app.dev=true
        }
        // Datos para la app ("clave=valor" que no son git ni folder, ej. juego=truco):
        // se le entregan en unik.getProperty("parametros") al abrirla. Ver ENLACES.md
        let extras={}
        let extrasTxt=''
        for(var i2=0; i2 < m00.length; i2++){
            let a=m00[i2].trim()
            let k=a.indexOf('=')
            if(k<=0)continue
            let clave=a.substring(0, k)
            if(clave==='git' || clave==='folder' || !/^[A-Za-z_][A-Za-z0-9_-]*$/.test(clave))continue
            extras[clave]=a.substring(k+1)
            extrasTxt+='|'+a
        }
        app.parametrosPendientes=extras
        // "window": abrir en otra ventana (otra instancia de Runik)
        let otraVentana=m00.map(function(x){return x.trim()}).indexOf('window')>=0
        if(otraVentana && !(app.hayInstancias && instancias.disponible)){
            otraVentana=false
            statusText.text='No hay otra ventana disponible: se abre en esta.'
        }
        for(var i0=0; i0 < m00.length; i0++){
            let arg=m00[i0]
            if(arg.indexOf('folder=')===0){
                let mArg=arg.split('folder=')
                let folder=carpetaConMain(mArg[1])
                if(folder===''){
                    statusText.text='No hay main.qml en '+mArg[1]
                    l('No se encontró main.qml en la carpeta:\n'+mArg[1])
                    return
                }
                if(otraVentana){
                    app.parametrosPendientes={}
                    app.abrirOtraVentana('folder='+folder+extrasTxt)
                    return
                }
                let mainPath=folder+'/main.qml'
                unikObj.cd(folder)
                unik.addImportPath(folder+'/modules')
                entregarParametros(mainPath)
                app.abrirQml(mainPath)
                usadaCarpeta(folder)
                app.close()
                return
            }
            if(arg.indexOf('git=')===0){
                let mArg=arg.split('git=')
                if(otraVentana){
                    app.parametrosPendientes={}
                    app.abrirOtraVentana('git='+mArg[1]+extrasTxt)
                    return
                }
                tiAppId.text=mArg[1]
                btnActualizar.run()
                return
            }
        }
    }
    // true si este QML no es el Main.qml interno de la APK (qrc:/Main.qml)
    function esRunikStart(){
        let carpeta=Qt.resolvedUrl('.').toString()
        let url=Qt.resolvedUrl('').toString()
        let archivo=url.substring(url.lastIndexOf('/')+1)
        let r=carpeta.indexOf('qrc:')!==0 && archivo!=='Main.qml'
        console.log('isRunikStart: '+r+' ('+url+')')
        return r
    }
    // Arma el pedido para abrir la app del campo de texto en otra instancia
    // de Runik: "folder=..." si ya está descargada, si no "git=url".
    function paramOtraVentana(){
        let t=app.idEscrito()
        let url=''
        if(t.indexOf('https:')===0){
            url=t
        }else{
            for(var i=0;i<app.uAppsList.length;i++){
                let args=app.uAppsList[i].split(' ')
                if(args.length>2 && args[0]===t && t!=='0'){
                    url=args[2].trim()
                    break
                }
            }
        }
        if(url==='')return ''
        if(url.endsWith('/'))url=url.slice(0, -1)
        let m0=url.split('/')
        let pn=m0[m0.length-1]
        let folder=Qt.platform.os==='android'?unikObj.getPath(3)+'/runik':unikObj.getPath(4)+'/runik'
        let folderQml=folder+'/'+pn+'-main'
        if(unikObj.fileExist(folderQml+'/main.qml')){
            return 'folder='+folderQml
        }
        return 'git='+url
    }
    function l(t){
        log.text+=t+'\n'
        xLog.abierto=true
    }
    // La GUI lee tres archivos de la raíz de la rama main de nextsigner/runik:
    //   apps.json           las aplicaciones
    //   ejemplos.json       los ejemplos y los demos de plugins
    //   instrucciones.json  lo que hay para cada usuario (lo lee UsuarioRunik.qml)
    // Formato de los dos primeros: [{"id": "ss", "nombre": "Sistema Solar", "url": "https://github.com/nextsigner/sistema-solar"}, ...]
    // y, si se quiere, "descripcion" y "grupo". Si uno no se puede leer se usa el que trae la APK (qrc).
    // Los id de las dos listas sirven como código. Van a uAppsList como "id repositorio url".
    property string urlListas: 'https://raw.githubusercontent.com/nextsigner/runik/main/'
    property bool leyendoListas: false
    function getAppsList(){
        if(app.leyendoListas)return
        app.leyendoListas=true
        statusText.text='Cargando...'
        let faltan=2
        let listo=function(){
            faltan--
            if(faltan>0)return
            app.leyendoListas=false
            let todas=app.uAppsJson.concat(app.uEjemplos)
            statusText.text=todas.length===0?'No se pudieron leer apps.json ni ejemplos.json.'
                                            :todas.map(function(a){ return a.id+': '+a.nombre }).join('\n')
            usarAppsList(todas.map(function(a){ return a.id+' '+a.url.substring(a.url.lastIndexOf('/')+1)+' '+a.url }))
        }
        leerLista('apps.json', function(lista){ app.uAppsJson=lista; listo() })
        leerLista('ejemplos.json', function(lista){ app.uEjemplos=lista; listo() })
    }
    function leerLista(archivo, luego){
        fetchAppsList(app.urlListas+archivo+'?r='+Date.now(), function(success, data){
            let lista=success?listaDeJson(data, archivo):[]
            if(lista.length===0){
                console.log(archivo+' del repositorio no disponible, se usa el de la APK (qrc:/'+archivo+')')
                let local=''+unikObj.getFile(':/'+archivo)      // las APK hasta la v1.12.29.0 no traen ejemplos.json
                if(local.trim().charAt(0)==='[')lista=listaDeJson(local, archivo)
            }
            luego(lista)
        })
    }
    function listaDeJson(data, archivo){
        let lista=[]
        try{
            let j=JSON.parse(data)
            for(let i=0;i<j.length;i++){
                let a=j[i]
                if(!a || !a.id || !a.url)continue
                let url=(''+a.url).trim()
                if(url.endsWith('/'))url=url.slice(0, -1)
                lista.push({id: ''+a.id, nombre: ''+(a.nombre||url.substring(url.lastIndexOf('/')+1)), url: url,
                            descripcion: ''+(a.descripcion||''), grupo: ''+(a.grupo||'Ejemplos')})
            }
        }catch(e){
            console.log('Error en '+archivo+': '+e)
            return []
        }
        return lista
    }
    function ejemplosDeGrupo(grupo){
        return app.uEjemplos.filter(function(a){ return a.grupo===grupo })
    }
    function gruposDeEjemplos(){
        let r=[]
        app.uEjemplos.forEach(function(a){ if(r.indexOf(a.grupo)<0)r.push(a.grupo) })
        return r
    }
    // Renglones de "Apps disponibles": los ejemplos por grupo y después las de apps.json que no estén ya ahí
    function renglonesApps(){
        let r=[]
        app.gruposDeEjemplos().forEach(function(g){ r=r.concat([{titulo: g}], app.ejemplosDeGrupo(g)) })
        let otras=app.uAppsJson.filter(function(a){ return !app.uEjemplos.some(function(e){ return e.url===a.url }) })
        return otras.length===0?r:r.concat([{titulo: 'Aplicaciones'}], otras)
    }
    // Los ID de aplicación y las direcciones nunca llevan espacios: los que haya se escribieron sin querer
    // (muchos teclados agregan uno al final de la palabra).
    function sinEspacios(t){
        return (''+t).replace(/[\s\u200B\uFEFF]+/g, '')
    }
    // Lo que dice el campo de texto, ya sin espacios. Se llama antes de procesarlo y corrige también el campo.
    function idEscrito(){
        Qt.inputMethod.commit()      // la palabra que el teclado tiene a medio escribir
        let t=sinEspacios(tiAppId.text)
        if(tiAppId.text!==t)tiAppId.text=t
        return t
    }
    // ---------- La app escrita en el campo de texto: ¿está en el equipo?, ¿es la última versión? ----------
    // Ver ACTUALIZAR.md, "Versión de cada aplicación"
    property int revDisco: 0       // cambia cuando se baja o se borra una app: se vuelve a mirar la carpeta
    readonly property var appEscrita: app.revDisco>=0?datosDeApp(tiAppId.text):null
    readonly property string textoDesconocida: 'No conozco esa aplicación. Escribí su dirección de GitHub o un código de Apps disponibles.'
    // t: dirección, código o nombre. url '' si no se sabe de dónde bajarla
    function datosDeApp(t){
        t=sinEspacios(t)
        let r={url: '', nombre: '', carpeta: '', existe: false}
        let u=t==='0'?app.urlRunikStart:(/^https?:/i.test(t)?t:urlDeCodigo(t))
        if(u===''){
            let l=app.uAppsList.map(function(x){ return x.split(' ') }).filter(function(x){ return x.length>2 && x[1]===t })
            if(l.length>0)u=l[0][2].trim()
        }
        u=u.replace(/\/+$/, '').replace(/\.git$/i, '')
        if(getGitHubZipUrl(u)!=='')r.url=u
        else if(t==='' || t.indexOf('/')>=0)return r
        r.nombre=r.url===''?t:u.substring(u.lastIndexOf('/')+1)
        r.carpeta=carpetaRunik()+'/'+r.nombre+'-main'
        r.existe=unikObj.fileExist(r.carpeta+'/main.qml')
        return r
    }
    // Enter en el campo, o una app elegida de la lista: solo se pregunta si hay una copia para cargar
    function usarEscrita(){
        let a=datosDeApp(tiAppId.text)
        if(a.existe && a.url!=='')xCargarActualizar.abrir()
        else if(a.existe)btnCargar.clicked()
        else btnActualizar.run()
    }
    // que: '' nada para decir, 'desconocida', 'falta' (no está en el equipo), 'buscando', 'aldia', 'nueva', 'falla'
    // cambios: [{sha, fecha, texto}]. exacto: son justo los que faltan (si no, los últimos)
    property var estadoApp: ({que: '', cambios: [], exacto: false})
    property string claveRevisada: ''
    function ponerEstadoApp(que, cambios, exacto){ app.estadoApp={que: que, cambios: cambios||[], exacto: exacto===true} }
    function claveApp(a){ return a.nombre+' '+a.url+' '+a.existe }
    onAppEscritaChanged: {
        // Con algo a medio escribir la clave no cambia: ahí siempre se espera de nuevo
        if(appEscrita.nombre!=='' && claveApp(appEscrita)===claveRevisada)return
        claveRevisada=''
        ponerEstadoApp('')
        tRevisarApp.restart()
    }
    onEstadoAppChanged: {
        if(xCargarActualizar.visible)xCargarActualizar.sugerir()
        if(guiNV.activa && guiNV.vista==='app' && estadoApp.que==='nueva')guiNV.hablar(textoEstado())
    }
    Timer{
        id: tRevisarApp
        interval: 900         // cuando se deja de escribir
        onTriggered: app.revisarEscrita()
    }
    function revisarEscrita(){
        if(app.delegado || app.qmlAbierto || !app.visible)return
        if(app.eligiendoGui || app.bajandoGui || app.revisandoVersion || app.leyendoListas){
            tRevisarApp.restart()
            return
        }
        let a=datosDeApp(tiAppId.text)
        let clave=claveApp(a)
        if(clave===app.claveRevisada)return
        tRevisarApp.stop()
        app.claveRevisada=clave
        if(tiAppId.text.trim()===''){
            ponerEstadoApp('')
        }else if(!a.existe){
            ponerEstadoApp(a.url===''?'desconocida':'falta')
        }else if(a.url===''){
            ponerEstadoApp('')
        }else{
            ponerEstadoApp('buscando')
            revisarApp(a, function(que, cambios, exacto){
                if(app.claveRevisada===clave)ponerEstadoApp(que, cambios, exacto)
            })
        }
    }
    function textoEstado(){
        let e=app.estadoApp
        if(e.que==='desconocida')return app.textoDesconocida
        if(e.que==='falta')return 'No está en este equipo. Con Descargar se baja y se abre.'
        if(e.que==='buscando')return 'Está en este equipo. Buscando si hay una versión nueva…'
        if(e.que==='aldia')return 'Está en este equipo y es la última versión.'
        if(e.que==='falla')return 'Está en este equipo. No se pudo comprobar si hay una versión nueva.'
        if(e.que!=='nueva')return ''
        let t='Hay una versión nueva. '+(e.exacto?(e.cambios.length===1?'Este es el cambio:':'Estos son los cambios:'):'Últimos cambios:')
        t+=e.cambios.slice(0, 5).map(function(c){ return '\n• '+c.fecha+': '+c.texto }).join('')
        return t+(e.cambios.length>5?'\nY '+(e.cambios.length-5)+' más.':'')
    }
    // Qué versión hay en cada carpeta: {carpeta: sha del commit}. Lo anota Runik al descargar.
    Settings{ id: cfgVersiones; category: 'versiones-apps' }
    function shaGuardado(nombre){ return ''+(cfgVersiones.value(nombre, '')||'') }
    function guardarSha(nombre, sha){
        cfgVersiones.setValue(nombre, sha)
        cfgVersiones.sync()
    }
    property var bajada: ({nombre: '', sha: ''})
    function anotarBajada(a){
        let b={nombre: a.nombre, sha: ''}
        app.bajada=b
        pedirCommits(a.url, function(lista){ if(lista && lista.length>0)b.sha=lista[0].sha })
    }
    // Si GitHub todavía no contestó queda vacío, y la próxima vez se comparan los archivos
    function guardarBajada(nombre){
        guardarSha(nombre, app.bajada.nombre===nombre?app.bajada.sha:'')
        // De qué repositorio es: lo usa F5 dentro de la app (Atajos.qml)
        let u=(''+unikObj.uUrl).replace(/\/+$/, '')
        if(u.indexOf('https://github.com/')===0)cfgUrls.setValue(nombre, u)
        cfgUrls.sync()
    }
    Settings{ id: cfgUrls; category: 'urls-apps' }
    // Los últimos 30 commits de main, del más nuevo al más viejo, o null. GitHub da 60 consultas por hora:
    // la respuesta sirve por 2 minutos
    property var commitsLeidos: ({})
    function pedirCommits(url, luego){
        let k=url.toLowerCase()
        let c=app.commitsLeidos[k]
        if(c && Date.now()-c.t<120000){
            luego(c.lista)
            return
        }
        fetchAppsList('https://api.github.com/repos/'+url.split('/').slice(3, 5).join('/')+'/commits?sha=main&per_page=30', function(ok, datos){
            let lista=ok?commitsDe(datos):null
            if(lista)app.commitsLeidos[k]={t: Date.now(), lista: lista}
            luego(lista)
        })
    }
    function commitsDe(datos){
        try{
            return JSON.parse(datos).map(function(c){
                let f=(''+c.commit.committer.date).substring(0, 10).split('-')
                let t=(''+c.commit.message).split('\n')[0].trim()
                return {sha: c.sha, fecha: f[2]+'/'+f[1], texto: t.length>140?t.substring(0, 140)+'…':t}
            })
        }catch(e){
            console.log('No se entienden los cambios que mandó GitHub: '+e)
            return null
        }
    }
    // luego(que, cambios, exacto)
    function revisarApp(a, luego){
        pedirCommits(a.url, function(lista){
            if(!lista || lista.length===0){
                luego('falla')
                return
            }
            let sha=shaGuardado(a.nombre)
            let i=lista.findIndex(function(c){ return c.sha===sha })
            if(i===0){
                luego('aldia')
            }else if(i>0){
                luego('nueva', lista.slice(0, i), true)
            }else{
                // Descargada antes de que Runik anotara la versión: se comparan los archivos
                compararCarpeta(a, lista[0].sha, function(igual){
                    if(igual===null){
                        luego('falla')
                        return
                    }
                    if(igual)guardarSha(a.nombre, lista[0].sha)
                    luego(igual?'aldia':'nueva', igual?[]:lista.slice(0, 5))
                })
            }
        })
    }
    // ¿La carpeta es igual al commit? true, false o null si no se pudo saber. Compara los archivos de texto con la
    // firma que les pone git, de a uno para que la pantalla no se trabe. Los .json no: las apps guardan datos ahí.
    function compararCarpeta(a, sha, luego){
        fetchAppsList('https://api.github.com/repos/'+a.url.split('/').slice(3, 5).join('/')+'/git/trees/'+sha+'?recursive=1', function(ok, datos){
            let cola=ok?archivosParaComparar(datos):null
            if(!cola || cola.length===0){
                luego(null)
                return
            }
            tComparar.stop()
            tComparar.carpeta=a.carpeta
            tComparar.cola=cola
            tComparar.luego=luego
            tComparar.start()
        })
    }
    function archivosParaComparar(datos){
        try{
            let total=0
            return JSON.parse(datos).tree.filter(function(x){
                return x.type==='blob' && x.size<200000 && (/\.(qml|js|mjs|txt|md)$/i.test(x.path) || x.path==='version')
            }).sort(function(x, y){
                return x.path==='main.qml'?-1:(y.path==='main.qml'?1:x.size-y.size)
            }).filter(function(x){ return (total+=x.size)<400000 })
        }catch(e){ return null }
    }
    Timer{
        id: tComparar
        property string carpeta: ''
        property var cola: []
        property var luego: null
        interval: 5
        repeat: true
        onTriggered: {
            let x=cola.shift()
            if(x && app.archivoIgual(carpeta+'/'+x.path, x.sha))return
            stop()
            luego(!x)
        }
    }
    function archivoIgual(archivo, sha){
        if(!unikObj.fileExist(archivo))return false
        let t=''+unikObj.getFile(archivo)
        return shaGit(t)===sha || shaGit(t.replace(/\n/g, '\r\n'))===sha      // getFile() saca los \r
    }
    // SHA-1 como lo calcula git para un archivo ("blob <bytes>\0" y el contenido)
    function shaGit(texto){
        let s=unescape(encodeURIComponent(texto))
        s='blob '+s.length+'\0'+s
        let n=s.length
        let w=new Int32Array(80)
        let h0=0x67452301, h1=0xEFCDAB89|0, h2=0x98BADCFE|0, h3=0x10325476, h4=0xC3D2E1F0|0
        let bloques=((n+8)>>6)+1
        let octeto=function(p){
            if(p<n)return s.charCodeAt(p)
            if(p===n)return 0x80
            let resto=bloques*64-1-p
            return resto<4?((n*8)>>>(resto*8))&255:0
        }
        for(let b=0;b<bloques;b++){
            for(let i=0;i<16;i++){
                let p=b*64+i*4
                w[i]=(octeto(p)<<24)|(octeto(p+1)<<16)|(octeto(p+2)<<8)|octeto(p+3)
            }
            for(let i=16;i<80;i++){
                let x=w[i-3]^w[i-8]^w[i-14]^w[i-16]
                w[i]=(x<<1)|(x>>>31)
            }
            let a=h0, bb=h1, c=h2, d=h3, e=h4
            for(let i=0;i<80;i++){
                let f=i<20?((bb&c)|(~bb&d)):(i<40?(bb^c^d):(i<60?((bb&c)|(bb&d)|(c&d)):(bb^c^d)))
                let k=i<20?0x5A827999:(i<40?0x6ED9EBA1:(i<60?0x8F1BBCDC:0xCA62C1D6))
                let t=(((a<<5)|(a>>>27))+f+e+k+w[i])|0
                e=d; d=c; c=(bb<<30)|(bb>>>2); bb=a; a=t
            }
            h0=(h0+a)|0; h1=(h1+bb)|0; h2=(h2+c)|0; h3=(h3+d)|0; h4=(h4+e)|0
        }
        return [h0, h1, h2, h3, h4].map(function(x){ return (x>>>0).toString(16).padStart(8, '0') }).join('')
    }
    // Url de una app a partir de su código (id) de la lista; '' si no está.
    function urlDeCodigo(codigo){
        for(var i=0;i<app.uAppsList.length;i++){
            let args=app.uAppsList[i].split(' ')
            if(args.length>2 && args[0]===codigo && codigo!=='0')return args[2].trim()
        }
        return ''
    }
    function usarAppsList(lineas){
        app.uAppsList=lineas
        // "Auto cargar última app", una sola vez al iniciar
        if(app.autoCargada)return
        app.autoCargada=true
        // Mientras tanto se pudo haber abierto un enlace
        if(app.qmlAbierto || xDescarga.enCurso || xVersion.visible)return
        // -volver: Runik Linux lo abre así cuando se cierra una app, para volver a esta pantalla
        if(!apps.autoLoad || Qt.application.arguments.indexOf('-dev')>=0 || Qt.application.arguments.indexOf('-volver')>=0 || tiAppId.text.trim()==='')return
        // Antes de abrirla avisa y espera, por si se quiere cancelar
        if(app.nv)guiNV.ofrecerUltima()
        else xAutoAbrir.empezar()
    }
    property bool autoCargada: false

    function fetchAppsList(url, callback) {
        var xhr = new XMLHttpRequest();
        xhr.open("GET", url);
        xhr.onreadystatechange = function() {
            if (xhr.readyState === XMLHttpRequest.DONE) {
                if (xhr.status === 200) {
                    // Éxito: pasamos el texto al callback
                    callback(true, xhr.responseText);
                } else {
                    // Error en la petición (ej. 404, 500)
                    callback(false, "Error al cargar el archivo. Código: " + xhr.status);
                }
            }
        }
        xhr.send();
    }
    function getGitHubZipUrl(repoUrl) {
        if (!repoUrl || typeof repoUrl !== "string") {
            return "";
        }

        // Limpiamos espacios y removemos una barra diagonal al final si existe
        let cleanUrl = repoUrl.trim();
        if (cleanUrl.endsWith("/")) {
            cleanUrl = cleanUrl.slice(0, -1);
        }

        // Si la URL ya termina en .git, se lo removemos
        if (cleanUrl.endsWith(".git")) {
            cleanUrl = cleanUrl.slice(0, -4);
        }

        // Verificamos si es una URL válida de GitHub (ej: https://github.com/usuario/repositorio)
        const regex = /^https?:\/\/github\.com\/([^\/]+)\/([^\/]+)$/i;
        const match = cleanUrl.match(regex);

        if (match) {
            const owner = match[1];
            const repo = match[2];
            // Retorna la URL estándar del zip de la rama principal (main)
            return "https://github.com/" + owner + "/" + repo + "/archive/refs/heads/main.zip";
        }

        // Si la URL ya es más específica (ej. incluye /tree/main o /blob/main), la adaptamos
        // O si no coincide con el formato básico, devolvemos cadena vacía o intentamos parsear
        return "";
    }
    // historial.txt: un renglón por app. La última usada va al final del archivo, y se muestra primera.
    function lineasHistorial(){
        let fp=unikObj.getPath(4)+'/historial.txt'
        if(!unikObj.fileExist(fp))return []
        return unikObj.getFile(fp).split('\n').filter(function(x){ return x.trim().length>1 })
    }
    // El código y la dirección de una app son la misma app
    function claveHistorial(dato){
        let d=sinEspacios(dato)
        while(d.endsWith('/'))d=d.slice(0, -1)
        return (urlDeCodigo(d)||d).toLowerCase()
    }
    function setHistorial(dato){
        dato=(''+dato).trim()
        if(dato==='')return
        let clave=claveHistorial(dato)
        let lines=lineasHistorial().filter(function(x){ return claveHistorial(x)!==clave })
        lines.push(dato)
        unikObj.setFile(unikObj.getPath(4)+'/historial.txt', lines.join('\n')+'\n')
    }
    // App abierta por su carpeta (un ícono del escritorio, otra ventana): si está en el historial, pasa a ser la última
    function usadaCarpeta(folder){
        let nombre=folder.substring(folder.lastIndexOf('/')+1).toLowerCase()
        let lines=lineasHistorial()
        for(let i=lines.length-1;i>=0;i--){
            let c=claveHistorial(lines[i])
            if(c.substring(c.lastIndexOf('/')+1)+'-main'===nombre){
                setHistorial(lines[i])
                return
            }
        }
    }
    function delHistorial(dato){
        let s=''
        let fp=unikObj.getPath(4)+'/historial.txt'
        let fd=''//unikObj.getFile(fp)
        if(unikObj.fileExist(fp)){
            fd=unikObj.getFile(fp)
        }else{
            fd=''
        }
        let lines=fd.split('\n')
        for(var i=0;i<lines.length;i++){
            //console.log('l: ['+lines[i]+']')
            //console.log('dato: ['+dato+']')
            if(lines[i]!==dato && lines[i]!==''){
                s+=lines[i]+'\n'
            }
        }
        unikObj.setFile(fp, s)
        console.log('Se eliminó la url: '+dato+' Archvivo: '+fp+':\nContenido:\n '+unikObj.getFile(fp))
        getHistorial()
    }
    function abrirHistorial(){
        getHistorial()
        lv.positionViewAtBeginning()
    }
    function getHistorial(){
        let lines=lineasHistorial()
        lm.clear()
        for(let i=lines.length-1;i>=0;i--)lm.append(lm.addItem(lines[i]))      // la última usada, primera
        xHistorial.visible=lines.length>0
        if(lines.length===0)l('El historial está vacío.')
    }
    function abrirEscena3D() {
        var comp = Qt.createComponent("qrc:/Escena3D.qml");
        if (comp.status === Component.Ready) {
            var obj = comp.createObject(xApp, {
                "x": 0,
                "y": 0,
                "width": xApp.width,
                "height": xApp.height,
                "z": 999
            });
        } else if (comp.status === Component.Error) {
            console.error("Error cargando 3D:", comp.errorString());
        }
    }
}


