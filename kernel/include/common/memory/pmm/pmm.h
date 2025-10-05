#ifndef PMM_PMM_H
#define PMM_PMM_H

#include <stddef.h>
#include <stdint.h>
#include "memory/memmap.h"

#ifndef CONFIG_PAGE_SIZE
#define CONFIG_PAGE_SIZE 4096
#endif

void initPMM(struct MemoryMap *memmap);
void *palloc(void);
void pfree(void *addr);
void *pallocn(size_t size);
void pfreen(void *addr, size_t size);
uintptr_t ptranslate(uintptr_t paddr);

#endif