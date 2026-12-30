// node pruebas/versiones.js: la app escrita, ¿está en el equipo y es la última versión? Con -red compara con GitHub
const fs = require('fs'), os = require('os'), path = require('path'), assert = require('assert'), vm = require('vm'), { execSync } = require('child_process')
const src = fs.readFileSync(path.join(__dirname, '../Main.qml'), 'utf8')
const f = n => (src.match(new RegExp('^    function ' + n + '\\(.*\\}$', 'm')) || src.match(new RegExp('^    function ' + n + '\\([\\s\\S]*?^    \\}', 'm')))[0]
const U = 'https://github.com/nextsigner/', pasos = []
let red = {}, disco = {}, guardado = {}
const c = { console, unescape, encodeURIComponent, Int32Array, Date, guiNV: {}, uAppsList: ['ss sistema-solar ' + U + 'sistema-solar'], urlRunikStart: U + 'runik-start',
    carpetaRunik: () => '/r', commitsLeidos: {}, textoDesconocida: 'X', tiAppId: { text: '' }, bajada: {}, estadoApp: {},
    unikObj: { fileExist: a => a in disco, getFile: a => disco[a].replace(/\r/g, '') },
    cfgVersiones: { value: (k, d) => k in guardado ? guardado[k] : d, setValue: (k, v) => guardado[k] = v, sync() {} },
    fetchAppsList: (u, l) => { pasos.push(u); u in red ? l(true, red[u]) : l(false, '404') },
    btnActualizar: { run: () => pasos.push('BAJA') }, btnCargar: { clicked: () => pasos.push('CARGA') }, xCargarActualizar: { abrir: () => pasos.push('PREGUNTA') },
    tComparar: { stop() {}, start() { for (;;) { const x = this.cola.shift(); if (x && c.archivoIgual(this.carpeta + '/' + x.path, x.sha)) continue; return this.luego(!x) } } } }
c.app = c; vm.createContext(c)
vm.runInContext(['sinEspacios', 'urlDeCodigo', 'getGitHubZipUrl', 'datosDeApp', 'usarEscrita', 'ponerEstadoApp', 'textoEstado', 'shaGuardado', 'guardarSha', 'anotarBajada',
    'guardarBajada', 'pedirCommits', 'commitsDe', 'revisarApp', 'compararCarpeta', 'archivosParaComparar', 'archivoIgual', 'shaGit'].map(f).join('\n'), c)
// Firma igual a la de git, también con acentos, vacío y en los bordes de los bloques
const tmp = path.join(os.tmpdir(), 'sha.txt')
for (const t of ['', 'hola', 'ñandú 日本 😀\n', ...[54, 55, 56, 63, 64, 65, 119, 120].map(n => 'a'.repeat(n)), src]) {
    fs.writeFileSync(tmp, t); assert.strictEqual(c.shaGit(t), execSync('git hash-object --no-filters ' + tmp).toString().trim()) }
// Qué hace Enter
const enter = t => { c.tiAppId.text = t; pasos.length = 0; c.usarEscrita(); return pasos.join() }
assert.strictEqual(enter('ss'), 'BAJA'); assert.strictEqual(enter(U + 'zoolink'), 'BAJA')
disco['/r/zoolink-main/main.qml'] = 'v2\n'; disco['/r/sistema-solar-main/main.qml'] = 'x'; disco['/r/mia-main/main.qml'] = 'x'
assert.strictEqual(enter('ss'), 'PREGUNTA'); assert.strictEqual(enter('sistema-solar'), 'PREGUNTA'); assert.strictEqual(enter(U + 'zoolink.git/ '), 'PREGUNTA')
assert.strictEqual(enter('mia'), 'CARGA'); assert.strictEqual(c.datosDeApp('https://github.com/nextsigner').existe, false)
// Versión
const API = 'https://api.github.com/repos/nextsigner/zoolink/', A = c.datosDeApp(U + 'zoolink')
const com = n => ({ sha: 's' + n, commit: { committer: { date: '2026-12-0' + n + 'T10:00:00Z' }, message: 'Cambio ' + n + '\n\nmás' } })
const ver = () => { c.commitsLeidos = {}; let r; c.revisarApp(A, (q, k, x) => { r = q; c.ponerEstadoApp(q, k, x) }); return r }
assert.strictEqual(ver(), 'falla')                                                          // sin internet
red[API + 'commits?sha=main&per_page=30'] = JSON.stringify([com(3), com(2), com(1)])
const arbol = t => red[API + 'git/trees/s3?recursive=1'] = JSON.stringify({ tree: [{ type: 'blob', path: 'main.qml', size: 3, sha: c.shaGit(t) }, { type: 'blob', path: 'd.json', size: 3, sha: 'no' }] })
assert.strictEqual(ver(), 'falla')
arbol('v3\n'); assert.strictEqual(ver(), 'nueva'); assert(c.textoEstado().includes('Últimos cambios:\n• 03/12: Cambio 3\n')); assert(!guardado.zoolink)
arbol('v2\r\n'); assert.strictEqual(ver(), 'aldia'); assert.strictEqual(guardado.zoolink, 's3')
guardado.zoolink = 's1'; assert.strictEqual(ver(), 'nueva'); assert.strictEqual(c.estadoApp.cambios.length, 2); assert(c.textoEstado().includes('Estos son los cambios'))
c.anotarBajada(A); c.guardarBajada('zoolink'); assert.strictEqual(ver(), 'aldia')              // recién descargada
c.guardarBajada('otra'); assert.strictEqual(guardado.otra, '')
if (process.argv[2] === '-red') {                                                             // una copia de verdad: actual y con un cambio de atraso
    const D = path.resolve(process.argv[3]); red = new Proxy({}, { has: () => true, get: (_, u) => execSync(`curl -s '${u}'`, { maxBuffer: 1e8 }).toString() })
    c.unikObj = { fileExist: fs.existsSync, getFile: a => fs.readFileSync(a, 'utf8').replace(/\r/g, '') }; guardado = {}
    A.carpeta = D; A.url = U + path.basename(D); A.nombre = path.basename(D); const t = Date.now(); console.log(ver(), Date.now() - t, 'ms'); console.log(c.textoEstado())
}
console.log('Versión de cada app: bien')
