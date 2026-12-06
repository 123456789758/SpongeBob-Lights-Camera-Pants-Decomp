#include "TRK_MINNOW_DOLPHIN/MetroTRK/Export/mslsupp.h"
#include "TRK_MINNOW_DOLPHIN/MetroTRK/Portable/msghndlr.h"
#include "TRK_MINNOW_DOLPHIN/Os/dolphin/target_options.h"
#include "TRK_MINNOW_DOLPHIN/ppc/Export/targsupp.h"

DSIOResult __read_file(u32 handle, u8* buffer, size_t* count, void* ref_con);
DSIOResult __write_file(u32 handle, u8* buffer, size_t* count, void* ref_con);
DSIOResult __access_file(u32 handle, u8* buffer, size_t* count, void* ref_con,
                         MessageCommandID cmd);

DSIOResult __read_console(u32 handle, u8* buffer, size_t* count, void* ref_con) {
    if (GetUseSerialIO() == 0) {
        return DS_IOError;
    }
    return __read_file(DS_Stdin, buffer, count, ref_con);
}

DSIOResult __TRK_write_console(u32 handle, u8* buffer, size_t* count, void* ref_con) {
    if (GetUseSerialIO() == 0) {
        return DS_IOError;
    }
    return __write_file(DS_Stdout, buffer, count, ref_con);
}

DSIOResult __read_file(u32 handle, u8* buffer, size_t* count, void* ref_con) {
    return __access_file(handle, buffer, count, ref_con, DSMSG_ReadFile);
}

DSIOResult __write_file(u32 handle, u8* buffer, size_t* count, void* ref_con) {
    return __access_file(handle, buffer, count, ref_con, DSMSG_WriteFile);
}

static inline u8 convertFileMode(__file_modes* mode);

DSIOResult __open_file(const char* name, __file_modes* mode, u32* handle) {
    u32 r0;

    if (GetTRKConnected() == DS_NoError) {
        return DS_IOError;
    }

    r0 = TRKOpenFile(DSMSG_OpenFile, name, (u8)convertFileMode(mode), handle);

    switch ((u8)r0) {
    case DS_IONoError:
        return DS_IONoError;
    case DS_IOEOF:
        return DS_IOEOF;
    }

    return DS_IOError;
}

DSIOResult __close_file(u32 handle) {
    u32 r0;

    if (GetTRKConnected() == DS_NoError) {
        return DS_IOError;
    }

    r0 = TRKCloseFile(DSMSG_CloseFile, handle);

    switch ((u8)r0) {
    case DS_IONoError:
        return DS_IONoError;
    case DS_IOEOF:
        return DS_IOEOF;
    }

    return DS_IOError;
}

DSIOResult __position_file(u32 handle, u32* position, int mode, void* ref_con) {
    u32 r0;
    int m = 0;

    if (GetTRKConnected() == DS_NoError) {
        return DS_IOError;
    }

    if (mode == 0) {
        m = 0;
    } else if (mode == 1) {
        m = 1;
    } else if (mode == 2) {
        m = 2;
    }

    r0 = TRKPositionFile(DSMSG_PositionFile, handle, position, m);

    switch ((u8)r0) {
    case DS_IONoError:
        return DS_IONoError;
    case DS_IOEOF:
        return DS_IOEOF;
    }

    return DS_IOError;
}

static inline u8 convertFileMode(__file_modes* mode) {
    u8 result = 0;
    unsigned int open_mode = mode->open_mode;
    unsigned int io_mode = mode->io_mode;
    unsigned int binary_io = mode->binary_io;

    switch (open_mode) {
    case 0:
        result |= 1;
        break;
    case 2:
        result |= 2;
        break;
    case 1:
        result |= 4;
        break;
    }

    switch (io_mode) {
    case 1:
        result |= 1;
        break;
    case 2:
        result |= 2;
        break;
    case 6:
        result |= 4;
        break;
    case 3:
        result |= 0x12;
        break;
    case 7:
        result |= 7;
        break;
    }

    if (binary_io == 1) {
        result |= 8;
    }

    return result;
}

static DSIOResult __access_file(u32 handle, u8* buffer, size_t* count, void* ref_con,
                                       MessageCommandID cmd) {
    size_t countTemp;
    u32 r0;

    if (GetTRKConnected() == DS_NoError) {
        return DS_IOError;
    }

    countTemp = *count;
    r0 = TRKAccessFile(cmd, handle, &countTemp, buffer);
    *count = countTemp;

    switch ((u8)r0) {
    case DS_IONoError:
        return DS_IONoError;
    case DS_IOEOF:
        return DS_IOEOF;
    }

    return DS_IOError;
}
