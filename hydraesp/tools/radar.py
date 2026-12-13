#!/usr/bin/env python3
"""
Radar de consola para verificar el backend sin instalar el tweak.

Uso:
    python3 radar.py --port 8080

Escucha los paquetes HydraESP y dibuja los jugadores en un mapa
relativo a la camara. No necesita dependencias.
"""

import argparse
import math
import socket
import struct
import time

MAGIC = 0x48594431
HDR = struct.Struct("<IHH3f3ff")          # magic, ver, count, cam, rot, fov
PLAYER = struct.Struct("<ff3f")           # health, max_health, pos
MAX_PLAYERS = 32


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--port", type=int, default=8080)
    ap.add_argument("--scale", type=float, default=0.05, help="metros por celda")
    args = ap.parse_args()

    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    s.bind(("127.0.0.1", args.port))
    s.settimeout(1.0)

    print(f"escuchando UDP :{args.port} (Ctrl+C para salir)")
    last = 0.0

    while True:
        try:
            data, _ = s.recvfrom(4096)
        except socket.timeout:
            print("\rsin datos...          ", end="", flush=True)
            continue

        if len(data) < HDR.size:
            continue

        magic, ver, count, cx, cy, cz, pitch, yaw, roll, fov = HDR.unpack_from(data, 0)
        if magic != MAGIC or ver != 1:
            continue
        count = min(count, MAX_PLAYERS)

        grid = [[" " for _ in range(41)] for _ in range(21)]
        yaw_r = math.radians(yaw)
        cos_y, sin_y = math.cos(yaw_r), math.sin(yaw_r)

        for i in range(count):
            off = HDR.size + i * PLAYER.size
            if off + PLAYER.size > len(data):
                break
            hp, max_hp, px, py, pz = PLAYER.unpack_from(data, off)
            dx, dy = px - cx, py - cy
            # rotar al marco de la camara
            rx = dx * cos_y + dy * sin_y
            ry = -dx * sin_y + dy * cos_y
            gx = int(20 + rx / args.scale)
            gy = int(10 - ry / args.scale)
            if 0 <= gx < 41 and 0 <= gy < 21:
                ch = "@" if hp <= 0 else ("!" if hp / max(max_hp, 1) < 0.35 else "*")
                grid[gy][gx] = ch

        grid[10][20] = "+"
        now = time.time()
        fps = 1.0 / max(now - last, 1e-6) if last else 0.0
        last = now

        print("\033[2J\033[H", end="")
        print(f"HydraESP radar  players={count:2d}  fov={fov:5.1f}  fps={fps:4.1f}")
        for row in grid:
            print("|" + "".join(row) + "|")
        print("+ = vos   * = enemigo   ! = herido   @ = muerto")


if __name__ == "__main__":
    main()
