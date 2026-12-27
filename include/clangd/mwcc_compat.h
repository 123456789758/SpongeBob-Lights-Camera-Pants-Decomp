/* Only for clangd (the editor's code analysis): configure.py force-includes this header in every
 * compile_commands.json entry. The build never sees it. It declares CodeWarrior's PowerPC
 * intrinsics, which clang doesn't have. (CodeWarrior's whole-function asm blocks can't be parsed
 * by clang at all.) They have C linkage, as MSL's <cmath> declares them. */
#ifndef CLANGD_MWCC_COMPAT_H
#define CLANGD_MWCC_COMPAT_H

#ifdef __cplusplus
extern "C" {
#endif

int __cntlzw(unsigned int value);
unsigned int __rlwimi(unsigned int dst, unsigned int src, int shift, int maskBegin, int maskEnd);
void __sync(void);
double __frsqrte(double value);
float __fabsf(float value);
double __fabs(double value);
void* __alloca(unsigned int size);

#ifdef __cplusplus
}
// MSL's <va_list> leaves _var_arg_typeof empty for other compilers, so va_arg doesn't parse
#ifdef __cplusplus
#include <va_list>
#undef _var_arg_typeof
#define _var_arg_typeof(...) 0
#endif

#endif

#endif
