#pragma once

#include "pch.h"

bool net_init(int port);
void net_send_packet(const hydra_packet *pkt);
