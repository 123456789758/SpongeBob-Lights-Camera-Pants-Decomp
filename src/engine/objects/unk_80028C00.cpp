// The file name is made up (the original's isn't known).
// A trigger (an object of type 4): a collision trigger (a box or a sphere, from the object's frame)
// that calls the object's script functions OnTriggerEnter and OnTriggerLeave with the objects that
// come into it and leave it. The names are made up.
// NON-MATCHING: 1 of 8 functions still differs (it has a note). This file also emits an unused weak
// copy of gmUserObject::GetType, which the original's linker would have stripped.
#include "engine/objects/unk_80021BB0.h"
#include "engine/physics/unk_80009DAC.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/objects/unk_80028C00.h"
#include "engine/physics/unk_8000BE94.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "gmCallScript.h"

inline Struct_80007C74::Struct_80007C74() {}

// The scale of m's axes
void fn_80094F10(const RwMatrix* m, Struct_80007C74* scale);

// Takes scale s out of axis v (an axis with no scale is zeroed first)
static inline void fn_unscale(Struct_80007C74& v, float s) {
    if (s == 0.0f) {
        v.x = v.y = v.z = 0.0f;
    }
    float inv = 1.0f / s;
    v.x *= inv;
    v.y *= inv;
    v.z *= inv;
}

static void fn_80029064(Struct_80021F3C* o, Struct_80021F3C* other);
static void fn_800292D0(Struct_80021F3C* o, Struct_80021F3C* other);

// Called by the collision trigger as objects come and go
static void fn_80028C00(Struct_8000BE94* t, Struct_80009DAC* o, int left) {
    Struct_80030D80* otherPart = o->unkC;
    Struct_80030D80* part = t->unkC;
    Struct_80021F3C* self = part->unk4;
    Struct_80021F3C* other = otherPart->unk4;
    if (otherPart->unk19 && part->unk19) {
        if (!left) {
            fn_80029064(self, other);
        } else {
            fn_800292D0(self, other);
        }
    }
}

Struct_80028C58::Struct_80028C58(const Struct_80026CAC& h, int type)
    : Struct_80021F3C(h, type | 0x10) {}

Struct_80028C58::~Struct_80028C58() {}

bool Struct_80028C58::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    // NON-MATCHING: the data and the frame's matrix are kept in each other's registers (r28/r30).
    Struct_80028D08* d = static_cast<Struct_80028D08*>(data);
    Struct_80021F3C::fn_vt24(world, data);
    unk2C = fn_80030538(this);
    int mask = d->unk64;
    Struct_8000BE94* t = static_cast<Struct_8000BE94*>(unk2C->unk14);
    t->unk58 = 0x40;
    t->unk5C = mask;
    t->unkA0 = fn_80028C00;
    // The trigger is where the frame is, as big as its scale
    RwMatrix* m = &unk6C->unk10;
    Struct_80007C74 pos(m->unk30);
    Struct_80007C74 scale;
    fn_80094F10(m, &scale);
    if (d->unk60 == 0) {
        // A box: the frame's axes without the scale
        Struct_80007C74 axes[3] = {m->unk0, m->unk10, m->unk20};
        fn_unscale(axes[0], scale.x);
        fn_unscale(axes[1], scale.y);
        fn_unscale(axes[2], scale.z);
        scale *= 0.5f;
        // Sitting on the frame's position
        pos.y += scale.y;
        t->fn_80009ECC(&pos);
        unk2C->unk8 = Struct_80007C74(0.0f, scale.y, 0.0f);
        // Lined up with the world's axes, it's a plain box
        if (axes[0].x > 0.99f && axes[1].y > 0.99f && axes[2].z > 0.99f) {
            t->fn_8000BFB8(&scale);
        } else {
            t->fn_8000BFE0(axes, (const Struct_800059D4*)&scale);
        }
    } else if (d->unk60 == 1) {
        // A sphere
        scale *= 0.5f;
        t->fn_8000BF98(scale.x);
        t->fn_80009ECC(&pos);
        unk2C->unk8 = Struct_80007C74(0.0f, 0.0f, 0.0f);
    }
    fn_80022900();
    if (d->unk68 != 0 && d->unk68->unk0 == 1) {
        unk28 = fn_8003A04C(this, d->unk68, d);
    }
    if (d->unk6C != 0) {
        unk24 = fn_80046EA8(this, d->unk6C, d->fn_findChunk(0xA0006));
    }
    return true;
}

// Calls o's script function OnTriggerEnter with other
static void fn_80029064(Struct_80021F3C* o, Struct_80021F3C* other) {
    Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
    if (script == 0) {
        return;
    }
    if (gmCallScript::BeginObject("OnTriggerEnter", &script->unk18, script->fn_8004724C(), true)) {
        gmCallScript::Thread()->m_user = (int)o;
        gmCallScript::AddParamUser(static_cast<Struct_8004729C*>(other->fn_80022D64())->fn_8004724C());
        gmCallScript::End();
    }
}

// Calls o's script function OnTriggerLeave with other
static void fn_800292D0(Struct_80021F3C* o, Struct_80021F3C* other) {
    Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
    if (script == 0) {
        return;
    }
    if (gmCallScript::BeginObject("OnTriggerLeave", &script->unk18, script->fn_8004724C(), true)) {
        gmCallScript::Thread()->m_user = (int)o;
        gmCallScript::AddParamUser(static_cast<Struct_8004729C*>(other->fn_80022D64())->fn_8004724C());
        gmCallScript::End();
    }
}
