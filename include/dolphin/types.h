#ifndef _DOLPHIN_TYPES_H_
#define _DOLPHIN_TYPES_H_

typedef signed   char          s8;
typedef unsigned char          u8;
typedef signed   short int     s16;
typedef unsigned short int     u16;
typedef signed   long          s32;
typedef unsigned long          u32;
typedef signed   long long int s64;
typedef unsigned long long int u64;

typedef float  f32;
typedef double f64;

typedef char *Ptr;

typedef int BOOL;

#define FALSE 0
#define TRUE 1

#if defined(__MWERKS__)
#define AT_ADDRESS(addr) : (addr)
#elif defined(__GNUC__)
//#define AT_ADDRESS(addr) __attribute__((address((addr))))
#define AT_ADDRESS(addr)  // was removed in GCC. define in linker script instead.
#else
#error unknown compiler
#endif

#define ATTRIBUTE_ALIGN(num) __attribute__((aligned(num)))

#if defined(__MWERKS__)
#define DECL_WEAK __declspec(weak)
#elif defined(__GNUC__)
#define DECL_WEAK __attribute__((weak))
#else
#define DECL_WEAK
#endif

#define INT_MAX 2147483647

#ifndef NULL
#define NULL ((void*)0)
#endif

#ifdef DOLPHIN_MSL_LIBC
// The CodeWarrior runtime, MSL C and MetroTRK (src/PowerPC_EABI_Support, src/TRK_MINNOW_DOLPHIN)
// are built against MSL's own C headers, whose definitions include/libc's would clash with
#include <cstddef>
#include <cstdarg>

#ifdef __MWERKS__
#define __REGISTER register
#else
#define __REGISTER
#endif
#else
#include "libc/stdio.h"
#include "libc/stdarg.h"
#include "libc/string.h"
#include "libc/ctype.h"

#include "cmath.h"
#endif

#endif
