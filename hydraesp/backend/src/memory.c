#include "pch.h"

/*
 * Kernel pointer heuristic for arm64e: the kernel lives in the top
 * 0xffff... range, user pointers are far below it.
 */
static bool is_kernel_ptr(uint64_t p)
{
    return p >= 0xffff000000000000ULL;
}

static bool is_phys_ptr(uint64_t p)
{
    return p != 0 && p < 0x10000000000ULL && (p & 0xfff) == 0;
}

uint64_t mem_proc_find(int pid) { return g_jb.proc_find(pid); }
uint64_t mem_proc_task(uint64_t proc) { return g_jb.proc_task(proc); }
uint64_t mem_kread_ptr(uint64_t va) { return g_jb.kread_ptr(va); }

bool mem_read(uint64_t ttep, uint64_t vaddr, void *buffer, size_t size)
{
    if (!ttep || !vaddr || !buffer || !size)
        return false;
    return g_jb.vreadbuf(ttep, (const void *)vaddr, buffer, size) == 0;
}

bool mem_write(uint64_t ttep, uint64_t vaddr, const void *buffer, size_t size)
{
    if (!ttep || !vaddr || !buffer || !size)
        return false;
    if (!g_jb.vwritebuf)
        return false;
    return g_jb.vwritebuf(ttep, (void *)vaddr, buffer, size) == 0;
}

uint8_t mem_read_u8(uint64_t ttep, uint64_t vaddr)
{
    uint8_t v = 0;
    mem_read(ttep, vaddr, &v, sizeof(v));
    return v;
}

uint16_t mem_read_u16(uint64_t ttep, uint64_t vaddr)
{
    uint16_t v = 0;
    mem_read(ttep, vaddr, &v, sizeof(v));
    return v;
}

uint32_t mem_read_u32(uint64_t ttep, uint64_t vaddr)
{
    uint32_t v = 0;
    mem_read(ttep, vaddr, &v, sizeof(v));
    return v;
}

uint64_t mem_read_u64(uint64_t ttep, uint64_t vaddr)
{
    uint64_t v = 0;
    mem_read(ttep, vaddr, &v, sizeof(v));
    return v;
}

float mem_read_float(uint64_t ttep, uint64_t vaddr)
{
    float v = 0;
    mem_read(ttep, vaddr, &v, sizeof(v));
    return v;
}

static bool is_macho(uint64_t ttep, uint64_t base)
{
    uint32_t magic = 0;
    if (!mem_read(ttep, base, &magic, sizeof(magic)))
        return false;
    return magic == 0xfeedfacf; /* MH_MAGIC_64 */
}

/*
 * libjailbreak (Dopamine 3.x) knows the kernel struct offsets for the
 * running build and serialises them through jbinfo_get_serialized().
 * If we can read that dictionary we avoid guessing anything.
 */
typedef struct {
    uint32_t task_map;
    uint32_t vm_pmap;
    uint32_t pmap_ttep;
    uint32_t vm_hdr;
    uint32_t hdr_first;
    uint32_t entry_start;
    uint32_t entry_next;
} koffs;

typedef uint64_t (*xpc_get_u64_fn)(void *dict, const char *key);
static xpc_get_u64_fn g_xpc_u64 = NULL;

static bool load_xpc(void)
{
    if (g_xpc_u64)
        return true;
    void *h = dlopen("/usr/lib/libxpc.dylib", RTLD_LAZY);
    if (h)
        g_xpc_u64 = (xpc_get_u64_fn)dlsym(h, "xpc_dictionary_get_uint64");
    if (!g_xpc_u64)
        g_xpc_u64 = (xpc_get_u64_fn)dlsym(RTLD_DEFAULT, "xpc_dictionary_get_uint64");
    return g_xpc_u64 != NULL;
}

static bool koffs_dynamic(koffs *o)
{
    if (!load_xpc())
        return false;

    void *dict = NULL;
    if (g_jb.root_get_sysinfo) {
        if (g_jb.root_get_sysinfo(&dict) != 0)
            dict = NULL;
    }
    if (!dict && g_jb.info_serialized)
        dict = g_jb.info_serialized();
    if (!dict)
        return false;

    memset(o, 0, sizeof(*o));
    o->task_map    = (uint32_t)g_xpc_u64(dict, "kernelStruct.task.map");
    o->vm_pmap     = (uint32_t)g_xpc_u64(dict, "kernelStruct.vm_map.pmap");
    o->pmap_ttep   = (uint32_t)g_xpc_u64(dict, "kernelStruct.pmap.ttep");
    o->vm_hdr      = (uint32_t)g_xpc_u64(dict, "kernelStruct.vm_map.hdr");
    o->hdr_first   = (uint32_t)g_xpc_u64(dict, "kernelStruct.vm_map_header.first");
    o->entry_start = (uint32_t)g_xpc_u64(dict, "kernelStruct.vm_map_entry.start");
    o->entry_next  = (uint32_t)g_xpc_u64(dict, "kernelStruct.vm_map_entry.next");

    return o->task_map && o->vm_pmap && o->pmap_ttep && o->hdr_first && o->entry_start;
}

