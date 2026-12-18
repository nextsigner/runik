#!/bin/bash
# Pone el número de versión de Runik. Lo corre Claude en cada cambio que se vaya a compilar.
#   bash cambiar_version.sh             -> número siguiente para hoy
#   bash cambiar_version.sh v1.12.18.0  -> ese número
# Versión: v<año-2025>.<mes>.<día>.<n>   (n = número de versión de ese día, empieza en 0)
# Escribe VERSION y android/AndroidManifest.xml (versionName y versionCode).
# Para el día se usa la hora de Argentina. FECHA=AAAA-MM-DD la cambia, para probar.
set -e
cd "$(dirname "$0")"
export TZ=America/Argentina/Buenos_Aires
ANTES=$(tr -d ' \r\n' < VERSION 2>/dev/null || true)
VERSION="$1"
if [ -z "$VERSION" ]; then
    read -r A M D <<< "$(date -d "${FECHA:-now}" '+%Y %-m %-d')"
    DIA="v$((A - 2025)).$M.$D"
    N=0
    [ "${ANTES%.*}" = "$DIA" ] && N=$(( ${ANTES##*.} + 1 ))
    VERSION="$DIA.$N"
fi
if ! [[ "$VERSION" =~ ^v([0-9]+)\.([0-9]+)\.([0-9]+)\.([0-9]+)$ ]]; then
    echo "Versión no válida: $VERSION (ejemplo: v1.12.18.0)"; exit 1
fi
# versionCode: año, mes, día y n, dos cifras cada uno (v1.12.18.0 -> 1121800).
# Android exige que crezca siempre: si baja, no deja instalar.
CODIGO=$(printf '%d%02d%02d%02d' "${BASH_REMATCH[@]:1:4}")
M=android/AndroidManifest.xml
sed -i -E "s/android:versionName=\"[^\"]*\"/android:versionName=\"$VERSION\"/; s/android:versionCode=\"[^\"]*\"/android:versionCode=\"$CODIGO\"/" "$M"
echo "$VERSION" > VERSION
echo "Runik ${ANTES:-(sin versión)} -> $VERSION (versionCode $CODIGO)"
