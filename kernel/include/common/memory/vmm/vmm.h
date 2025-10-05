#ifndef VMM_VMM_H
#define VMM_VMM_H

#include <stddef.h>
#include <stdint.h>

void initVMM(void);
int vmap(uintptr_t vaddr, uintptr_t paddr, size_t size, uint32_t flags);
int vunmap(uintptr_t vaddr, size_t size);
void *valloc(size_t size);
void vfree(void *vaddr, size_t size);
uintptr_t vtranslate(uintptr_t vaddr);

#endif