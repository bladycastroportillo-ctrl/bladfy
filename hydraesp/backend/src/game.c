#include "pch.h"

hydra_offsets g_off;

void offsets_load(void)
{
    /*
     * Defaults are for PUBG Mobile 4.5.0 (iOS), the last public set.
     * For 4.7.0 override them in config.ini -> [offsets].
     * See tools/OFFSETS.md.
     */
    g_off.uworld                            = cfg_hex("offsets.uworld", 0xacec620);
    g_off.unetdriver_serverconnection       = cfg_hex("offsets.unetdriver_serverconnection", 0x78);
    g_off.uplayer_playercontroller          = cfg_hex("offsets.uplayer_playercontroller", 0x30);
    g_off.auaecharacter_playeruid           = cfg_hex("offsets.auaecharacter_playeruid", 0x988);
    g_off.auaecharacter_teamid              = cfg_hex("offsets.auaecharacter_teamid", 0x998);
    g_off.aplayercontroller_acknowledgedpawn = cfg_hex("offsets.aplayercontroller_acknowledgedpawn", 0x528);
    g_off.aplayercontroller_playercameramanager = cfg_hex("offsets.aplayercontroller_playercameramanager", 0x548);
    g_off.astextracharacter_bdead           = cfg_hex("offsets.astextracharacter_bdead", 0xe7c);
    g_off.astextracharacter_health          = cfg_hex("offsets.astextracharacter_health", 0xe60);
    g_off.astextracharacter_healthmax       = cfg_hex("offsets.astextracharacter_healthmax", 0xe64);
    g_off.astextracharacter_currentvehicle  = cfg_hex("offsets.astextracharacter_currentvehicle", 0xeb0);
    g_off.aactor_rootcomponent              = cfg_hex("offsets.aactor_rootcomponent", 0x208);
    g_off.uscenecomponent_relativelocation  = cfg_hex("offsets.uscenecomponent_relativelocation", 0x1e4);
    g_off.aplayercameramanager_cameracache  = cfg_hex("offsets.aplayercameramanager_cameracache", 0x520);
    g_off.ulevel_actorcluster               = cfg_hex("offsets.ulevel_actorcluster", 0xa0);
    g_off.actorcluster_encrypted            = cfg_hex("offsets.actorcluster_encrypted", 0x448);
    g_off.astextracharacter_size            = cfg_hex("offsets.astextracharacter_size", 0x12c0);
    g_off.aplayercontroller_controlrotation = cfg_hex("offsets.aplayercontroller_controlrotation", 0x5b0);
    g_off.astextracharacter_bisdbno         = cfg_hex("offsets.astextracharacter_bisdbno", 0);

    if (g_off.astextracharacter_size < 0x400 || g_off.astextracharacter_size > 0x4000)
        g_off.astextracharacter_size = 0x12c0;
}

/*
 * UE4 UWorld pointer obfuscation. 64 byte-indexed reads build a 64-bit
 * pointer, one byte at a time.
 */
uint64_t game_decrypt_uworld(uint64_t ttep, uint64_t addr)
{
    uint64_t out = 0;
    for (uint64_t i = 0; i < 64; i++) {
        uint32_t idx = mem_read_u32(ttep, addr + 0x80 + (i * 4));
        out |= (uint64_t)mem_read_u8(ttep, addr + idx) << (i * 8);
    }
    return out;
}

bool game_check_uid(uint64_t ttep, uint64_t fstring)
{
    FString uid = { 0 };
    if (!mem_read(ttep, fstring, &uid, sizeof(uid)))
        return false;

    /* UID strings are short (5..13 wchars), everything else is noise. */
    if (!uid.wstring || uid.length < 5 || uid.length > 13)
        return false;
    if (uid.length > uid.capacity)
        return false;

    return true;
}

/*
 * Actors array may be encrypted (Tencent). Ported from the public
 * PUBGM decryption routine, same one used by iOSEsp.
 */
