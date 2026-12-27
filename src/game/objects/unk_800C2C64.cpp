// The file name is made up (the original's isn't known).
// The rope part of an object: a rope hanging from another object, with a mesh drawn through its
// points, a climber that moves up and down it and swings on it (unk_800C4A4C.cpp), six animations
// the climber's object plays as it hangs, climbs, slides and swings, and a list of objects the
// script is told about when they touch the climber. Then the scripts' functions for it (they work
// on the object that has the part, and on the climber). The names are made up.
#include "game/objects/unk_800C2C64.h"
#include "game/effects/unk_800A6FC4.h"
#include "game/util/unk_80104D88_Matrix.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/physics/unk_80009DAC.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/files/unk_80063AFC.h"
#include "engine/math/unk_8009D3A8.h"
#include "engine/world/unk_8005C3B0.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>
#include <new>

// Whether the mesh is being written to (unk_800A6FC4.cpp)
extern signed char lbl_804E6938;

// The limits the animations' weights are kept to
#pragma explicit_zero_data on
int lbl_804E5748 = 0;
float lbl_804E574C = 0.0f;
#pragma explicit_zero_data off
float lbl_804E5750 = 1.0f;
#pragma explicit_zero_data on
float lbl_804E5754 = 0.0f;
#pragma explicit_zero_data off
float lbl_804E5758 = 1.0f;

// The pair of numbers that say the stick isn't pushed (unk_8009D394.cpp)

// (this unit has its own copy)
inline Struct_80007C74::Struct_80007C74() {}

// 0x800C2C64
Struct_800C2C64::~Struct_800C2C64() {
    if (unk30 != 0) {
        delete unk30;
    }
    if (unk2C != 0) {
        delete unk2C;
    }
}

// 0x800C2D28
// Makes the part for o from its data
Struct_8002CE84* fn_800C2D28(Struct_80021F3C* o, Struct_800C2D28_Data* data) {
    Struct_800C2C64* p = (Struct_800C2C64*)fn_800959F4(sizeof(Struct_800C2C64), 0);
    new (p) Struct_800C2C64;
    p->fn_vt10(o);
    // Left over from the original: three strings that are never used
    Struct_8009A2A8 unused1;
    Struct_8009A2A8 unused2;
    Struct_8009A2A8 unused3;
    p->unk2C = new Struct_800C4A4C(p);
    p->unk2C->fn_800C4FEC(data->unkA4);
    p->unk2C->fn_800C4FF4(data->unkA8);
    p->unk2C->fn_800C4FFC(data->unkAC);
    p->unk2C->fn_800C5020(&data->unk8C);
    p->unk30 = new Struct_80011A9C(data->unk9C, &data->unk8C, data->unkA0, data->unk98);
    p->unk38 = data->unkA0;
    p->unk3C = (float)data->unk9C * data->unkA0;
    return p;
}

// 0x800C2F68
void Struct_800C2C64::fn_vt0C() {
    this->~Struct_800C2C64();
    fn_80095A24(this);
}

// A number kept from lo to hi
static inline int fn_limit(int n, int lo, int hi) {
    if (n < lo) {
        return lo;
    }
    if (n > hi) {
        return hi;
    }
    return n;
}

// Sets v to (x, y, z)
static inline void fn_set(Struct_80007C74& v, float x, float y, float z) {
    v.x = x;
    v.y = y;
    v.z = z;
}

