#!/bin/bash
# Copia el APK release firmado de Runik a /home/ns/gd/apks con el nombre
#   runik_<versión>_<arquitectura>.apk     (ej. runik_v1.12.18.0_arm64-v8a.apk)
# La versión es la del archivo VERSION, que define Claude (ver APK_RELEASE.md).
#
# Uso: bash apk_release.sh <carpeta de compilación>
# En Qt Creator va como paso propio DESPUÉS de "Build Android APK".
# Variable para probar: DESTINO.

set -e

CARPETA="${1:-.}"
DESTINO="${DESTINO:-/home/ns/gd/apks}"
VERSION=$(tr -d ' \r\n' < "$(dirname "$0")/VERSION")

# APK firmado más nuevo de la carpeta de compilación
APK=$(find "$CARPETA" -type f -name '*release-signed.apk' -printf '%T@ %p\n' 2>/dev/null \
      | sort -n | tail -n 1 | cut -d' ' -f2-)
if [ -z "$APK" ]; then
    echo "apk_release: no encontré ningún *release-signed.apk en $CARPETA"
    echo "apk_release: ¿compilaste en Release con 'Firmar paquete' activado?"
    exit 0   # no corta la compilación (por ejemplo, en Debug)
fi

# Arquitectura: la de la librería de Runik que trae adentro
LISTA=$(unzip -l "$APK")
case "$LISTA" in
    *lib/arm64-v8a/*)   ARQ=_arm64-v8a ;;
    *lib/armeabi-v7a/*) ARQ=_armeabi-v7a ;;
    *)                  ARQ= ;;
esac

mkdir -p "$DESTINO"
NOMBRE="runik_$VERSION$ARQ.apk"
cp "$APK" "$DESTINO/$NOMBRE"
echo "apk_release: $APK"
echo "apk_release: copiado a $DESTINO/$NOMBRE"
