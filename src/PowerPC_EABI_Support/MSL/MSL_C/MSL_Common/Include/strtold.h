#ifndef MSL_STRTOLD_H
#define MSL_STRTOLD_H

#ifdef __cplusplus
extern "C" {
#endif

long double __strtold(int max_width, int (*ReadProc)(void*, int, int), void* ReadProcArg, int* chars_scanned,
                      int* overflow);
double strtod(const char* str, char** end);
double atof(const char* str);

#ifdef __cplusplus
}
#endif

#endif
