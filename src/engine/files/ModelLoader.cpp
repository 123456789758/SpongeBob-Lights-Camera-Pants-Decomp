// The file name is made up (the original's isn't known).
// The loader of models and zones: a clump with its animation and UV animations. Also finds the
// textures they use, which are resources themselves. The names are made up; the functions not named
// yet keep their address names.
#include "engine/files/ResourceSystem.h"
#include "engine/files/TextureLoader.h"
#include "engine/objects/parts/Module.h"
#include "game/rendering/WorldRenderer.h"
#include "game/rendering/RenderWareUtil.h"
#include "engine/files/RwStreamTypes.h"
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
extern RwStreamCustom g_resourceStream;

// 0x80063DE8
// Stops RenderWare reading texture files itself
static RwTexture* NoTextureRead(const char* a_name, const char* a_mask) {
    return 0;
}

// The texture with the given name, if something has its resource
static inline RwTexture* FindLoadedTexture(const char* a_name) {
    ResourceFile* resource = BorrowResource(a_name);
    if (resource != 0) {
        RwTexture* texture = (RwTexture*)resource->GetData();
        ReturnResource(resource);
        return texture;
    }
    return 0;
}

// 0x80063DF0
// Finds a texture a model uses, by its name in lower case: in the dictionary, then among the
// resources under that name or its other name, else "tex_missing"
static RwTexture* FindModelTexture(const char* a_name) {
    int length = strlen(a_name) + 1;
    char* lower = (char*)alloca(length);
    memcpy(lower, a_name, length);
    strlwr(lower);
    RwTexture* texture = RwTexDictionaryFindNamedTexture(GetTextureDictionary(), lower);
    if (texture == 0) {
        texture = FindLoadedTexture(lower);
        if (texture == 0) {
            String otherName(GetOtherTextureName(lower));
            if (otherName.Length() > 0) {
                texture = FindLoadedTexture(otherName.m_chars);
            }
            if (texture == 0) {
                texture = FindLoadedTexture("tex_missing");
            }
        }
    }
    return texture;
}

// 0x80063F50
// Destroys the animations of the hierarchies under a frame
static RwFrame* DestroyAnimations(RwFrame* a_frame, void* a_data) {
    RpHAnimHierarchy* hierarchy = RpHAnimFrameGetHierarchy(a_frame);
    if (hierarchy != 0 && hierarchy->interpolator->pCurrentAnim != 0) {
        fn_8037CA48(hierarchy->interpolator->pCurrentAnim);
    }
    RwFrameForAllChildren(a_frame, DestroyAnimations, a_data);
    return a_frame;
}

// 0x80063FBC
// Reads a model from the stream; its size is that of the first clump
static void* LoadModel(void* a_streamed, void* a_buffer, int a_fileSize, const char* a_name, int* a_size) {
    RpClump* clump = 0;
    RtDict* uvAnimations = 0;
    RtAnimAnimation* animation = 0;
    RwChunkHeaderInfo chunk;
    RwStream* stream = RwStreamOpen(4, 1, &g_resourceStream);  // a custom stream, to read
    if (stream != 0) {
        while (RwStreamReadChunkHeaderInfo(stream, &chunk)) {
            switch (chunk.type) {
            case 0xCAFE10:  // not RenderWare's
                RwStreamSkip(stream, chunk.length);
                break;
            case 0x10:  // clump: only the first is kept
                if (clump == 0) {
                    clump = RpClumpStreamRead(stream);
                    *a_size = chunk.length;
                } else {
                    RpClump* extraClump = RpClumpStreamRead(stream);
                    if (extraClump != 0) {
                        RpClumpDestroy(extraClump);
                    }
                }
                break;
            case 0x2B:  // UV animation dictionary
                uvAnimations = RtDictSchemaStreamReadDict(&lbl_803AB2E8, stream);
                RtDictSchemaSetCurrentDict(&lbl_803AB2E8, uvAnimations);
                break;
            case 0x1B:  // animation
                animation = fn_8037CA78(stream);
                break;
            case 0xB:  // world: left to be read as the chunks inside it
                break;
            default:
                RwStreamSkip(stream, chunk.length);
                break;
            }
        }
        RwStreamClose(stream, &g_resourceStream);
    }
    if (clump != 0) {
        fn_8030A9F0(1);
        RwFrameUpdateObjects(static_cast<RwFrame*>(clump->object.parent));
        fn_8030A9F0(0);
        if (animation != 0) {
            RpHAnimHierarchy* hierarchy = FindClumpHierarchy(clump);
            if (hierarchy != 0) {
                fn_8037CF68(hierarchy->interpolator, animation);
            } else {
                fn_8037CA48(animation);
            }
        }
        GetWorldRenderer()->AddClump(clump, 0);
    }
    if (uvAnimations != 0) {
        RtDictSchemaSetCurrentDict(&lbl_803AB2E8, 0);
        RtDictDestroy(uvAnimations);
    }
    return clump;
}

// 0x8006418C
// Frees a model
static bool FreeModel(void* a_data) {
    if (a_data != 0) {
        RpClump* clump = (RpClump*)a_data;
        RwFrameForAllChildren(static_cast<RwFrame*>(clump->object.parent), DestroyAnimations, 0);
        RpClumpDestroy(clump);
    }
    return true;
}

// 0x800641DC
// Registers the models' and zones' loaders
void RegisterModelLoaders() {
    fn_80313BD4(FindModelTexture);
    RwTextureSetReadCallBack(NoTextureRead);
    RegisterResourceType("dff", "dff", 1, 8, LoadModel, FreeModel, 0x300000);
    RegisterResourceType("zone", "zpw", 1, 5, LoadModel, FreeModel, 0);
}
