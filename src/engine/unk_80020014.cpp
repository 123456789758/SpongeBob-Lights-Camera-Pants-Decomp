// The file name is made up (the original's isn't known).
// The game's top level: the fonts (loaded from their files, or kept in a cache of their raw files
// that's never set up in this build), starting the game's systems up and shutting them down, a
// frame (moving everything on, drawing the world for the screen showing, the debug text, and
// picking the frame rate), and the screens. The names are made up.
// NON-MATCHING: 5 of 41 functions still differ (each has a note). Some string literals are named
// differently from the original's pool.
#include "engine/unk_80020014.h"
#include "engine/unk_80008514.h"
#include "engine/unk_80021BB0.h"
#include "engine/unk_80062F18.h"
#include "engine/unk_80063AFC.h"
#include "engine/unk_8009A140.h"
#include "engine/unk_8009C08C.h"
#include "engine/unk_8009597C.h"
#include "engine/unk_8001FEB4.h"
#include "engine/unk_80023FF8.h"
#include "engine/unk_80026928.h"
#include "engine/unk_8002780C.h"
#include "engine/unk_80027490.h"
#include "engine/unk_80027A14.h"
#include "engine/unk_80027BDC.h"
#include "engine/unk_8002735C.h"
#include "engine/unk_80028C00.h"
#include "gmMachine.h"
#include <stdlib.h>
#include <string.h>

// RenderWare (only the parts used)
struct RwStream;
struct RwFrame;
struct RpWorld;


struct RwRGBA {
    unsigned char red;
    unsigned char green;
    unsigned char blue;
    unsigned char alpha;
};

struct RwMemory {
    void* start;
    unsigned int length;
};

struct RwStreamCustom {
    bool (*sfnclose)(void* data);
    unsigned int (*sfnread)(void* data, void* buffer, unsigned int length);
    bool (*sfnwrite)(void* data, const void* buffer, unsigned int length);
    bool (*sfnskip)(void* data, unsigned int offset);
    void* data;
};

struct RwVideoMode {
    int width;
    int height;
    int depth;
    int flags;
    int refRate;
    int format;
};

extern "C" {
RwStream* RwStreamOpen(int type, int accessType, const void* data);
bool RwStreamClose(RwStream* stream, void* data);
int RwEngineGetCurrentVideoMode();
RwVideoMode* RwEngineGetVideoModeInfo(RwVideoMode* modeInfo, int modeIndex);
RwCamera* RwCameraClear(RwCamera* camera, RwRGBA* colour, int clearMode);
RwCamera* RwCameraShowRaster(RwCamera* camera, void* dev, unsigned int flags);
bool RwCameraDestroy(RwCamera* camera);
bool RwFrameDestroy(RwFrame* frame);
void _rwObjectHasFrameSetFrame(void* object, RwFrame* frame);
RpWorld* RpWorldAddCamera(RpWorld* world, RwCamera* camera);
RpWorld* RpWorldRemoveCamera(RpWorld* world, RwCamera* camera);
}

// The stream the resources are read through (unk_80063AFC.cpp)
extern RwStreamCustom lbl_804AFD20;
bool fn_80069390(void* data);
unsigned int fn_80069344(void* data, void* buffer, unsigned int length);
bool fn_8006933C(void* data, const void* buffer, unsigned int length);
bool fn_80069368(void* data, unsigned int offset);

// A font (unk_800A61E8.cpp)
class Struct_800AFC88 {
public:
    Struct_800AFC88();
    // Frees it
    void fn_800AFD50();
    // Reads it from stream (false if it can't)
    bool fn_800AFDF4(RwStream* stream, bool b);
    // How much memory it takes
    int fn_800AFF94();

    // The resource it came from
    Struct_8006784C* unk0;
    int unk4[8];
    // Its name
    const char* unk24;
    int unk28[4];
};

