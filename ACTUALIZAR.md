# Actualización de Runik desde la app

Al iniciar, una vez por día y antes de abrir nada, Runik consulta los
[Releases](https://github.com/nextsigner/runik/releases). Si hay una versión mayor que la instalada,
con APK para la misma arquitectura, pregunta:

- **Actualizar ahora**: descarga el APK, revisa tamaño y SHA-256 y abre el instalador de Android.
- **Ahora no**: vuelve a preguntar otro día.
- **No volver a avisar**: no pregunta más por esa versión. Cuando salga otra, avisa.

Mientras haya una versión nueva, el menú muestra **Actualizar Runik**. Sin internet no avisa nada, y
prueba de nuevo en el próximo inicio.

Android pide confirmar la instalación y, la primera vez, permitir que Runik instale aplicaciones.

Partes: `actualizador.cpp` (objeto `actualizador` en QML), `InstaladorApk.java` y `xVersion` en
`Main.qml`. Los nombres de los APK (`..._arm64-v8a.apk`, `..._armeabi-v7a.apk`) los pone
`deploy_to_release.sh`: si cambian, cambiar `finalApk()`.

## La GUI: Main.qml de la APK o runik-start
La pantalla de Runik puede actualizarse sin compilar otra APK. Está en dos lugares, con el mismo
contenido y cada uno con su versión:

| GUI | Versión |
|---|---|
| `Main.qml`, dentro de la APK | archivo `VERSION` |
| `main.qml` de [runik-start](https://github.com/nextsigner/runik-start), en `Documents/runik/runik-start-main` | archivo `version` |

Al encender, después de los términos, Runik lee la versión remota de runik-start (espera hasta 5 segundos):

| Situación | Qué hace |
|---|---|
| La remota es más nueva que la APK y la carpeta no la tiene | Descarga runik-start y lo abre |
| La remota es más nueva que la APK y la carpeta ya la tiene | Abre la de la carpeta, sin descargar |
| La remota no es más nueva que la APK | Sigue con la de la APK |
| Sin internet | Usa la más nueva entre la APK y la carpeta |
| La descarga falla o no avanza en 20 segundos, o el `main.qml` tiene errores | La de la carpeta si sirve y es más nueva, o la de la APK |

Con un ícono o un enlace se abre directo la aplicación, sin este paso. Con `-dev` se usa siempre la de la APK.

Para publicar una GUI: `bash cambiar_version.sh`, `bash copiar_a_runik_start.sh` y push de los dos repositorios.
El script copia también `UsuarioRunik.qml`, que `Main.qml` necesita al lado (y a `../juegos/comun`, si está).
