// node pruebas/actualizar.js: "Buscar actualizaciones" (F5 y menú), con un actualizador de mentira
const fs = require('fs'), path = require('path'), assert = require('assert'), vm = require('vm')
const src = fs.readFileSync(path.join(__dirname, '../Main.qml'), 'utf8')
const v = src.slice(src.indexOf('        id: xVersion\n'), src.indexOf('GUI PARA NO VIDENTES (apps.noVidente)'))
const f = n => v.match(new RegExp('^        function ' + n + '\\([\\s\\S]*?^        \\}', 'm'))[0]
const p = n => { const i = v.indexOf('property var ' + n + ': {') >= 0 ? v.indexOf('property var ' + n + ': {') : v.indexOf('property string ' + n + ': {'), a = v.indexOf('{', i)
    return 'function _' + n + '() ' + v.slice(a, v.indexOf('\n        }', a) + 10) }
function armar({ red = true, nueva = '', ventana = 1, os = 'android', yaRevisado = true }) {
    const aj = { dia: yaRevisado ? 'hoy' : '' }, c = { visible: false, consulta: '', estado: '', nueva: '', consultas: 0, abierto: '',
        Qt: { platform: { os }, openUrlExternally: u => c.abierto = u },
        cfgActualizador: { setValue: (k, x) => aj[k] = x, value: k => aj[k], sync() {} }, xAutoAbrir: { abierto: false }, tTopeBusqueda: { restart() {}, stop() {} },
        app: { apkAtrasada: false, apkInstalada: 'v1', buscarPublicada() {}, textoVersiones: () => 'V', hayActualizador: ventana <= 1, revisandoVersion: false, versionNueva: '', nInstancia: ventana, seguirInicio() {}, urlReleasesRunik: 'U' },
        actualizador: { version: 'v1', error: '', cancelar() {}, noAvisarMas() {}, actualizar() { c.estado = 'descargando' },
            revisarDelDia() { if (aj.dia === 'hoy') return; c.consultas++; if (red) { aj.dia = 'hoy'; c.app.versionNueva = c.nueva = nueva } } } }
    vm.createContext(c); vm.runInContext(['buscar', 'terminarBusqueda', 'cerrar', 'elegir'].map(f).concat([p('titulo'), p('opciones')]).join('\n'), c)
    return c
}
let c = armar({})                                          // ya se revisó hoy: consulta igual
c.buscar(); assert(c.visible); assert.strictEqual(c._opciones().join(), 'Cancelar'); assert.strictEqual(c.consultas, 1)
c.terminarBusqueda(); assert(c._titulo().includes('actualizada')); c.elegir('Listo'); assert(!c.visible && c.consulta === '')
c = armar({ nueva: 'v2' }); c.buscar(); c.terminarBusqueda()
assert(c._titulo().includes('v2')); assert.strictEqual(c._opciones()[0], 'Actualizar ahora'); c.elegir('Actualizar ahora'); assert.strictEqual(c.estado, 'descargando')
c.visible = false; c.buscar(); assert(c.visible && c.consultas === 1 && c._opciones().join() === 'Cancelar')     // no corta una descarga
c = armar({ red: false }); c.buscar(); c.terminarBusqueda(); assert(c._titulo().includes('No se pudo')); c.elegir('Probar de nuevo'); assert(c.visible && c.consultas === 2)
c = armar({ ventana: 2 }); c.buscar(); assert(c._titulo().includes('ventana principal') && !c.consultas); c.elegir('Página de descargas'); assert.strictEqual(c.abierto, 'U/latest')
c = armar({ os: 'linux' }); c.buscar(); assert(c._titulo().includes('página de descargas'))
c = armar({}); c.app.revisandoVersion = true; c.buscar(); c.terminarBusqueda(); let siguio = 0; c.app.seguirInicio = () => siguio++; c.elegir('Listo'); assert.strictEqual(siguio, 1)   // F5 mientras arranca
// La APK instalada y la publicada, sin mezclar con la pantalla
const g = n => src.match(new RegExp('^    function ' + n + '\\([\\s\\S]*?^    \\}', 'm'))[0]
const d = { console, Number, apkInstalada: 'v1.12.30.1', apkPublicada: '', consultaPublicada: '', apkAtrasada: false }; d.app = d; vm.createContext(d)
vm.runInContext(['numerosDeVersion', 'compararVersiones', 'publicadaDe', 'textoVersiones'].map(g).join('\n'), d)
const rel = (t, a = 'x.apk', o = {}) => ({ tag_name: t, assets: [{ name: a }], ...o })
assert.strictEqual(d.publicadaDe(JSON.stringify([rel('qml'), rel('v1.12.9.0'), rel('v1.12.30.2'), rel('v1.12.30.9', 'nota.txt'), rel('v2.1.1.1', 'x.apk', { draft: true })])), 'v1.12.30.2')
assert.strictEqual(d.publicadaDe('{"message":"límite"}'), ''); assert(d.textoVersiones().includes('no se pudo'))
d.apkPublicada = 'v1.12.30.2'; d.apkAtrasada = true; assert(/instalada: v1.12.30.1\nÚltima APK publicada: v1.12.30.2. Hay que/.test(d.textoVersiones()))
console.log('Buscar actualizaciones: bien')
