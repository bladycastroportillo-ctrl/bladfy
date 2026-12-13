# HydraESP

ESP a nivel de kernel para **PUBG Mobile Global y KR** en **iPad**,
pensado para **iOS 17.1 con rootHide** (Dopamine / Relaxin).

Es la misma idea que Anubis: un exploit de kernel lee la memoria del
juego desde afuera del proceso, y un tweak dibuja las cajas sobre
SpringBoard. La diferencia es que aca el exploit lo pone tu jailbreak
(`libjailbreak`) y los offsets del juego se editan en un `.ini`, sin
recompilar.

```
  PUBG (ShadowTracker)
        │  memoria
        ▼
  backend (hydraesp)  ──UDP 8080──▶  tweak en SpringBoard
  kernel r/w + offsets                 overlay (CAShapeLayer)
```

## Requisitos

- iPad con **iOS 17.1**.
- Jailbreak **rootHide** que exponga `basebin/libjailbreak.dylib`
  (Dopamine 3.x rootHide, Relaxin rootHide, etc.).
- **PUBG Mobile Global** y/o **KR** instalado (proceso `ShadowTracker`).
- Para compilar: Linux/macOS con [Theos](https://theos.dev) o Docker.
- Para instalar: SSH al iPad (`openssh`), `dpkg`.

## Estructura

```
hydraesp/
├── backend/          binario que corre en el iPad (root)
│   └── src/          kernel r/w, offsets, lectura UE4, UDP
├── frontend/         tweak de SpringBoard (overlay)
│   ├── src/          hook UIWindow, red, dibujo, w2s
│   └── layout/       backend + config + LaunchDaemon dentro del .deb
├── config.ini        offsets del juego + ajustes
├── tools/
│   ├── OFFSETS.md    como actualizar offsets tras un parche
│   └── radar.py      radar de consola para depurar
├── build.sh
├── install.sh
└── Dockerfile
```

## 1. Compilar

Con Theos instalado:

```sh
export THEOS=$HOME/theos
./build.sh
```

(si el archivo no tiene permiso de ejecucion: `bash build.sh`)

Con Docker (no necesitas Theos local):

```sh
docker build -t hydraesp-build .
docker run --rm -v "$PWD":/work hydraesp-build
```

Sin Theos ni Docker: subi el repo a GitHub y usa el workflow
`.github/workflows/build.yml` (runner macOS). El `.deb` y el binario
quedan como artifacts del run.

### Compilar en la iPad (Theos on-device)

Theos soporta iOS como host. En la iPad, una vez por dispositivo:

```sh
# como root
apt-get update && apt-get install -y bash curl coreutils xz-utils

# como mobile (no root)
bash -c "$(curl -fsSL https://raw.githubusercontent.com/theos/theos/master/bin/install-theos)"
```

Despues, con el proyecto copiado a `/var/mobile/hydraesp`:

```sh
cd /var/mobile/hydraesp
export THEOS=$HOME/theos
make -C backend clean all
make -C frontend clean package
dpkg -i frontend/packages/*.deb   # como root
```

Salidas:

- `backend/hydraesp` (binario)
- `frontend/packages/com.hydra.esp_1.0.0_iphoneos-arm64.deb`

## 2. Instalar

```sh
./install.sh root@192.168.1.50
```

(o `bash install.sh root@IP`)

El `.deb` ya trae el backend, el `config.ini` y un LaunchDaemon que
arranca el backend solo. A mano:

```sh
scp frontend/packages/*.deb root@IP:/tmp/
ssh root@IP "dpkg -i /tmp/*.deb && killall -9 SpringBoard"
```

## 3. Primer arranque

1. Abri PUBG (Global o KR).
2. El backend arranca solo. El log esta en
   `/var/mobile/hydraesp/hydraesp.log` (abrilo con Filza).
3. Si queres diagnosticar por SSH:

```sh
/var/mobile/hydraesp/hydraesp --diag
/var/mobile/hydraesp/hydraesp --probe
```

`--diag` muestra si `libjailbreak` expone todo lo necesario y que
offsets de kernel reporta el jailbreak (util para saber si tu build de
Relaxin/rootHide es compatible).

Tenes que ver algo asi:

```
[+] libjailbreak: /var/containers/Bundle/Application/.jbroot-XXXX/basebin/libjailbreak.dylib
[+] offsets de kernel via libjailbreak (task.map=0x28 pmap.ttep=0x8)
[+] pid=1234 ttep=0x... base=0x...
[+] UWorld = 0x...
[probe] frame=0 cam=(0.0,0.0,0.0) fov=90.0
```

- `UWorld = 0x0` → el offset `uworld` no es el de tu version.
- `frame = -1` → offset de `ulevel_actorcluster` o de personaje.
- `frame = 0` en lobby es normal.

4. Entra a una partida. El tweak toma los paquetes solo.

## 4. Config (`/var/mobile/hydraesp/config.ini`)

| clave | default | que hace |
|---|---|---|
| `general.port` | 8080 | puerto UDP backend → tweak (el tweak lo tiene compilado en `HYDRA_PORT`) |
| `general.interval_ms` | 30 | cada cuanto lee memoria |
| `general.process` | ShadowTracker,... | nombres de proceso |
| `offsets.uworld` | 0xacec620 | GWorld (cambia por parche) |
| `offsets.ulevel_actorcluster` | 0xa0 | TArray de actores |
| `offsets.actorcluster_encrypted` | 0x448 | puntero encriptado |
| `offsets.astextracharacter_size` | 0x12c0 | bytes a leer por actor |
| `offsets.aplayercontroller_controlrotation` | 0x5b0 | aimbot: rotacion de camara |
| `offsets.astextracharacter_bisdbno` | 0 | aimbot: derribado (0 = off) |

Los offsets de kernel **no** se configuran: el backend los pide a
`libjailbreak` en runtime (`kernelStruct.task.map`, `vm_map.pmap`,
`pmap.ttep`, `vm_map_entry.*`). Si tu build no los exporta, usa un
fallback para iOS 16/17.

> **Importante:** los valores de `[offsets]` son de referencia
> (pre-4.7, repo iOSEsp). Para **4.7.0** hay que actualizarlos.
> Ver `tools/OFFSETS.md`.

## Aimbot (nuevo)

El aimbot es la parte que Anubis no te dejaba ajustar. Aca todo va por
`config.ini`, sin recompilar:

| clave | default | que hace |
|---|---|---|
| `aim.enabled` | 1 | prende/apaga el aimbot |
| `aim.fov` | 20 | cono en grados: solo apunta a enemigos dentro de la mira |
| `aim.smooth` | 5.0 | 1 = snap; mas alto = movimiento mas suave y humano |
| `aim.bone_z` | 75 | parte del cuerpo: 75 = cabeza, 45 = pecho |
| `aim.max_distance` | 100000 | alcance maximo en cm |
| `aim.lead` | 0.0 | prediccion en segundos (0.15 = adelanta al blanco) |
| `aim.ignore_knocked` | 1 | no apunta a derribados (necesita bisdbno) |
| `aim.write_target` | controlrotation | `cameracache` como alternativa |

Como funciona: cada frame elige el enemigo mas cerca de la mira dentro
del cono FOV, calcula el yaw/pitch hasta el hueso elegido y escribe solo
una fraccion del angulo (`smooth`). Es lectura + escritura minima de
3 floats: no toca el proceso del juego mas alla de la rotacion.

**Valores recomendados para empezar:**

```ini
fov = 15
smooth = 8.0
bone_z = 75
lead = 0.1
```

Si la mira no se mueve, ver `tools/OFFSETS.md` -> "Aimbot".

## 5. Ajustes del overlay

En `frontend/src/config.h`:

| macro | default | que hace |
|---|---|---|
| `ESP_LINE_WIDTH` | 1.5 | grosor de cajas |
| `HIDE_OVERLAY_FROM_CAPTURE` | 1 | oculta el overlay en grabaciones |
| `OVERLAY_ROTATION` | `-M_PI_2` | landscape derecha; usa `M_PI_2` si sale espejado |
| `MIRROR_X` | 0 | espeja el eje X |
| `DRAW_HEALTH_BAR` | 1 | barra de vida arriba de la caja |

Si las cajas aparecen rotadas o fuera de lugar, primero cambia
`OVERLAY_ROTATION`; despues `MIRROR_X`.

## 6. Debug sin tweak

El backend manda todo por UDP. Para ver los datos sin el tweak, cambia
`general.port` a `8081` en `config.ini`, reinicia el backend y corre en
el iPad:

```sh
python3 /var/mobile/hydraesp/radar.py --port 8081
```

(usa solo stdlib).

Para probar **el overlay** sin PUBG, deja el puerto en 8080 y manda
paquetes falsos:

```sh
python3 /var/mobile/hydraesp/sim.py --port 8080
```

Si ves 3 cajas girando, el tweak y el dibujo funcionan; lo que falta
es el backend real.

## 7. Problemas comunes

| sintoma | causa |
|---|---|
| `no pude cargar libjailbreak` | el jbroot no tiene `basebin/libjailbreak.dylib`; proba `HYDRA_JBROOT=/ruta/al/jbroot` |
| `initialize_primitives fallo` | el jailbreak no expone kernel r/w al binario; corre como root |
| error de `THEOS_PACKAGE_SCHEME=roothide` | actualiza Theos (soporte roothide) o compila `THEOS_PACKAGE_SCHEME=rootless` |
| `UWorld decrypt fallo` | offset `uworld` viejo |
| `frame=-1` | offsets de `ULevel`/personaje viejos |
| no se dibuja nada | el tweak no se inyecto (mira `dpkg -l`), o el puerto no coincide |
| cajas espejadas | `OVERLAY_ROTATION` / `MIRROR_X` |
| pantalla negra o respring | el overlay se engancho a una ventana rara; reinicia SpringBoard |
| ¿hace falta "Allow JIT"? | No. Theos compila AOT y el backend es un binario normal; JIT lo usan emuladores/loaders. |

## Estado y limites

- Diseñado y revisado a nivel codigo, pero **no compilado ni probado en
  un iPad real** desde este entorno (Windows, sin Theos). Los offsets de
  4.7.0 y el arranque en tu combinacion exacta (Relaxin + rootHide +
  17.1) son lo primero a validar con `--diag` y `--probe`.
- Es un cheat: hay riesgo de ban y de kernel panic. Usalo en una cuenta
  secundaria.
- A diferencia de Anubis (no-jailbreak), HydraESP **requiere** el
  jailbreak: usa `libjailbreak` para el primitivo de kernel y un tweak
  para dibujar. En tu iPad con rootHide es el camino natural.
- No escribe kernel: solo lee (`vreadbuf`), asi que el riesgo de panic
  es bajo comparado con un jailbreak completo.
- Global y KR comparten binario y offsets si estan en la misma version.

## Creditos

- [iOSEsp](https://github.com/3a1/iOSEsp) de Z3bra: la base conceptual
  (kfd + libjailbreak + overlay SpringBoard) y el writeup
  [ios-kernel-cheat](https://z3bra.cat/posts/ios-kernel-cheat/).
- [Dopamine](https://github.com/opa334/Dopamine) y `libjailbreak`
  (opa334) por el primitivo de kernel.
- [Theos](https://theos.dev) por el toolchain.
