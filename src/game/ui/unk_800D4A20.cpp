// The file name is made up (the original's isn't known).
// The flash movies: a resource type of the player's data (the flash files), the movies (made with
// the flash player library), the system that steps and draws them on the game's camera, and the
// scripts' functions for them. The names are made up.
// NON-MATCHING: 4 functions
#include "game/ui/unk_800D4A20.h"
#include "game/rendering/unk_801771DC.h"
#include "engine/system/unk_80020014.h"
#include "engine/sound/unk_80047788.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/memory/unk_8009597C.h"
#include "gmThread.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// The flash player library (names unknown): its movies, what they send, and drawing them
struct Struct_8037A5E4;
struct Struct_8037B6C8 {
    /* 0x00 */ char unk0[8];
    /* 0x08 */ float unk8;
    /* 0x0C */ float unkC;
};
struct RwV2d {
    /* 0x00 */ float x;
    /* 0x04 */ float y;
};
struct RwCamera;

extern "C" {
Struct_8037A5E4* fn_8037A5E4(int x, struct RwStream* stream);
void fn_8037A408(Struct_8037A5E4* flash);
void fn_80379E20(Struct_8037A5E4* flash, int* event, int x);
void fn_80379E74(Struct_8037A5E4* flash);
void fn_8037B128(float dt, Struct_8037A5E4* flash);
void fn_8037AC6C(Struct_8037A5E4* flash);
void fn_8037B67C(Struct_8037A5E4* flash);
void fn_8037BCA0(Struct_8037A5E4* flash, int* event);
void fn_8037BED4(Struct_8037A5E4* flash, void (*cb)(Struct_8037A5E4*, int*));
void fn_8037ABC4(Struct_8037A5E4* flash, void* (*cb)(void*, void*, void*, void*), int x);
void* fn_8037AE2C(Struct_8037A5E4* flash);
Struct_8037B6C8* fn_8037B6C8(Struct_8037A5E4* flash);
void fn_80377DD8(void* a, void* b);
void fn_803745E0(float sx, float sy, void* view);
void fn_80374638(float x, float y, void* view);
void fn_803745D0(void* view);
void fn_8036FDE4(float* a, float* b, float* c);
void fn_8036FCE0();
void fn_803705C4();
void fn_8037099C();
void fn_8037007C(RwCamera* camera);
void fn_8037C3F8();
void fn_8037003C(float x);
void fn_8037C5A8();
void fn_803701D0();
unsigned int fn_80307F24(RwStream* stream, void* buf, unsigned int size);
RwStream* RwStreamOpen(int type, int accessType, const void* data);
bool RwStreamClose(RwStream* stream, void* data);
RwStream* RwStreamReadChunkHeaderInfo(RwStream* stream, void* info);
void RwCameraSetViewWindow(RwCamera* camera, const RwV2d* window);
void RwCameraBeginUpdate(RwCamera* camera);
void RwCameraEndUpdate(RwCamera* camera);
}

// The data of a flash file: what was read, how much, and how many have it
struct Struct_800D4A20_Data {
    Struct_800D4A20_Data() {
        unk0 = 0;
        unk4 = 0;
        unk8 = 1;
    }
    ~Struct_800D4A20_Data() {
        if (unk0 != 0) {
            fn_80095A24(unk0);
        }
    }

    /* 0x00 */ void* unk0;
    /* 0x04 */ unsigned int unk4;
    /* 0x08 */ int unk8;
};

// The info of a chunk in a stream
struct Struct_800D4A20_Chunk {
    /* 0x00 */ unsigned int unk0;
    /* 0x04 */ int unk4[5];
};

// The camera (only the parts used): the raster it draws to, and its view window
struct Struct_800D52C4_Raster {
    /* 0x00 */ char unk0[0xC];
    /* 0x0C */ int unkC;
    /* 0x10 */ int unk10;
};
struct RwCamera {
    /* 0x00 */ char unk0[0x60];
    /* 0x60 */ Struct_800D52C4_Raster* unk60;
    /* 0x64 */ int unk64;
    /* 0x68 */ RwV2d unk68;
};

// What draws the world for the game's camera (only the part used: unk_8010BC20.h's
// Struct_8010BFDC)
struct Struct_800D5114_Drawer {
    /* 0x00 */ char unk0[0x20];
    /* 0x20 */ int unk20;
};
extern Struct_800D5114_Drawer* lbl_804E6A18;

// The scripts' machine, the camera the game is drawn with, and what the level's stream is read
// through (unk_80020014.cpp): defined elsewhere
extern RwCamera* lbl_804E6754;
struct RwStreamCustom;
extern RwStreamCustom lbl_804AFD20;

static Struct_800D4C4C* lbl_804E69DC;

// The scripts' type for the flash movies, the manager of the movies and the one being played
gmType lbl_804E69D8;

