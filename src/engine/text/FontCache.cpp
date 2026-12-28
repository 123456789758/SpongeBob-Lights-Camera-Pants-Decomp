// The file name is made up (the original's isn't known).
// The font cache and the font files' loader: hands fonts to the text drawing and lets go of them.
// The cache (of raw font files and the fonts made from them) is never set up in this build, so each
// font is loaded as a resource. The names are made up; the functions not named yet keep their
// address names.
#include "engine/text/FontCache.h"
#include "engine/files/ResourceSystem.h"
#include "game/rendering/GamePlugins.h"
#include "engine/files/RwStreamTypes.h"
#include <stdlib.h>
#include <string.h>

// RenderWare (only the parts used)
struct RwStream;

struct RwMemory {
    /* 0x00 */ unsigned char* start;
    /* 0x04 */ unsigned int length;
};

// RenderWare's boolean
typedef int RwBool;

extern "C" {
RwStream* RwStreamOpen(int type, int accessType, const void* data);
bool RwStreamClose(RwStream* stream, void* data);
}

// The stream the resources are read through (defined in ResourceSystem.cpp)
extern RwStreamCustom g_resourceStream;

// The text drawing (TextRenderer.cpp): adds a font (false if it can't), finds one by name, and
// takes one out
bool AddFont(Font* a_font);
Font* FindFont(const char* a_name);
void RemoveFont(Font* a_font);

// A font in the cache
struct CachedFont {
    /* 0x00 */ char m_name[0x40];
    /* 0x40 */ char* m_data;
    /* 0x44 */ int m_dataSize;
    // The font made from it, and how many hold it
    /* 0x48 */ Font* m_font;
    /* 0x4C */ int m_refCount;
};

char* g_fontCacheMemory;  // the raw files' memory (NULL: there's no cache)
char* g_fontCacheNext;
CachedFont* g_cachedFonts;
int g_cachedFontCount;
// The fonts being loaded into the cache
int g_loadListRoom;
int g_loadListCount;
ResourceFile** g_loadList;

// 0x80020014
void InitFontCache() {
    g_fontCacheMemory = 0;
    g_fontCacheNext = 0;
    g_cachedFonts = 0;
    g_cachedFontCount = 0;
    g_loadList = 0;
}

// 0x80020030
// Lets go of all the fonts held
void ReleaseAllFonts() {
    if (g_fontCacheMemory != 0) {
        for (int i = 0; i < g_cachedFontCount; i++) {
            while (g_cachedFonts[i].m_refCount > 0) {
                ReleaseCachedFont(g_cachedFonts[i].m_name);
            }
        }
    }
}

// 0x800200B0
void FreeFontCache() {
    if (g_fontCacheMemory != 0) {
        free(g_fontCacheMemory);
        free(g_cachedFonts);
    }
    g_fontCacheMemory = 0;
    g_fontCacheNext = 0;
    g_cachedFonts = 0;
    g_cachedFontCount = 0;
    g_loadList = 0;
}

// 0x800200FC
// Lets go of the font with the given name (freeing it when nothing holds it)
void ReleaseCachedFont(const char* a_name) {
    for (int i = 0; i < g_cachedFontCount; i++) {
        if (stricmp(g_cachedFonts[i].m_name, a_name) == 0) {
            CachedFont* cachedFont = &g_cachedFonts[i];
            cachedFont->m_refCount--;
            if (cachedFont->m_refCount == 0) {
                cachedFont->m_font->Release();
                cachedFont->m_font = 0;
            }
        }
    }
}

// The font with the given name's raw file (NULL if it isn't in the cache)
inline char* FindCachedFontData(const char* a_name) {
    char* data = 0;
    for (int i = 0; i < g_cachedFontCount; i++) {
        if (stricmp(g_cachedFonts[i].m_name, a_name) == 0) {
            data = g_cachedFonts[i].m_data;
            break;
        }
    }
    return data;
}

// 0x8002018C
// Starts the font with the given name loading into the cache
void StartLoadingFont(const char* a_name) {
    if (g_fontCacheMemory != 0 && FindCachedFontData(a_name) == 0) {
        ResourceFile** list = g_loadList;
        if (list == 0) {
            list = (ResourceFile**)malloc(g_loadListRoom * sizeof(ResourceFile*));
            g_loadListCount = 0;
            g_loadList = list;
        }
        ResourceFile* resource = LoadResource(a_name, 0);
        if (resource != 0) {
            list[g_loadListCount] = resource;
            g_loadListCount++;
        }
    }
}

// 0x80020288
// Waits for the fonts started loading into the cache
void WaitForFonts() {
    if (g_fontCacheMemory != 0) {
        ResourceFile** list = g_loadList;
        if (list != 0) {
            for (int i = 0; i < g_loadListCount; i++) {
                ResourceFile* resource = list[i];
                resource->WaitForLoad();
                resource->GetState();
                resource->Release();
            }
            g_loadListCount = 0;
            free(list);
            g_loadList = 0;
        }
    }
}

