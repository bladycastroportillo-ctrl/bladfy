#pragma once

#include "pch.h"

void overlay_create(UIWindow *window);
void overlay_update(const net_packet_t *pkt);
void overlay_clear(void);
