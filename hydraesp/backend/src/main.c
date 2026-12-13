#include "pch.h"

static void usage(const char *argv0)
{
    printf("HydraESP backend\n");
    printf("usage: %s [--config PATH] [--diag] [--probe] [--pid N] [--once]\n", argv0);
}

static int find_target_pid(void)
{
    static const char *names[] = { "ShadowTracker", "ShadowTrackerKR" };
    const char *custom = cfg_get("general.process", NULL);

    if (custom && *custom) {
        char buf[128];
        snprintf(buf, sizeof(buf), "%s", custom);
        char *save = NULL;
        for (char *tok = strtok_r(buf, ",", &save); tok; tok = strtok_r(NULL, ",", &save)) {
            while (*tok == ' ')
                tok++;
            int pid = mem_pid_by_name(tok);
            if (pid)
                return pid;
        }
    }

    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
        int pid = mem_pid_by_name(names[i]);
        if (pid)
            return pid;
    }
    return 0;
}

int main(int argc, char **argv)
{
    const char *cfg_path = NULL;
    bool probe = false;
    bool once = false;
    bool diag = false;
    int forced_pid = 0;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--config") == 0 && i + 1 < argc)
            cfg_path = argv[++i];
        else if (strcmp(argv[i], "--probe") == 0)
            probe = true;
        else if (strcmp(argv[i], "--once") == 0)
            once = true;
        else if (strcmp(argv[i], "--diag") == 0)
            diag = true;
        else if (strcmp(argv[i], "--pid") == 0 && i + 1 < argc)
            forced_pid = atoi(argv[++i]);
        else if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            usage(argv[0]);
            return 0;
        }
    }

    if (!cfg_path) {
        if (access("/var/mobile/hydraesp/config.ini", R_OK) == 0)
            cfg_path = "/var/mobile/hydraesp/config.ini";
        else if (access("config.ini", R_OK) == 0)
            cfg_path = "config.ini";
    }

    cfg_load(cfg_path);
    if (cfg_path)
        printf("[+] config: %s\n", cfg_path);
    else
        printf("[!] sin config.ini, usando defaults\n");

    offsets_load();
    aim_load();

    if (!jb_load()) {
        fprintf(stderr, "[-] no pude cargar libjailbreak.\n");
        fprintf(stderr, "    probe: HYDRA_JBROOT=/var/containers/Bundle/Application/.jbroot-XXXX\n");
        return 1;
    }
    printf("[+] libjailbreak: %s\n", jb_path());

    if (g_jb.initialize_primitives(true) == -1) {
        fprintf(stderr, "[-] initialize_primitives fallo\n");
        return 1;
    }

    if (diag) {
        printf("[diag] libjailbreak: %s\n", jb_path());
        printf("[diag] simbolos: init=%d proc_find=%d proc_task=%d kread=%d vread=%d sysinfo=%d\n",
               g_jb.initialize_primitives != NULL, g_jb.proc_find != NULL,
               g_jb.proc_task != NULL, g_jb.kread_ptr != NULL,
               g_jb.vreadbuf != NULL, g_jb.root_get_sysinfo != NULL);
        mem_print_kernel_offsets();
        return 0;
    }

    int port = cfg_int("general.port", 8080);
    int interval = cfg_int("general.interval_ms", 30);
    if (interval < 10)
        interval = 10;

    if (!net_init(port)) {
        fprintf(stderr, "[-] no pude abrir UDP :%d\n", port);
        return 1;
    }
    printf("[+] enviando a 127.0.0.1:%d cada %d ms\n", port, interval);

    int announced = 0;

    for (;;) {
        int pid = forced_pid ? forced_pid : find_target_pid();
        if (!pid) {
            if (!announced) {
                printf("[.] esperando ShadowTracker (PUBGM Global/KR)...\n");
                announced = 1;
            }
            usleep(1000 * 1000);
            continue;
        }
        announced = 0;

        uint64_t ttep = 0, base = 0;
        if (!mem_discover(pid, &ttep, &base)) {
            printf("[-] no pude descubrir ttep/base del pid %d\n", pid);
            usleep(1000 * 1000);
            continue;
        }
        printf("[+] pid=%d ttep=0x%llx base=0x%llx\n",
               pid, (unsigned long long)ttep, (unsigned long long)base);

        uint64_t uworld = game_decrypt_uworld(ttep, base + g_off.uworld);
        if (!uworld) {
            printf("[-] UWorld decrypt fallo (offset 0x%x). Ver tools/OFFSETS.md\n", g_off.uworld);
            usleep(1000 * 1000);
            continue;
        }
        printf("[+] UWorld = 0x%llx\n", (unsigned long long)uworld);

        hydra_packet pkt;
        memset(&pkt, 0, sizeof(pkt));
        pkt.magic = HYDRA_MAGIC;
        pkt.version = HYDRA_VERSION;

        if (probe) {
            int n = game_read_frame(ttep, uworld, &pkt);
            printf("[probe] frame=%d cam=(%.1f,%.1f,%.1f) fov=%.1f\n",
                   n, pkt.cam_loc.x, pkt.cam_loc.y, pkt.cam_loc.z, pkt.fov);
            return 0;
        }

        for (;;) {
            usleep(interval * 1000);

            memset(&pkt, 0, sizeof(pkt));
            pkt.magic = HYDRA_MAGIC;
            pkt.version = HYDRA_VERSION;

            int n = game_read_frame(ttep, uworld, &pkt);
            if (n < 0) {
                printf("[.] partida cerrada o lectura fallida, reenganchando...\n");
                break;
            }

            pkt.count = (uint16_t)n;
            net_send_packet(&pkt);

            if (once)
                return 0;
        }
        usleep(1000 * 1000);
    }
}
