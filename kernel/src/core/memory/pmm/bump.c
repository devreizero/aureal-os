#include <stddef.h>
#include <stdint.h>
#include "debug/assert.h"
#include "memory/memmap.h"
#include "memory/pmm/pmm.h"
#include "memory/pmm/bump.h"

static uintptr_t base;
static uintptr_t bump;
static size_t size;

void initBumpAllocator(struct MemoryMap *memmap) {
    kassert(memmap != NULL);

    struct MemoryMapEntry *biggestEntry = NULL;
    struct MemoryMapEntry *entry;
    for (size_t i = memmap->entryCount; i > 0; --i) {
        entry = memmap->entries + i - 1;
        if (entry->type == MEM_USABLE) {
            if (biggestEntry == NULL) {
                biggestEntry = entry;
                continue;
            }

            if (biggestEntry->length < entry->length)
                biggestEntry = entry;
        } else if (entry->type == MEM_KERNEL) {
            break;
        }
    }

    base = biggestEntry->base;
    bump = biggestEntry->base;
    size = biggestEntry->length;
}

void *ealloc(size_t size) {
    uintptr_t ret = bump;
    bump += size;
    return (void *) ptranslate(ret);
}