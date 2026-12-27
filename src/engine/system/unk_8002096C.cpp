// The file name is made up (the original's isn't known).
// The game's top level: starting the game's systems up and shutting them down, a frame (moving
// everything on, drawing the world for the screen showing, the debug text, and picking the frame
// rate), and the screens. The names are made up.
#include "engine/system/unk_8002096C.h"
#include "engine/text/unk_80020014.h"
#include "engine/sound/unk_8007490C.h"
#include "engine/files/unk_800706E0.h"
#include "engine/physics/unk_80008514.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/objects/unk_80021630.h"
#include "engine/rendering/unk_80062F18.h"
#include "engine/files/unk_80063AFC.h"
#include "engine/util/unk_8009A140.h"
#include "engine/util/unk_8009C08C.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/util/unk_8001FEB4.h"
#include "engine/camera/unk_80023FF8.h"
#include "engine/cutscenes/unk_80026928.h"
#include "engine/objects/unk_8002780C.h"
#include "engine/objects/unk_80027490.h"
#include "engine/objects/unk_80027A14.h"
#include "engine/objects/unk_80027BDC.h"
#include "engine/objects/unk_8002735C.h"
#include "engine/objects/unk_80028C00.h"
#include "game/system/unk_800B04CC.h"
#include "game/movies/unk_800B18E0.h"
#include "game/rendering/unk_8010BC20.h"
#include "game/rendering/unk_80175B84.h"
#include "game/system/unk_800C5BDC.h"
#include "gmMachine.h"
#include "engine/rendering/unk_80304924.h"
#include "engine/files/unk_80307E44.h"
#include "engine/system/unk_8030CB84.h"

// RenderWare (only the parts used)
struct RwFrame;
struct RpWorld;

// RenderWare's boolean
typedef int RwBool;

extern "C" {
int RwEngineGetCurrentVideoMode();
RwVideoMode* RwEngineGetVideoModeInfo(RwVideoMode* modeinfo, int modeIndex);
RwCamera* RwCameraClear(RwCamera* camera, RwRGBA* colour, int clearMode);
RwCamera* RwCameraShowRaster(RwCamera* camera, void* dev, unsigned int flags);
bool RwCameraDestroy(RwCamera* camera);
bool RwFrameDestroy(RwFrame* frame);
void _rwObjectHasFrameSetFrame(void* object, RwFrame* frame);
RpWorld* RpWorldAddCamera(RpWorld* world, RwCamera* camera);
RpWorld* RpWorldRemoveCamera(RpWorld* world, RwCamera* camera);
}

// The stream the resources are read through (unk_8006933C.cpp)
extern RwStreamCustom lbl_804AFD20;
RwBool fn_80069390(void* data);
unsigned int fn_80069344(void* data, void* buffer, unsigned int length);
RwBool fn_8006933C(void* data, const void* buffer, unsigned int length);
RwBool fn_80069368(void* data, unsigned int offset);

// The text drawing (unk_800A144C.cpp)
void fn_800A148C();
void fn_800A1494();
void fn_800A14C0();
void fn_800A1524();
void fn_800A1608(RwCamera* camera);
void fn_800A1610(bool update);
// Sets the font, draws text with it, and sets the colour
void fn_800A1AB0(const char* font);
void fn_800A1DD4(const char* text, int x, float left, float top);
void fn_800A3DC8(int red, int green, int blue, int alpha);

// The game's systems
Struct_8007490C* fn_8007490C();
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
void fn_80201448();
extern int lbl_804E6958;

// The script parts' pool (unk_80046E6C.cpp)
extern Struct_800087C8 lbl_803ABCEC;

// A line of debug text
struct Struct_800218DC {
    /* 0x00 */ Struct_8009A2A8 unk0;
    /* 0x04 */ float unk4;
    /* 0x08 */ float unk8;
};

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

Struct_800C8D3C* lbl_803ABC20[10];
Struct_8009C0AC lbl_803ABC48;
Struct_8009C0AC lbl_803ABC68;

// 0x8002096C
bool fn_8002096C() {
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
    fn_80026C30(0, new Struct_80021630<Struct_80021F3C>);
    fn_80026C30(1, new Struct_80021630<Struct_8002780C>);
    fn_80026C30(2, new Struct_80021630<Struct_80027A14>);
    fn_80026C30(3, new Struct_80021630<Struct_80023FF8>);
    fn_80026C30(4, new Struct_80021630<Struct_80028C58>);
    fn_80026C30(6, new Struct_80021630<Struct_80027BDC>);
    fn_80026C30(7, new Struct_80021630<Struct_8002735C>);
    fn_80026C30(5, new Struct_80021630<Struct_80027490>);
    fn_80026C30(8, new Struct_80021630<Struct_80026928>);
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

// 0x80020D74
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
        fn_80176014()->fn_80175F98();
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
            RwFrame* frame = static_cast<RwFrame*>(lbl_804E6754->object.object.parent);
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

// Moves the screen's viewports on a frame and gives back the list of them
static inline Struct_8010D524* fn_stepViewports(float dt) {
    Struct_8010D524* list = lbl_804E676C->unk18;
    list->fn_8010D524(dt);
    return list;
}

// 0x80020F50
void fn_80020F50(float dt) {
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
    RwRGBA colour = {0, 0, 0, 0};
    RwCameraClear(lbl_804E6754, &colour, 2);
    Struct_800C8D3C* screen = lbl_803ABC20[lbl_804E674C];
    if (screen != 0 && screen->unkC) {
        screen->fn_vt10(dt);
    }
    Struct_8010D524* list = fn_stepViewports(dt);
    if (!lbl_804E6751 && fn_80176014() != 0 && fn_80176014()->fn_materials() != 0) {
        fn_80176014()->fn_materials()->fn_800ABC78(dt);
    }
    if (lbl_803ABC20[lbl_804E674C] != 0 && lbl_803ABC20[lbl_804E674C]->unkC) {
        Struct_8010BFDC* o;
        for (unsigned int i = 0; i < list->unk0; i++) {
            o = list->fn_get(i);
            if (o != 0 && o->fn_8010BFDC(lbl_804E6754)) {
                lbl_803ABC20[lbl_804E674C]->fn_vt14(dt);
                o->fn_8010C0BC();
            }
        }
        o = list->unk4;
        if (o != 0 && o->fn_8010BFDC(lbl_804E6754)) {
            lbl_803ABC20[lbl_804E674C]->fn_vt14(dt);
            o->fn_8010C0BC();
        }
    }
    fn_800A3DC8(0xFF, 0xFF, 0xFF, 0xFF);
    fn_800A1608(lbl_804E6754);
    fn_800A1AB0("boot.fon");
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

// 0x800213BC
void fn_800213BC(int slot) {
    if (lbl_804E6748 == 0) {
        return;
    }
    lbl_804E674C = slot;
}

// 0x800213D0
void fn_800213D0(int slot, Struct_800C8D3C* screen) {
    if (lbl_804E6748 == 0) {
        return;
    }
    lbl_803ABC20[slot] = screen;
}

// 0x800213F0
Struct_800C8D3C* fn_800213F0(int slot) {
    if (lbl_804E6748 != 0) {
        return lbl_803ABC20[slot];
    }
    return 0;
}
