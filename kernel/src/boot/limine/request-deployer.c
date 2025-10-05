#include "limine/limine.h"
#include "limine/request-deployer.h"

#define LIMINE_DEFINE(VARIABLE_NAME, TYPE, ID, EXTRA)    \
__attribute__((used, section(".limine_requests")))       \
volatile struct TYPE LIMINE_REQ(VARIABLE_NAME) = {       \
    .id = ID,                                            \
    .revision = 0 EXTRA                                  \
}

__attribute__((used, section(".limine_requests")))
volatile LIMINE_BASE_REVISION(3);

LIMINE_DEFINE(memmap, limine_memmap_request, LIMINE_MEMMAP_REQUEST, );
LIMINE_DEFINE(framebuffer, limine_framebuffer_request, LIMINE_FRAMEBUFFER_REQUEST, );
LIMINE_DEFINE(rsdp, limine_rsdp_request, LIMINE_RSDP_REQUEST, );
LIMINE_DEFINE(executableAddress, limine_executable_address_request, LIMINE_EXECUTABLE_ADDRESS_REQUEST, );
LIMINE_DEFINE(hhdm, limine_hhdm_request, LIMINE_HHDM_REQUEST, );
LIMINE_DEFINE(mp, limine_mp_request, LIMINE_MP_REQUEST, );