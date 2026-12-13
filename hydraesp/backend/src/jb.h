#pragma once

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

typedef struct {
    void *handle;

    int (*initialize_primitives)(bool rw);
    uint64_t (*proc_find)(int pid);
    uint64_t (*proc_task)(uint64_t proc);
    uint64_t (*kread_ptr)(uint64_t va);
    int (*vreadbuf)(uint64_t ttep, const void *addr, void *out, size_t len);
    int (*vwritebuf)(uint64_t ttep, void *addr, const void *data, size_t len);
    void *(*info_serialized)(void);
    int (*root_get_sysinfo)(void **out);
} hydra_jb;

extern hydra_jb g_jb;

/* Finds libjailbreak (rootHide / Dopamine / Relaxin-style jbroots) and resolves symbols. */
bool jb_load(void);

/* Prints where libjailbreak was found, useful for debugging. */
const char *jb_path(void);
