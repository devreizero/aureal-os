#include <stdint.h>

#include "x86/interrupt/idt.h"
#include "debug/logger.h"

extern void *isrStubTable[];
extern void *irqStubTable[];

static struct IDTEntry entries[256];
static struct IDTDescriptor descriptor = (struct IDTDescriptor) {
    .limit     = sizeof(entries) - 1,
    .vaddrBase = (uintptr_t) entries
};

static void setEntry(struct IDTEntry *target, uintptr_t offset, uint16_t segmentSelector, uint8_t ist, uint8_t typeAttributes) {
    target->offsetLow = offset & 0xFFFF;
    target->segmentSelector = segmentSelector;
    target->typeAttributes = typeAttributes;
    target->offsetHigh = (offset >> 16) & 0xFFFF;
    #ifdef BUILD_64BITS
    target->interruptStackTable = ist;
    target->offset64 = (offset >> 32) & 0xFFFFFFFF;
    target->reserved = 0;
    #else
    target->interruptStackTable = 0;
    #endif
}

void initInterrupt() {
    for (uint8_t i = 0; i < 32; i++)  {
        setEntry(entries + i, (uintptr_t) isrStubTable[i], 0x28, 0, 0x8E);
    }

    for (uint8_t i = 32; i < 255; i++) {
        setEntry(entries + i, (uintptr_t) irqStubTable[i - 32], 0x28, 0, 0x8E);
    }

    setEntry(entries + 255, (uintptr_t) irqStubTable[223], 0x28, 0, 0x8E);

    __asm__ volatile("lidt %0" : : "m"(descriptor));
    __asm__ volatile("sti");

    kdprintln("IDT Initialized");
}