static bool resolve_with(const koffs *o, uint64_t task, uint64_t *out_ttep, uint64_t *out_base)
{
    uint64_t map = mem_kread_ptr(task + o->task_map);
    if (!is_kernel_ptr(map))
        return false;

    uint64_t pmap = mem_kread_ptr(map + o->vm_pmap);
    if (!is_kernel_ptr(pmap))
        return false;

    uint64_t ttep = mem_kread_ptr(pmap + o->pmap_ttep);
    if (!is_phys_ptr(ttep))
        return false;

    uint64_t entry = mem_kread_ptr(map + o->vm_hdr + o->hdr_first);
    for (int i = 0; i < 8 && is_kernel_ptr(entry); i++) {
        /* vm_map_entry lives in kernel memory, so use kread_ptr, not vreadbuf. */
        uint64_t base = mem_kread_ptr(entry + o->entry_start);
        if (base && !is_kernel_ptr(base) && is_macho(ttep, base)) {
            *out_ttep = ttep;
            *out_base = base;
            return true;
        }
        entry = mem_kread_ptr(entry + o->entry_next);
    }

    return false;
}

bool mem_discover(int pid, uint64_t *out_ttep, uint64_t *out_base)
{
    uint64_t proc = mem_proc_find(pid);
    if (!proc)
        return false;

    uint64_t task = mem_proc_task(proc);
    if (!task)
        return false;

    koffs o;
    if (koffs_dynamic(&o)) {
        if (resolve_with(&o, task, out_ttep, out_base)) {
            printf("[+] offsets de kernel via libjailbreak (task.map=0x%x pmap.ttep=0x%x)\n",
                   o.task_map, o.pmap_ttep);
            return true;
        }
        printf("[!] offsets dinamicos no resolvieron, probando fallback\n");
    }

    /*
     * Fallback for older libjailbreak builds that do not export
     * jbinfo_get_serialized. These are the iOS 16/17 values.
     */
    static const koffs fallback[] = {
        { 0x28, 0x40, 0x8, 0x10, 0x18, 0x10, 0x0 },
        { 0x28, 0x48, 0x8, 0x10, 0x18, 0x10, 0x0 },
        { 0x30, 0x40, 0x8, 0x10, 0x18, 0x10, 0x0 },
    };

    for (size_t i = 0; i < sizeof(fallback) / sizeof(fallback[0]); i++) {
        if (resolve_with(&fallback[i], task, out_ttep, out_base)) {
            printf("[+] offsets de kernel via fallback #%zu\n", i);
            return true;
        }
    }

    return false;
}

void mem_print_kernel_offsets(void)
{
    koffs o;
    if (!koffs_dynamic(&o)) {
        printf("[diag] sysinfo no disponible; se usaria el fallback 0x28/0x40/0x8\n");
        return;
    }

    printf("[diag] task.map=0x%x  vm_map.pmap=0x%x  pmap.ttep=0x%x\n",
           o.task_map, o.vm_pmap, o.pmap_ttep);
    printf("[diag] vm_map.hdr=0x%x  hdr.first=0x%x  entry.start=0x%x  entry.next=0x%x\n",
           o.vm_hdr, o.hdr_first, o.entry_start, o.entry_next);
}

int mem_pid_by_name(const char *name)
{
    int mib[4] = { CTL_KERN, KERN_PROC, KERN_PROC_ALL, 0 };
    size_t size = 0;

    if (sysctl(mib, 4, NULL, &size, NULL, 0) != 0 || size == 0)
        return 0;

    struct kinfo_proc *procs = malloc(size);
    if (!procs)
        return 0;

    if (sysctl(mib, 4, procs, &size, NULL, 0) != 0) {
        free(procs);
        return 0;
    }

    int count = (int)(size / sizeof(struct kinfo_proc));
    int pid = 0;
    for (int i = 0; i < count; i++) {
        if (strcmp(procs[i].kp_proc.p_comm, name) == 0) {
            pid = procs[i].kp_proc.p_pid;
            break;
        }
    }

    free(procs);
    return pid;
}
