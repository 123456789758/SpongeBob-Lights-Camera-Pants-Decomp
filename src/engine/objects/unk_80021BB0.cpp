// The file name is made up (the original's isn't known).
// The fx files' loader: reads one from a RenderWare stream, frees one, and registers both for the
// "fx" files. The names are made up.
#include "game/effects/unk_800A6218.h"
#include "engine/files/unk_80307E44.h"
#include "engine/files/unk_80063AFC.h"

// RenderWare (only the parts used)
struct RwStream;

extern "C" {
RwStream* RwStreamOpen(int type, int accessType, const void* data);
bool RwStreamClose(RwStream* stream, void* data);
int RwStreamFindChunk(RwStream* stream, unsigned int type, unsigned int* length,
                      unsigned int* version);
}

// The stream the file being loaded is read through
extern RwStreamCustom lbl_804AFD20;

// 0x80021BB0
// Loads an fx file
static void* fn_80021BB0(void* x, void* y, int fileSize, const char* name, int* size) {
    Struct_800A62A4* fx = 0;
    RwStream* stream = RwStreamOpen(4, 1, &lbl_804AFD20);
    if (stream != 0) {
        if (RwStreamFindChunk(stream, 0xCAFE66, (unsigned int*)size, 0) != 0) {
            fx = fn_800A62A4(stream);
        }
        RwStreamClose(stream, &lbl_804AFD20);
    }
    return fx;
}

// 0x80021C44
// Frees one
static bool fn_80021C44(void* data) {
    Struct_800A62A4* fx = (Struct_800A62A4*)data;
    if (fx != 0) {
        delete fx;
    }
    return true;
}

// 0x80021C84
void fn_80021C84() {
    fn_80067424("fx", "fx", 1, 9, fn_80021BB0, fn_80021C44, 0);
}