Struct_800D5114* lbl_804E69E0;

// The smaller of the two
static inline float fn_min(const float& a, const float& b) {
    return a <= b ? a : b;
}

// 0x800D4A20
// Loads a flash file: the movie's data
void* fn_800D4A20(void* x, void* y, int fileSize, const char* name, int* size) {
    // NON-MATCHING: first draft
    Struct_800D4A20_Data* data = 0;
    *size = 0;
    RwStream* stream = RwStreamOpen(4, 1, &lbl_804AFD20);
    if (stream != 0) {
        Struct_800D4A20_Chunk chunk;
        if (RwStreamReadChunkHeaderInfo(stream, &chunk) != 0 && chunk.unk0 == 0x1B1) {
            *size = fileSize - 0xC;
            void* buf = fn_800959F4(*size, 0);
            unsigned int read = fn_80307F24(stream, buf, *size);
            if (*size == read) {
                data = new (fn_800959F4(sizeof(Struct_800D4A20_Data), 0)) Struct_800D4A20_Data;
                data->unk0 = buf;
                data->unk4 = read;
            } else {
                fn_80095A24(buf);
            }
        }
        RwStreamClose(stream, &lbl_804AFD20);
    }
    return data;
}

// 0x800D4B30
// Lets go of a flash file's data when the last one that has it does
bool fn_800D4B30(void* p) {
    Struct_800D4A20_Data* data = static_cast<Struct_800D4A20_Data*>(p);
    if (data != 0) {
        if (--data->unk8 == 0) {
            data->~Struct_800D4A20_Data();
            fn_80095A24(data);
        }
        return true;
    }
    return false;
}

// 0x800D4B98
// Adds the flash file type
void fn_800D4B98() {
    fn_80067424("flash", "swf", 1, 10, fn_800D4A20, fn_800D4B30, 0);
}

Struct_800D4C4C::Struct_800D4C4C() {
    // NON-MATCHING: first draft
    unk4 = 0;
    unk0 = 0;
    unkE = false;
    unkD = false;
    unkC = false;
    unk10 = 0;
    unk14 = 0;
}

// 0x800D4BE0
// Starts it playing (the first time)
void Struct_800D4C4C::fn_800D4BE0() {
    if (!unkD) {
        if (fn_flash() != 0) {
            int event[4];
            event[0] = 1;
            event[1] = 0;
            event[2] = 0;
            event[3] = 0;
            fn_80379E20(fn_flash(), event, 1);
        }
        unkD = true;
    }
}

// Takes it off the list, lets go of its resources and its player, and tells the scripts it's gone
Struct_800D4C4C::~Struct_800D4C4C() {
    // NON-MATCHING: first draft
    if (unk0 != 0) {
        unk0->unk4 = unk4;
        unk4->unk0 = unk0;
        unk4 = 0;
        unk0 = 0;
    }
    unk54.fn_8006454C();
    unk54.fn_800644D4();
    if (fn_flash() != 0) {
        fn_8037A408(fn_flash());
    }
    if (unk14 != 0) {
        fn_800D4E20();
        unk14->m_user = 0;
        unk14 = 0;
    }
}

// 0x800D4C4C
// Frees a flash movie
static void fn_800D4C4C(Struct_800D4C4C* flash) {
    flash->~Struct_800D4C4C();
    fn_80095A24(flash);
}

// 0x800D4D2C
// Steps a movie on, making its player when its file has loaded (false while it isn't)
bool Struct_800D4C4C::fn_800D4D2C(float dt) {
    if (unkE) {
        if (unkD) {
            unkD = false;
            fn_800D4E20();
        }
        return false;
    }
    if (fn_flash() == 0) {
        if (!unk54.unk10) {
            if (unk74.unk4 != 0) {
                unk18.fn_80064AA8();
            }
            return true;
        }
        if (!fn_800D4F3C()) {
            unkE = true;
            return false;
        }
        if (!unkD) {
            fn_800D4E20();
        }
    }
    if (unkD) {
        lbl_804E69DC = this;
        fn_8037B128(dt, fn_flash());
        fn_8037AC6C(fn_flash());
        fn_80379E74(fn_flash());
    }
    return true;
}

// 0x800D4E20
// Sends the scripts' signal for the movie (on its user object)
void Struct_800D4C4C::fn_800D4E20() {
    if (unk14 != 0) {
        gmVariable signal(lbl_804E69D8, (gmptr)unk14);
        lbl_804E6770->Signal(signal, 0, 0);
    }
}

// 0x800D4E68
// What the player says when a movie ends: it's done, then the player's own end
static void fn_800D4E68(Struct_8037A5E4* flash, int* event) {
    switch (event[0]) {
    case 1:
        break;
    case 2:
        lbl_804E69DC->unkD = false;
        lbl_804E69DC->unkC = true;
        lbl_804E69DC->fn_800D4E20();
        break;
    }
    fn_8037BCA0(flash, event);
}

