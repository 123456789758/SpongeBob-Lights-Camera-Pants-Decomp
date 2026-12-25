// Jellyfish Jamboree: The jellyfish (object type 0x54): it gives itself its behaviour part, and is
// scaled by its size (or squashed). The file name and the names in it are made up.
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_8017B4CC.h"
#include "game/menus/unk_80179FA4.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_8017F308.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/unk_80187194.h"
#include "engine/physics/unk_80007BC8.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/math/unk_80093884.h"

extern "C" {
RwMatrix* RwMatrixOptimize(RwMatrix* m, const void* tolerance);
}

// The jellyfish's scale at each size
float lbl_804E5A98 = 1.0f;
float lbl_804E5A9C = 1.5f;
float lbl_804E5AA0 = 2.0f;
// The vector's default constructor, which leaves it unset
inline Struct_80007C74::Struct_80007C74() {}

// 0x8017B4CC
Struct_8017B4CC::Struct_8017B4CC(const Struct_80026CAC& h) : Struct_800DC068(h) {
    unk80 = 0;
    unk84 = 1.0f;
}

// 0x8017B520
Struct_8017B4CC::~Struct_8017B4CC() {
}

// 0x8017B588
// Makes the jellyfish's behaviour (not the thrust part its base has)
bool Struct_8017B4CC::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_80027A14::fn_vt24(world, data);
    unk7C = Struct_8009A2A8(static_cast<Struct_800DC068_Data*>(data)->unk78);
    unk34 = fn_8017F4FC(this, static_cast<Struct_800DC068_Data*>(data));
    return true;
}

// 0x8017B5F8
bool Struct_8017B4CC::fn_vt34() {
    return Struct_800DC068::fn_vt34();
}

// 0x8017B618
void Struct_8017B4CC::fn_vt0C() {
    Struct_800DC068::fn_vt0C();
}

// 0x8017B638
void Struct_8017B4CC::fn_vt10() {
    Struct_80021F3C::fn_vt10();
    fn_8017B688(this, unk80);
    fn_8017BA3C(this)->fn_vt44();
}

// 0x8017B688
// Gives a jellyfish a size
void fn_8017B688(Struct_80021F3C* o, int size) {
    Struct_8017B4CC* jellyfish = static_cast<Struct_8017B4CC*>(o);
    jellyfish->unk80 = size;
    if (jellyfish->unk10) {
        switch (jellyfish->unk80) {
        case 0:
            jellyfish->fn_8017B74C(
                fn_scriptFloat(jellyfish, "m_jellyfishScaleSmall", lbl_804E5A98));
            break;
        case 1:
            jellyfish->fn_8017B74C(
                fn_scriptFloat(jellyfish, "m_jellyfishScaleMedium", lbl_804E5A9C));
            break;
        case 2:
            jellyfish->fn_8017B74C(
                fn_scriptFloat(jellyfish, "m_jellyfishScaleLarge", lbl_804E5AA0));
            break;
        }
    }
}

// 0x8017B74C
void Struct_8017B4CC::fn_8017B74C(float scale) {
    unk84 = scale;
    Struct_80031DC8_Matrix m = unk6C->unk10;
    fn_80094B58(reinterpret_cast<Struct_80007BC8*>(&m), 0);
    m.unk0.x *= scale;
    m.unk0.y *= scale;
    m.unk0.z *= scale;
    m.unk10.x *= scale;
    m.unk10.y *= scale;
    m.unk10.z *= scale;
    m.unk20.x *= scale;
    m.unk20.y *= scale;
    m.unk20.z *= scale;
    RwMatrixOptimize(&m, 0);
    m.unkC &= ~0x20000;
    RwFrameTransform(unk6C, &m, 0);
    fn_800DC20C();
}

// 0x8017B8C8
// Squashes a jellyfish: scales each of its axes
void fn_8017B8C8(Struct_80021F3C* o, const Struct_80007C74* scale) {
    Struct_80031DC8_Matrix m = o->unk6C->unk10;
    fn_80094B58(reinterpret_cast<Struct_80007BC8*>(&m), 0);
    m.unk0.x *= scale->x;
    m.unk0.y *= scale->x;
    m.unk0.z *= scale->x;
    m.unk10.x *= scale->y;
    m.unk10.y *= scale->y;
    m.unk10.z *= scale->y;
    m.unk20.x *= scale->z;
    m.unk20.y *= scale->z;
    m.unk20.z *= scale->z;
    RwMatrixOptimize(&m, 0);
    m.unkC &= ~0x20000;
    RwFrameTransform(o->unk6C, &m, 0);
}

// 0x8017BA3C
// The jellyfish's behaviour part
Struct_8017F308* fn_8017BA3C(Struct_80021F3C* o) {
    return static_cast<Struct_8017F308*>(o->unk34);
}

// 0x8017BA44
unsigned int Struct_8017B4CC::fn_vt44() {
    return 0x54;
}