// Sets out to a vector at right angles to a and b
static inline void fn_setCross(Struct_80007C74& out, const Struct_80007C74& a, const Struct_80007C74& b) {
    fn_set(out, a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}

// 0x800C2FAC
void Struct_800C2C64::fn_vt2C(float dt) {
    if (unk28 || fn_800C3744()) {
        unk2C->fn_800C4AE8(dt);
        unk30->fn_80011E50(dt);
        // The links the climber's hanging down
        float down = unk2C->fn_800C50AC();
        float len = unk38;
        int n = (int)(down / len);
        if (unk2C->fn_800C50AC() - (float)n * len > len / 2) {
            n++;
        }
        n = fn_limit(n, lbl_804E5748, (int)unk30->unk0.unk4 - 1);
        for (int i = 1; i <= n; i++) {
            unk30->unk0[i] = unk30->unk4C + -unk2C->fn_800C50FC(false) * (float)i * unk38;
        }
        if (unk2C->fn_800C50AC() > 0.01f) {
            // Moves the object to where the end of the rope is
            Struct_80104D88_Matrix m(fn_matrix(fn_object()));
            Struct_80007C74 up(0.0f, 0.0f, 1.0f);
            Struct_80007C74 right;
            fn_setCross(right, up, unk2C->fn_800C50FC(false));
            Struct_80007C74 top = fn_cross(right, up);
            m.unk0.right.x = right.x;
            m.unk0.right.y = right.y;
            m.unk0.right.z = right.z;
            m.unk0.up.x = top.x;
            m.unk0.up.y = top.y;
            m.unk0.up.z = top.z;
            m.unk0.at.x = up.x;
            m.unk0.at.y = up.y;
            m.unk0.at.z = up.z;
            Struct_80007C74 hold = lbl_804C0F60;
            Struct_8002CF54* tree = fn_object()->fn_80022E30();
            if (tree != 0) {
                int bone = tree->fn_8002D820("bob_connect");
                if (bone != -1) {
                    hold = fn_object()->unk30->fn_8002B0CC(bone, true);
                }
            }
            Struct_80007C74 pos = unk30->unk4C + -unk2C->fn_800C50FC(false) * unk2C->fn_800C50AC() - hold;
            fn_setPos(m, pos);
            fn_place(fn_object(), m);
        }
        unk40.fn_8001CE00(fn_object()->unk30);
        unk118[0].unkC = 1.0f;
        float moved = unk2C->fn_800C50EC();
        if (moved > 0.001f) {
            fn_object()->unk30->fn_vt68((moved / dt) / 1.2f, 8);
            unk118[3].unkC = 1.0f;
            unk118[0].unkC = -1.0f;
        } else if (moved < -0.001f) {
            fn_object()->unk30->fn_vt68((fabsf(moved) / dt) / 1.2f, 8);
            unk118[2].unkC = 1.0f;
            unk118[0].unkC = -1.0f;
        }
        if (fabsf(moved / dt) < 0.1f || (unk118[2].unkC < 0.0f && unk118[3].unkC < 0.0f)) {
            float sway = unk2C->fn_800C5320();
            if (sway > 0.001f || unk118[5].unk10 > 0.001f) {
                float t = 0.2f * (sway - unk118[5].unk10) + unk118[5].unk10;
                t = fn_clamp(t, lbl_804E574C, lbl_804E5750);
                unk118[5].unkC = t;
                unk118[0].unkC = 1.0f - t;
            } else if (sway < -0.001f || unk118[4].unk10 > 0.001f) {
                float t = 0.2f * (fabsf(sway) - unk118[4].unk10) + unk118[4].unk10;
                t = fn_clamp(t, lbl_804E5754, lbl_804E5758);
                unk118[4].unkC = t;
                unk118[0].unkC = 1.0f + t;
            }
        }
        unk40.fn_8001CE54();
        fn_800C38F4();
    }
}

// 0x800C35D0
bool Struct_800C2C64::fn_vt14() {
    Struct_8001DA18* anim = fn_object()->unk30;
    if (anim != 0) {
        anim->unkB0 = &unk40;
    }
    Struct_800C2C64_Object* o = static_cast<Struct_800C2C64_Object*>(fn_object());
    if (o != 0 && o->unk74 != 0) {
        Struct_8006784C* r = fn_8006784C(o->unk74);
        if (r != 0) {
            unk34 = static_cast<Struct_800A76D8*>(r->fn_80067BF0());
            unk34->fn_800A7608(unk30->unk0.unk4 - 1);
            unk34->unkD8_10 = 1;
        }
    }
    return true;
}

// 0x800C3668
void Struct_800C2C64::fn_vt18() {
    unk34 = 0;
}

// 0x800C3674
// Sets up the six animations: hanging, sliding, climbing up and down, swinging to each side
void fn_800C3674(void* part) {
    Struct_800C2C64* p = static_cast<Struct_800C2C64*>(part);
    p->unk118[0].unk14 = 0x42;
    p->unk118[0].unk28 = "Hang";
    p->unk118[1].unk14 = 0x42;
    p->unk118[1].unk28 = "Slide";
    p->unk118[2].unk14 = 0x42;
    p->unk118[2].unk28 = "ClimbUp";
    p->unk118[3].unk14 = 0x42;
    p->unk118[3].unk28 = "ClimbDown";
    p->unk118[4].unk14 = 0x42;
    p->unk118[4].unk28 = "SwingLeft";
    p->unk118[5].unk14 = 0x42;
    p->unk118[5].unk28 = "SwingRight";
}

// 0x800C3744
bool Struct_800C2C64::fn_800C3744() {
    if (unk28) {
        return true;
    }
    Struct_800C2C64_Object* o = static_cast<Struct_800C2C64_Object*>(fn_object());
    if (o == 0) {
        return false;
    }
    Struct_80021F3C* anchor = o->unk50->fn_8005E4E0(o->unk78);
    if (anchor == 0) {
        return false;
    }
    RwMatrixTag* ltm = RwFrameGetLTM(anchor->unk6C);
    Struct_80007C74 top(ltm->pos);
    float total = unk38 * (float)unk30->unk0.unk4;
    Struct_80007C74 bottom = top - Struct_80007C74(0.0f, total, 0.0f);
    unk30->fn_80011D38(&top, &bottom);
    unk30->unk68 = false;
    unk2C->fn_800C5004(&unk30->unk4C);
    unk2C->fn_800C503C(1.0f);
    unk2C->fn_800C5074(total);
    unk2C->fn_800C50B4(unk3C);
    for (int i = 0; i < (int)unk30->unk0.unk4; i++) {
        unk30->unk0[i] = top - Struct_80007C74(0.0f, (float)i * unk38, 0.0f);
    }
    unk28 = true;
    return true;
}

// Whether two boxes touch (each a middle and half its size)
static inline bool fn_boxesTouch(const Struct_80007C74& a, const Struct_80007C74& aSize, const Struct_80007C74& b,
                                 const Struct_80007C74& bSize) {
    if (fabsf(b.x - a.x) > aSize.x + bSize.x) {
        return false;
    }
    if (fabsf(b.y - a.y) > aSize.y + bSize.y) {
        return false;
    }
    if (fabsf(b.z - a.z) > aSize.z + bSize.z) {
        return false;
    }
    return true;
}

// 0x800C38F4
void Struct_800C2C64::fn_800C38F4() {
    for (int i = 0; i < (int)unk238.unk4; i++) {
        Struct_80021F3C* other = fn_findObject(unk238.unk0[i].unk4);
        if (other == 0) {
            fn_removeTrack(i);
            i--;
        } else {
            Struct_80030D80* theirs = other->unk2C;
            Struct_80030D80* mine = fn_object()->unk2C;
            Struct_80007C74 myPos = fn_posOf(fn_object());
            myPos += mine->unk8 * 0.5f;
            Struct_80007C74 mySize = mine->unk14->unk3C;
            Struct_80007C74 theirPos = fn_posOf(other);
            theirPos += theirs->unk8 * 0.5f;
            if (fn_boxesTouch(myPos, mySize, theirPos, theirs->unk14->unk3C + unk238.unk0[i].unk8)) {
                Struct_8004729C* script = fn_object()->unk24;
                if (script != 0) {
                    // The script hears that the object touched the climber
                    if (gmCallScript::BeginObject(unk238.unk0[i].unk0.fn_80069074(), &script->unk18,
                                                  script->fn_8004724C(), true)) {
                        gmCallScript::Thread()->m_user = (int)other;
                        gmCallScript::End();
                    }
                    fn_removeTrack(i);
                    i--;
                }
            }
        }
    }
}

// 0x800C3D80
void fn_800C3D80(Struct_8002CE84* part) {
    Struct_800C2C64* rope = static_cast<Struct_800C2C64*>(part->Struct_80023F8C::unk4->unk34);
    if (rope->unk34 != 0) {
        lbl_804E6938 = -1;
        Struct_800A7DC4* mesh = rope->unk34->fn_800A7DC4(0);
        for (int i = 0; i < (int)rope->unk30->unk0.unk4; i++) {
            mesh[i] = rope->unk30->unk0[i];
        }
        rope->unk34->fn_vt18();
        lbl_804E6938 = 0;
    }
}

// 0x800C3E30
// AddTrackingObject(name, object, x, y, z): has the script function called when the object (with
// a box around it of the given size) touches the climber
int fn_800C3E30(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(5);
    GM_CHECK_STRING_PARAM(name, 0);
    GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, target, 1);
    GM_CHECK_FLOAT_PARAM(x, 2);
    GM_CHECK_FLOAT_PARAM(y, 3);
    GM_CHECK_FLOAT_PARAM(z, 4);
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    Struct_800C2C64* rope = static_cast<Struct_800C2C64*>(o->unk34);
    if (rope == 0) {
        return GM_EXCEPTION;
    }
    Struct_800C3E30 track;
    track.unk0 = name;
    track.unk4 = Struct_80026CAC(target);
    track.unk8.x = x;
    track.unk8.y = y;
    track.unk8.z = z;
    rope->unk238.fn_push(track);
    return GM_OK;
}

