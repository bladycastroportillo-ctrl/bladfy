#!/usr/bin/env python3
"""
Simulador de backend: manda paquetes HydraESP falsos al tweak.

Sirve para verificar que el overlay dibuja, sin depender de PUBG ni del
kernel. Uso:

    python3 sim.py --host 127.0.0.1 --port 8080

En el iPad, correlo por SSH. Deberias ver 3 cajas girando alrededor
del centro de la pantalla.
"""

import argparse
import math
import socket
import struct
import time

MAGIC = 0x48594431
HDR = struct.Struct("<IHH3f3ff")
PLAYER = struct.Struct("<ff3f")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--host", default="127.0.0.1")
    ap.add_argument("--port", type=int, default=8080)
    ap.add_argument("--rate", type=float, default=30.0)
    args = ap.parse_args()

    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    t0 = time.time()

    while True:
        t = time.time() - t0
        cam = (0.0, 0.0, 0.0)
        rot = (0.0, math.degrees(t * 0.3) % 360.0, 0.0)
        fov = 90.0

        players = []
        for i in range(3):
            a = t * 0.8 + i * (2 * math.pi / 3)
            r = 400.0 + 100.0 * math.sin(t + i)
            players.append((
                100.0,
                100.0,
                math.cos(a) * r,
                math.sin(a) * r,
                0.0,
            ))

        pkt = HDR.pack(MAGIC, 1, len(players), *cam, *rot, fov)
        for p in players:
            pkt += PLAYER.pack(*p)

        s.sendto(pkt, (args.host, args.port))
        time.sleep(1.0 / args.rate)


if __name__ == "__main__":
    main()