// The text drawing (unk_800A1484.cpp)
void fn_800A148C();
void fn_800A1494();
void fn_800A14C0();
void fn_800A1524();
void fn_800A1608(RwCamera* camera);
void fn_800A1610(bool update);
// Adds a font (false if it can't), finds one by name, and takes one out
bool fn_800A17EC(Struct_800AFC88* font);
Struct_800AFC88* fn_800A1A08(const char* name);
void fn_800A1908(Struct_800AFC88* font);
// Sets the font, draws text with it, and sets the colour
void fn_800A1AB0(const char* font);
void fn_800A1DD4(const char* text, int x, float left, float top);
void fn_800A3DC8(int red, int green, int blue, int alpha);

void fn_80175B84();
void fn_80175E68();
void fn_80175F98();

// The game objects' types, and what makes each (unk_80021BB0.cpp onwards)

class Struct_80021890 : public Struct_80021628 {
public:
    virtual Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) { return new Struct_80021F3C(h, 0); }
};

class Struct_80021844 : public Struct_80021628 {
public:
    virtual Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) { return new Struct_8002780C(h, 0); }
};

class Struct_800217F8 : public Struct_80021628 {
public:
    virtual Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) { return new Struct_80027A14(h, 0); }
};

class Struct_800217AC : public Struct_80021628 {
public:
    virtual Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) { return new Struct_80023FF8(h, 0); }
};

class Struct_80021760 : public Struct_80021628 {
public:
    virtual Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) { return new Struct_80028C58(h, 0); }
};

class Struct_80021714 : public Struct_80021628 {
public:
    virtual Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) { return new Struct_80027BDC(h, 0); }
};

class Struct_800216C8 : public Struct_80021628 {
public:
    virtual Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) { return new Struct_8002735C(h, 0); }
};

class Struct_8002167C : public Struct_80021628 {
public:
    virtual Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) { return new Struct_80027490(h, 0); }
};

class Struct_80021630 : public Struct_80021628 {
public:
    virtual Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) { return new Struct_80026928(h, 0); }
};


// The game's systems
Struct_8007490C* fn_8007490C();
Struct_800B30C4* fn_800B30C4();
gmMachine* fn_8006CCA4(int x, int size);
void fn_8006CF7C(gmMachine* machine);
void fn_8006CFB8();
void fn_8006DD1C();
void fn_8006DD54();
void fn_80021C84();
void fn_80063B30();
void fn_800641DC();
void fn_80064330();
void fn_80064388();
void fn_800653E4();
void fn_800654BC();
void fn_800657A8();
void fn_80071310();
void fn_8007153C();
void fn_800B0698(float dt);
void fn_80201448();
extern int lbl_804E6958;

// The script parts' pool (unk_80046EA8.cpp)
extern Struct_800087C8 lbl_803ABCEC;

// A line of debug text
struct Struct_800218DC {
    Struct_8009A2A8 unk0;
    float unk4;
    float unk8;
};

// The font cache: each font's raw file (0 if fonts are loaded from their files), where the next
// one goes, and the fonts in it
struct Struct_80020014_Font {
    char unk0[0x40];
    char* unk40;
    int unk44;
    // The font made from it, and how many hold it
    Struct_800AFC88* unk48;
    int unk4C;
};

char* lbl_804E6728;
char* lbl_804E672C;
Struct_80020014_Font* lbl_804E6730;
int lbl_804E6734;
// The fonts to load first (and how many there's room for)
int lbl_804E6738;
int lbl_804E673C;
Struct_8006784C** lbl_804E6740;

