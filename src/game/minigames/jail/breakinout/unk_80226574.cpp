// Breakin' Out: The springpads: an object (type 0x73) that keeps a mode part made from its data and
// plays the animation its data names. The file name and the names in it are made up.
#include "game/minigames/jail/breakinout/unk_80226574.h"
#include "game/minigames/jail/breakinout/unk_8024256C.h"
#include "engine/animation/unk_8001C9D4.h"
#include "engine/objects/parts/unk_8002A6E8.h"

// 0x80226574
// Makes the springpad
Struct_80226574::Struct_80226574(const Struct_80026CAC& h) : Struct_80027A14(h, 0) {
}

// 0x802265D4
// Frees it
Struct_80226574::~Struct_80226574() {
}

// 0x8022664C
// Sets it up from its data: keeps the animation's name and makes its mode part
bool Struct_80226574::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_80027A14::fn_vt24(world, data);
    unk70 = static_cast<Struct_80226574_Data*>(data)->unk78;
    unk34 = fn_802427E0(this, data);
    return true;
}

// 0x802266A4
// Rewinds its animation before it's unloaded
bool Struct_80226574::fn_vt34() {
    if (unk30 != 0) {
        Struct_8001CAB8* anim = unk30->unkB0;
        if (anim != 0) {
            anim->fn_8001D09C(0.0f);
            anim->fn_8001CC84();
        }
    }
    return Struct_80021F3C::fn_vt34();
}

// 0x80226708
// Releases it
void Struct_80226574::fn_vt0C() {
    Struct_80021F3C::fn_vt0C();
    fn_80226774();
}

// 0x8022673C
// Gives it to an object
void Struct_80226574::fn_vt10() {
    Struct_80021F3C::fn_vt10();
    fn_802267B4()->fn_80243C48();
}

// 0x80226774
// Starts its animation
void Struct_80226574::fn_80226774() {
    if (unk30 != 0 && unk30->unkB0 != 0) {
        unk30->unkB0->fn_8001D32C(unk70.fn_80069074());
    }
}

// 0x802267B4
Struct_8024256C* Struct_80226574::fn_802267B4() {
    return (Struct_8024256C*)unk34;
}

// 0x802267BC
// Its type
unsigned int Struct_80226574::fn_vt44() {
    return 0x73;
}
