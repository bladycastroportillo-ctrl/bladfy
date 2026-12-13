#include "pch.h"

aim_config_t g_aim;

/*
 * Cache de posiciones para estimar velocidad sin offsets extra:
 * velocidad = (pos_ahora - pos_antes) / dt, por puntero de actor.
 */
#define AIM_CACHE_SIZE 96

typedef struct {
    uint64_t actor;
    vec3_t pos;
    double t;
} aim_vel_t;

static aim_vel_t g_vel[AIM_CACHE_SIZE];
static int g_vel_count = 0;
static bool g_warned_write = false;

static double now_seconds(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

static float wrap180(float a)
{
    while (a > 180.0f) a -= 360.0f;
    while (a < -180.0f) a += 360.0f;
    return a;
}

void aim_load(void)
{
    g_aim.enabled        = cfg_int("aim.enabled", 1) != 0;
    g_aim.fov            = cfg_float("aim.fov", 20.0f);
    g_aim.smooth         = cfg_float("aim.smooth", 5.0f);
    g_aim.bone_z         = cfg_float("aim.bone_z", 75.0f);
    g_aim.max_distance   = cfg_float("aim.max_distance", 100000.0f);
    g_aim.lead           = cfg_float("aim.lead", 0.0f);
    g_aim.ignore_knocked = cfg_int("aim.ignore_knocked", 1) != 0;
    g_aim.write_camera   = strcmp(cfg_get("aim.write_target", "controlrotation"),
                                  "cameracache") == 0;

    if (g_aim.fov < 1.0f) g_aim.fov = 1.0f;
    if (g_aim.fov > 180.0f) g_aim.fov = 180.0f;
    if (g_aim.smooth < 1.0f) g_aim.smooth = 1.0f;
    if (g_aim.bone_z < 0.0f) g_aim.bone_z = 0.0f;
    if (g_aim.max_distance < 100.0f) g_aim.max_distance = 100.0f;
    if (g_aim.lead < 0.0f) g_aim.lead = 0.0f;

    printf("[+] aim: %s fov=%.0f smooth=%.1f bone=%.0f lead=%.2f target=%s\n",
           g_aim.enabled ? "on" : "off", g_aim.fov, g_aim.smooth,
           g_aim.bone_z, g_aim.lead,
           g_aim.write_camera ? "cameracache" : "controlrotation");
}

/* Escribe una FRotator {Pitch, Yaw, Roll} en el destino configurado. */
static bool aim_write_rot(const aim_ctx_t *ctx, float pitch, float yaw, float roll)
{
    if (!g_jb.vwritebuf) {
        if (!g_warned_write) {
            printf("[!] aim: libjailbreak no expone vwritebuf\n");
            g_warned_write = true;
        }
        return false;
    }

    float rot[3] = { pitch, yaw, roll };
    uint64_t addr;

    if (g_aim.write_camera) {
        /* FCameraCacheEntry.POV.Rotation = cache + 0x10 + 0x18 */
        addr = ctx->camera_manager + g_off.aplayercameramanager_cameracache + 0x28;
    } else {
        if (!g_off.aplayercontroller_controlrotation) {
            if (!g_warned_write) {
                printf("[!] aim: falta offsets.aplayercontroller_controlrotation "
                       "(ver tools/OFFSETS.md)\n");
                g_warned_write = true;
            }
            return false;
        }
        addr = ctx->player_controller + g_off.aplayercontroller_controlrotation;
    }

    return mem_write(ctx->ttep, addr, rot, sizeof(rot));
}

/* Actualiza el cache con las posiciones actuales (despues de usarlo). */
static void vel_update(const aim_ctx_t *ctx, double now)
{
    for (int i = 0; i < ctx->player_count; i++) {
        uint64_t actor = ctx->actor_ids[i];
        int slot = -1;

        for (int k = 0; k < g_vel_count; k++) {
            if (g_vel[k].actor == actor) {
                slot = k;
                break;
            }
        }

        if (slot < 0) {
            if (g_vel_count < AIM_CACHE_SIZE) {
                slot = g_vel_count++;
                g_vel[slot].actor = actor;
                g_vel[slot].pos = ctx->players[i].pos;
                g_vel[slot].t = now;
            }
            continue; /* primera vez: sin velocidad todavia */
        }

        g_vel[slot].pos = ctx->players[i].pos;
        g_vel[slot].t = now;
    }
}

void aim_step(const aim_ctx_t *ctx)
{
    if (!g_aim.enabled || !ctx || ctx->player_count == 0)
        return;

    double now = now_seconds();

    /* Direccion actual de la vista (igual que el w2s del overlay). */
    float yaw_r   = DEG2RAD(ctx->cam_rot.yaw);
    float pitch_r = DEG2RAD(ctx->cam_rot.pitch);
    vec3_t forward = {
        cosf(pitch_r) * cosf(yaw_r),
        cosf(pitch_r) * sinf(yaw_r),
        sinf(pitch_r)
    };

    int best = -1;
    float best_angle = 1e9f;
    vec3_t best_pos = { 0, 0, 0 };

    for (int i = 0; i < ctx->player_count; i++) {
        const hydra_player *p = &ctx->players[i];

        if (g_aim.ignore_knocked && ctx->dbno && ctx->dbno[i])
            continue;

        vec3_t bone = p->pos;
        bone.z += g_aim.bone_z;

        vec3_t d = {
            bone.x - ctx->cam_loc.x,
            bone.y - ctx->cam_loc.y,
            bone.z - ctx->cam_loc.z
        };

        float dist = sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
        if (dist < 1.0f || dist > g_aim.max_distance)
            continue;

        vec3_t dir = { d.x / dist, d.y / dist, d.z / dist };
        float dot = forward.x * dir.x + forward.y * dir.y + forward.z * dir.z;
        if (dot > 1.0f) dot = 1.0f;
        if (dot < -1.0f) dot = -1.0f;
        float angle = acosf(dot) * 180.0f / (float)M_PI_F;

        /* fov es el cono completo; el objetivo debe estar dentro de la mitad. */
        if (angle * 2.0f > g_aim.fov)
            continue;

        if (angle < best_angle) {
            best_angle = angle;
            best = i;
            best_pos = bone;
        }
    }

    if (best < 0) {
        vel_update(ctx, now);
        return;
    }

    /* Prediccion: adelantar el hueso con la velocidad estimada. */
    if (g_aim.lead > 0.0f) {
        for (int k = 0; k < g_vel_count; k++) {
            if (g_vel[k].actor != ctx->actor_ids[best])
                continue;

            double dt = now - g_vel[k].t;
            if (dt > 0.001 && dt < 0.5) {
                float idt = (float)(1.0 / dt);
                vec3_t vel = {
                    (ctx->players[best].pos.x - g_vel[k].pos.x) * idt,
                    (ctx->players[best].pos.y - g_vel[k].pos.y) * idt,
                    (ctx->players[best].pos.z - g_vel[k].pos.z) * idt
                };
                best_pos.x += vel.x * g_aim.lead;
                best_pos.y += vel.y * g_aim.lead;
                best_pos.z += vel.z * g_aim.lead;
            }
            break;
        }
    }

    /* Rotacion deseada (mismo convenio UE: yaw=atan2(dy,dx), pitch=atan2(dz,xy)). */
    float dx = best_pos.x - ctx->cam_loc.x;
    float dy = best_pos.y - ctx->cam_loc.y;
    float dz = best_pos.z - ctx->cam_loc.z;
    float dist_xy = sqrtf(dx * dx + dy * dy);

    float desired_yaw = atan2f(dy, dx) * 180.0f / (float)M_PI_F;
    float desired_pitch = atan2f(dz, dist_xy) * 180.0f / (float)M_PI_F;
    if (desired_pitch > 89.0f) desired_pitch = 89.0f;
    if (desired_pitch < -89.0f) desired_pitch = -89.0f;

    /* Solo una fraccion del angulo por frame = movimiento suave. */
    float dyaw = wrap180(desired_yaw - ctx->cam_rot.yaw) / g_aim.smooth;
    float dpitch = (desired_pitch - ctx->cam_rot.pitch) / g_aim.smooth;

    vel_update(ctx, now);

    aim_write_rot(ctx,
                 ctx->cam_rot.pitch + dpitch,
                 wrap180(ctx->cam_rot.yaw + dyaw),
                 ctx->cam_rot.roll);
}
