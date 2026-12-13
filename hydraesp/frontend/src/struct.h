#pragma once

#include <stdint.h>

#define HYDRA_MAGIC   0x48594431u
#define HYDRA_VERSION 1

typedef struct {
    float x, y;
} vec2_t;

typedef struct {
    float x, y, z;
} vec3_t;

typedef struct {
    float pitch, yaw, roll;
} rot3_t;

typedef struct {
    float health;
    float max_health;
    vec3_t pos;
} net_player_t;

typedef struct __attribute__((packed)) {
    uint32_t magic;
    uint16_t version;
    uint16_t count;
    vec3_t cam_loc;
    rot3_t cam_rot;
    float fov;
    net_player_t players[HYDRA_MAX_PLAYERS];
} net_packet_t;
