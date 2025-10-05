#ifndef UTILS_MACROS
#define UTILS_MACROS

#define ROUND_DOWN(x, align) ((x) & ~((align) - 1))
#define ROUND_UP(x, align) (((x) + (align) - 1) & ~((align) - 1))

#define ALIGN_DOWN ROUND_DOWN
#define ALIGN_UP ROUND_UP

#define __asm __asm__
#define __noret __attribute__((__noreturn__))

#if !defined(__fastcall) && defined(_fastcall)
#define __fastcall _fastcall
#endif

#define __coldfn __attribute__((cold))
#define __hotfn __attribute__((hot))
#define __aligned(x) __attribute__((aligned(x)))

#endif