uint64_t game_decrypt_actors_array(uint64_t ttep, uint64_t ulevel)
{
    struct ActorsEncryption {
        uint64_t Enc_1, Enc_2, Enc_3, Enc_4;
    };
    struct Encryption_Chunk {
        uint32_t val_1, val_2, val_3, val_4;
        uint32_t val_5, val_6, val_7, val_8;
    };

    uint64_t enc_off = ulevel + g_off.actorcluster_encrypted;

    if (mem_read_u64(ttep, enc_off) > 0)
        return enc_off;

    struct ActorsEncryption e = { 0 };
    if (!mem_read(ttep, enc_off + 0x10, &e, sizeof(e)))
        return 0;

    if (e.Enc_1 > 0) {
        struct Encryption_Chunk c = { 0 };
        if (!mem_read(ttep, e.Enc_1 + 0x80, &c, sizeof(c)))
            return 0;

        return (((mem_read_u8(ttep, e.Enc_1 + c.val_1)
                | (mem_read_u8(ttep, e.Enc_1 + c.val_2) << 8))
                | (mem_read_u8(ttep, e.Enc_1 + c.val_3) << 0x10)) & 0xFFFFFF)
                | ((uint64_t)mem_read_u8(ttep, e.Enc_1 + c.val_4) << 0x18)
                | (((uint64_t)mem_read_u8(ttep, e.Enc_1 + c.val_5) << 0x20) & 0xFFFF00FFFFFFFFFF)
                | ((uint64_t)mem_read_u8(ttep, e.Enc_1 + c.val_6) << 0x28)
                | ((uint64_t)mem_read_u8(ttep, e.Enc_1 + c.val_7) << 0x30)
                | ((uint64_t)mem_read_u8(ttep, e.Enc_1 + c.val_8) << 0x38);
    }

    if (e.Enc_2 > 0) {
        uint64_t a = mem_read_u64(ttep, e.Enc_2);
        if (a)
            return ((uint16_t)(a - 0x400) & 0xFF00)
                 | (uint8_t)(a - 0x04)
                 | ((a + 0xFC0000) & 0xFF0000)
                 | ((a - 0x4000000) & 0xFF000000)
                 | ((a + 0xFC00000000) & 0xFF00000000)
                 | ((a + 0xFC0000000000) & 0xFF0000000000)
                 | ((a + 0xFC000000000000) & 0xFF000000000000)
                 | ((a - 0x400000000000000) & 0xFF00000000000000);
    }

    if (e.Enc_3 > 0) {
        uint64_t a = mem_read_u64(ttep, e.Enc_3);
        if (a)
            return (a >> 0x38) | (a << (64 - 0x38));
    }

    if (e.Enc_4 > 0) {
        uint64_t a = mem_read_u64(ttep, e.Enc_4);
        if (a)
            return a ^ 0xCDCD00;
    }

    return 0;
}

static int read_local_team(uint64_t ttep, uint64_t pawn)
{
    static int cached = 0;
    int team = (int)mem_read_u32(ttep, pawn + g_off.auaecharacter_teamid);
    if (team == 0)
        return cached;
    cached = team;
    return team;
}

