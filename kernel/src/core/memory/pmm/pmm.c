#include <stddef.h>
#include <stdint.h>
#include "memory/pmm/pmm.h"
#include "debug/logger.h"
#include "memory/hhdm.h"
#include "memory/memmap.h"
#include "memory/pmm/buddy.h"
#include "misc/memops.h"

// static struct BuddyAllocator *zones = NULL;

// void initPMM(struct MemoryMap *memmap) {
//     struct MemoryMapEntry *mEntry;

//     for (size_t i = memmap->entryCount; i > 0; --i) {
//         mEntry = memmap->entries + i - 1;

        
//     }
// }

uintptr_t ptranslate(uintptr_t paddr) {
    return paddr + hhdmBase;
}