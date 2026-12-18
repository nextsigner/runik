# Runik: reglas para Claude

- La versión del APK la manejás vos. En cada cambio que haya que compilar (C++, Java, Main.qml,
  qrc, android/), corré `bash cambiar_version.sh` antes del commit y decile a Ricardo el número.
  Ver APK_RELEASE.md.
- Los cambios van directo a `main`.
- Cada cambio de Runik se anota en nextsigner/runik-help (`contenido.js`, `novedades`).
- Se compila con qmake (`runik.pro`).
