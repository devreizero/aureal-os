#include "debug/logger.h"
#include "memory/hhdm.h"
#include "memory/memmap.h"
#include "memory/pmm/bump.h"
#include "memory/pmm/buddy.h"
#include "memory/pmm/pmm.h"
#include "misc/macros.h"
#include "misc/memops.h"
#include "portability/hang.h"
#include "portability/portable-boot-data.h"

extern uintptr_t hhdmBase;
extern void initInterrupt();

uintptr_t hhdmBase;

#ifndef BUILD_STASH
#define BUILD_STASH "No Stash"
#endif

#ifdef BUILD_64BITS
#define BUILD_BIT "64-bit"
#else
#define BUILD_BIT "32-bit"
#endif

void __noret kmain(struct PortableBootData *bootData) {
    kdprintln("Build Stash: " BUILD_STASH);
    kdprintln("Build is " BUILD_BIT);

    hhdmBase = bootData->hhdmOffset;

    if (!bootData->pagingEnabled) {
        // initPaging();
    }
    dumpMemoryMap(&bootData->memmap);
    initInterrupt();
    initBumpAllocator(&bootData->memmap);
    // initZoneAllocator();
    // initPaging();
    // initInterrupt();

    const char msg[] = "kernel reached end";
    char *out = ealloc(sizeof(msg));
    memcpy(out, msg, sizeof(msg));

    kdprintln(out);

    hang();
}