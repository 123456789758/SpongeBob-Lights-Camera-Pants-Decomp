// The file name is made up (the original's isn't known).
// The loader of textures, their dictionary, and the other names textures can have. The names are
// made up; the functions not named yet keep their address names.
#include "engine/files/TextureLoader.h"
#include "engine/files/ResourceSystem.h"
#include "game/system/ResetAndDisc.h"
#include "engine/files/RwStreamTypes.h"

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

RwTexDictionary* g_textureDictionary;
String (*g_getOtherTextureName)(const char* name);  // gives a texture's other name

// The stream the loaders read through
extern RwStreamCustom g_resourceStream;

// 0x80064270
RwTexDictionary* GetTextureDictionary() {
    return g_textureDictionary;
}

// 0x80064278
// Reads a texture
static void* LoadTexture(void* a_streamed, void* a_buffer, int a_fileSize, const char* a_name, int* a_size) {
    RwTexture* texture = 0;
    RwStream* stream = RwStreamOpen(4, 1, &g_resourceStream);  // a custom stream, to read
    if (stream != 0) {
        texture = ReadDdsTexture(stream, a_size);
        if (texture != 0) {
            RwTextureSetName(texture, a_name);
        }
        RwStreamClose(stream, 0);
    }
    return texture;
}

// 0x80064304
// Frees a texture
static bool FreeTexture(void* a_data) {
    if (a_data != 0) {
        RwTextureDestroy((RwTexture*)a_data);
    }
    return true;
}

// 0x80064330
// Makes the textures' dictionary and registers their loader
void InitTextures() {
    g_textureDictionary = RwTexDictionaryCreate();
    RegisterResourceType("texture", "tex", 1, 3, LoadTexture, FreeTexture, 0x180000);
    RwTexDictionaryGetCurrent(g_textureDictionary);
}

// 0x80064388
// Frees the dictionary
void ShutdownTextures() {
    if (g_textureDictionary != 0) {
        RwTexDictionaryDestroy(g_textureDictionary);
        g_textureDictionary = 0;
    }
}

// 0x800643BC
// The texture's other name ("" if nothing gives them)
String GetOtherTextureName(const char* a_name) {
    if (g_getOtherTextureName != 0) {
        return g_getOtherTextureName(a_name);
    }
    return String("");
}
