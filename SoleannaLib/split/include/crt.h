// The few standard declarations that the recompiled code needs, so that it can be compiled without
// Microsoft's headers. The program provides the functions (see from_program.txt).
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <limits.h>
#include <float.h>

#define NAN __builtin_nanf("")
#define INFINITY __builtin_inff()
#define HUGE_VAL __builtin_huge_val()

typedef struct alignas(16) _SETJMP_FLOAT128 { unsigned long long Part[2]; } _JBTYPE;
typedef _JBTYPE jmp_buf[16];

extern "C"
{
    void* __cdecl memcpy(void*, const void*, size_t);
    void* __cdecl memset(void*, int, size_t);
    void* __cdecl memmove(void*, const void*, size_t);
    int __cdecl memcmp(const void*, const void*, size_t);
    double __cdecl sqrt(double);
    float __cdecl exp2f(float);
    float __cdecl log2f(float);
    // Clang only adds the frame by itself with Microsoft's headers. longjmp needs it to unwind the stack.
    __attribute__((returns_twice)) int __cdecl soleanna_setjmp(jmp_buf, void*) __asm__("_setjmp");
    [[noreturn]] void __cdecl longjmp(jmp_buf, int);
}
#define setjmp(buffer) soleanna_setjmp(buffer, __builtin_frame_address(0))
#define _setjmp setjmp


// simde wants these from the standard library.
namespace std
{
    using ::size_t;
    template <typename T> inline int isnan(T x) { return __builtin_isnan(x); }
    template <typename T> inline int isinf(T x) { return __builtin_isinf(x); }
    template <typename T> inline int isnormal(T x) { return __builtin_isnormal(x); }
}
