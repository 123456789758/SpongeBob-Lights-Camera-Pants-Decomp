// The file name is made up (the original's isn't known).
// The textures' loader and their dictionary, and the other names textures go by. The names are
// made up.
#include "engine/files/unk_80064270.h"
#include "engine/files/unk_80063AFC.h"
#include "game/system/unk_800B04CC.h"
#include "engine/files/unk_80307E44.h"

// RenderWare (only the parts used)
struct RwStream;
struct RwTexture;

extern "C" {
RwStream* RwStreamOpen(int type, int accessType, const void* data);
bool RwStreamClose(RwStream* stream, void* data);
RwTexDictionary* RwTexDictionaryCreate();
bool RwTexDictionaryDestroy(RwTexDictionary* dict);
RwTexDictionary* RwTexDictionaryGetCurrent(RwTexDictionary* dict);
RwTexture* RwTextureSetName(RwTexture* tex, const char* name);
bool RwTextureDestroy(RwTexture* tex);
}

// The textures' dictionary, and what gives a texture's other name
RwTexDictionary* lbl_804E67E0;
Struct_8009A2A8 (*lbl_804E67E4)(const char* name);

// The stream the loaders read through
extern RwStreamCustom lbl_804AFD20;

// 0x80064270
RwTexDictionary* fn_80064270() {
    return lbl_804E67E0;
}

// 0x80064278
// Reads a texture
static void* fn_80064278(void* x, void* y, int fileSize, const char* name, int* size) {
    RwTexture* tex = 0;
    RwStream* stream = RwStreamOpen(4, 1, &lbl_804AFD20);
    if (stream != 0) {
        tex = fn_800B0F58(stream, size);
        if (tex != 0) {
            RwTextureSetName(tex, name);
        }
        RwStreamClose(stream, 0);
    }
    return tex;
}

// 0x80064304
// Frees a texture
static bool fn_80064304(void* data) {
    if (data != 0) {
        RwTextureDestroy((RwTexture*)data);
    }
    return true;
}

// 0x80064330
// Makes the textures' dictionary and registers their loader, and frees the dictionary
void fn_80064330() {
    lbl_804E67E0 = RwTexDictionaryCreate();
    fn_80067424("texture", "tex", 1, 3, fn_80064278, fn_80064304, 0x180000);
    RwTexDictionaryGetCurrent(lbl_804E67E0);
}

// 0x80064388
void fn_80064388() {
    if (lbl_804E67E0 != 0) {
        RwTexDictionaryDestroy(lbl_804E67E0);
        lbl_804E67E0 = 0;
    }
}

// 0x800643BC
// A texture's other name (none if nothing gives them)
Struct_8009A2A8 fn_800643BC(const char* name) {
    if (lbl_804E67E4 != 0) {
        return lbl_804E67E4(name);
    }
    return Struct_8009A2A8("");
}
