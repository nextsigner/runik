// node pruebas/id.js: el ID escrito en Runik se procesa sin espacios (Main.qml: sinEspacios, idEscrito, urlDeCodigo)
const fs = require('fs'), path = require('path'), assert = require('assert'), vm = require('vm')
const src = fs.readFileSync(path.join(__dirname, '../Main.qml'), 'utf8')
const f = n => src.match(new RegExp('^    function ' + n + '\\([\\s\\S]*?^    \\}', 'm'))[0]
const apps = JSON.parse(fs.readFileSync(path.join(__dirname, '../apps.json'), 'utf8'))
apps.forEach(a => assert(!/\s/.test(a.id), 'ID con espacios en apps.json: ' + a.id))
const c = { tiAppId: { text: '' }, Qt: { inputMethod: { commit() { c.tiAppId.text += c.pendiente; c.pendiente = '' } } }, pendiente: '',
            uAppsList: apps.map(a => `${a.id} repo ${a.url}`) }
c.app = c; vm.createContext(c); vm.runInContext(['sinEspacios', 'idEscrito', 'urlDeCodigo'].map(f).join('\n'), c)
const escribir = (t, pendiente = '') => { c.tiAppId.text = t; c.pendiente = pendiente; const r = c.idEscrito(); assert.strictEqual(c.tiAppId.text, r); return r }
const URL = 'https://github.com/nextsigner/juegos'
for (const t of ['juegos', 'juegos ', ' juegos', ' jue gos  ', 'juegos\u00a0', 'juegos\u200b\n']) assert.strictEqual(c.urlDeCodigo(escribir(t)), URL, JSON.stringify(t))
assert.strictEqual(c.urlDeCodigo(escribir('', 'juegos ')), URL)      // la palabra todavía a medio escribir en el teclado
assert.strictEqual(escribir(' ' + URL + ' '), URL); assert.strictEqual(escribir('   '), ''); assert.strictEqual(escribir('0 '), '0')
console.log('ID sin espacios: bien')
