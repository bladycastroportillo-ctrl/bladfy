#pragma once

#include "pch.h"

bool hydra_world_to_screen(vec3_t cam, rot3_t rot, vec3_t world,
                           float fov, float screen_w, float screen_h,
                           vec2_t *out);
