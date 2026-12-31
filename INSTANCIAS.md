# Varias instancias de Runik a la vez

Runik puede tener hasta **3 apps QML abiertas al mismo tiempo**, por ejemplo
`sistema-solar` en una ventana y `zoolar` en otra (pantalla dividida).

## Cómo funciona

- **Ranura 1**: el Runik de siempre (la actividad principal).
- **Ranuras 2 y 3**: copias completas de Runik que corren cada una en su propio
  proceso de Android (`org.unikode.runik:inst2` y `:inst3`), con su propio motor
  QML, su propio directorio actual y sus propias rutas de módulos. Están
  declaradas en `android/AndroidManifest.xml` y las clases están en
  `android/src/org/unikode/runik/RunikInstancia2.java` y `RunikInstancia3.java`.
- La app a abrir se pasa con el mismo extra `runik_param` que usan los accesos
  directos (`folder=...` o `git=...`), así que `Main.qml` la carga igual que
  desde un ícono.
- Al abrir, Android intenta ponerla **al lado** de la actual (pantalla
  dividida). Si el equipo no lo hace solo, se puede armar la pantalla dividida
  desde el botón de apps recientes: cada ranura aparece como una tarjeta
  aparte ("runik 2", "runik 3").
- Si una ranura ya tiene una app abierta y se pide otra en esa ranura, la
  anterior se cierra y arranca la nueva.

## Desde la interfaz de Runik

En `Main.qml` está el botón **Otra ventana**: abre la app escrita en el campo
de texto (url de GitHub o código de la lista) en la primera ranura libre. Si
la app ya está descargada usa la carpeta local; si no, la descarga.

## Desde cualquier app QML

El objeto global `instancias` está disponible en todas las apps:

```qml
// Abrir otro repo de GitHub en otra ventana
instancias.abrirGit("https://github.com/nextsigner/zoolar")

// Abrir una carpeta ya descargada (que tenga main.qml)
instancias.abrirCarpeta(unik.getPath(3) + "/runik/sistema-solar-main")

// Elegir la ranura (2 o 3)
instancias.abrirGit("https://github.com/nextsigner/sistema-solar", 3)

instancias.numero          // 1, 2 o 3: en qué ranura corre esta app
instancias.maximo          // 3
instancias.estaAbierta(2)  // true si la ranura 2 está corriendo
instancias.cerrar(3)       // cierra la ranura 3
```

Las funciones `abrir...` devuelven el número de ranura usada (0 si falló).
Para que una app funcione también en versiones viejas de Runik, conviene
preguntar antes: `if (typeof instancias !== 'undefined') ...`

## Escritorio (GNU/Linux)

`instancias.abrir...` lanza otro proceso de Runik con
`-runik_param=folder=...` (o `git=...`) y `-instancia=N`. Hay hasta 4 ventanas:
se usa la primera ranura libre, y si no queda ninguna `abrir...` devuelve 0.
`estaAbierta()` y `cerrar()` también funcionan.

La app_id de cada ventana es `runik-N`. En Runik Linux el programa `mosaico` las usa
para repartir el ancho de la pantalla: 1 ventana entera, 2 mitades, 3 tercios, 4
cuartos. Al cerrar una, las demás se agrandan. Antes de moverlas, `mosaico` escribe
`$XDG_RUNTIME_DIR/mosaico` y Runik saca sus ventanas de pantalla completa.

## A tener en cuenta

- Cada instancia usa memoria propia (Qt + QML + Quick3D por proceso).
- La configuración de la pantalla de Runik (`Settings` de `Main.qml`) es
  separada por ranura. Los `Settings` propios de cada app QML se comparten
  entre instancias si las dos son la misma app.
- Para sumar una ranura 4: copiar `RunikInstancia3.java` como
  `RunikInstancia4.java`, copiar su bloque `<activity>` del manifest cambiando
  `3` por `4`, y subir `maximo()` en `instancias.h`.

## Elegir la pantalla (2 monitores o más)

Al abrir una app en otra ventana (botón "Otra ventana" o enlaces con `?param=window`),
Runik mira cuántas pantallas hay. Si hay 2 o más (por ejemplo el celular y la TV con
Smart Connect / Ready For, o dos monitores en la PC), pregunta en cuál abrirla.

```qml
instancias.pantallas()                         // [{id, nombre, ancho, alto}, ...]
instancias.abrirEnPantalla("git=https://github.com/nextsigner/movete", id)
```

- Android: `id` es el número de pantalla de Android (`RunikPantallas.java`). Si esa
  pantalla no acepta ventanas de apps (por ejemplo una pantalla solo duplicada), la
  ventana se abre en la normal.
- Escritorio: `id` es la posición en la lista de pantallas de Qt; la otra instancia se
  lanza con `-pantalla=N` y sus ventanas se centran en esa pantalla.

## Escritorio de Android: lugar y tamaño de la ventana

Desde la v1.12.30.1. En un escritorio (Smart Connect, Ready For, DeX) las ventanas son libres, y se puede abrir otra
en un lugar y con un tamaño dados. Lo usa Zoolink con Ctrl + P.

```qml
let p = instancias.pantallaActual()   // {id, ancho, alto, x, y, w, h, escritorio}
// x, y, w y h: la parte útil, sin la barra de tareas. escritorio: verdadero en una TV, un monitor o una ventana libre
if (p.escritorio)
    instancias.abrirEnArea("folder=" + carpeta, p.id, p.x, p.y, Math.round(p.h * 9 / 16), p.h)
```

Android no deja que una ventana ya abierta se cambie el tamaño sola: por eso se abre otra. Si el equipo no tiene
ventanas libres, se abre a pantalla completa.
