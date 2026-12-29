// node pruebas/historial.js: el historial muestra primero la última app usada, y la lista de apps (apps.json) está bien
const fs = require('fs'), path = require('path'), assert = require('assert'), vm = require('vm')
const src = fs.readFileSync(path.join(__dirname, '../Main.qml'), 'utf8')
const f = n => src.match(new RegExp('^    function ' + n + '\\([\\s\\S]*?^    \\}', 'm'))[0]
let disco = {}, avisos = []
const lm = { l: [], clear() { this.l = [] }, append(x) { this.l.push(x.dato) }, addItem: d => ({ dato: d }) }
const c = { console, lm, xHistorial: {}, l: t => avisos.push(t), uAppsList: [], uAppsJson: [],
    unikObj: { getPath: () => '/p', fileExist: a => a in disco, getFile: a => a in disco ? disco[a] : 'error', setFile(a, t) { disco[a] = t } } }
c.app = c; vm.createContext(c)
vm.runInContext(['sinEspacios', 'urlDeCodigo', 'lineasHistorial', 'claveHistorial', 'setHistorial', 'usadaCarpeta', 'delHistorial', 'getHistorial',
    'appsJsonALineas', 'appsDeGrupo', 'gruposDeApps'].map(f).join('\n'), c)
c.uAppsList = c.appsJsonALineas(fs.readFileSync(path.join(__dirname, '../apps.json'), 'utf8'))
const ver = () => { c.getHistorial(); return lm.l.join(' ') }
const U = 'https://github.com/nextsigner/', F = '/p/historial.txt'
assert.strictEqual(ver(), ''); assert.strictEqual(avisos.length, 1); assert(!c.xHistorial.visible)
disco[F] = `\n\n${U}a\n\n${U}b\n${U}juegos\n`                                   // como lo dejaban las versiones anteriores
assert.strictEqual(ver(), `${U}juegos ${U}b ${U}a`)
c.setHistorial(U + 'a'); assert.strictEqual(ver(), `${U}a ${U}juegos ${U}b`)    // usada de nuevo: arriba y una sola vez
c.setHistorial('juegos'); assert.strictEqual(ver(), `juegos ${U}a ${U}b`)       // el código es la misma app
c.usadaCarpeta('/sdcard/Documents/runik/b-main'); assert.strictEqual(ver(), `${U}b juegos ${U}a`)
c.usadaCarpeta('/sdcard/otra'); assert.strictEqual(ver(), `${U}b juegos ${U}a`)
c.delHistorial('juegos'); assert.strictEqual(ver(), `${U}b ${U}a`)
assert.strictEqual(disco[F], `${U}a\n${U}b\n`)
const A = c.uAppsJson
assert.strictEqual(new Set(A.map(a => a.id)).size, A.length, 'códigos repetidos')
for (const r of ['im1', 'juegos', 'runik-iptv', 'flowcam']) assert(c.appsDeGrupo('').some(a => a.url === U + r), r)
assert.deepStrictEqual([...c.gruposDeApps()], ['Demos de plugins']); assert.strictEqual(c.appsDeGrupo('Demos de plugins').length, 8)
console.log('Historial y lista de apps: bien')
