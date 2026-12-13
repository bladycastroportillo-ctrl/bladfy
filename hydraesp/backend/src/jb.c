#include "pch.h"

hydra_jb g_jb = {0};
static char g_jb_path[PATH_MAX] = "";
static char g_jb_root[PATH_MAX] = "";

static bool is_file(const char *p)
{
    return access(p, R_OK) == 0;
}

static bool try_root(const char *root)
{
    if (!root || !*root)
        return false;

    char lib[PATH_MAX];
    snprintf(lib, sizeof(lib), "%s/basebin/libjailbreak.dylib", root);
    if (!is_file(lib))
        return false;

    snprintf(g_jb_path, sizeof(g_jb_path), "%s", lib);
    snprintf(g_jb_root, sizeof(g_jb_root), "%s", root);
    return true;
}

static bool find_roothide_root(void)
{
    /*
     * rootHide randomises the jbroot name, e.g.
     * /var/containers/Bundle/Application/.jbroot-1A2B3C4D
     */
    DIR *d = opendir("/var/containers/Bundle/Application");
    if (!d)
        return false;

    struct dirent *de;
    bool found = false;
    while ((de = readdir(d))) {
        if (strncmp(de->d_name, ".jbroot-", 8) != 0)
            continue;

        char root[PATH_MAX];
        snprintf(root, sizeof(root), "/var/containers/Bundle/Application/%s", de->d_name);
        if (try_root(root)) {
            found = true;
            break;
        }
    }
    closedir(d);
    return found;
}

static void *pick(void *handle, const char *primary, const char *fallback)
{
    void *sym = dlsym(handle, primary);
    if (!sym && fallback)
        sym = dlsym(handle, fallback);
    return sym;
}

bool jb_load(void)
{
    if (g_jb.handle)
        return true;

    const char *env_root = getenv("HYDRA_JBROOT");
    const char *env_root2 = getenv("JBROOT");

    if (try_root(env_root) || try_root(env_root2) || try_root("/var/jb") || find_roothide_root()) {
        /* found a root with basebin/libjailbreak.dylib */
    } else {
        /*
         * Last resort: let dyld resolve it. Works when the binary is started
         * from a shell that already has the jailbreak environment set up.
         */
        snprintf(g_jb_path, sizeof(g_jb_path), "libjailbreak.dylib");
    }

    void *h = dlopen(g_jb_path, RTLD_NOW | RTLD_LOCAL);
    if (!h) {
        fprintf(stderr, "[-] dlopen(%s): %s\n", g_jb_path, dlerror());
        return false;
    }

    g_jb.handle = h;
    g_jb.initialize_primitives = (int (*)(bool))pick(h, "jbclient_initialize_primitives_internal",
                                                       "jbclient_initialize_primitives");
    g_jb.proc_find = (uint64_t (*)(int))pick(h, "proc_find", "jbclient_proc_find");
    g_jb.proc_task = (uint64_t (*)(uint64_t))pick(h, "proc_task", "jbclient_proc_task");
    g_jb.kread_ptr = (uint64_t (*)(uint64_t))pick(h, "kread_ptr", "jbclient_kread_ptr");
    g_jb.vreadbuf = (int (*)(uint64_t, const void *, void *, size_t))pick(h, "vreadbuf", "jbclient_vreadbuf");
    g_jb.vwritebuf = (int (*)(uint64_t, void *, const void *, size_t))pick(h, "vwritebuf", "jbclient_vwritebuf");
    g_jb.info_serialized = (void *(*)(void))dlsym(h, "jbinfo_get_serialized");
    g_jb.root_get_sysinfo = (int (*)(void **))dlsym(h, "jbclient_root_get_sysinfo");

    if (!g_jb.initialize_primitives || !g_jb.proc_find || !g_jb.proc_task ||
        !g_jb.kread_ptr || !g_jb.vreadbuf) {
        fprintf(stderr, "[-] libjailbreak cargada pero faltan simbolos\n");
        return false;
    }

    return true;
}

const char *jb_path(void)
{
    return g_jb_path;
}
