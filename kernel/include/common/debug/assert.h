#ifndef DEBUG_ASSERT_H
#define DEBUG_ASSERT_H

#include "debug/logger.h"
#include "portability/hang.h"

#ifndef NDEBUG
#define kassert(condition)                  \
if(!(condition)) {                            \
    kdprintln("AssertError: " #condition " is not TRUE");    \
    hang();                                 \
}
#else
#define kassert(condition) ((void) 0)
#endif

#endif