// The font's raw file in the cache, made room for and loaded if it isn't there yet
static inline char* AddCachedFont(const char* a_name, int a_fileSize, int* a_size) {
    char* raw = FindCachedFontData(a_name);
    if (raw == 0) {
        CachedFont* cachedFont = &g_cachedFonts[g_cachedFontCount];
        strcpy(cachedFont->m_name, a_name);
        cachedFont->m_data = g_fontCacheNext;
        cachedFont->m_dataSize = a_fileSize;
        g_fontCacheNext += a_fileSize;
        g_cachedFontCount++;
        ReadLoadData(a_fileSize, cachedFont->m_data);
        raw = cachedFont->m_data;
    }
    *a_size = a_fileSize;
    return raw;
}

// 0x80020330
// Loads a font file: the font (or, with the cache, its raw file)
void* LoadFontFile(void* a_streamed, void* a_buffer, int a_fileSize, const char* a_name, int* a_size) {
    void* data = 0;
    *a_size = 0;
    if (g_fontCacheMemory == 0) {
        RwStream* stream = RwStreamOpen(4, 1, &g_resourceStream);
        if (stream != 0) {
            Font* font = new Font;
            data = font;
            if (!font->Load(stream, true)) {
                font->Release();
                data = 0;
            } else {
                *a_size = font->GetStreamSize();
            }
            RwStreamClose(stream, &g_resourceStream);
        }
    } else {
        RwStream* stream = RwStreamOpen(4, 1, &g_resourceStream);
        if (stream != 0) {
            RwStreamClose(stream, &g_resourceStream);
            return AddCachedFont(a_name, a_fileSize, a_size);
        }
    }
    return data;
}

// 0x800204D8
// Frees a loaded font file
bool FreeFontFile(void* a_data) {
    if (g_fontCacheMemory == 0 && a_data != 0) {
        static_cast<Font*>(a_data)->Release();
    }
    return true;
}

// Makes the font with the given name from its raw file in the cache (the first time), and holds it
inline Font* HoldCachedFont(const char* a_name) {
    Font* font = 0;
    for (int i = 0; i < g_cachedFontCount; i++) {
        if (stricmp(g_cachedFonts[i].m_name, a_name) == 0) {
            CachedFont* cachedFont = &g_cachedFonts[i];
            if (cachedFont->m_font == 0) {
                RwMemory memory;
                memory.length = cachedFont->m_dataSize;
                memory.start = (unsigned char*)cachedFont->m_data;
                RwStream* stream = RwStreamOpen(3, 1, &memory);  // a memory stream, to read
                if (stream != 0) {
                    font = new Font;
                    if (!font->Load(stream, true)) {
                        font->Release();
                        font = 0;
                    }
                    RwStreamClose(stream, &memory);
                    cachedFont->m_font = font;
                }
            }
            if (cachedFont->m_font != 0) {
                cachedFont->m_refCount++;
            }
            font = cachedFont->m_font;
            break;
        }
    }
    return font;
}

// 0x80020510
bool LoadFont(const char* a_name) {
    if (g_fontCacheMemory != 0) {
        if (FindCachedFontData(a_name) == 0) {
            // Read its raw file into the cache first
            ResourceFile* resource = LoadResource(a_name, 0);
            if (resource != 0) {
                resource->WaitForLoad();
                resource->GetState();
                resource->Release();
                if (FindCachedFontData(a_name) == 0) {
                    return false;
                }
            } else {
                return false;
            }
        }
        Font* font = HoldCachedFont(a_name);
        if (font != 0) {
            if (stricmp(a_name, font->m_name) == 0) {
                font->m_resource = 0;
                if (AddFont(font)) {
                    return true;
                }
            }
            ReleaseCachedFont(a_name);
        }
    } else {
        SetPriorityLoading(true);  // ahead of what's already queued
        ResourceFile* resource = LoadResource(a_name, 0);
        SetPriorityLoading(false);
        if (resource != 0) {
            resource->WaitForLoad();
            if (resource->GetState() == RESOURCE_LOADED) {
                Font* font = static_cast<Font*>(resource->GetData());
                if (stricmp(a_name, font->m_name) == 0) {
                    font->m_resource = resource;
                    if (AddFont(font)) {
                        return true;
                    }
                }
            }
            resource->Release();
        }
    }
    return false;
}

// 0x8002084C
bool UnloadFont(const char* a_name) {
    Font* font = FindFont(a_name);
    if (font != 0) {
        RemoveFont(font);
        if (g_fontCacheMemory == 0) {
            font->m_resource->Release();
        } else {
            ReleaseCachedFont(a_name);
        }
        return true;
    }
    return false;
}

// 0x80020910
// Registers the font files' loader
void RegisterFontLoader() {
    int size = 0x4B000;
    if (g_fontCacheMemory != 0) {
        size = 0;
    }
    RegisterResourceType("font", "fon", 1, 4, LoadFontFile, FreeFontFile, size);
}
