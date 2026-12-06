#ifndef _MSL_COMMON_EXTRAS_H
#define _MSL_COMMON_EXTRAS_H

#include <cstddef>

#ifdef __cplusplus
extern "C" {
#endif

char* strlwr(char* string);
int stricmp(const char* str1, const char* str2);
int strnicmp(const char* str1, const char* str2, int n);
char* strupr(char* string);
int strcmpi(const char* str1, const char* str2);
size_t wcslen(const wchar_t* s);

#ifdef __cplusplus
}
#endif

#endif /* _MSL_COMMON_EXTRAS_H */
