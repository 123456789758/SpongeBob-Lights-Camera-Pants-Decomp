#ifndef _MSL_COMMON_MBSTRING_H
#define _MSL_COMMON_MBSTRING_H

#include <wchar_io.h>

#ifdef __cplusplus
extern "C" {
#endif

int mbtowc(wchar_t* pwc, const char* s, size_t n);
int mbstowcs(wchar_t* pwcs, const char* s, int n);
int wctomb(char* s, wchar_t wchar);
size_t wcstombs(char* s, const wchar_t* pwcs, size_t n);

#ifdef __cplusplus
}
#endif

#endif /* _MSL_COMMON_MBSTRING_H */
