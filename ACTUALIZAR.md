# Actualización de Runik desde la app

Al iniciar, una vez por día y antes de abrir nada, Runik consulta los
[Releases](https://github.com/nextsigner/runik/releases). Si hay una versión mayor que la instalada,
con APK para la misma arquitectura, pregunta:

- **Actualizar ahora**: descarga el APK, revisa tamaño y SHA-256 y abre el instalador de Android.
- **Ahora no**: vuelve a preguntar otro día.
- **No volver a avisar**: no pregunta más por esa versión. Cuando salga otra, avisa.

Sin internet no avisa nada, y prueba de nuevo en el próximo inicio.

**F5**, o el primer ítem del menú, comprueba en el momento, aunque ya se haya revisado hoy o se haya elegido *No volver
a avisar*. El ítem está siempre: dice **Buscar actualizaciones** o, si ya se sabe que hay una versión nueva, **Actualizar
Runik**. En el modo para no videntes está en *Más opciones*. Contesta que Runik está actualizado, que hay una versión
nueva o que no se pudo comprobar. Es `xVersion.buscar()`: borra la clave `dia` de los ajustes de `actualizador.cpp` y
llama a `revisarDelDia()`, así que anda también con las APK anteriores. Abajo de la
pantalla principal están, por separado, la APK instalada (la que dice Android), la última APK publicada en los Releases y
la versión de runik-start. F5 vale solo en la pantalla de Runik, porque las
aplicaciones tienen el suyo. En las ventanas 2 y 3 y en la PC muestra el enlace a la página de descargas.

Android pide confirmar la instalación y, la primera vez, permitir que Runik instale aplicaciones.

Partes: `actualizador.cpp` (objeto `actualizador` en QML), `InstaladorApk.java` y `xVersion` en
`Main.qml`. Los nombres de los APK (`..._arm64-v8a.apk`, `..._armeabi-v7a.apk`) los pone
`deploy_to_release.sh`: si cambian, cambiar `finalApk()`.

## La GUI es siempre la de runik-start

La pantalla de Runik es el `main.qml` de [runik-start](https://github.com/nextsigner/runik-start), que se actualiza sin
compilar otra APK. El `Main.qml` de la APK tiene el mismo contenido, pero no se muestra: al encender aparece
"Iniciando Runik" (`xInicio`) mientras busca, descarga y abre la última. Solo se usa como respaldo.

| Situación | Qué pantalla abre |
|---|---|
| Hay una más nueva en runik-start, o no hay ninguna guardada | La descarga y la abre |
| La guardada ya es la última | La guardada, sin descargar |
| Sin internet, o la descarga falla o no avanza en 20 segundos | La guardada, aunque sea anterior |
| Lo mismo, y no hay ninguna guardada (el primer inicio) | La de la APK |
| La guardada está dañada | La descarga de nuevo. Si no se puede, la de la APK |

- Los términos, la pregunta de accesibilidad y el aviso de APK nueva también los muestra runik-start.
- Con un ícono o un enlace hace lo mismo y después abre la aplicación. Espera la respuesta 2 segundos en lugar de 5, para no demorarla.
- Con `-dev` o `-folder` se usa siempre la de la APK.
- Se guarda en la carpeta privada de Runik (`files/gui/runik-start-main`), que no necesita el permiso de archivos.

### APK anteriores

| APK | Qué hace |
|---|---|
| Hasta la v1.12.18.0 | Muestra su propia pantalla. Para ver la nueva hay que abrir `https://github.com/nextsigner/runik-start` |
| v1.12.19.2 a v1.12.24.1 | Abre la de runik-start si es más nueva que la suya. La guarda en `Documents/runik/runik-start-main` |
| v1.12.24.2 en adelante | Lo de arriba |

Para publicar una GUI: `bash cambiar_version.sh`, `bash copiar_a_runik_start.sh` y push de los dos repositorios.
El script copia también `UsuarioRunik.qml`, que `Main.qml` necesita al lado (y a `../juegos/comun`, si está).

## Versión de cada aplicación

Cuando se escribe una dirección o un código, Runik mira si la carpeta `<repo>-main` está en el equipo:

- **No está:** el botón dice **Descargar**, Cargar queda apagado y Enter la baja sin preguntar.
- **Está:** consulta los últimos 30 commits de `main` en la API de GitHub y dice si es la última versión o cuáles son los
  cambios (el primer renglón de cada commit: conviene que se entienda). Enter pregunta ¿Cargar o Actualizar?

Runik anota al descargar el commit de cada carpeta (ajustes, grupo `versiones-apps`). Si la carpeta es de antes, compara
los `.qml`, `.js`, `.txt` y `.md` con las firmas de git; los `.json` no, porque las aplicaciones guardan datos ahí. En ese
caso muestra los últimos cambios, sin saber cuáles exactamente faltan. GitHub permite 60 consultas por hora sin cuenta: si
se pasa, avisa que no se pudo comprobar. Ver `revisarApp()` en `Main.qml` y `node pruebas/versiones.js`.

## Teclado en la pantalla de Runik

Tab y Shift+Tab recorren todo lo que tenga `activeFocusOnTab`, solo dentro de lo que está abierto (`moverFoco()`). Un botón
nuevo que no sea `BotonVerde` ni `BotonRedondo` tiene que poner esa propiedad y `Keys.onPressed` con `app.esElegir(e)`, y
un diálogo nuevo tiene que estar en `panelAbierto()`. Escape sale del campo de texto; fuera de él pregunta si cerrar.
