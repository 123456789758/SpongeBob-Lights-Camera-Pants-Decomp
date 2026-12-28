// The file name is made up (the original's isn't known).
// The loader of the "fx" files (effects): reads one from a RenderWare stream, frees one, and
// registers both. The names are made up; unknown things keep their address names.
#include "game/effects/FxEffect.h"
#include "engine/files/RwStreamTypes.h"
#include "engine/files/ResourceSystem.h"

// RenderWare (only the parts used)
struct RwStream;

extern "C" {
RwStream* RwStreamOpen(int type, int accessType, const void* data);
bool RwStreamClose(RwStream* stream, void* data);
int RwStreamFindChunk(RwStream* stream, unsigned int type, unsigned int* length,
                      unsigned int* version);
}

// The stream the file being loaded is read through
extern RwStreamCustom g_resourceStream;

// 0x80021BB0
static void* LoadFxFile(void* a_unused, void* a_fileData, int a_fileSize, const char* a_name,
                        int* a_size) {
    FxEffect* fx = 0;
    // A custom stream (4), opened for reading (1)
    RwStream* stream = RwStreamOpen(4, 1, &g_resourceStream);
    if (stream != 0) {
        // The effect's chunk
        if (RwStreamFindChunk(stream, 0xCAFE66, (unsigned int*)a_size, 0) != 0) {
            fx = ReadFxEffect(stream);
        }
        RwStreamClose(stream, &g_resourceStream);
    }
    return fx;
}

// 0x80021C44
static bool FreeFxFile(void* a_data) {
    FxEffect* fx = (FxEffect*)a_data;
    if (fx != 0) {
        delete fx;
    }
    return true;
}

// 0x80021C84
void RegisterFxLoader() {
    RegisterResourceType("fx", "fx", 1, 9, LoadFxFile, FreeFxFile, 0);
}
