// The file name is made up (the original's isn't known).
// The font cache: empties and frees it, loads fonts into it (their raw files, and the fonts made
// from them), hands fonts to the text drawing and lets go of them, and registers the font files'
// loader. The cache is never set up in this build, so fonts are loaded from their files. The names
// are made up.
#include "engine/text/unk_80020014.h"
#include "engine/files/unk_80063AFC.h"
#include "game/rendering/unk_800AEF4C.h"
#include "engine/files/unk_80307E44.h"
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

// The stream the resources are read through (unk_8006933C.cpp)
extern RwStreamCustom lbl_804AFD20;

// The text drawing (unk_800A144C.cpp): adds a font (false if it can't), finds one by name, and
// takes one out
bool fn_800A17EC(Struct_800AFC88* font);
Struct_800AFC88* fn_800A1A08(const char* name);
void fn_800A1908(Struct_800AFC88* font);

// The font cache: each font's raw file (0 if fonts are loaded from their files), where the next
// one goes, and the fonts in it
struct Struct_80020014_Font {
    /* 0x00 */ char unk0[0x40];
    /* 0x40 */ char* unk40;
    /* 0x44 */ int unk44;
    // The font made from it, and how many hold it
    /* 0x48 */ Struct_800AFC88* unk48;
    /* 0x4C */ int unk4C;
};

char* lbl_804E6728;
char* lbl_804E672C;
Struct_80020014_Font* lbl_804E6730;
int lbl_804E6734;
// The fonts to load first (and how many there's room for)
int lbl_804E6738;
int lbl_804E673C;
Struct_8006784C** lbl_804E6740;

// 0x80020014
void fn_80020014() {
    lbl_804E6728 = 0;
    lbl_804E672C = 0;
    lbl_804E6730 = 0;
    lbl_804E6734 = 0;
    lbl_804E6740 = 0;
}

// 0x80020030
// Lets go of all the fonts held
void fn_80020030() {
    if (lbl_804E6728 != 0) {
        for (int i = 0; i < lbl_804E6734; i++) {
            while (lbl_804E6730[i].unk4C > 0) {
                fn_800200FC(lbl_804E6730[i].unk0);
            }
        }
    }
}

// 0x800200B0
void fn_800200B0() {
    if (lbl_804E6728 != 0) {
        free(lbl_804E6728);
        free(lbl_804E6730);
    }
    lbl_804E6728 = 0;
    lbl_804E672C = 0;
    lbl_804E6730 = 0;
    lbl_804E6734 = 0;
    lbl_804E6740 = 0;
}

// 0x800200FC
// Lets go of the font with the given name (freeing it when nothing holds it)
void fn_800200FC(const char* name) {
    for (int i = 0; i < lbl_804E6734; i++) {
        if (stricmp(lbl_804E6730[i].unk0, name) == 0) {
            Struct_80020014_Font* f = &lbl_804E6730[i];
            f->unk4C--;
            if (f->unk4C == 0) {
                f->unk48->fn_800AFD50();
                f->unk48 = 0;
            }
        }
    }
}

// The font with the given name's raw file (0 if it isn't in the cache)
inline char* fn_findFont(const char* name) {
    char* data = 0;
    for (int i = 0; i < lbl_804E6734; i++) {
        if (stricmp(lbl_804E6730[i].unk0, name) == 0) {
            data = lbl_804E6730[i].unk40;
            break;
        }
    }
    return data;
}

// 0x8002018C
// Starts the font with the given name loading into the cache
void fn_8002018C(const char* name) {
    if (lbl_804E6728 != 0 && fn_findFont(name) == 0) {
        Struct_8006784C** list = lbl_804E6740;
        if (list == 0) {
            list = (Struct_8006784C**)malloc(lbl_804E6738 * sizeof(Struct_8006784C*));
            lbl_804E673C = 0;
            lbl_804E6740 = list;
        }
        Struct_8006784C* r = fn_80067588(name, 0);
        if (r != 0) {
            list[lbl_804E673C] = r;
            lbl_804E673C++;
        }
    }
}

// 0x80020288
// Waits for the fonts started loading into the cache
void fn_80020288() {
    if (lbl_804E6728 != 0) {
        Struct_8006784C** list = lbl_804E6740;
        if (list != 0) {
            for (int i = 0; i < lbl_804E673C; i++) {
                Struct_8006784C* r = list[i];
                r->fn_80067C00();
                r->fn_80067BF8();
                r->fn_80067BCC();
            }
            lbl_804E673C = 0;
            free(list);
            lbl_804E6740 = 0;
        }
    }
}

