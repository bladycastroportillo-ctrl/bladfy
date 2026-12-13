#!/usr/bin/env bash
#
# Instala HydraESP en un iPad por SSH.
#
#   ./install.sh root@192.168.1.50
#
set -euo pipefail

ROOT="$(cd "$(dirname "$0")" && pwd)"
HOST="${1:-}"

if [ -z "$HOST" ]; then
    echo "uso: $0 root@IP_DEL_IPAD"
    exit 1
fi

DEB="$(ls -t "$ROOT"/frontend/packages/*.deb 2>/dev/null | head -n1 || true)"
if [ -z "$DEB" ]; then
    echo "[-] no hay .deb. Corre ./build.sh primero."
    exit 1
fi

echo "[*] instalando tweak"
scp "$DEB" "$HOST:/tmp/hydraesp.deb"
ssh "$HOST" "if command -v dpkg >/dev/null 2>&1; then dpkg -i /tmp/hydraesp.deb; else /var/jb/usr/bin/dpkg -i /tmp/hydraesp.deb; fi"

echo "[*] reiniciando SpringBoard"
ssh "$HOST" "killall -9 SpringBoard || true"

echo "[+] listo. Ahora:"
echo "    abri PUBG y mira /var/mobile/hydraesp/hydraesp.log"
