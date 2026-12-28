// node pruebas/usuario.js: revisa instrucciones.json y prueba las funciones de UsuarioRunik.qml
const fs = require('fs'), path = require('path'), assert = require('assert'), vm = require('vm')
const raiz = path.join(__dirname, '..')
const lista = JSON.parse(fs.readFileSync(path.join(raiz, 'instrucciones.json'), 'utf8'))
assert(lista && typeof lista === 'object' && !Array.isArray(lista))
const ids = Object.keys(lista).map(k => k.padStart(8, '0'))
ids.forEach(k => assert(/^\d{8}$/.test(k), 'ID no válido: ' + k))
assert.strictEqual(new Set(ids).size, ids.length, 'hay un ID repetido')

for (const k in lista) {
    const inv = (lista[k].juegos || {}).invitacion
    if (inv) assert(inv.de && /^https:\/\/github\.com\/nextsigner\/juegos\?\S*juego=\w+&servidor=\S+$/.test(inv.enlace), 'invitación mal escrita: ' + k)
}

const src = fs.readFileSync(path.join(raiz, 'UsuarioRunik.qml'), 'utf8')
const funciones = src.match(/^    function (?:.*\}$|[\s\S]*?^    \})/mg).join('\n')
function celular() {        // un celular: su configuración guardada dura entre inicios
    const guardado = {}, envios = []
    return { guardado, envios, abrir(bloque, estado, texto, pushover = 200) {
        const c = { console: { log() {} }, JSON, Math, Date, Number, String, Array, encodeURIComponent,
            bloque, desde: bloque, url: 'u', idUsuario: '', nombre: '', faltaNombre: false, instrucciones: {}, qml: '',
            esperando: false, listos: 0, listo() { c.listos++ },
            cfg: { value: (k, d) => k in guardado ? guardado[k] : d, setValue: (k, v) => { guardado[k] = v }, sync() {} },
            cfgJuegos: { value: (k, d) => d }, tEspera: { restart() {}, stop() {} },
            XMLHttpRequest: function () {
                this.open = (m) => { this.m = m }; this.setRequestHeader = () => {}
                this.send = (d) => {
                    this.readyState = 4
                    if (this.m === 'POST') { envios.push(decodeURIComponent(d.split('message=')[1])); this.status = pushover }
                    else { this.status = estado; this.responseText = texto }
                    this.onreadystatechange()
                }
            } }
        c.XMLHttpRequest.DONE = 4
        c.r = c
        vm.createContext(c)
        vm.runInContext(funciones, c)
        c.revisar()
        assert.strictEqual(c.listos, 1)
        return c
    } }
}
let t = celular(), c = t.abrir('runik', 200, '{}')
const id = c.idUsuario
assert(/^\d{8}$/.test(id)); assert(c.faltaNombre)
assert.strictEqual(t.envios.length, 1); assert(t.envios[0].includes(id))
c = t.abrir('juegos', 200, '{}')                    // mismo ID, sin repetir el aviso
assert.strictEqual(c.idUsuario, id); assert.strictEqual(t.envios.length, 1); assert(c.faltaNombre)
assert.strictEqual(c.guardarNombre('   '), '')
assert.strictEqual(c.guardarNombre('  Ana   María '), 'Ana María')
assert.strictEqual(t.envios.length, 2); assert(t.envios[1].includes(id) && t.envios[1].includes('Ana María'))
c = t.abrir('runik', 200, '{}'); assert(!c.faltaNombre); assert.strictEqual(t.envios.length, 2)
const reg = JSON.stringify({ [id]: { nombre: 'X', runik: { autoLoad: true, qml: ['Timer {', '}'] } } })
c = t.abrir('runik', 200, reg)
assert.strictEqual(c.instrucciones.autoLoad, true); assert.strictEqual(c.qml, 'import QtQuick\nTimer {\n}')
c = t.abrir('juegos', 200, reg); assert.strictEqual(c.qml, ''); assert.strictEqual(c.instrucciones.autoLoad, undefined)
c = t.abrir('runik', 0, ''); assert.strictEqual(c.instrucciones.autoLoad, true)      // sin internet: las últimas
c = t.abrir('runik', 200, '{}'); assert.strictEqual(c.instrucciones.autoLoad, undefined)
for (const [e, x] of [[0, ''], [404, 'no'], [200, '{mal'], [200, '[]']]) {           // no se sabe: ni avisa ni pregunta
    t = celular(); c = t.abrir('runik', e, x); assert(!c.faltaNombre); assert.strictEqual(t.envios.length, 0)
}
t = celular(); t.abrir('runik', 200, '{}', 0); t.abrir('runik', 200, '{}'); assert.strictEqual(t.envios.length, 2)   // falló: reintenta
t = celular(); t.guardado.id = '00000111'
c = t.abrir('runik', 200, '{"0000111":{"nombre":"Beto"}}')      // ceros de menos en el archivo
assert(!c.faltaNombre); assert.strictEqual(c.nombre, 'Beto'); assert.strictEqual(t.envios.length, 0)
console.log('Bien. Usuarios registrados: ' + ids.length)
