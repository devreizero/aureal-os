#include <stddef.h>
#include "limine/limine.h"
#include "limine/request-deployer.h"
#include "memory/memmap.h"

LIMINE_MEMMAP();

static struct MemoryMapEntry initialEntries[64];

void standardizeMemmap(struct MemoryMap *memmap) {
    struct limine_memmap_response res = *LIMINE_REQ(memmap).response;
    struct limine_memmap_entry *limineEntry;

    for (size_t i = 0;
            i < res.entry_count
            && i < (sizeof(initialEntries) / sizeof(struct MemoryMapEntry));
            i++) {
        
        limineEntry = res.entries[i];
        initialEntries[i].base   = limineEntry->base;
        initialEntries[i].length = limineEntry->length;

        switch (limineEntry->type) {
            case LIMINE_MEMMAP_USABLE:                  initialEntries[i].type = MEM_USABLE; break;
            case LIMINE_MEMMAP_RESERVED:                initialEntries[i].type = MEM_RESERVED; break;
            case LIMINE_MEMMAP_ACPI_NVS:                initialEntries[i].type = MEM_ACPI_NVS; break;
            case LIMINE_MEMMAP_ACPI_RECLAIMABLE:        initialEntries[i].type = MEM_ACPI_RECLAIMABLE; break;
            case LIMINE_MEMMAP_BOOTLOADER_RECLAIMABLE:  initialEntries[i].type = MEM_BOOTLOADER_RECLAIMABLE; break;
            case LIMINE_MEMMAP_BAD_MEMORY:              initialEntries[i].type = MEM_BADMEM; break;
            case LIMINE_MEMMAP_EXECUTABLE_AND_MODULES:  initialEntries[i].type = MEM_KERNEL; break;
            case LIMINE_MEMMAP_FRAMEBUFFER:             initialEntries[i].type = MEM_FRAMEBUFFER; break;
            default:                                    initialEntries[i].type = MEM_UNKNOWN; break;
        }
    }

    memmap->entryCount = res.entry_count;
    memmap->entries    = initialEntries;
}