#include "memory/vmm/vmm.h"
#include "memory/hhdm.h"
#include <stdint.h>
uintptr_t vtranslate(uintptr_t vaddr) {
    return vaddr - hhdmBase;
}