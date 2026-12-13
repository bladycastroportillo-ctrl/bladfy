#include "hydra_math.h"

#define HYDRA_PI 3.1415926535f
#define DEG2RAD(x) ((x) * (HYDRA_PI / 180.0f))

bool hydra_world_to_screen(vec3_t cam, rot3_t rot, vec3_t world,
                           float fov, float screen_w, float screen_h,
                           vec2_t *out)
{
    if (!out || screen_w <= 0 || screen_h <= 0)
        return false;

    if (fov < 1.0f || fov > 170.0f)
        fov = 90.0f;

    float yaw = DEG2RAD(rot.yaw);
    float pitch = DEG2RAD(rot.pitch);

    float cy = cosf(yaw), sy = sinf(yaw);
    float cp = cosf(pitch), sp = sinf(pitch);

    vec3_t forward = { cp * cy, cp * sy, sp };
    vec3_t right = { -sy, cy, 0.0f };
    vec3_t up = {
        forward.y * right.z - forward.z * right.y,
        forward.z * right.x - forward.x * right.z,
        forward.x * right.y - forward.y * right.x
    };

    vec3_t d = { world.x - cam.x, world.y - cam.y, world.z - cam.z };

    float fwd = d.x * forward.x + d.y * forward.y + d.z * forward.z;
    if (fwd <= 0.1f)
        return false;

    float hor = d.x * right.x + d.y * right.y + d.z * right.z;
    float ver = d.x * up.x + d.y * up.y + d.z * up.z;

    float half = DEG2RAD(fov / 2.0f);
    float tan_h = tanf(half);
    float tan_v = tan_h / (screen_w / screen_h);

    float fx = (hor / fwd) / tan_h;
    float fy = (ver / fwd) / tan_v;

    out->x = (screen_w / 2.0f) + fx * (screen_w / 2.0f);
    out->y = (screen_h / 2.0f) - fy * (screen_h / 2.0f);

    return (out->x >= 0.0f && out->x <= screen_w &&
            out->y >= 0.0f && out->y <= screen_h);
}