// 0x800D4F04
static void* fn_800D4F04(void* a, void* b, void* c, void* d) {
    fn_80377DD8(b, d);
    return a;
}

// 0x800D4F3C
// Makes the movie's player from its file (false if it can't), sized to fit the screen
bool Struct_800D4C4C::fn_800D4F3C() {
    if (fn_flash() != 0) {
        return true;
    }
    Struct_800D4A20_Data* file = static_cast<Struct_800D4A20_Data*>(unk54.fn_800646D0(unk8.unk0));
    if (file == 0) {
        return false;
    }
    struct {
        void* start;
        unsigned int length;
    } memory;
    memory.start = file->unk0;
    memory.length = file->unk4;
    RwStream* stream = RwStreamOpen(3, 1, &memory);
    if (stream != 0) {
        unk10 = fn_8037A5E4(0, stream);
        if (fn_flash() != 0) {
            fn_8037BED4(fn_flash(), fn_800D4E68);
            fn_8037ABC4(fn_flash(), fn_800D4F04, 1);
            float a[2];
            float b[2];
            float c[2];
            fn_8036FDE4(a, b, c);
            void* view = fn_8037AE2C(fn_flash());
            Struct_8037B6C8* movie = fn_8037B6C8(fn_flash());
            float scaleY = (480.0f * b[1] + 480.0f * b[0]) / movie->unkC;
            float scaleX = (640.0f * a[0] + 640.0f * a[1]) / movie->unk8;
            float scale = fn_min(scaleY, scaleX);
            fn_803745E0(scale, scale, view);
            fn_80374638(((640.0f * a[0]) / scale - movie->unk8) / 2.0f,
                        ((480.0f * b[1]) / scale - movie->unkC) / 2.0f + movie->unkC, view);
            fn_803745D0(view);
        }
        RwStreamClose(stream, 0);
    }
    return fn_flash() != 0;
}

// 0x800D5114
Struct_800D5114::Struct_800D5114() {
    lbl_804E69E0 = this;
}

// 0x800D516C
Struct_800D5114::~Struct_800D5114() {
    lbl_804E69E0 = 0;
}

// 0x800D51E8
// Starts the flash system
bool Struct_800D5114::fn_vt0C() {
    fn_8037007C(lbl_804E6754);
    fn_8037C3F8();
    fn_8037003C(32.0f);
    return true;
}

// 0x800D521C
// Stops it: frees every movie
bool Struct_800D5114::fn_vt18() {
    fn_800D568C();
    fn_8037C5A8();
    fn_803701D0();
    return true;
}

// 0x800D5248
// Steps every movie on
bool Struct_800D5114::fn_vt10(float dt) {
    Struct_80049D3C_Iter<Struct_800D4C4C> it(&unk18);
    while (it.fn_valid()) {
        Struct_800D4C4C* flash = *it;
        ++it;
        flash->fn_800D4D2C(dt);
    }
    return true;
}

// 0x800D52C4
// Draws the movies (on their own camera view) when nothing else is
bool Struct_800D5114::fn_vt14(float dt) {
    if (lbl_804E6A18->unk20 >= 0) {
        return true;
    }
    if (unk18.fn_80069018()) {
        return true;
    }
    RwCamera* const camera = lbl_804E6754;
    RwV2d window = camera->unk68;
    window.x = 1.0f;
    window.y = (float)camera->unk60->unk10 / (float)camera->unk60->unkC;
    RwCameraSetViewWindow(camera, &window);
    RwCameraBeginUpdate(camera);
    fn_setRenderState(8, 0);
    fn_setRenderState(6, 0);
    fn_setRenderState(7, 2);
    fn_setRenderState(9, 2);
    fn_setRenderState(0xC, 1);
    fn_setRenderState(0x14, 1);
    fn_8036FCE0();
    fn_803705C4();
    Struct_80049D3C_Iter<Struct_800D4C4C> it;
    for (it.fn_begin(&unk18); it.fn_valid(); ++it) {
        Struct_800D4C4C* flash = *it;
        if (flash->fn_flash() != 0 && (flash->unkD || flash->unkC)) {
            fn_8037B67C(flash->fn_flash());
            flash->unkC = false;
        }
    }
    fn_8037099C();
    RwCameraEndUpdate(camera);
    return true;
}

