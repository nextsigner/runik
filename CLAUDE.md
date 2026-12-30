# Runik: reglas para Claude

- La versión del APK la manejás vos. En cada cambio que haya que compilar (C++, Java, Main.qml,
  qrc, android/), corré `bash cambiar_version.sh` antes del commit y decile a Ricardo el número.
  Ver APK_RELEASE.md.
- Cada cambio de la GUI (`Main.qml`) va también a nextsigner/runik-start con el mismo número de
  versión: después de `cambiar_version.sh`, correr `bash copiar_a_runik_start.sh` y subir los dos
  repositorios. Runik muestra siempre la GUI de runik-start, y la de la APK solo si no la pudo descargar, así que
  lo que se sube ahí les llega a todos. Tiene que andar también con APK anteriores: preguntar antes
  (`typeof`) por lo nuevo de C++. Ver ACTUALIZAR.md.
- Toda GUI para no videntes usa el doble toque de paula-fitness (1200 ms), nunca `onDoubleClicked`. En
  Main.qml es el componente `ToqueNV`.
- Una pantalla nueva en Main.qml tiene que tener su versión en `guiNV` (la GUI para no videntes).
- Los cambios van directo a `main`.
- Cada cambio de Runik se anota en nextsigner/runik-help (`contenido.js`, `novedades`).
- Cada plugin o app nueva lleva un README.md que explique de qué se trata y cómo probarlo, con los
  enlaces a https://github.com/nextsigner/runik/releases/latest y al propio repositorio.
- Toda app que necesite cálculos astronómicos o astrológicos carga runik-swe-plugin (con su `CargadorSwe.qml`),
  nunca `import swe`: Swiss Ephemeris no va en la APK. Ver PLUGINS.md.
- Se compila con qmake (`runik.pro`).
- Usuarios nuevos: cuando Ricardo pase un ID, se agrega en `instrucciones.json` (ver INSTRUCCIONES.md). Antes de
  subirlo, comprobar que el JSON sea válido: `node pruebas/usuario.js`. Este cambio no lleva versión nueva.
