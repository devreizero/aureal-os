#include <stddef.h>
#include <stdint.h>
#include "debug/assert.h"
#include "debug/logger.h"
#include "memory/hhdm.h"
#include "memory/memmap.h"
#include "memory/pmm.h"
#include "misc/memops.h"

#define TOP_1MB (0x100000 / CONFIG_PAGE_SIZE)
#define TOP_4GB ((uint64_t) 0x100000000 / CONFIG_PAGE_SIZE)

#define ROUND_DOWN(x, align) ((x) & ~((align) - 1))
#define ROUND_UP(x, align) (ROUND_DOWN((x) + ((align) - 1), (align)))

#define GET_PAGEID(page) (((uintptr_t) (page) - (uintptr_t) pages) / sizeof(struct Page))
#define BOUNDCHECK_PAGE(pageID) kassert((pageID) * CONFIG_PAGE_SIZE < (uintptr_t) pages || (pageID) * CONFIG_PAGE_SIZE >= (uintptr_t) (pages + pageCount))

struct Section {
    uintmax_t baseID;
    uintmax_t topID;
    uintmax_t searchStart;
};

static struct Section sections[PMM_SECTION_COUNT] = {
    {0, TOP_1MB, 0},
    {TOP_1MB, TOP_4GB, TOP_1MB},
    {TOP_4GB, 0xffffffffffffffffL, TOP_4GB}
};

static size_t memorySize;
static size_t pageCount;
static size_t freePageCount;
static struct Page *pages;

uintptr_t hhdmBase;

static void insertToFreeList(struct Page *page) {
    uintmax_t pageID = GET_PAGEID(page);
    BOUNDCHECK_PAGE(pageID);

    struct Page **list;
    struct Page **tail;

    int section;

    if (pageID < TOP_1MB) {
        section = PMM_SECTION_1MB;
    } else if (pageID < TOP_4GB) {
        section = PMM_SECTION_4GB;
    } else {
        section = PMM_SECTION_DEFAULT;
    }

    
}

void initPMM(struct MemoryMap *memmap, uintptr_t hhdmOffset) {
    hhdmBase = hhdmOffset;

    size_t top = 0, sectionTop;
    struct MemoryMapEntry *biggest = NULL,
                          *entry;

    kprintln("pmm: ranges:");
    for (size_t i = 0; i < memmap->entryCount; i++) {
        entry = memmap->entries + i;

        kprintz("pmm: ");
        kprinthex(entry->base);
        kprintz(" -> ");
        kprinthex(entry->base + entry->length);
        kprintz(": ");
        kprintint(entry->type);
        kprintz("\r\n");

        switch (entry->type) {
            case MEM_BOOTLOADER_RECLAIMABLE:
            case MEM_ACPI_RECLAIMABLE:
                sectionTop = entry->base + entry->length;
                if (sectionTop > top) {
                    top = sectionTop;
                }
            case MEM_USABLE:
                if (biggest == NULL || entry->length > biggest->length) {
                    biggest = entry;
                }

                memorySize += entry->length;
            default: break;
        }

        pages = (struct Page *) getVirtualAddress(biggest->base);
        pageCount = ROUND_UP(top, CONFIG_PAGE_SIZE) / CONFIG_PAGE_SIZE;

        memset(pages, 0, pageCount * sizeof(struct Page));
        kprintz("pmm: ");
        kprintint(ROUND_UP(pageCount * sizeof(struct Page), CONFIG_PAGE_SIZE) / CONFIG_PAGE_SIZE);
        kprintln(" pages used for page list");

        for (size_t i = 0; i < memmap->entryCount; i++) {
            entry = memmap->entries + i;
            if (entry->type == MEM_USABLE) {
                unsigned int firstUsablePage = entry == biggest
                                                ? ROUND_UP(entry->base + pageCount * sizeof(struct Page), CONFIG_PAGE_SIZE) / CONFIG_PAGE_SIZE
                                                : entry->base / CONFIG_PAGE_SIZE;
                
                for (uint32_t i = firstUsablePage; i < (entry->base + entry->length) / CONFIG_PAGE_SIZE; i++) {
                    pages[i].flags = PG_FREE;
                    insertToFreeList(pages + i);
                }
            }
        }
    }
}