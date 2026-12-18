# Runik: reglas para Claude

- La versión del APK la manejás vos. En cada cambio que haya que compilar (C++, Java, Main.qml,
  qrc, android/), corré `bash cambiar_version.sh` antes del commit y decile a Ricardo el número.
  Ver APK_RELEASE.md.
- Los cambios van directo a `main`.
- Cada cambio de Runik se anota en nextsigner/runik-help (`contenido.js`, `novedades`).
- Cada plugin o app nueva lleva un README.md que explique de qué se trata y cómo probarlo, con los
  enlaces a https://github.com/nextsigner/runik/releases/latest y al propio repositorio.
- Se compila con qmake (`runik.pro`).
