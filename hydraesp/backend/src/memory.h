#pragma once

#include "pch.h"

uint64_t mem_proc_find(int pid);
uint64_t mem_proc_task(uint64_t proc);
uint64_t mem_kread_ptr(uint64_t va);

bool mem_read(uint64_t ttep, uint64_t vaddr, void *buffer, size_t size);
bool mem_write(uint64_t ttep, uint64_t vaddr, const void *buffer, size_t size);
uint8_t mem_read_u8(uint64_t ttep, uint64_t vaddr);
uint16_t mem_read_u16(uint64_t ttep, uint64_t vaddr);
uint32_t mem_read_u32(uint64_t ttep, uint64_t vaddr);
uint64_t mem_read_u64(uint64_t ttep, uint64_t vaddr);
float mem_read_float(uint64_t ttep, uint64_t vaddr);

/*
 * Discovers task->map, vm_map->pmap and pmap->ttep for the running iOS
 * instead of trusting hardcoded kernel offsets (iOS 17.1 differs from 16.x).
 */
bool mem_discover(int pid, uint64_t *out_ttep, uint64_t *out_base);
void mem_print_kernel_offsets(void);

int mem_pid_by_name(const char *name);