// The font's raw file in the cache, made room for and loaded if it isn't there yet
static inline char* fn_addFont(const char* name, int fileSize, int* size) {
    char* raw = fn_findFont(name);
    if (raw == 0) {
        Struct_80020014_Font* f = &lbl_804E6730[lbl_804E6734];
        strcpy(f->unk0, name);
        f->unk40 = lbl_804E672C;
        f->unk44 = fileSize;
        lbl_804E672C += fileSize;
        lbl_804E6734++;
        fn_8006801C(fileSize, f->unk40);
        raw = f->unk40;
    }
    *size = fileSize;
    return raw;
}

// 0x80020330
// Loads a font file: the font (or, with the cache, its raw file)
void* fn_80020330(void* x, void* y, int fileSize, const char* name, int* size) {
    void* data = 0;
    *size = 0;
    if (lbl_804E6728 == 0) {
        RwStream* stream = RwStreamOpen(4, 1, &lbl_804AFD20);
        if (stream != 0) {
            Struct_800AFC88* font = new Struct_800AFC88;
            data = font;
            if (!font->fn_800AFDF4(stream, true)) {
                font->fn_800AFD50();
                data = 0;
            } else {
                *size = font->fn_800AFF94();
            }
            RwStreamClose(stream, &lbl_804AFD20);
        }
    } else {
        RwStream* stream = RwStreamOpen(4, 1, &lbl_804AFD20);
        if (stream != 0) {
            RwStreamClose(stream, &lbl_804AFD20);
            return fn_addFont(name, fileSize, size);
        }
    }
    return data;
}

// 0x800204D8
// Frees a loaded font file
bool fn_800204D8(void* data) {
    if (lbl_804E6728 == 0 && data != 0) {
        static_cast<Struct_800AFC88*>(data)->fn_800AFD50();
    }
    return true;
}

// Makes the font with the given name from its raw file in the cache (the first time), and holds it
inline Struct_800AFC88* fn_holdFont(const char* name) {
    Struct_800AFC88* font = 0;
    for (int i = 0; i < lbl_804E6734; i++) {
        if (stricmp(lbl_804E6730[i].unk0, name) == 0) {
            Struct_80020014_Font* f = &lbl_804E6730[i];
            if (f->unk48 == 0) {
                RwMemory mem;
                mem.length = f->unk44;
                mem.start = (unsigned char*)f->unk40;
                RwStream* stream = RwStreamOpen(3, 1, &mem);
                if (stream != 0) {
                    font = new Struct_800AFC88;
                    if (!font->fn_800AFDF4(stream, true)) {
                        font->fn_800AFD50();
                        font = 0;
                    }
                    RwStreamClose(stream, &mem);
                    f->unk48 = font;
                }
            }
            if (f->unk48 != 0) {
                f->unk4C++;
            }
            font = f->unk48;
            break;
        }
    }
    return font;
}

// 0x80020510
bool fn_80020510(const char* name) {
    if (lbl_804E6728 != 0) {
        if (fn_findFont(name) == 0) {
            // Read its raw file into the cache first
            Struct_8006784C* r = fn_80067588(name, 0);
            if (r != 0) {
                r->fn_80067C00();
                r->fn_80067BF8();
                r->fn_80067BCC();
                if (fn_findFont(name) == 0) {
                    return false;
                }
            } else {
                return false;
            }
        }
        Struct_800AFC88* font = fn_holdFont(name);
        if (font != 0) {
            if (stricmp(name, font->unk24) == 0) {
                font->unk0 = 0;
                if (fn_800A17EC(font)) {
                    return true;
                }
            }
            fn_800200FC(name);
        }
    } else {
        fn_80068914(true);
        Struct_8006784C* r = fn_80067588(name, 0);
        fn_80068914(false);
        if (r != 0) {
            r->fn_80067C00();
            if (r->fn_80067BF8() == 0) {
                Struct_800AFC88* font = static_cast<Struct_800AFC88*>(r->fn_80067BF0());
                if (stricmp(name, font->unk24) == 0) {
                    font->unk0 = r;
                    if (fn_800A17EC(font)) {
                        return true;
                    }
                }
            }
            r->fn_80067BCC();
        }
    }
    return false;
}

// 0x8002084C
bool fn_8002084C(const char* name) {
    Struct_800AFC88* font = fn_800A1A08(name);
    if (font != 0) {
        fn_800A1908(font);
        if (lbl_804E6728 == 0) {
            font->unk0->fn_80067BCC();
        } else {
            fn_800200FC(name);
        }
        return true;
    }
    return false;
}

// 0x80020910
// Registers the font files' loader
void fn_80020910() {
    int size = 0x4B000;
    if (lbl_804E6728 != 0) {
        size = 0;
    }
    fn_80067424("font", "fon", 1, 4, fn_80020330, fn_800204D8, size);
}
