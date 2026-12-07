# APK release con nombre por fecha

`apk_release.sh` copia el APK release firmado a `/home/ns/gd/apks` como
`runik_v<versión>.<mes>.<día>.<n>.apk`:

- **versión** = año − 2025 (2026 → v1, 2027 → v2)
- **n** = número de compilación de ese día, empieza en 0
- Ej.: el 7/12/2026, si ya existe `runik_v1.12.7.4.apk`, crea `runik_v1.12.7.5.apk`.
  Primera compilación del 1/1/2027: `runik_v2.1.1.0.apk`.

## Configurarlo en Qt Creator (una sola vez)
El APK firmado lo arma `androiddeployqt` en el último paso de compilación
("Build Android APK"), después de qmake y make, así que se copia con un paso propio:

1. **Proyectos** → kit de Android → **Compilar** (configuración *Release*).
2. En **Build Android APK**: activar **Firmar paquete** con tu keystore.
3. **Agregar paso de compilación** → **Paso de proceso personalizado**:
   - Comando: `/bin/sh`
   - Argumentos: `%{sourceDir}/apk_release.sh %{buildDir}`
   - Directorio de trabajo: `%{sourceDir}`
4. Dejarlo **debajo** de *Build Android APK* (con las flechitas).

En la salida de compilación aparece `apk_release: copiado a /home/ns/gd/apks/runik_v1.12.7.5.apk`.
En Debug (sin APK firmado) solo avisa y no corta la compilación.

A mano: `sh apk_release.sh <carpeta de compilación>`.
