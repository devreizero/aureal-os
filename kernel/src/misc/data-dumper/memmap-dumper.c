#ifndef NDEBUG

#include <stddef.h>
#include "debug/logger.h"
#include "memory/memmap.h"

void dumpMemoryMap(struct MemoryMap *memmap) {
    struct MemoryMapEntry *entry;

    kdprintln("memmap-dumper: dumping");
    kdprintz("memmap-dumper: entry count = ");
    kdprintint(memmap->entryCount);
    kdprintln("");

    for (size_t i = 0; i < memmap->entryCount; i++) {
        entry = memmap->entries + i;

        kdprintz("\r\nmemmap-dumper: entry ");
        kdprintint(i);

        kdprintchar(' ');
        switch (entry->type) {
            case MEM_USABLE:                    kdprintz("USABLE"); break;
            case MEM_RESERVED:                  kdprintz("RESERVED"); break;
            case MEM_ACPI_NVS:                  kdprintz("ACPI_NVS"); break;
            case MEM_ACPI_RECLAIMABLE:          kdprintz("ACPI_RECLAMABLE"); break;
            case MEM_BOOTLOADER_RECLAIMABLE:    kdprintz("BOOTLOADER_RECLAIMABLE"); break;
            case MEM_BADMEM:                    kdprintz("BAD_MEMORY"); break;
            case MEM_KERNEL:                    kdprintz("KERNEL"); break;
            case MEM_FRAMEBUFFER:               kdprintz("FRAMEBUFFER"); break;
            case MEM_MMIO:                      kdprintz("MMIO"); break;
            case MEM_UNKNOWN:                   kdprintz("UNKNOWN"); break;
        }

        kdprintz("\r\n\tbase: ");
        kdprintint(entry->base);
        kdprintz(" (");
        kdprinthex(entry->base);
        kdprintln(")");

        kdprintz("\tlength: ");
        kdprintint(entry->length);
        kdprintz(" (");
        kdprinthex(entry->length);
        kdprintln(")");
    }
}

#else

void dumpMemoryMap(struct MemoryMap *memmap) {}

#endif