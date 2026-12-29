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
    'getAppsList', 'leerLista', 'listaDeJson', 'ejemplosDeGrupo', 'gruposDeEjemplos', 'renglonesApps'].map(f).join('\n'), c)
// red y apk: archivos que se pueden leer en cada lado
const leer = a => fs.readFileSync(path.join(__dirname, '..', a), 'utf8'), DOS = ['apps.json', 'ejemplos.json']
let red, apk, veces = 0
Object.assign(c, { statusText: {}, urlListas: '', leyendoListas: false, uEjemplos: [], usarAppsList: x => { c.uAppsList = x; veces++ },
    fetchAppsList: (u, luego) => { u = u.split('?')[0]; red.includes(u) ? luego(true, leer(u)) : luego(false, '404') } })
const delDisco = c.unikObj.getFile
c.unikObj.getFile = a => a.startsWith(':/') ? (apk.includes(a.slice(2)) ? leer(a.slice(2)) : 'error') : delDisco(a)
c.console = { log() {} }
const cargar = (r, a) => { red = r; apk = a; veces = 0; c.getAppsList(); assert.strictEqual(veces, 1); assert(!c.leyendoListas); return [c.uAppsJson.length, c.uEjemplos.length].join() }
assert.strictEqual(cargar([], []), '0,0'); assert.strictEqual(c.renglonesApps().length, 0)
assert.strictEqual(cargar(['apps.json'], ['apps.json']), '6,0')        // una APK anterior, si falla ejemplos.json
assert.strictEqual(cargar([], DOS), '6,12'); assert.strictEqual(cargar(DOS, []), '6,12')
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
const porId = {}
for (const a of [...c.uAppsJson, ...c.uEjemplos]) { assert(!/\s/.test(a.id)); assert(!porId[a.id] || porId[a.id] === a.url, 'código repetido: ' + a.id); porId[a.id] = a.url }
for (const r of ['im1', 'juegos', 'runik-iptv', 'flowcam']) assert(c.ejemplosDeGrupo('Ejemplos').some(a => a.url === U + r), r)
assert.strictEqual(c.ejemplosDeGrupo('Demos de plugins').length, 8)
const R = c.renglonesApps(), urls = R.filter(x => x.url).map(x => x.url)
assert.strictEqual(R.filter(x => x.titulo).map(x => x.titulo).join(), 'Ejemplos,Demos de plugins,Aplicaciones')
assert.strictEqual(new Set(urls).size, urls.length); assert.strictEqual(urls.length, 17)
assert.strictEqual(c.urlDeCodigo('im1'), U + 'im1'); assert.strictEqual(c.urlDeCodigo('ss'), U + 'sistema-solar')
console.log('Historial y listas de apps: bien')
