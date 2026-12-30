# Plugins en C++ para Runik (objeto `plugins`)

Runik puede descargar y cargar librerías hechas en C++ con Qt **mientras está funcionando**, sin
volver a compilar la APK. El primero es
[runik-fluidsynth-plugin](https://github.com/nextsigner/runik-fluidsynth-plugin) (sonido MIDI).
También está [runik-audio-record-plugin](https://github.com/nextsigner/runik-audio-record-plugin)
(graba el micrófono en un archivo WAV y mezcla varias pistas; lo usa
[audio-mix](https://github.com/nextsigner/audio-mix)),
[runik-acm-plugin](https://github.com/nextsigner/runik-acm-plugin) (elige por qué salida suena cada
audio: parlante, Bluetooth, auriculares, USB o HDMI),
[runik-conexion-plugin](https://github.com/nextsigner/runik-conexion-plugin) (datos por USB OTG,
Bluetooth y BLE: Arduino, ESP32, ELM327, sensores),
[runik-stream-plugin](https://github.com/nextsigner/runik-stream-plugin) (transmite la pantalla en
vivo por RTMP, como OBS, y la graba en un .mp4 con voz; desde la 1.2.0, también solo la ventana de la app),
[runik-video-plugin](https://github.com/nextsigner/runik-video-plugin) (reproductor de video con mpv:
más formatos, subtítulos, pistas, M3U8 y cámaras),
[runik-swe-plugin](https://github.com/nextsigner/runik-swe-plugin) (Swiss Ephemeris: cálculos
astronómicos y astrológicos) y
[runik-vision-plugin](https://github.com/nextsigner/runik-vision-plugin) (reconoce objetos con la
cámara, sin internet: orienta a personas no videntes y vigila).

## Astronomía y astrología: siempre con runik-swe-plugin

Hasta la v1.12.29.1, Swiss Ephemeris venía dentro de la APK (`import swe 1.0`). Desde la **v1.12.30.0** no
está más: toda app que haga cálculos astronómicos o astrológicos carga runik-swe-plugin, con
`import runik.Swe`. Las funciones son las mismas. Lo más simple es copiar a la app su `CargadorSwe.qml`,
que carga el plugin, lo descarga si falta y avisa cuando está listo.

## Desde una app QML

| Miembro | Para qué |
|---|---|
| `plugins.cargar(nombre)` | Carga un plugin ya descargado. Devuelve `true` si quedó cargado. |
| `plugins.instalar(nombre)` | Lo descarga de GitHub y lo carga. Termina con la señal `instalado`. |
| `plugins.instalado(nombre, ok, error)` | Señal: terminó `instalar`. |
| `plugins.progreso(nombre, recibido, total)` | Señal: bytes descargados (`total` = -1 si no se sabe). |
| `plugins.error` | El último error, en texto. |
| `plugins.cargado(nombre)`, `plugins.descargado(nombre)` | Estado. |
| `plugins.version(nombre)` | Versión del plugin cargado. |
| `plugins.carpeta(nombre)` | Carpeta del repositorio descargado (para usar sus archivos). |
| `plugins.abi` | Procesador: `arm64-v8a`, `armeabi-v7a`... |

```qml
if (typeof plugins !== "undefined" && plugins.cargar("runik-fluidsynth-plugin"))
    sinte = Qt.createQmlObject("import runik.FluidSynth; FluidSynth { }", app)
```

## Cómo funciona

1. `instalar` baja el zip de la rama main a `Documents/runik/<nombre>-main`, como una app.
2. `cargar` toma `lib/<abi>/*.so` de esa carpeta. Android no deja cargar librerías desde Documents,
   así que la copia a la carpeta privada de Runik, de solo lectura.
3. La carga con `QPluginLoader` y llama a su función `registrar()`, que registra el módulo QML.

Si se descarga otra versión de un plugin que ya está cargado, se usa al cerrar y volver a abrir Runik.

## Hacer otro plugin

- Un repositorio de `github.com/nextsigner` (solo se descargan de esa cuenta: un plugin es código
  nativo con los mismos permisos que Runik). El nombre lleva letras, números, `-` y `_`.
- Un `QObject` con `Q_PLUGIN_METADATA(IID "org.unikode.runik.Plugin/1.0" FILE "../plugin.json")` y
  `Q_INVOKABLE bool registrar()`, que llama a `qmlRegisterType`.
- `TEMPLATE = lib`, `CONFIG += plugin`, compilado con el **mismo Qt** que Runik.
- El `.so` de cada procesador subido en `lib/arm64-v8a/` y `lib/armeabi-v7a/`.
- Solo puede usar módulos de Qt que ya vienen en la APK.
- No puede traer clases Java ni permisos: si hacen falta, van en Runik. Así están `Ble.java`, que usa
  runik-conexion-plugin, y `Captura.java`, que usa runik-stream-plugin.
- `cargar` toma la primera librería de `lib/<abi>`: si el plugin trae otras, van en otra carpeta y las
  abre él, desde la carpeta privada. Si se llaman como una de la APK (por ejemplo `libavcodec.so`, que
  trae Qt Multimedia) hay que cambiarles el nombre interno. Así lo hace runik-video-plugin.
- Un `README.md` que explique de qué se trata y cómo probarlo, con el enlace a
  [Runik Releases](https://github.com/nextsigner/runik/releases/latest).
