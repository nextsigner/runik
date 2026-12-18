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