// Whether the systems are up, the screen showing, whether the scripts are paused, whether the world
// isn't moving, and the camera
int lbl_804E6748;
int lbl_804E674C;
bool lbl_804E6750;
bool lbl_804E6751;
RwCamera* lbl_804E6754;
// The systems
Struct_8007490C* lbl_804E6758;
Struct_8006FB30* lbl_804E675C;
Struct_800B30C4* lbl_804E6760;
Struct_800B30C4* lbl_804E6764;
Struct_800706E0* lbl_804E6768;
Struct_800633E8* lbl_804E676C;
gmMachine* lbl_804E6770;
// The frame rate: 1 for every frame, 2 for every other one; whether it's picked from how fast the
// game runs, and whether it's held at every other one
int lbl_804E6774;
bool lbl_804E6778;
bool lbl_804E6779;
float lbl_804E677C;
// The debug text
Struct_8001FEB4<Struct_800218DC>* lbl_804E6780;
// The time (in milliseconds), the last frame's, and the last frame's in seconds
unsigned int lbl_804E6784;
unsigned int lbl_804E6788;
float lbl_804E678C;

Struct_800213D0* lbl_803ABC20[10];
Struct_8009C0AC lbl_803ABC48;
Struct_8009C0AC lbl_803ABC68;

const RwRGBA lbl_804EC120 = {0, 0, 0, 0};
// The debug text's font
const char lbl_80380B20[] = "boot.fon";

void fn_80020014() {
    lbl_804E6728 = 0;
    lbl_804E672C = 0;
    lbl_804E6730 = 0;
    lbl_804E6734 = 0;
    lbl_804E6740 = 0;
}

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

// Waits for the fonts started loading into the cache
void fn_80020288() {
    // NON-MATCHING: the cursor and the list swap registers
    if (lbl_804E6728 != 0) {
        Struct_8006784C** p = lbl_804E6740;
        Struct_8006784C** list = p;
        if (p != 0) {
            for (int i = 0; i < lbl_804E673C; i++) {
                Struct_8006784C* r = *p;
                r->fn_80067C00();
                r->fn_80067BF8();
                r->fn_80067BCC();
                p++;
            }
            lbl_804E673C = 0;
            free(list);
            lbl_804E6740 = 0;
        }
    }
}

