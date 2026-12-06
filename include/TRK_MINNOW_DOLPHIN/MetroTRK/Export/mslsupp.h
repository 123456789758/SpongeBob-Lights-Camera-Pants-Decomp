#ifndef METROTRK_EXPORT_MSLSUPP_H
#define METROTRK_EXPORT_MSLSUPP_H

#include "trk.h"
#include <cstddef>

/* MSL's file_modes (ansi_files.h). MetroTRK keeps its own copy of the bit fields because MSL's
 * header also declares the console hooks, with types that clash with MetroTRK's. */
typedef struct __file_modes {
    unsigned int open_mode : 2;
    unsigned int io_mode : 3;
    unsigned int buffer_mode : 2;
    unsigned int file_kind : 3;
    unsigned int file_orientation : 2;
    unsigned int binary_io : 1;
} __file_modes;

DSIOResult __read_console(u32 handle, u8* buffer, size_t* count, void* ref_con);
DSIOResult __TRK_write_console(u32 handle, u8* buffer, size_t* count, void* ref_con);
DSIOResult __open_file(const char* name, __file_modes* mode, u32* handle);
DSIOResult __close_file(u32 handle);
DSIOResult __position_file(u32 handle, u32* position, int mode, void* ref_con);

#endif /* METROTRK_EXPORT_MSLSUPP_H */
