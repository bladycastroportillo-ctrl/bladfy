# Actualizar offsets de PUBG Mobile

Los offsets de juego cambian en cada parche. Los de kernel **no**:
el backend los saca en runtime de `libjailbreak`
(`kernelStruct.task.map`, `vm_map.pmap`, `pmap.ttep`, etc.), asi que
iOS 17.1 no necesita nada especial.

Lo unico que hay que actualizar es `[offsets]` en `config.ini`. Los
valores que vienen son de referencia (pre-4.7); no son de 4.7.0.

## 1. Probar lo que hay

En el iPad, con el juego abierto y en el lobby:

```sh
hydraesp --probe
```

Salida esperada:

```
[+] libjailbreak: /var/containers/.../basebin/libjailbreak.dylib
[+] pid=1234 ttep=0x... base=0x...
[+] UWorld = 0x...
[probe] frame=0 cam=(...) fov=...
```

Si `UWorld = 0x0`, el offset `uworld` esta mal (o el juego cambio la
rutina de desencriptado).
Si `frame=-1`, el offset de `ulevel_actorcluster` o los campos de
personaje estan mal.

## 2. Sacar `uworld` (GWorld)

1. Decrypta el binario `ShadowTracker` del IPA (o copialo del dispositivo
   con `decache`/`frida-dump`).
2. Abrilo en Ghidra/IDA.
3. Busca el puntero global que se pasa a la rutina de desencriptado:
   en ensamblador se ve como una direccion en `__DATA` seguida de una
   lectura de 64 indices (`LDR Wn, [Xm, #0x80]` en loop) y shifts
   `<< 8`.
4. La direccion de ese global, menos la base del binario, es `uworld`.

Alternativa rapida: en el juego, con el backend en `--probe`, proba
offset candidatos de a uno; el correcto imprime un `UWorld` en rango
`0x1...` (heap de la app) y `frame >= 0`.

## 3. Sacar offsets de clases

Con un dump de clases UE4 de la version exacta (Global/KR comparten
layout si estan en la misma version):

```
UWorld.PersistentLevel
UWorld.NetDriver
UNetDriver.ServerConnection
UPlayer.PlayerController
APlayerController.AcknowledgedPawn
APlayerController.PlayerCameraManager
AUAECharacter.PlayerUID
AUAECharacter.TeamID
ASTExtraCharacter.bDead
ASTExtraCharacter.Health
ASTExtraCharacter.HealthMax
ASTExtraCharacter.CurrentVehicle
AActor.RootComponent
USceneComponent.RelativeLocation
APlayerCameraManager.CameraCache
```

`ULevel.ActorCluster` no suele aparecer en el dump: se encuentra
comparando el `ULevel` en memoria y buscando el `TArray` cuyo `count`
coincida con la cantidad de actores.

`ActorClusterEncryptedOffset` es el offset dentro de `ULevel` donde
esta el puntero encriptado; si el array no esta encriptado, el backend
lo detecta solo.

## Aimbot

El aimbot necesita un offset extra que el ESP no usa:

```
APlayerController.ControlRotation   (FRotator: Pitch, Yaw, Roll)
ASTExtraCharacter.bIsDBNO           (bool, opcional)
```

`ControlRotation` aparece en el dump de clases como
`APlayerController -> ControlRotation`. Es la rotacion que UE4 usa
como autoridad de la camara; escribirla mueve la mira.

`bIsDBNO` es "down but not out" (derribado). Si tu dump lo tiene,
ponelo en `astextracharacter_bisdbno` y el aimbot lo ignorara
(con `ignore_knocked = 1`). Si no lo tenes, dejalo en `0`: el ESP
sigue funcionando igual.

### La mira no se mueve

1. Corre `hydraesp` y mira el log: si dice
   `[!] aim: falta offsets.aplayercontroller_controlrotation`, falta el offset.
2. Si el offset es correcto pero no mueve, cambiá en `config.ini`:

   ```
   write_target = cameracache
   ```

   Eso escribe en `CameraCache.POV.Rotation` en lugar de
   `ControlRotation`. Algunas builds responden mejor a uno u otro.
3. Subi `fov` a `90` y `smooth` a `2` para probar: si la mira se mueve
   brusca pero se mueve, el problema eran los valores, no el offset.

## 4. KR

PUBG Mobile KR usa el mismo binario (`ShadowTracker`) y, en la misma
version, los mismos offsets. Si KR va un parche atras, mantene dos
archivos:

```
config.ini          -> Global
config.kr.ini       -> KR
```

y arranca `hydraesp --config /var/mobile/hydraesp/config.kr.ini`.
