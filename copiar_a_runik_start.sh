#!/bin/bash
# Pasa la GUI de Runik (Main.qml) a runik-start, con el mismo número de versión.
# Lo corre Claude en cada cambio de Main.qml, después de cambiar_version.sh. Ver ACTUALIZAR.md
#   bash copiar_a_runik_start.sh [carpeta de runik-start]     (por defecto ../runik-start)
# Después hay que hacer commit y push en los dos repositorios.
set -e
cd "$(dirname "$0")"
DESTINO="${1:-../runik-start}"
if [ ! -f "$DESTINO/main.qml" ]; then
    echo "No encontré runik-start en $DESTINO"; exit 1
fi
cp Main.qml "$DESTINO/main.qml"
cp UsuarioRunik.qml "$DESTINO/UsuarioRunik.qml"
cp VERSION "$DESTINO/version"
# Juegos usa el mismo componente: si está al lado, también se actualiza (subirlo aparte)
if [ -d ../juegos/comun ]; then cp UsuarioRunik.qml ../juegos/comun/UsuarioRunik.qml; fi
echo "runik-start -> $(cat VERSION)"
