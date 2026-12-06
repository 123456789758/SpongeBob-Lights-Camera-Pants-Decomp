#include "buffer_io.h"
#include "char_io.h"
#include "critical_regions.h"
#include "FILE_POS.h"
#include "misc_io.h"
#include "wchar_io.h"

#include "global.h"

int __get_char(FILE* stream) {
    int io_state;
    int result;

    stream->buffer_length = 0;

    if (stream->file_state.error != 0 || stream->file_mode.file_kind == __closed_file) {
        return -1;
    }

    io_state = stream->file_state.io_state;
    if (io_state == __writing || !(stream->file_mode.io_mode & __read)) {
        stream->file_state.error = 1;
        stream->buffer_length = 0;
        return -1;
    }

    if (io_state >= __rereading) {
        stream->file_state.io_state = io_state - 1;
        if (io_state == __rereading) {
            stream->buffer_length = stream->save_buffer_length;
        }
        return (unsigned char)stream->ungetc_buffer[io_state - __rereading];
    }

    stream->file_state.io_state = __reading;
    result = __load_buffer(stream, NULL, __align_buffer);
    if (result != __no_io_error || stream->buffer_length == 0) {
        if (result == __io_error) {
            stream->file_state.error = 1;
            stream->buffer_length = 0;
        } else {
            stream->file_state.io_state = __neutral;
            stream->file_state.eof = 1;
            stream->buffer_length = 0;
        }
        return -1;
    }

    stream->buffer_length--;
    return *stream->buffer_ptr++;
}

#define __getc(file) \
    ((fwide(file, -1) >= 0) ? -1 : (file)->buffer_length-- ? (int) *(file)->buffer_ptr++ : __get_char(file))

char* fgets(char* s, int n, FILE* stream) {
    char* p = s;
    int c;

    if (--n < 0) {
        return NULL;
    }

    __begin_critical_region(stdin_access);

    if (n) {
        do {
            c = __getc(stream);

            if (c == -1) {
                if (stream->file_state.eof && p != s) {
                    break;
                }
                __end_critical_region(stdin_access);
                return NULL;
            }

            *p++ = c;
        } while (c != '\n' && --n);
    }

    __end_critical_region(stdin_access);

    *p = 0;
    return s;
}

int __put_char(int c, FILE* stream) {
    int ret;

    int file_kind = stream->file_mode.file_kind;
    stream->buffer_length = 0;

    if (stream->file_state.error != 0 || file_kind == __closed_file) {
        return -1;
    }

    if (file_kind == __console_file) {
        __stdio_atexit();
    }

    if (stream->file_state.io_state == __neutral && (stream->file_mode.io_mode & __write)) {
        if ((stream->file_mode.io_mode & __append)) {
            #if PLATFORM_GCN
            if (fseek(stream, 0, 2) != 0)
            #else
            if (_fseek(stream, 0, 2) != 0)
            #endif
            {
                return 0;
            }
        }

        stream->file_state.io_state = __writing;
        __prep_buffer(stream);
    }

    if (stream->file_state.io_state != __writing) {
        stream->file_state.error = 1;
        ret = -1;
        stream->buffer_length = 0;
    } else if ((stream->file_mode.buffer_mode == 2 ||
                stream->buffer_size ==
                    (unsigned int)stream->buffer_ptr - (unsigned int)stream->buffer) &&
               __flush_buffer(stream, NULL) != 0)
    {
        stream->file_state.error = 1;
        ret = -1;
        stream->buffer_length = 0;
    } else {
        stream->buffer_length--;
        *stream->buffer_ptr++ = c;

        if (stream->file_mode.buffer_mode != 2) {
            if ((stream->file_mode.buffer_mode == 0 || c == 10) &&
                __flush_buffer(stream, NULL) != 0)
            {
                stream->file_state.error = 1;
                ret = -1;
                stream->buffer_length = 0;
                goto exit;
            }
            stream->buffer_length = 0;
        }

        ret = c & 0xFF;
    }

exit:
    return ret;
}

#if PLATFORM_GCN
#define __putc(c, file) \
	((fwide(file, -1) >= 0) ? -1 : (file)->buffer_length-- ? (int) (*(file)->buffer_ptr++ = (unsigned char)(c)) : __put_char(c, file))
#else
#define __putc(c, file) \
	((__fwide(file, -1) >= 0) ? -1 : (file)->buffer_length-- ? (int) (*(file)->buffer_ptr++ = (unsigned char)(c)) : __put_char(c, file))
#endif

int fputs(const char* s, FILE* stream) {
    char c;
    int ret = 0;

    __begin_critical_region(stdin_access);
    while (c = *s++, c != 0) {
        if (__putc(c, stream) == -1) {
            ret = -1;
            break;
        }
    }
    __end_critical_region(stdin_access);

    return ret;
}
