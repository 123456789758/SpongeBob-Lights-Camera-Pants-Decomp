#ifndef MSL_STDIO_H_
#define MSL_STDIO_H_

/* The C name of the MSL stdio header: the declarations live in <cstdio> and the headers below. */
#include <cstdio>
#include <char_io.h>
#include <direct_io.h>
#include <misc_io.h>
#include <wchar_io.h>
#include "global.h"

#define EOF -1L

MSL_INLINE int getc(FILE* file) {
    return (fwide(file, -1) >= 0) ? EOF
                                  : (file->buffer_length-- ? (int)*file->buffer_ptr++ : __get_char(file));
}

MSL_INLINE int ferror(FILE* file) {
    return file->file_state.error;
}

#endif
