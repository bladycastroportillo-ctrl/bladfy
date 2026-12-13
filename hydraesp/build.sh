#!/usr/bin/env bash
#
# Compila backend + tweak con Theos.
#
#   THEOS=/opt/theos ./build.sh
#
# Requiere Theos (https://theos.dev) y el SDK de iOS.
# Para rootHide se usa THEOS_PACKAGE_SCHEME=roothide.
#
set -euo pipefail

ROOT="$(cd "$(dirname "$0")" && pwd)"
export THEOS="${THEOS:-$HOME/theos}"
export THEOS_PACKAGE_SCHEME="${THEOS_PACKAGE_SCHEME:-roothide}"

if [ ! -d "$THEOS" ]; then
    echo "[-] THEOS no encontrado en $THEOS"
    echo "    export THEOS=/ruta/a/theos"
    exit 1
fi

echo "[*] Theos: $THEOS"
echo "[*] scheme: $THEOS_PACKAGE_SCHEME"

make -C "$ROOT/backend" clean all
make -C "$ROOT/frontend" clean package

echo
echo "[+] backend:  $ROOT/backend/hydraesp"
echo "[+] paquete:  $ROOT/frontend/packages/"
