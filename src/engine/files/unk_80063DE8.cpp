// The file name is made up (the original's isn't known).
// The models' loader: reads a clump with its animation and UV animations, finds the textures it
// uses (loaded by name), and frees them again. The names are made up.
#include "engine/files/unk_80063AFC.h"
#include "engine/files/unk_80064270.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "game/rendering/unk_80175B84.h"
#include "game/rendering/unk_800AD704.h"
#include "engine/files/unk_80307E44.h"
#include <alloca.h>
#include <string.h>

// RenderWare (only the parts used)
struct RwStream;
struct RtDictSchema;
struct RtDict;
struct RwTexture;
extern "C" {
RwStream* RwStreamOpen(int type, int accessType, const void* data);
bool RwStreamClose(RwStream* stream, void* data);
RwStream* RwStreamSkip(RwStream* stream, unsigned int offset);
RwStream* RwStreamReadChunkHeaderInfo(RwStream* stream, RwChunkHeaderInfo* info);
RpClump* RpClumpStreamRead(RwStream* stream);
bool RpClumpDestroy(RpClump* clump);
RtAnimAnimation* fn_8037CA78(RwStream* stream);
RtDict* RtDictSchemaStreamReadDict(RtDictSchema* schema, RwStream* stream);
void RtDictSchemaSetCurrentDict(RtDictSchema* schema, RtDict* dict);
void RtDictDestroy(RtDict* dict);
void fn_8030A9F0(int on);
RwTexture* RwTexDictionaryFindNamedTexture(RwTexDictionary* dict, const char* name);
void RwTextureSetReadCallBack(RwTexture* (*cb)(const char* name, const char* mask));
void fn_80313BD4(RwTexture* (*cb)(const char* name));
char* strlwr(char* s);
}

// The UV animations' dictionary schema
extern RtDictSchema lbl_803AB2E8;
// The stream the loaders read through
extern RwStreamCustom lbl_804AFD20;

// 0x80063DE8
// RenderWare reading a texture itself: never
static RwTexture* fn_80063DE8(const char* name, const char* mask) {
    return 0;
}

// The texture with the given name, from a loaded resource
static inline RwTexture* fn_findTexture(const char* name) {
    Struct_8006784C* r = fn_800678BC(name);
    if (r != 0) {
        RwTexture* tex = (RwTexture*)r->fn_80067BF0();
        fn_800679A8(r);
        return tex;
    }
    return 0;
}

// 0x80063DF0
// Finds a texture a model uses: in the dictionary, then loaded by its name or its other name, and
// if there's none of those the missing texture
static RwTexture* fn_80063DF0(const char* name) {
    int len = strlen(name) + 1;
    char* lower = (char*)alloca(len);
    memcpy(lower, name, len);
    strlwr(lower);
    RwTexture* tex = RwTexDictionaryFindNamedTexture(fn_80064270(), lower);
    if (tex == 0) {
        tex = fn_findTexture(lower);
        if (tex == 0) {
            Struct_8009A2A8 other(fn_800643BC(lower));
            if (other.fn_length() > 0) {
                tex = fn_findTexture(other.unk0);
            }
            if (tex == 0) {
                tex = fn_findTexture("tex_missing");
            }
        }
    }
    return tex;
}

// 0x80063F50
// Destroys the animations of the hierarchies under a frame
static RwFrame* fn_80063F50(RwFrame* frame, void* data) {
    RpHAnimHierarchy* h = RpHAnimFrameGetHierarchy(frame);
    if (h != 0 && h->unk20->pCurrentAnim != 0) {
        fn_8037CA48(h->unk20->pCurrentAnim);
    }
    RwFrameForAllChildren(frame, fn_80063F50, data);
    return frame;
}

// 0x80063FBC
// Reads a model: its clump, with its animation and UV animations
static void* fn_80063FBC(void* x, void* y, int fileSize, const char* name, int* size) {
    RpClump* clump = 0;
    RtDict* uv = 0;
    RtAnimAnimation* anim = 0;
    RwChunkHeaderInfo info;
    RwStream* stream = RwStreamOpen(4, 1, &lbl_804AFD20);
    if (stream != 0) {
        while (RwStreamReadChunkHeaderInfo(stream, &info)) {
            switch (info.type) {
            case 0xCAFE10:
                RwStreamSkip(stream, info.length);
                break;
            case 0x10:
                if (clump == 0) {
                    clump = RpClumpStreamRead(stream);
                    *size = info.length;
                } else {
                    RpClump* c = RpClumpStreamRead(stream);
                    if (c != 0) {
                        RpClumpDestroy(c);
                    }
                }
                break;
            case 0x2B:
                uv = RtDictSchemaStreamReadDict(&lbl_803AB2E8, stream);
                RtDictSchemaSetCurrentDict(&lbl_803AB2E8, uv);
                break;
            case 0x1B:
                anim = fn_8037CA78(stream);
                break;
            case 0xB:
                break;
            default:
                RwStreamSkip(stream, info.length);
                break;
            }
        }
        RwStreamClose(stream, &lbl_804AFD20);
    }
    if (clump != 0) {
        fn_8030A9F0(1);
        RwFrameUpdateObjects(static_cast<RwFrame*>(clump->object.parent));
        fn_8030A9F0(0);
        if (anim != 0) {
            RpHAnimHierarchy* h = fn_800AE670(clump);
            if (h != 0) {
                fn_8037CF68(h->unk20, anim);
            } else {
                fn_8037CA48(anim);
            }
        }
        fn_80176014()->fn_80176220(clump, 0);
    }
    if (uv != 0) {
        RtDictSchemaSetCurrentDict(&lbl_803AB2E8, 0);
        RtDictDestroy(uv);
    }
    return clump;
}

// 0x8006418C
// Frees a model
static bool fn_8006418C(void* data) {
    if (data != 0) {
        RpClump* clump = (RpClump*)data;
        RwFrameForAllChildren(static_cast<RwFrame*>(clump->object.parent), fn_80063F50, 0);
        RpClumpDestroy(clump);
    }
    return true;
}

// 0x800641DC
// Registers the models' and zones' loaders
void fn_800641DC() {
    fn_80313BD4(fn_80063DF0);
    RwTextureSetReadCallBack(fn_80063DE8);
    fn_80067424("dff", "dff", 1, 8, fn_80063FBC, fn_8006418C, 0x300000);
    fn_80067424("zone", "zpw", 1, 5, fn_80063FBC, fn_8006418C, 0);
}
