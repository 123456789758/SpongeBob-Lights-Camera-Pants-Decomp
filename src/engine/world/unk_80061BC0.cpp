// The file name is made up (the original's isn't known).
// The level being played: the system that makes the world, loads a level into it, steps it on and
// draws it through the camera. The names are made up.
#include "engine/world/unk_80061BC0.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/camera/unk_80023FF8.h"
#include "game/rendering/unk_8010BC20.h"
#include "game/rendering/unk_80175B84.h"

extern "C" {
void _rwFrameSyncDirty();
}

extern Struct_8010BFDC* lbl_804E6A18;
extern RwCamera* lbl_804E6754;
// Whether the level being played is paused
extern bool lbl_804E6A1C;

// Starts drawing to the camera, and stops
void fn_800A1608(RwCamera* camera);
void fn_800A1610(bool update);

// 0x80061BC0
Struct_80061BC0::Struct_80061BC0() {
    unk1C = 0;
    unk18 = false;
}

// 0x80061C10
Struct_80061BC0::~Struct_80061BC0() {
    fn_vt28();
}

// 0x80061C98
bool Struct_80061BC0::fn_vt0C() {
    fn_vt28();
    return true;
}

// 0x80061CC8
bool Struct_80061BC0::fn_vt10(float dt) {
    unk1C->fn_vt64(dt);
    return true;
}

// 0x80061CFC
bool Struct_80061BC0::fn_vt14(float dt) {
    if (lbl_804E6A18->unk20 < 0) {
        return true;
    }
    RwCamera* const camera = lbl_804E6754;
    fn_800A1608(camera);
    Struct_80023FF8* game = lbl_804E6A18->fn_8010C1A0();
    if (game != 0) {
        game->fn_vt4C(camera);
    }
    fn_80176014()->fn_80176448(camera, unk1C->unk8);
    _rwFrameSyncDirty();
    fn_8010D110(lbl_804E6A18, camera);
    unk1C->fn_vt68();
    fn_80176014()->fn_801764F0();
    fn_800A1610(1);
    return true;
}

// 0x80061DC0
bool Struct_80061BC0::fn_vt18() {
    fn_vt28();
    return true;
}

// 0x80061DF0
bool Struct_80061BC0::fn_vt24(const char* name) {
    fn_vt28();
    unk1C = fn_vt2C();
    if (!unk1C->fn_vt10(name)) {
        unk1C->fn_vt0C();
        unk1C = 0;
        return false;
    }
    unk1C->fn_vt18();
    unk1C->fn_vt20("A");
    unk1C->fn_vt20("B");
    unk1C->fn_vt28();
    const char* room = unk1C->unk14->unk20;
    if (room != 0 && *room != '\0') {
        unk18 = false;
        unk1C->fn_8005E020(unk1C->unk14->unk20);
    } else {
        unk18 = true;
    }
    return true;
}

// 0x80061F3C
void Struct_80061BC0::fn_vt28() {
    if (unk1C != 0) {
        unk1C->fn_vt0C();
        unk1C = 0;
    }
}

// 0x80061F88
void Struct_80061BC0::fn_vt1C(bool b) {
    lbl_804E6A1C = b;
}

// 0x80061F90
Struct_8005DF84* Struct_80061BC0::fn_vt2C() {
    return new Struct_8005DF84;
}
