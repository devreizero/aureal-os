#include <stddef.h>
#include <stdint.h>
#include "debug/assert.h"
#include "memory/pmm/buddy.h"
#include "debug/logger.h"
#include "memory/pmm/pmm.h"
#include "memory/vmm/vmm.h"
#include "misc/macros.h"

static const size_t MAX_ORDER = 11;
static const size_t PAGE_SIZE = CONFIG_PAGE_SIZE;

static void insertBlock(struct BuddyAllocator *self, uint8_t order, uintptr_t paddr);
static uintptr_t popBlock(struct BuddyAllocator *self, uint8_t order);
static void removeBlock(struct BuddyAllocator *self, uint8_t order, struct FreeBlock *node);

void initBuddyAllocator(struct BuddyAllocator *self, void *paddrStart, size_t size) {
    kassert(paddrStart != NULL);
    kassert(size > 0);

    uintptr_t paddrStartAligned = ALIGN_UP((uintptr_t) paddrStart, PAGE_SIZE);
    size_t sizeAligned = ALIGN_DOWN(size, PAGE_SIZE);

    self->baseAddr  = paddrStartAligned;
    self->totalSize = sizeAligned;
    
    for (uint8_t i = 0; i < MAX_ORDER; i++) {
        self->freelist[i].count = 0;
        self->freelist[i].head  = NULL;
    }

    kdprintln("|-- Buddy freelists nulled");
    uintptr_t addr = paddrStartAligned;
    size_t remaining = sizeAligned;
    size_t blockSize;

    kdprintln("|-- Buddy freelists order loop start");
    for (uint8_t order = MAX_ORDER; order <= MAX_ORDER; order--) {
        blockSize = (1UL << order) * PAGE_SIZE;
        kassert(blockSize > 0);

        kdprintz("  |-- order: ");
        kdprintint(order);
        kdprintz("\tblockSize: ");
        kdprintint(blockSize);
        kdprintln("");

        while (remaining >= blockSize) {
            kdprintln("  |-- Buddy insert block start");
            insertBlock(self, order, addr);
            kdprintln("  |-- Buddy insert block post");

            addr += blockSize;
            remaining -= blockSize;
            kdprintln("  |-- Buddy insert block done");
        }
        kdprintln("|--|-- Buddy freelists order loop entry end");
    }
    kdprintln("|-- Buddy freelists order loop end");
}

void *oalloc(struct BuddyAllocator *self, size_t order) {
    kdprintz("oalloc: arg(order): ");
    kdprintint(order);
    kdprintln("");
    kassert(self != NULL);
    kassert(order > 0);

    for (size_t i = order; i <= MAX_ORDER; i++) {
        uintptr_t paddr = popBlock(self, i);
        if (!paddr) {
            continue;
        }

        // Split down if bgger
        while (i > order) {
            i--;
            size_t blockSize = (1UL << i) * PAGE_SIZE;
            insertBlock(self, i, paddr + blockSize);
        }

        return (void *) ptranslate(paddr);
    }

    return NULL;
}

void ofree(struct BuddyAllocator *self, void *vaddr, size_t order) {
    uintptr_t paddr = vtranslate((uintptr_t) vaddr);
    size_t blockSize = (1UL << order) * PAGE_SIZE;

    while (order < MAX_ORDER) {
        uintptr_t buddyPaddr = ((paddr - self->baseAddr) ^ blockSize) + self->baseAddr;

        struct FreeList *freelist = self->freelist + order;
        struct FreeBlock *node = freelist->head;

        while (node) {
            uintptr_t nodePAddr = vtranslate((uintptr_t) node);
            if (nodePAddr == buddyPaddr) {
                removeBlock(self, order, node);
                if (buddyPaddr < paddr) {
                    paddr = buddyPaddr;
                }
                blockSize <<= 1;
                order++;
                goto tryMerge;
            }
            node = node->next;
        }
        break;
        tryMerge:;
    }

    insertBlock(self, order, paddr);
}

static void insertBlock(struct BuddyAllocator *self, uint8_t order, uintptr_t paddr) {
    size_t blockSize = (1UL << order) * PAGE_SIZE;

    if ((paddr - self->baseAddr) & (blockSize - 1)) {
        return;
    }

    struct FreeList *freelist = self->freelist + order;
    struct FreeBlock *node = (struct FreeBlock *) ptranslate(paddr);

    node->next = freelist->head;
    freelist->head = node;
    freelist->count++;
}

static uintptr_t popBlock(struct BuddyAllocator *self, uint8_t order) {
    kassert(self != NULL);
    struct FreeList *freelist = self->freelist + order;
    kassert(freelist != NULL);
    if (!freelist->head) {
        return 0;
    }

    kdprintz("buddy-popBlock: order = ");
    kdprintint(order);
    kdprintln("");

    struct FreeBlock *node = freelist->head;
    freelist->head = node->next;
    freelist->count--;

    kdprintz("buddy-popBlock: retuned virtual address = ");
    kdprintint((uintptr_t) node);
    kdprintln("");

    kdprintz("buddy-popBlock: retuned physical address = ");
    kdprintint(vtranslate((uintptr_t) node));
    kdprintln("");
    
    return vtranslate((uintptr_t) node);
}

static void removeBlock(struct BuddyAllocator *self, uint8_t order, struct FreeBlock *node) {
    struct FreeList *freelist = self->freelist + order;
    freelist->head = node->next;
    freelist->count--;
}