int game_read_frame(uint64_t ttep, uint64_t uworld_ptr, hydra_packet *pkt)
{
    uint64_t uworld = mem_read_u64(ttep, uworld_ptr);
    if (!uworld)
        return -1;

    UWorld world = { 0 };
    if (!mem_read(ttep, uworld, &world, sizeof(world)))
        return -1;
    if (!world.PersistentLevel)
        return 0; /* todavia no hay nivel */
    if (!world.NetDriver)
        return 0; /* menu / lobby */

    uint64_t server_connection = mem_read_u64(ttep, world.NetDriver + g_off.unetdriver_serverconnection);
    if (!server_connection)
        return 0;

    uint64_t player_controller = mem_read_u64(ttep, server_connection + g_off.uplayer_playercontroller);
    if (!player_controller)
        return 0;

    uint64_t pawn = mem_read_u64(ttep, player_controller + g_off.aplayercontroller_acknowledgedpawn);
    if (!pawn)
        return 0;

    int local_team = read_local_team(ttep, pawn);

    TArray actors = { 0 };
    if (!mem_read(ttep, world.PersistentLevel + g_off.ulevel_actorcluster, &actors, sizeof(actors)))
        return -1;

    if (!actors.array) {
        uint64_t dec = game_decrypt_actors_array(ttep, world.PersistentLevel);
        if (!dec)
            return -1;
        if (!mem_read(ttep, dec, &actors, sizeof(actors)))
            return -1;
    }

    if (!actors.count || actors.count > 4000 || actors.count > actors.max)
        return -1;

    static uint64_t cache[4000];
    static int cache_count = 0;

    uint64_t local[4000];
    if (mem_read(ttep, actors.array, local, actors.count * sizeof(uint64_t))) {
        memcpy(cache, local, actors.count * sizeof(uint64_t));
        cache_count = actors.count;
    } else {
        if (!cache_count)
            return -1;
        memcpy(local, cache, cache_count * sizeof(uint64_t));
        actors.count = cache_count;
        printf("[!] actors array trap detectado, usando cache\n");
    }

    static uint8_t actor_buf[0x4000];
    /* Arrays paralelos para el aimbot: id estable del actor + derribado. */
    static uint64_t aim_actor_ids[HYDRA_MAX_PLAYERS];
    static bool aim_dbno[HYDRA_MAX_PLAYERS];
    int count = 0;

    for (int i = 0; i < actors.count && count < HYDRA_MAX_PLAYERS; i++) {
        uint64_t actor = local[i];
        if (!actor || actor == pawn)
            continue;
        if (!game_check_uid(ttep, actor + g_off.auaecharacter_playeruid))
            continue;
        if (!mem_read(ttep, actor, actor_buf, g_off.astextracharacter_size))
            continue;

        if (*(uint8_t *)(actor_buf + g_off.astextracharacter_bdead))
            continue;

        aim_actor_ids[count] = actor;
        aim_dbno[count] = false;
        if (g_off.astextracharacter_bisdbno &&
            g_off.astextracharacter_bisdbno < g_off.astextracharacter_size) {
            aim_dbno[count] = *(uint8_t *)(actor_buf + g_off.astextracharacter_bisdbno) != 0;
        }

        int team = *(int *)(actor_buf + g_off.auaecharacter_teamid);
        if (team == local_team)
            continue;

        float health = *(float *)(actor_buf + g_off.astextracharacter_health);
        float max_health = *(float *)(actor_buf + g_off.astextracharacter_healthmax);
        if (max_health <= 0.0f || health > max_health)
            continue;

        vec3_t pos = { 0 };
        uint64_t vehicle = *(uint64_t *)(actor_buf + g_off.astextracharacter_currentvehicle);
        if (vehicle) {
            uint64_t root = mem_read_u64(ttep, vehicle + g_off.aactor_rootcomponent);
            if (!root)
                continue;
            if (!mem_read(ttep, root + g_off.uscenecomponent_relativelocation, &pos, sizeof(pos)))
                continue;
        } else {
            uint64_t root = *(uint64_t *)(actor_buf + g_off.aactor_rootcomponent);
            if (!root)
                continue;
            if (!mem_read(ttep, root + g_off.uscenecomponent_relativelocation, &pos, sizeof(pos)))
                continue;
        }

        pkt->players[count].health = health;
        pkt->players[count].max_health = max_health;
        pkt->players[count].pos = pos;
        count++;
    }

    uint64_t camera = mem_read_u64(ttep, player_controller + g_off.aplayercontroller_playercameramanager);
    if (!camera)
        return 0;

    FCameraCacheEntry cc = { 0 };
    if (!mem_read(ttep, camera + g_off.aplayercameramanager_cameracache, &cc, sizeof(cc)))
        return 0;

    pkt->cam_loc = cc.POV.Location;
    pkt->cam_rot = cc.POV.Rotation;
    pkt->fov = cc.POV.FOV;

    aim_ctx_t actx = {
        .ttep = ttep,
        .player_controller = player_controller,
        .camera_manager = camera,
        .cam_loc = pkt->cam_loc,
        .cam_rot = pkt->cam_rot,
        .local_team = local_team,
        .local_pawn = pawn,
        .player_count = count,
        .players = pkt->players,
        .actor_ids = aim_actor_ids,
        .dbno = aim_dbno,
    };
    aim_step(&actx);

    return count;
}
