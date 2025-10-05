#ifndef PORTABLE_BOOT_DATA
#define PORTABLE_BOOT_DATA

#include <stdint.h>
#include "driver/framebuffer.h"
#include "memory/memmap.h"

struct PortableBootData {
    struct Framebuffer framebuffer;
    struct MemoryMap memmap;
    uintptr_t hhdmOffset;
    uint8_t pagingEnabled;
};

#endif