// 0x800C40DC
// RemoveTrackingObject(object): stops tracking the object
int fn_800C40DC(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, target, 0);
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    Struct_800C2C64* rope = static_cast<Struct_800C2C64*>(o->unk34);
    if (rope == 0) {
        return GM_EXCEPTION;
    }
    Struct_80026CAC h(target);
    for (int i = 0; i < (int)rope->unk238.unk4; i++) {
        if (rope->unk238[i].unk4 == h) {
            rope->fn_removeTrack(i);
            break;
        }
    }
    return GM_OK;
}

// 0x800C4250
// LockController(lock): whether the pad's ignored
int fn_800C4250(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(lock, 0);
    Struct_800C2C64_Object* o = (Struct_800C2C64_Object*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    o->unk84 = lock != 0;
    return GM_OK;
}

// 0x800C42C8
// ControllerInput(x, y): the stick to use instead of the pad
int fn_800C42C8(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_FLOAT_PARAM(x, 0);
    GM_CHECK_FLOAT_PARAM(y, 1);
    Struct_800C2C64_Object* o = (Struct_800C2C64_Object*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    o->unk88 = x;
    o->unk8C = y;
    return GM_OK;
}

// 0x800C43CC
// SetController(pad): which pad moves the climber
int fn_800C43CC(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(pad, 0);
    Struct_800C2C64_Object* o = (Struct_800C2C64_Object*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    o->unk80 = pad;
    return GM_OK;
}

// 0x800C4438
// KnockClimber(duration, speed): sends the climber swinging
int fn_800C4438(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_FLOAT_PARAM(duration, 0);
    GM_CHECK_FLOAT_PARAM(speed, 1);
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    Struct_800C2C64* rope = static_cast<Struct_800C2C64*>(o->unk34);
    if (rope == 0) {
        return GM_EXCEPTION;
    }
    rope->unk2C->fn_800C5328(duration, speed);
    return GM_OK;
}

// 0x800C4560
// IsClimberKnocked(): whether it's swinging from being knocked
int fn_800C4560(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    Struct_800C2C64* rope = static_cast<Struct_800C2C64*>(o->unk34);
    if (rope == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(rope->unk2C->fn_800C5344());
    return GM_OK;
}

// 0x800C4608
// GetSwingDirection(): which way it's swinging
int fn_800C4608(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    Struct_800C2C64* rope = static_cast<Struct_800C2C64*>(o->unk34);
    if (rope == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(rope->unk2C->fn_800C534C());
    return GM_OK;
}

// 0x800C46AC
// GetRotationAngle(): the swing's angle in degrees
int fn_800C46AC(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    Struct_800C2C64* rope = static_cast<Struct_800C2C64*>(o->unk34);
    if (rope == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushFloat(57.295776f * rope->unk2C->fn_800C5378());
    return GM_OK;
}

// 0x800C4758
// SetAngularVelocity(degrees): the swing's speed
int fn_800C4758(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_FLOAT_PARAM(speed, 0);
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    Struct_800C2C64* rope = static_cast<Struct_800C2C64*>(o->unk34);
    if (rope == 0) {
        return GM_EXCEPTION;
    }
    rope->unk2C->fn_800C5380(0.017453292f * speed);
    return GM_OK;
}

// 0x800C4834
// Registers the scripts' functions for objects with a rope part
void fn_800C4834(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_803973A0, 10);
}

gmFunctionEntry lbl_803973A0[] = {
    {"AddTrackingObject", fn_800C3E30},
    {"RemoveTrackingObject", fn_800C40DC},
    {"LockController", fn_800C4250},
    {"ControllerInput", fn_800C42C8},
    {"SetController", fn_800C43CC},
    {"KnockClimber", fn_800C4438},
    {"IsClimberKnocked", fn_800C4560},
    {"GetSwingDirection", fn_800C4608},
    {"GetRotationAngle", fn_800C46AC},
    {"SetAngularVelocity", fn_800C4758},
};
