#pragma once

#include "pch.h"

/*
 * Aimbot suave ("aim assist") a nivel kernel.
 *
 * Selecciona el enemigo mas cerca de la mira dentro de un cono de FOV,
 * calcula la rotacion deseada y escribe en la camara avanzando solo una
 * fraccion del angulo por frame (smooth). Todo configurable por .ini:
 *
 *   [aim]
 *   enabled = 1
 *   fov = 20            cono completo en grados
 *   smooth = 5.0         1 = snap, mas alto = mas suave
 *   bone_z = 75          75 = cabeza, ~45 = pecho
 *   max_distance = 100000 alcance maximo en cm (UE)
 *   lead = 0.0           segundos de prediccion (0 = off)
 *   ignore_knocked = 1  ignora enemigos derribados
 *   write_target = controlrotation | cameracache
 */

typedef struct {
    bool enabled;
    float fov;           /* cono completo en grados */
    float smooth;        /* 1 = snap, >1 = suave */
    float bone_z;        /* altura del hueso sobre el centro del actor */
    float max_distance;  /* cm, unidades de UE */
    float lead;          /* seg de prediccion por velocidad */
    bool ignore_knocked; /* requiere offset astextracharacter_bisdbno */
    bool write_camera;   /* false = ControlRotation, true = CameraCache */
} aim_config_t;

typedef struct {
    uint64_t ttep;
    uint64_t player_controller; /* destino si write_target=controlrotation */
    uint64_t camera_manager;     /* destino si write_target=cameracache */
    vec3_t cam_loc;
    rot3_t cam_rot; /* rotacion actual */
    int local_team;
    uint64_t local_pawn;
    int player_count;

    /* arrays paralelos a los jugadores del paquete */
    const hydra_player *players;
    const uint64_t *actor_ids; /* puntero del actor como id estable */
    const bool *dbno;          /* derribado (knocked), si hay offset */
} aim_ctx_t;

extern aim_config_t g_aim;

/* Lee [aim] del config.ini. Llamar despues de cfg_load(). */
void aim_load(void);

/* Un paso de aimbot. Llamar cada frame despues de leer camara y jugadores. */
void aim_step(const aim_ctx_t *ctx);
