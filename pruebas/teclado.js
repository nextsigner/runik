// node pruebas/teclado.js: Tab, Shift+Tab y Escape, con una pantalla de mentira
const fs = require('fs'), path = require('path'), assert = require('assert'), vm = require('vm')
const src = fs.readFileSync(path.join(__dirname, '../Main.qml'), 'utf8')
const f = n => src.match(new RegExp('^    function ' + n + '\\([\\s\\S]*?^    \\}', 'm'))[0]
const P = 'xNoVidente xVersion xCerrar xElegirPantalla xFalloDescarga xLog xDescarga xCargarActualizar xNombreUsuario xAutoAbrir xTerminos xAjustes xApps xHistorial xAcercaDe xComoSeUsa xContacto xMenu'.split(' ')
const it = (nombre, y, x, o = {}) => { const i = { nombre, y, x, width: 10, height: 10, visible: true, enabled: true, activeFocusOnTab: !o.children, children: [], ...o,
    forceActiveFocus() { c.activeFocusItem = i }, mapToItem: () => ({ y: i.y }) }; i.children.forEach(h => h.parent = i); return i }
const c = { Math, Qt: { TabFocusReason: 1, inputMethod: { hide() {} }, quit: () => c.salio = true }, fs: 1, activeFocusItem: null, itemTab: null, nv: false, guiNV: { activa: false } }
P.forEach(p => c[p] = { visible: false, children: [] })
const ti = c.tiAppId = it('texto', 0, 0), menu = it('menu', 5, 0), der = it('col', 6, 90, { children: [it('apagar', 0, 0), it('reloj', 9, 0)] })
const cargar = it('cargar', 20, 0), act = it('actualizar', 20, 30); c.btnApps = it('apps', 30, 0)
c.contentItem = it('raiz', 0, 0, { children: [it('xApp', 40, 0, { children: [ti, act, cargar, c.btnApps, it('oculto', 25, 0, { visible: false })] }), der, menu] })
Object.defineProperty(c.xCerrar, 'elegir', { value: n => { if (n === 0) c.salio = true; else c.xCerrar.visible = false } }); c.xCerrar.abrir = () => c.xCerrar.visible = true
ti.focus = true; ti.deselect = () => {}; Object.defineProperty(ti, 'activeFocus', { get: () => c.activeFocusItem === ti }); Object.defineProperty(ti, 'focus', { set: v => { if (!v) c.activeFocusItem = null } })
c.app = c; vm.createContext(c); vm.runInContext(['panelAbierto', 'enfocables', 'moverFoco', 'enfocar', 'soltarFoco'].map(f).join('\n'), c)
const tab = n => { c.moverFoco(n); return c.activeFocusItem.nombre }, vuelta = []
for (let i = 0; i < 8; i++) vuelta.push(tab(1))
assert.strictEqual(vuelta.join(), 'texto,cargar,actualizar,apps,menu,apagar,reloj,texto')
assert.strictEqual(tab(-1), 'reloj')
cargar.enabled = false; c.activeFocusItem = ti; assert.strictEqual(tab(1), 'actualizar'); cargar.enabled = true       // sin nada para cargar
// Con una lista abierta no sale de ella, y se desplaza hasta el que tiene el foco
const cont = it('cont', 0, 0, { children: [it('a', 0, 0), it('b', 50, 0), it('c', 100, 0)] })
const lista = it('lista', 10, 0, { children: [cont], contentY: 0, contentHeight: 110, height: 40, contentItem: cont })
c.xApps = it('xApps', 0, 0, { children: [it('cerrar', 60, 0), lista] })
assert.strictEqual([1, 1, 1].map(tab).join(), 'a,b,c'); assert.strictEqual(lista.contentY, 70); assert.strictEqual([1, 1].map(tab).join(), 'cerrar,a'); assert.strictEqual(lista.contentY, 0)
c.xApps.visible = false; c.xDescarga.visible = true; c.moverFoco(1); assert.strictEqual(c.activeFocusItem.nombre, 'a'); c.xDescarga.visible = false
// Escape: sale del texto; afuera del texto, pregunta; en la pregunta, vuelve
const i = src.indexOf("sequence: 'Esc'"), a = src.indexOf('onActivated: {', i) + 13
vm.runInContext('function esc()' + src.slice(a, src.indexOf('\n        }\n', a) + 10), c)
c.activeFocusItem = ti; c.esc(); assert(!c.activeFocusItem && !c.xCerrar.visible); c.esc(); assert(c.xCerrar.visible); c.esc(); assert(!c.xCerrar.visible && !c.salio)
c.xMenu.visible = true; c.esc(); assert(!c.xMenu.visible && !c.xCerrar.visible)
console.log('Teclado: bien')
