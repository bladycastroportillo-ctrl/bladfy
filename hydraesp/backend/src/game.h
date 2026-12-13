#pragma once

#include "pch.h"

#define M_PI_F 3.1415926535f
#define DEG2RAD(x) ((x) * (M_PI_F / 180.0f))

typedef struct {
    uint64_t wstring;
    int32_t length;
    int32_t capacity;
} FString;

typedef struct {
    uint64_t array;
    int32_t count;
    int32_t max;
} TArray;

/*
 * Alias a los tipos del protocolo: asi el paquete UDP, el motor y el
 * aimbot comparten exactamente el mismo tipo y no hacen falta
 * conversiones (antes eran structs distintos y el compilador los
 * rechazaba).
 */
typedef hydra_vec3 vec3_t;
typedef hydra_rot3 rot3_t;

typedef struct {
    float health;
    float max_health;
    vec3_t pos;
} player_t;

typedef struct {
    char pad_0x28[0x30];
    uint64_t PersistentLevel; /* 0x30 */
    uint64_t NetDriver;       /* 0x38 */
} UWorld;

typedef struct {
    vec3_t Location;    /* 0x00 */
    vec3_t Local;       /* 0x0c */
    rot3_t Rotation;    /* 0x18 */
    float FOV;          /* 0x24 */
} FMinimalViewInfo;

typedef struct {
    float TimeStamp;    /* 0x00 */
    char pad[0x0c];
    FMinimalViewInfo POV; /* 0x10 */
} FCameraCacheEntry;

typedef struct {
    uint32_t uworld;
    uint32_t unetdriver_serverconnection;
    uint32_t uplayer_playercontroller;
    uint32_t auaecharacter_playeruid;
    uint32_t auaecharacter_teamid;
    uint32_t aplayercontroller_acknowledgedpawn;
    uint32_t aplayercontroller_playercameramanager;
    uint32_t astextracharacter_bdead;
    uint32_t astextracharacter_health;
    uint32_t astextracharacter_healthmax;
    uint32_t astextracharacter_currentvehicle;
    uint32_t aactor_rootcomponent;
    uint32_t uscenecomponent_relativelocation;
    uint32_t aplayercameramanager_cameracache;
    uint32_t ulevel_actorcluster;
    uint32_t actorcluster_encrypted;
    uint32_t astextracharacter_size;
    uint32_t aplayercontroller_controlrotation; /* aimbot */
    uint32_t astextracharacter_bisdbno;          /* aimbot, 0 = off */
} hydra_offsets;

extern hydra_offsets g_off;

void offsets_load(void);

uint64_t game_decrypt_uworld(uint64_t ttep, uint64_t addr);
uint64_t game_decrypt_actors_array(uint64_t ttep, uint64_t ulevel);
bool game_check_uid(uint64_t ttep, uint64_t fstring);

/*
 * Reads one frame. Returns player count (0 = none / not in match),
 * and fills camera + players.
 */
int game_read_frame(uint64_t ttep, uint64_t uworld_ptr, hydra_packet *pkt);