// Loads a font file: the font (or, with the cache, its raw file)
void* fn_80020330(void* x, void* y, int fileSize, const char* name, int* size) {
    // NON-MATCHING: the stream and the font, and the cache branch's variables, take other registers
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
            data = fn_findFont(name);
            if (data == 0) {
                Struct_80020014_Font* f = &lbl_804E6730[lbl_804E6734];
                strcpy(f->unk0, name);
                f->unk40 = lbl_804E672C;
                f->unk44 = fileSize;
                lbl_804E672C += fileSize;
                lbl_804E6734++;
                fn_8006801C(fileSize, f->unk40);
                data = f->unk40;
            }
            *size = fileSize;
            return data;
        }
    }
    return data;
}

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
                mem.start = f->unk40;
                RwStream* stream = RwStreamOpen(3, 1, &mem);
                if (stream != 0) {
                    Struct_800AFC88* made = new Struct_800AFC88;
                    if (!made->fn_800AFDF4(stream, true)) {
                        made->fn_800AFD50();
                        made = 0;
                    }
                    RwStreamClose(stream, &mem);
                    f->unk48 = made;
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

bool fn_80020510(const char* name) {
    // NON-MATCHING: the font held takes another register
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

// Registers the font files' loader
void fn_80020910() {
    int size = 0x4B000;
    if (lbl_804E6728 != 0) {
        size = 0;
    }
    fn_80067424("font", "fon", 1, 4, fn_80020330, fn_800204D8, size);
}

bool fn_8002096C() {
    // NON-MATCHING: fn_80020910 is inlined here; the original calls it
    if (lbl_804E6748 != 0) {
        return false;
    }
    lbl_804E6958 = 0;
    fn_80071310();
    fn_800654BC();
    lbl_804AFD20.sfnclose = fn_80069390;
    lbl_804AFD20.sfnread = fn_80069344;
    lbl_804AFD20.sfnwrite = fn_8006933C;
    lbl_804AFD20.sfnskip = fn_80069368;
    lbl_804AFD20.data = 0;
    fn_80064330();
    fn_800641DC();
    fn_80020910();
    fn_80063B30();
    fn_8006CFB8();
    fn_80021C84();
    fn_80201448();
    fn_80026ADC();
    fn_80026C30(0, new Struct_80021890);
    fn_80026C30(1, new Struct_80021844);
    fn_80026C30(2, new Struct_800217F8);
    fn_80026C30(3, new Struct_800217AC);
    fn_80026C30(4, new Struct_80021760);
    fn_80026C30(6, new Struct_80021714);
    fn_80026C30(7, new Struct_800216C8);
    fn_80026C30(5, new Struct_8002167C);
    fn_80026C30(8, new Struct_80021630);
    lbl_804E675C = fn_8006FB30();
    lbl_804E6758 = fn_8007490C();
    lbl_804E6760 = fn_800B30C4();
    lbl_804E6764 = 0;
    lbl_804E6768 = fn_800706E0();
    lbl_804E676C = new Struct_800633E8;
    RwVideoMode mode;
    RwEngineGetVideoModeInfo(&mode, RwEngineGetCurrentVideoMode());
    if (!lbl_804E676C->fn_80063474(mode.width, mode.height, 0, 0, 2, 1)) {
        return false;
    }
    lbl_804E6770 = fn_8006CCA4(0, 0x20000);
    lbl_804E6750 = false;
    lbl_804E6754 = lbl_804E676C->fn_80063630();
    if (lbl_804E6754 == 0) {
        return false;
    }
    for (int i = 0; i < 9; i++) {
        lbl_803ABC20[i] = 0;
    }
    lbl_804E674C = 0;
    lbl_803ABC48.fn_restart();
    lbl_803ABC68.fn_restart();
    lbl_804E677C = 60.0f;
    lbl_804E6774 = 1;
    lbl_804E6778 = false;
    lbl_804E6779 = false;
    fn_80175B84();
    RpWorldAddCamera(fn_80176014()->unk4C, lbl_804E6754);
    fn_800A148C();
    fn_800A14C0();
    fn_8006DD1C();
    lbl_804E6780 = new Struct_8001FEB4<Struct_800218DC>;
    lbl_804E6748 = 1;
    return true;
}

void fn_80020D74() {
    if (lbl_804E6748 != 0) {
        lbl_804E6748 = 0;
        if (lbl_804E6780 != 0) {
            delete lbl_804E6780;
            lbl_804E6780 = 0;
        }
        fn_8006DD54();
        fn_800A1494();
        fn_800A1524();
        fn_800679DC(0);
        fn_80176014();
        fn_80175F98();
        if (lbl_804E6770 != 0) {
            fn_8006CF7C(lbl_804E6770);
            lbl_804E6770 = 0;
        }
        fn_800657A8();
        fn_80064388();
        RpWorldRemoveCamera(fn_80176014()->unk4C, lbl_804E6754);
        fn_80175E68();
        if (lbl_804E6760 != 0) {
            lbl_804E6760->fn_vt08();
            lbl_804E6760 = 0;
        }
        if (lbl_804E6764 != 0) {
            lbl_804E6764->fn_vt08();
            lbl_804E6764 = 0;
        }
        if (lbl_804E675C != 0) {
            lbl_804E675C->fn_vt08();
            lbl_804E675C = 0;
        }
        if (lbl_804E6758 != 0) {
            lbl_804E6758->fn_vt08();
            lbl_804E6758 = 0;
        }
        if (lbl_804E6768 != 0) {
            lbl_804E6768->fn_vt08();
            lbl_804E6768 = 0;
        }
        if (lbl_804E676C != 0) {
            delete lbl_804E676C;
            lbl_804E676C = 0;
        }
        if (lbl_804E6754 != 0) {
            RwFrame* frame = lbl_804E6754->unk4;
            _rwObjectHasFrameSetFrame(lbl_804E6754, 0);
            RwCameraDestroy(lbl_804E6754);
            RwFrameDestroy(frame);
            lbl_804E6754 = 0;
        }
        fn_80026B68();
        fn_8007153C();
        lbl_803ABCEC.unk0 = 0;
        lbl_803ABCEC.unk4.fn_80095B54();
    }
}

void fn_80020F50(float dt) {
    // NON-MATCHING: the render list and the loop index swap registers
    if (lbl_804E6748 == 0) {
        return;
    }
    fn_800B0698(dt);
    lbl_804E678C = dt;
    lbl_804E6788 = 1000.0f * dt;
    lbl_804E6784 += lbl_804E6788;
    lbl_804E675C->fn_vt24(dt);
    if (lbl_804E6770 != 0 && !lbl_804E6750) {
        lbl_804E6770->Execute(lbl_804E6788);
    }
    RwRGBA colour = lbl_804EC120;
    RwCameraClear(lbl_804E6754, &colour, 2);
    Struct_800213D0* screen = lbl_803ABC20[lbl_804E674C];
    if (screen != 0 && screen->unkC) {
        screen->fn_vt14(dt);
    }
    Struct_8010D524* list = lbl_804E676C->unk18;
    list->fn_8010D524(dt);
    if (!lbl_804E6751 && fn_80176014() != 0 && fn_80176014()->fn_physics() != 0) {
        fn_80176014()->fn_physics()->fn_800ABC78(dt);
    }
    if (lbl_803ABC20[lbl_804E674C] != 0 && lbl_803ABC20[lbl_804E674C]->unkC) {
        Struct_8010BFDC* o;
        for (unsigned int i = 0; i < list->unk0; i++) {
            o = list->fn_get(i);
            if (o != 0 && o->fn_8010BFDC(lbl_804E6754)) {
                lbl_803ABC20[lbl_804E674C]->fn_vt18(dt);
                o->fn_8010C0BC();
            }
        }
        o = list->unk4;
        if (o != 0 && o->fn_8010BFDC(lbl_804E6754)) {
            lbl_803ABC20[lbl_804E674C]->fn_vt18(dt);
            o->fn_8010C0BC();
        }
    }
    fn_800A3DC8(0xFF, 0xFF, 0xFF, 0xFF);
    fn_800A1608(lbl_804E6754);
    fn_800A1AB0(lbl_80380B20);
    for (unsigned int i = 0; i < lbl_804E6780->unk4; i++) {
        Struct_800218DC* line = &lbl_804E6780->unk0[i];
        fn_800A1DD4(line->unk0.unk0, 0, line->unk4, line->unk8);
    }
    lbl_804E6780->fn_800218DC(0);
    fn_800A1610(1);
    if (lbl_804E6778) {
        // Every other frame if the game's running slow, back to every frame once it's caught up
        float fps = 1.0f / lbl_803ABC68.fn_lap();
        lbl_804E677C += (fps - lbl_804E677C) * (lbl_803ABC48.fn_lap() / 5.0f);
        if (lbl_804E6774 == 1) {
            if (lbl_804E677C < 52.0f) {
                lbl_804E6774 = 2;
            }
        } else if (lbl_804E677C > 59.0f) {
            lbl_804E6774 = 1;
        }
        if (lbl_804E6779) {
            lbl_804E6774 = 2;
        }
    } else {
        lbl_804E6774 = 1;
    }
    RwCameraShowRaster(lbl_804E6754, 0, 1);
    fn_800653E4();
    lbl_803ABC68.fn_lap();
    lbl_804E6758->fn_vt7C(dt);
    lbl_804E6768->fn_vt2C(dt);
}

void fn_800213BC(int slot) {
    if (lbl_804E6748 == 0) {
        return;
    }
    lbl_804E674C = slot;
}

void fn_800213D0(int slot, Struct_800213D0* screen) {
    if (lbl_804E6748 == 0) {
        return;
    }
    lbl_803ABC20[slot] = screen;
}

Struct_800213D0* fn_800213F0(int slot) {
    if (lbl_804E6748 != 0) {
        return lbl_803ABC20[slot];
    }
    return 0;
}
