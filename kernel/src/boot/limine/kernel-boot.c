#include "debug/logger.h"
#include "logger/serial.h"
#include "limine/limine.h"
#include "limine/request-deployer.h"
#include "memory/memmap.h"
#include "misc/macros.h"
#include "portability/portable-boot-data.h"

extern void  __noret kmain(struct PortableBootData *);
extern void ksetupArch();

LIMINE_HHDM();

void __noret kboot() {
    struct PortableBootData bootData;

    initSerialLogger(9600);
    kdprintln("Boot code ran, setting up things.");
    kdprintln("Using bootloader: Limine");
    standardizeMemmap(&bootData.memmap);

    bootData.hhdmOffset = LIMINE_REQ(hhdm).response->offset;
    bootData.pagingEnabled = 1;

    // initPaging();

    // ksetupArch();
    kmain(&bootData);
}