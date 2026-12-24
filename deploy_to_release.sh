#!/bin/bash
# Publica el APK de Runik en GitHub Releases (nextsigner/runik).
#
# Pregunta si se publica también la versión de 32 bits (armeabi-v7a):
#   - Sí: publica los dos APK (arm64-v8a y armeabi-v7a) con el mismo número de versión.
#   - No: publica solo el de 64 bits (arm64-v8a).
# El número de versión no se pregunta: es el del archivo VERSION, que define Claude y llega
# con git pull (ver APK_RELEASE.md). Antes de publicar revisa que cada APK tenga esa versión
# adentro: si no, hay que compilar de nuevo.
# Copia cada APK a /home/ns/gd/apks como runik_<versión>_<arquitectura>.apk
# (ej. runik_v1.12.18.0_arm64-v8a.apk) y después lo sube con gh.
# Si el release de esa versión ya existe, reemplaza los APK que tengan el mismo nombre.
#
# Uso, desde la carpeta de runik:  bash deploy_to_release.sh
# Necesita gh (GitHub CLI) con la sesión iniciada: gh auth login
# Variables para cambiar: BUILD (carpeta de compilaciones), DESTINO, REPO.

set -e
cd "$(dirname "$0")"

REPO="${REPO:-nextsigner/runik}"
BUILD="${BUILD:-$PWD/build}"
DESTINO="${DESTINO:-/home/ns/gd/apks}"

# APK firmado más nuevo de una arquitectura (busca en todas las carpetas de compilación)
buscar_apk() {
    find "$BUILD" -type f -path "*$1*" -name '*release-signed.apk' -printf '%T@ %p\n' 2>/dev/null \
        | sort -n | tail -n 1 | cut -d' ' -f2-
}

# true si el APK se compiló con esa versión (la busca en su AndroidManifest.xml binario,
# donde los textos están en UTF-16 o en UTF-8 y terminan en cero)
apk_tiene_version() {
    local utf8 utf16
    utf8=$(sed 's/\./\\./g' <<< "$2")
    utf16=$(sed -E 's/([^.])/\1\\x00/g; s/\./\\.\\x00/g' <<< "$2")
    unzip -p "$1" AndroidManifest.xml | LC_ALL=C grep -aqP "(${utf16}\\x00\\x00|${utf8}\\x00)"
}

# versión que tiene adentro un APK (vacío si no la encuentra)
apk_version() {
    unzip -p "$1" AndroidManifest.xml | tr -d '\000' \
        | LC_ALL=C grep -aoE 'v[0-9]+\.[0-9]+\.[0-9]+\.[0-9]+' | head -n 1 || true
}

# --- versión: la del último git pull ---
VERSION=$(tr -d ' \r\n' < VERSION)
if ! [[ "$VERSION" =~ ^v[0-9]+\.[0-9]+\.[0-9]+\.[0-9]+$ ]]; then
    echo "El archivo VERSION no tiene una versión válida: '$VERSION'"
    exit 1
fi
echo "Versión de Runik (definida por Claude): $VERSION"
echo

# --- gh listo ---
if ! command -v gh >/dev/null 2>&1; then
    echo "No está instalado gh (GitHub CLI). Instalalo y corré: gh auth login"
    exit 1
fi
if ! gh auth status >/dev/null 2>&1; then
    echo "gh no tiene la sesión iniciada. Corré: gh auth login"
    exit 1
fi

# --- ¿32 bits? ---
read -r -p "¿Publicar también la versión de 32 bits (armeabi-v7a)? [s/N]: " R32
case "$R32" in
    s|S|si|Si|SI|sí|Sí|y|Y) ARQS="arm64-v8a armeabi-v7a" ;;
    *)                      ARQS="arm64-v8a" ;;
esac

# --- revisar todos los APK antes de copiar ninguno, para informar juntos los que faltan ---
echo
echo "Revisando los APK en $BUILD"
declare -A APKS
FALTAN=()
for ARQ in $ARQS; do
    case "$ARQ" in arm64-v8a) BITS="64 bits" ;; *) BITS="32 bits" ;; esac
    # las carpetas de Qt Creator usan _ en vez de - (arm64_v8a, armeabi_v7a)
    APK=$(buscar_apk "${ARQ//-/_}")
    if [ -z "$APK" ]; then
        echo "   FALTA  $BITS ($ARQ): no hay ningún *release-signed.apk"
        FALTAN+=("$BITS ($ARQ)")
        continue
    fi
    FECHA_APK=$(date -r "$APK" '+%d/%m/%Y %H:%M')
    if apk_tiene_version "$APK" "$VERSION"; then
        echo "   BIEN   $BITS ($ARQ): $VERSION, compilado el $FECHA_APK"
        APKS[$ARQ]="$APK"
    else
        ADENTRO=$(apk_version "$APK")
        echo "   VIEJO  $BITS ($ARQ): tiene ${ADENTRO:-otra versión}, compilado el $FECHA_APK"
        echo "          $APK"
        FALTAN+=("$BITS ($ARQ)")
    fi
done
if [ ${#FALTAN[@]} -gt 0 ]; then
    echo
    echo "No se publicó nada. Falta compilar $VERSION en Release, con 'Firmar paquete', para:"
    for f in "${FALTAN[@]}"; do echo "   $f"; done
    echo "En Qt Creator hay que elegir ese kit y compilar: cada kit compila una sola arquitectura."
    exit 1
fi

# --- copiar ---
mkdir -p "$DESTINO"
ARCHIVOS=()
for ARQ in $ARQS; do
    NOMBRE="runik_${VERSION}_${ARQ}.apk"
    cp "${APKS[$ARQ]}" "$DESTINO/$NOMBRE"
    echo "   copiado a $DESTINO/$NOMBRE"
    ARCHIVOS+=("$DESTINO/$NOMBRE")
done

# --- confirmar ---
echo
echo "Se va a publicar en $REPO, release $VERSION:"
for f in "${ARCHIVOS[@]}"; do echo "   $(basename "$f")"; done
read -r -p "¿Seguir? [S/n]: " OK
case "$OK" in n|N|no|No|NO) echo "Cancelado. Los APK quedaron copiados en $DESTINO."; exit 0 ;; esac

# --- notas del release ---
NOTAS="Runik $VERSION

- runik_${VERSION}_arm64-v8a.apk: celulares y equipos de 64 bits (la mayoría de los actuales)."
if [[ "$ARQS" == *armeabi-v7a* ]]; then
    NOTAS="$NOTAS
- runik_${VERSION}_armeabi-v7a.apk: equipos de 32 bits (ej. radios Android de auto)."
fi

# --- gh ---
if gh release view "$VERSION" -R "$REPO" >/dev/null 2>&1; then
    echo "El release $VERSION ya existe: subo los APK (reemplaza los del mismo nombre)."
    gh release upload "$VERSION" "${ARCHIVOS[@]}" -R "$REPO" --clobber
else
    gh release create "$VERSION" "${ARCHIVOS[@]}" -R "$REPO" \
        --title "Runik $VERSION" --notes "$NOTAS"
fi

echo
echo "Listo: https://github.com/$REPO/releases/tag/$VERSION"
