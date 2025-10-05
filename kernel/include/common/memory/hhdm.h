#ifndef HHDM_H
#define HHDM_H

#include <stdint.h>

extern uintptr_t hhdmBase;

static inline uintptr_t getPhysicalAddress(uintptr_t vaddr) {
    return vaddr - hhdmBase;
}

static inline uintptr_t getVirtualAddress(uintptr_t paddr) {
    return paddr + hhdmBase;
}

#endif