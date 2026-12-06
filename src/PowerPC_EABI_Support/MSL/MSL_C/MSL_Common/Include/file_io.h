#ifndef _MSL_COMMON_FILE_IO_H
#define _MSL_COMMON_FILE_IO_H

#include <ansi_files.h>

#ifdef __cplusplus
extern "C" {
#endif

int __msl_strnicmp(const char* str1, const char* str2, int n);
int __get_file_modes(const char* mode, file_modes* modes);
FILE* fopen(const char* name, const char* mode);
FILE* freopen(const char* name, const char* mode, FILE* file);
int fflush(FILE* file);
int fclose(FILE* file);

int __open_file(const char* name, file_modes mode, __file_handle* handle);

int __position_file(__file_handle file, fpos_t* position, int mode, __idle_proc idle_proc);
int __read_file(__file_handle file, unsigned char* buff, size_t* count, __idle_proc idle_proc);
int __write_file(__file_handle file, unsigned char* buff, size_t* count, __idle_proc idle_proc);
int __close_file(__file_handle file);

#ifdef __cplusplus
}
#endif

#endif /* _MSL_COMMON_FILE_IO_H */
