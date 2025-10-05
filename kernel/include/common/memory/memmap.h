#ifndef MEMMAP_H
#define MEMMAP_H

#include <stddef.h>
#include <stdint.h>

enum MemoryMapType {
    MEM_USABLE,
    MEM_RESERVED,
    MEM_ACPI_NVS,
    MEM_ACPI_RECLAIMABLE,
    MEM_BOOTLOADER_RECLAIMABLE,
    MEM_BADMEM,
    MEM_KERNEL,
    MEM_FRAMEBUFFER,
    MEM_MMIO,
    MEM_UNKNOWN
};

struct MemoryMapEntry {
    uintptr_t base;
    size_t    length;
    enum MemoryMapType type;
};

struct MemoryMap {
    struct MemoryMapEntry *entries;
    size_t entryCount;
};

void dumpMemoryMap(struct MemoryMap *memmap);
void standardizeMemmap(struct MemoryMap *memmap);

#endif