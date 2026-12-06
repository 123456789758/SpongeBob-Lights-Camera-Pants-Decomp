#include "buffer_io.h"
#include "critical_regions.h"
#include <cstdlib>

void __convert_from_newlines(unsigned char* buf, size_t* n) {}

void __convert_to_newlines(unsigned char* buf, size_t* n) {}

void __prep_buffer(FILE* file) {
    file->buffer_ptr = file->buffer;
    file->buffer_length = file->buffer_size;
    file->buffer_length -= file->position & file->buffer_alignment;
    file->buffer_position = file->position;
}

int __load_buffer(FILE* file, size_t* bytes_loaded, int alignment) {
    int ioresult;
    int count;
    unsigned char* p;

    __prep_buffer(file);

    if (alignment == __dont_align_buffer)
        file->buffer_length = file->buffer_size;

    ioresult = (*file->read_fn)(file->handle, file->buffer, (size_t*)&file->buffer_length,
                                file->idle_fn);

    if (ioresult == __io_EOF)
        file->buffer_length = 0;

    if (bytes_loaded)
        *bytes_loaded = file->buffer_length;

    if (ioresult)
        return ioresult;

    file->position += file->buffer_length;

    if (!file->file_mode.binary_io) {
        count = file->buffer_length;
        p = file->buffer;
        while (count--) {
            if (*p++ == '\n')
                file->position++;
        }
    }

    return 0;
}

int __flush_buffer(FILE* file, size_t* bytes_flushed) {
    size_t buffer_len;
    int ioresult;

    buffer_len = file->buffer_ptr - file->buffer;

    if (buffer_len) {
        file->buffer_length = buffer_len;

        if (!file->file_mode.binary_io)
            __convert_from_newlines(file->buffer, (size_t*)&file->buffer_length);

        ioresult = (*file->write_fn)(file->handle, file->buffer, (size_t*)&file->buffer_length,
                                     file->idle_fn);

        if (bytes_flushed)
            *bytes_flushed = file->buffer_length;

        if (ioresult)
            return (ioresult);

        file->position += file->buffer_length;
    }

    __prep_buffer(file);

    return 0;
}

int setvbuf(FILE* file, char* buffer, int mode, size_t size) {
    int file_kind = file->file_mode.file_kind;

    if (mode == _IONBF)
        fflush(file);

    if (file->file_state.io_state != __neutral || file_kind == __closed_file)
        return -1;

    if (mode != _IONBF && mode != _IOLBF && mode != _IOFBF)
        return -1;

    if (file->buffer != NULL && file->file_state.free_buffer)
        free(file->buffer);

    __begin_critical_region(stdin_access);

    file->file_mode.buffer_mode = mode;
    file->file_state.free_buffer = 0;
    file->buffer = (unsigned char*)&file->char_buffer;
    file->buffer_ptr = (unsigned char*)&file->char_buffer;
    file->buffer_size = 1;
    file->buffer_length = 0;
    file->buffer_alignment = 0;

    if (mode == _IONBF || size < 1) {
        *file->buffer_ptr = 0;
        __end_critical_region(stdin_access);
        return 0;
    }

    if (buffer == NULL) {
        buffer = (char*)malloc(size);
        if (buffer == NULL) {
            __end_critical_region(stdin_access);
            return -1;
        }
        file->file_state.free_buffer = 1;
    }

    file->buffer = (unsigned char*)buffer;
    file->buffer_ptr = file->buffer;
    file->buffer_size = size;
    file->buffer_alignment = 0;
    __end_critical_region(stdin_access);
    return 0;
}
