#ifndef PMM_BUDDY_H
#define PMM_BUDDY_H

#include <stddef.h>
#include <stdint.h>
#include "memory/pmm/pmm.h"

#define SIZE_TO_ORDER(size) (((size) <= CONFIG_PAGE_SIZE)                                               \
                                ? 0                                                                     \
                                : (8 * sizeof(unsigned long) -                                          \
                                    __builtin_clz( (( (size) + 4096 - 1 ) >> 12) - 1) ))

struct FreeList {
    struct FreeBlock *head;
    size_t count;
};

struct FreeBlock {
    struct FreeBlock *next;
};

struct BuddyAllocator {
    uintptr_t baseAddr;
    size_t totalSize;
    size_t numBlocks;
    struct FreeList freelist[CONFIG_PAGE_SIZE + 1];
};

void initBuddyAllocator(struct BuddyAllocator *self, void *paddrStart, size_t size);
void *oalloc(struct BuddyAllocator *self, size_t order);
void ofree(struct BuddyAllocator *self, void *vaddr, size_t order);

#endif