// Pedal of Honor: The ramp part: it keeps the ramps that scripts register, in four lanes, searches
// them for the ramp a jump lands on, and has the script function that registers one. The file name
// and the names in it are made up.

#include "game/minigames/boatingschool/pedalofhonor/unk_801D1E48.h"
#include "engine/objects/unk_80021BB0.h"
#include "game/minigames/boatingschool/pedalofhonor/unk_801D2C88.h"
#include "game/rendering/unk_801CFC2C.h"
#include "engine/world/unk_8006E550.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/world/unk_8005C3B0.h"

// 0x801D1E48
Struct_801D1ECC::~Struct_801D1ECC() {
}

// 0x801D1ECC
Struct_801D1ECC* fn_801D1ECC(Struct_80021F3C* o, Struct_80022270* data) {
    Struct_801D1ECC* part = (Struct_801D1ECC*)fn_800959F4(sizeof(Struct_801D1ECC), 0);
    new (part) Struct_801D1ECC;
    part->fn_vt10(o);
    Struct_801D1ECC_Data* d = static_cast<Struct_801D1ECC_Data*>(data);
    part->unk28[0] = d->unk64[0];
    part->unk28[1] = d->unk64[1];
    part->unk28[2] = d->unk64[2];
    fn_801D26E4(lbl_804E6770);
    return part;
}

// 0x801D2024
// Releases it, with its ramps
void Struct_801D1ECC::fn_vt0C() {
    for (int i = 0; i < 4; i++) {
        for (unsigned int j = 0; j < unk70[i].unk4; j++) {
            delete unk70[i].unk0[j];
        }
        unk70[i].fn_clear();
    }
    this->~Struct_801D1ECC();
    fn_80095A24(this);
}

// 0x801D20EC
bool Struct_801D1ECC::fn_vt14() {
    return true;
}

// 0x801D20F4
// Does nothing
void Struct_801D1ECC::fn_vt2C(float dt) {
}

// 0x801D20F8
bool Struct_801D1ECC::fn_801D20F8(Struct_800059D4* pos, int lane, Struct_801D20F8_Hit* out) {
    if (lane < 0 || lane > 4) {
        return false;
    }
    for (unsigned int i = 0; i < unk70[lane].unk4; i++) {
        Struct_801D2C24* r = unk70[lane].unk0[i];
        int type = r->unkC;
        Struct_800059D4 p = r->unk0;
        float x = p.x;
        float z = p.z;
        float len = unk28[type].unk0;
        float w = unk28[type].unk4 / 2.0f;
        if (0.8f + pos->x < x - len) {
            return false;
        }
        if (pos->x - 0.8f > x) {
            continue;
        }
        if (pos->z >= z - w && pos->z <= z + w) {
            out->unk0 = type;
            out->unk10 = x;
            out->unk8 = unk28[type].unk8;
            out->unkC = unk28[type].unkC;
            out->unk14 = unk28[type].unk14;
            out->unk4 = unk28[type].unk10;
            return true;
        }
    }
    return false;
}

// 0x801D21E8
bool Struct_801D1ECC::fn_801D21E8(Struct_800059D4* pos, int lane, Struct_800059D4* out) {
    if (lane < 0 || lane > 4) {
        return false;
    }
    for (unsigned int i = 0; i < unk70[lane].unk4; i++) {
        Struct_801D2C24* r = unk70[lane].unk0[i];
        Struct_800059D4 p = r->unk0;
        float len = unk28[r->unkC].unk0;
        float w = unk28[r->unkC].unk4 / 2.0f;
        if (pos->x - 0.8f > p.x) {
            continue;
        }
        if (0.8f + pos->x > p.x - len) {
            if (pos->z >= p.z - w && pos->z <= p.z + w) {
                *out = p;
                return true;
            }
        } else {
            *out = p;
            out->y -= len;
            return true;
        }
    }
    return false;
}

// 0x801D22D8
bool Struct_801D1ECC::fn_801D22D8(const Struct_8009A2A8& name, int lane, int type) {
    if (type < 0 || type >= 3) {
        return false;
    }
    Struct_80021F3C* o = Struct_80023F8C::unk4->unk50->fn_8005E4E0(name.fn_80069074());
    if (o == 0) {
        return false;
    }
    Struct_801D2C24* ramp = new Struct_801D2C24(name);
    const RwMatrixTag* m = &o->unk6C->unk10;
    ramp->unk0.x = m->pos.x;
    ramp->unk0.y = m->pos.y;
    ramp->unk0.z = m->pos.z;
    ramp->unkC = type;
    float len = unk28[type].unk0;
    fn_801D2874(Struct_80023F8C::unk4, "OnRampCreated", ramp->unk0, len, unk28[type].unk4,
                Struct_8009A2A8(o->unk60[0]->unk2C->unk8), type);

    bool added = false;
    for (unsigned int i = 0; i < unk70[lane].unk4; i++) {
        if (unk70[lane].unk0[i]->unk0.x - len > ramp->unk0.x - len) {
            unk70[lane].fn_insert(i, ramp);
            added = true;
            break;
        }
    }
    if (!added) {
        unk70[lane].fn_80009A94(ramp);
    }
    return true;
}

// The ramps' part of an object of type 0x63 (0 if it isn't one)
static inline Struct_801D1ECC* fn_rampPart(Struct_80021F3C* o) {
    if (o == 0) {
        return 0;
    }
    if (o->fn_vt44() != 0x63) {
        return 0;
    }
    return static_cast<Struct_801D1ECC*>(o->unk34);
}

// 0x801D2564
// Script function: registers the ramp at the object with the name given, in a lane, of a type
static int fn_801D2564(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(3);
    Struct_801D1ECC* part = fn_rampPart((Struct_80021F3C*)a_thread->ThisUser_NoChecks());
    if (part == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_STRING_PARAM(name, 0);
    GM_CHECK_INT_PARAM(lane, 1);
    GM_CHECK_INT_PARAM(type, 2);
    a_thread->PushInt(part->fn_801D22D8(Struct_8009A2A8(name), lane, type) ? 1 : 0);
    return GM_OK;
}

gmFunctionEntry lbl_804E5D90[1] = {{"PH_RegisterRamp", fn_801D2564}};

// 0x801D26E4
void fn_801D26E4(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_804E5D90, 1);
}
