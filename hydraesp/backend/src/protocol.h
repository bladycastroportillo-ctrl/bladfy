#pragma once

#include <stdint.h>

/*
 * HydraESP wire protocol v1.
 *
 * Backend -> frontend, UDP on 127.0.0.1 (default 8080).
 * The backend sends world-space data + camera; the frontend owns
 * world-to-screen, so any iPad/iPhone resolution works without
 * recompiling the backend.
 */

#define HYDRA_MAGIC   0x48594431u /* 'HYD1' */
#define HYDRA_VERSION 1
#define HYDRA_MAX_PLAYERS 32

typedef struct {
    float x, y, z;
} hydra_vec3;

typedef struct {
    float pitch, yaw, roll;
} hydra_rot3;

typedef struct {
    float health;
    float max_health;
    hydra_vec3 pos;
} hydra_player;

typedef struct __attribute__((packed)) {
    uint32_t magic;
    uint16_t version;
    uint16_t count;
    hydra_vec3 cam_loc;
    hydra_rot3 cam_rot;
    float fov;
    hydra_player players[HYDRA_MAX_PLAYERS];
} hydra_packet;
