#include "network.h"
#include "overlay.h"

void network_start(void)
{
    int fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0)
        return;

    struct timeval tv = { .tv_sec = 1, .tv_usec = 0 };
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(HYDRA_PORT);
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        close(fd);
        return;
    }

    net_packet_t pkt;
    for (;;) {
        memset(&pkt, 0, sizeof(pkt));
        ssize_t n = recvfrom(fd, &pkt, sizeof(pkt), 0, NULL, NULL);

        if (n < (ssize_t)offsetof(net_packet_t, players)) {
            if (errno == EAGAIN || errno == EWOULDBLOCK)
                overlay_clear();
            continue;
        }

        if (pkt.magic != HYDRA_MAGIC || pkt.version != HYDRA_VERSION)
            continue;
        if (pkt.count > HYDRA_MAX_PLAYERS)
            continue;
        if (n < (ssize_t)(offsetof(net_packet_t, players) + pkt.count * sizeof(net_player_t)))
            continue;
        if (pkt.count == 0) {
            overlay_clear();
            continue;
        }

        overlay_update(&pkt);
    }
}