// 0x800D54CC
// Makes a movie of a file (or of the level's pack of the name), and adds it to the list
Struct_800D4C4C* Struct_800D5114::fn_800D54CC(const char* name) {
    // NON-MATCHING: first draft
    Struct_800D4C4C* flash = new (fn_800959F4(sizeof(Struct_800D4C4C), 0)) Struct_800D4C4C;
    int pack = lbl_804E67C8->unk14->fn_8005D164(name);
    if (pack < 0) {
        Struct_8006477C_Item item = {0, 10};
        item.unk0 = name;
        flash->unk74.fn_80009A94(item);
        flash->unk68.unk0 = "";
        flash->unk68.unk8 = flash->unk74.unk0;
        flash->unk68.unk4 = flash->unk74.unk4;
        flash->unk18.fn_80064964(&flash->unk68);
        flash->unk54.fn_80064490(&flash->unk18);
        flash->unk54.fn_80064504();
    } else {
        flash->unk54.fn_80064490(lbl_804E67C8->fn_8005F4CC(pack));
        flash->unk54.fn_80064504();
    }
    flash->unk8 = name;
    if (flash != 0) {
        unk18.fn_pushBack(flash);
    }
    return flash;
}

// Takes the first movie off a list (0 if there isn't one)
static inline Struct_800D4C4C* fn_takeMovie(Struct_80068FE4* list) {
    Struct_80008A8C* flash = list->unk0;
    if (flash == list) {
        return 0;
    }
    fn_80068FC8(flash);
    return static_cast<Struct_800D4C4C*>(flash);
}

// 0x800D568C
// Frees every movie
void Struct_800D5114::fn_800D568C() {
    // NON-MATCHING: first draft
    Struct_800D4C4C* flash;
    while ((flash = fn_takeMovie(&unk18)) != 0) {
        fn_800D4C4C(flash);
    }
}

// 0x800D57D8
// Whether any movie is drawn
bool Struct_800D5114::fn_800D57D8() {
    Struct_80049D3C_Iter<Struct_800D4C4C> it(&unk18);
    while (it.fn_valid()) {
        Struct_800D4C4C* flash = *it;
        ++it;
        if (flash->unkD) {
            return true;
        }
    }
    return false;
}

// 0x800D5844
// Play(): starts the movie
static int fn_800D5844(gmThread* a_thread) {
    Struct_800D4C4C* flash = static_cast<Struct_800D4C4C*>(a_thread->ThisUserCheckType(lbl_804E69D8));
    if (flash != 0) {
        flash->fn_800D4BE0();
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800D5908
// Destroy(): frees the movie
static int fn_800D5908(gmThread* a_thread) {
    // NON-MATCHING: first draft
    Struct_800D4C4C* flash = static_cast<Struct_800D4C4C*>(a_thread->ThisUserCheckType(lbl_804E69D8));
    if (flash != 0) {
        fn_800D4C4C(flash);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800D5A60
// IsLoaded(): whether the movie's player has been made
static int fn_800D5A60(gmThread* a_thread) {
    Struct_800D4C4C* flash = static_cast<Struct_800D4C4C*>(a_thread->ThisUserCheckType(lbl_804E69D8));
    if (flash != 0) {
        if (flash->fn_flash() != 0) {
            a_thread->PushInt(1);
        } else {
            a_thread->PushInt(0);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x800D5B2C
// ScreenFxCreate(name): makes a movie, and gives the scripts it
static int fn_800D5B2C(gmThread* a_thread) {
    GM_CHECK_STRING_PARAM(name, 0);
    Struct_800D5114* screenFx = lbl_804E69E0;
    if (screenFx != 0) {
        Struct_800D4C4C* flash = screenFx->fn_800D54CC(name);
        if (flash != 0) {
            if (flash->unk14 == 0) {
                flash->unk14 = lbl_804E6770->AllocUserObject(flash, lbl_804E69D8);
            }
            a_thread->PushUser(flash->unk14);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

static gmFunctionEntry lbl_804E57E0[] = {
    {"ScreenFxCreate", fn_800D5B2C},
};

static gmFunctionEntry lbl_8039AC80[] = {
    {"Play", fn_800D5844},
    {"Destroy", fn_800D5908},
    {"IsLoaded", fn_800D5A60},
};

// 0x800D5D7C
void fn_800D5D7C(gmMachine* a_machine) {
    a_machine->RegisterLibrary(lbl_804E57E0, 1, 0);
    lbl_804E69D8 = a_machine->CreateUserType("FlashInstance");
    a_machine->RegisterUserCallbacks(lbl_804E69D8, 0, fn_800D5E00, 0);
    a_machine->RegisterTypeLibrary(lbl_804E69D8, lbl_8039AC80, 3);
}

// 0x800D5E00
// Lets go of a flash movie's user object when the scripts are done with it
void fn_800D5E00(gmMachine* a_machine, gmUserObject* a_object, unsigned int a_mark) {
    Struct_800D4C4C* flash = static_cast<Struct_800D4C4C*>(a_object->m_user);
    if (flash == 0) {
        return;
    }
    flash->unk14 = 0;
}
