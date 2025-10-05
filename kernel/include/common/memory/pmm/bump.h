#ifndef PMM_BUMP_H
#define PMM_BUMP_H

#include "memory/memmap.h"

void initBumpAllocator(struct MemoryMap *memmap);
void *ealloc(size_t size);

#endif