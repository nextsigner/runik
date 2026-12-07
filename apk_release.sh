#!/bin/sh
# Copia el APK release firmado de Runik a /home/ns/gd/apks con el nombre
#   runik_v<versión>.<mes>.<día>.<n>.apk
#   versión = año - 2025 (2026 -> v1, 2027 -> v2)
#   n       = número de compilación de ese día, empieza en 0
# Ej.: 7/12/2026, si ya existe runik_v1.12.7.4.apk se crea runik_v1.12.7.5.apk.
#      Primera compilación del 1/1/2027: runik_v2.1.1.0.apk
#
# Uso: sh apk_release.sh <carpeta de compilación>
# En Qt Creator va como paso propio DESPUÉS de "Build Android APK"
# (ver APK_RELEASE.md). Variables para probar: DESTINO, FECHA (AAAA-MM-DD).

set -e

CARPETA="${1:-.}"
DESTINO="${DESTINO:-/home/ns/gd/apks}"

# APK firmado más nuevo de la carpeta de compilación
APK=$(find "$CARPETA" -type f -name '*release-signed.apk' -printf '%T@ %p\n' 2>/dev/null \
      | sort -n | tail -n 1 | cut -d' ' -f2-)
if [ -z "$APK" ]; then
    echo "apk_release: no encontré ningún *release-signed.apk en $CARPETA"
    echo "apk_release: ¿compilaste en Release con 'Firmar paquete' activado?"
    exit 0   # no corta la compilación (por ejemplo, en Debug)
fi

# Fecha (se puede forzar con FECHA=AAAA-MM-DD para probar)
if [ -n "$FECHA" ]; then
    ANIO=$(echo "$FECHA" | cut -d- -f1)
    MES=$(echo "$FECHA" | cut -d- -f2)
    DIA=$(echo "$FECHA" | cut -d- -f3)
else
    ANIO=$(date +%Y); MES=$(date +%m); DIA=$(date +%d)
fi
# sin ceros adelante (08 -> 8)
MES=$(echo "$MES" | sed 's/^0*//')
DIA=$(echo "$DIA" | sed 's/^0*//')
VERSION=$((ANIO - 2025))

mkdir -p "$DESTINO"

# Siguiente número del día: uno más que el mayor que ya exista
PREFIJO="runik_v$VERSION.$MES.$DIA."
N=-1
for f in "$DESTINO"/"$PREFIJO"*.apk; do
    [ -e "$f" ] || continue
    num=$(basename "$f" .apk)
    num=${num#"$PREFIJO"}
    case "$num" in
        ''|*[!0-9]*) continue ;;
    esac
    if [ "$num" -gt "$N" ]; then N=$num; fi
done
N=$((N + 1))

NOMBRE="$PREFIJO$N.apk"
cp "$APK" "$DESTINO/$NOMBRE"
echo "apk_release: $APK"
echo "apk_release: copiado a $DESTINO/$NOMBRE"
