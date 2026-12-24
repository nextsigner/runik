# Versión de Runik y publicación del APK

## Número de versión
`v<año − 2025>.<mes>.<día>.<n>`, por ejemplo `v1.12.18.0`:

- **año − 2025**: 2026 → v1, 2027 → v2.
- **n**: número de versión de ese día, empieza en 0.

**Lo define Claude** con `bash cambiar_version.sh` en cada cambio de Runik que haya que compilar.
Queda en el archivo `VERSION` y en `android/AndroidManifest.xml` (`versionName` y `versionCode`)
y llega con `git pull`. El `versionCode` sale de la versión (v1.12.18.0 → 1121800) y siempre tiene
que crecer: si baja, Android no deja instalar.

## Publicar
1. `git pull`
2. Compilar en Release, con el paquete firmado, para cada arquitectura.
3. `bash deploy_to_release.sh`: informa la versión, dice de cada APK si está BIEN, VIEJO o FALTA, y los
   sube a Releases. Pregunta solo si se publica también el de 32 bits y si se sigue.

**Publicar las dos arquitecturas**: los equipos de 32 bits solo reciben el aviso de actualización
si el release trae el APK `armeabi-v7a`.

**Firmar cada arquitectura siempre con su misma clave.** Los APK de 64 y de 32 bits publicados en
2026 están firmados con claves distintas. Android solo instala encima un APK con la misma firma, así
que si cambia, esos equipos no se pueden actualizar sin desinstalar Runik.

## Copia automática a /home/ns/gd/apks (opcional, en Qt Creator)
`apk_release.sh` copia el APK firmado como `runik_<versión>_<arquitectura>.apk`:

1. **Proyectos** → kit de Android → **Compilar** (configuración *Release*).
2. En **Build Android APK**: activar **Firmar paquete** con tu keystore.
3. **Agregar paso de compilación** → **Paso de proceso personalizado**:
   - Comando: `/bin/bash`
   - Argumentos: `%{sourceDir}/apk_release.sh %{buildDir}`
   - Directorio de trabajo: `%{sourceDir}`
4. Dejarlo **debajo** de *Build Android APK*.

En Debug (sin APK firmado) solo avisa y no corta la compilación.
