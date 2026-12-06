#ifndef _MSL_COMMON_CHAR_IO_H
#define _MSL_COMMON_CHAR_IO_H

#include <ansi_files.h>

#ifdef __cplusplus
extern "C" {
#endif

int __get_char(FILE* stream);
char* fgets(char* s, int n, FILE* stream);
int fputs(const char* str, FILE* stream);
int __put_char(int c, FILE* stream);

#ifdef __cplusplus
}
#endif


#endif /* _MSL_COMMON_CHAR_IO_H */
