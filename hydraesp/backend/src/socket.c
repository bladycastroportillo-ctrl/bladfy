#include "pch.h"

static int g_fd = -1;
static struct sockaddr_in g_dst;

bool net_init(int port)
{
    g_fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (g_fd < 0)
        return false;

    int one = 1;
    setsockopt(g_fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof(one));

    memset(&g_dst, 0, sizeof(g_dst));
    g_dst.sin_family = AF_INET;
    g_dst.sin_port = htons((uint16_t)port);
    inet_pton(AF_INET, "127.0.0.1", &g_dst.sin_addr);

    fcntl(g_fd, F_SETFL, O_NONBLOCK);
    return true;
}

void net_send_packet(const hydra_packet *pkt)
{
    if (g_fd < 0 || !pkt)
        return;

    size_t len = offsetof(hydra_packet, players) + (pkt->count * sizeof(hydra_player));
    sendto(g_fd, pkt, len, 0, (struct sockaddr *)&g_dst, sizeof(g_dst));
}
