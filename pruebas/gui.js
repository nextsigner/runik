// node pruebas/gui.js: qué pantalla abre la APK (Main.qml: elegirGui, resolverGui, sinGuiNueva)
const fs = require('fs'), path = require('path'), assert = require('assert'), vm = require('vm')
const src = fs.readFileSync(path.join(__dirname, '../Main.qml'), 'utf8')
const f = n => src.match(new RegExp('^    function ' + n + '\\([\\s\\S]*?^    \\}', 'm'))[0]
const codigo = ['usarRunikStart', 'carpetaRunik', 'carpetaGui', 'leerVersion', 'guiGuardada', 'numerosDeVersion', 'compararVersiones',
    'decidirGui', 'elegirGui', 'resolverGui', 'sinGuiNueva', 'abrirGuiGuardada'].map(f).join('\n')
const P = '/priv/gui/runik-start-main', D = '/doc/runik/runik-start-main'
// disco: {carpeta: version}; remota: '' sin respuesta; baja: versión que trae la descarga, o '' si falla
function encender({ disco = {}, remota = '', baja = '', danadas = [], param = '', args = [], start = false }) {
    const pasos = []; let rota = {}
    danadas.forEach(c => rota[c] = true)
    const c = { console: { log() {} }, Date, Number, Component: { Ready: 1 },
        Qt: { platform: { os: 'android' }, application: { arguments: ['runik', ...args] },
              createComponent: a => ({ status: rota[a.slice(7).replace('/main.qml', '')] ? 3 : 1, errorString: () => 'x', destroy() {} }) },
        unikObj: { getPath: n => n === 3 ? '/doc' : '/priv', getRunikLaunchParameter: () => param, cd() {},
                   fileExist: a => a.slice(0, a.lastIndexOf('/')) in disco, getFile: a => disco[a.slice(0, a.lastIndexOf('/'))] + '\n',
                   downloadGitHubZip() { pasos.push('baja'); c.app.bajandoGui = false
                       if (baja) { disco[P] = baja; delete rota[P]; if (c.abrirGuiGuardada()) return }
                       c.sinGuiNueva() } },
        unik: { clearComponentCache() {} }, xDescarga: { iniciar() {} }, tElegirGui: { start() {}, stop() {} }, tBajarGui: { start() {}, stop() {} },
        getGitHubZipUrl: u => u, arrancar: () => pasos.push('apk'), abrirQml: a => pasos.push(a.replace('/main.qml', '')),
        fetchAppsList: (u, luego) => { pasos.push('pregunta'); luego(remota !== '', remota) } }
    c.app = c; c.isRunikStart = start; c.close = () => {}; c.urlRunikStart = c.urlVersionStart = ''
    vm.createContext(c); vm.runInContext(codigo, c)
    if (c.usarRunikStart()) c.elegirGui(); else c.arrancar()
    assert(!c.eligiendoGui && !c.bajandoGui, 'quedó tapada')
    return pasos.join(' ')
}
const V1 = 'v1.12.24.1', V2 = 'v1.12.24.2'
assert.strictEqual(encender({ remota: V2, baja: V2 }), `pregunta baja ${P}`)                         // primer inicio
assert.strictEqual(encender({}), 'pregunta baja apk')                                               // primer inicio sin internet
assert.strictEqual(encender({ baja: V2 }), `pregunta baja ${P}`)                                     // tardó la versión, pero hay internet
assert.strictEqual(encender({ disco: { [P]: V2 }, remota: V2 }), `pregunta ${P}`)                    // ya es la última
assert.strictEqual(encender({ disco: { [P]: V1 }, remota: V2, baja: V2 }), `pregunta baja ${P}`)     // hay una más nueva
assert.strictEqual(encender({ disco: { [P]: V1 }, remota: V2 }), `pregunta baja ${P}`)               // falla la descarga: la anterior
assert.strictEqual(encender({ disco: { [P]: V1 } }), `pregunta ${P}`)                                // sin internet: la anterior
assert.strictEqual(encender({ disco: { [D]: V1 } }), `pregunta ${D}`)                                // la que dejó una APK anterior
assert.strictEqual(encender({ disco: { [D]: V1, [P]: V2 } }), `pregunta ${P}`)
assert.strictEqual(encender({ disco: { [D]: 'error' } }), 'pregunta baja apk')                       // runik-start viejo, sin versión
assert.strictEqual(encender({ disco: { [P]: V2 }, remota: V2, baja: V2, danadas: [P] }), `pregunta baja ${P}`)   // dañada
assert.strictEqual(encender({ disco: { [P]: V2 }, danadas: [P] }), 'pregunta baja apk')
assert.strictEqual(encender({ disco: { [P]: V1 }, remota: V2, baja: V2, param: 'git=x' }), `pregunta baja ${P}`)   // ícono
assert.strictEqual(encender({ remota: V2, baja: V2, param: 'git=x' }), `pregunta baja ${P}`)
assert.strictEqual(encender({ remota: V2, args: ['-dev'] }), 'apk'); assert.strictEqual(encender({ remota: V2, start: true }), 'apk')
console.log('GUI: bien')
