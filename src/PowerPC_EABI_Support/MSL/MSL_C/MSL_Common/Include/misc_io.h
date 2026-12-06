#ifndef _MSL_COMMON_MISC_IO_H
#define _MSL_COMMON_MISC_IO_H

#include <ansi_files.h>

#ifdef __cplusplus
extern "C" {
#endif

void clearerr(FILE* stream);
int feof(FILE* stream);
void __stdio_atexit(void);

#ifdef __cplusplus
}
#endif

#endif /* _MSL_COMMON_MISC_IO_H */