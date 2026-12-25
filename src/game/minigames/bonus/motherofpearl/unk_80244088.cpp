// Mother of Pearl: The player's mode part: it keeps the player in an L-shaped trench at a corner of
// the arena, steers it from a pad or by an AI that runs to where the pearls are heading, smacks
// back the pearls close by, and gives the scripts functions to control it. The file name and the
// names in it are made up.
// NON-MATCHING: 7 functions
#include "game/minigames/bonus/motherofpearl/unk_80243F34.h"
#include "game/minigames/bonus/motherofpearl/unk_80244088.h"
#include "game/minigames/bonus/motherofpearl/unk_8024E434.h"
#include "game/rendering/unk_8010BC20.h"
#include "engine/system/unk_80020014.h"
#include "engine/input/unk_80029550.h"
#include "engine/animation/unk_8001BE4C.h"
#include "engine/objects/parts/unk_80032EE0.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/camera/unk_8004FA34.h"
#include "gmCallScript.h"
#include "gmMachine.h"
#include "gmThread.h"
#include "game/minigames/jellyfishfields/jellyfishswish/unk_8024A39C.h"
#include "game/unk_ids.h"
#include "gmVector3Lib.h"

inline Struct_80007C74::Struct_80007C74() {}

const char* lbl_804E5FD0 = "Clamu";

// The Clamu's part, found by name
inline Struct_8024E434* fn_findClamu(Struct_80021F3C* o) {
    // NON-MATCHING: first draft
    return static_cast<Struct_8024E434*>(o->unk50->fn_8005E4E0(lbl_804E5FD0)->unk34);
}

// How far through its animation a blend is (0 without one)
inline float fn_phase(Struct_8001E37C* blend) {
    // NON-MATCHING: first draft
    return blend != 0 ? blend->fn_phase() : 0.0f;
}

// Whether a button went down or up this frame
inline bool fn_pressed(Struct_80029550* pad, int i) {
    // NON-MATCHING: first draft
    int b = pad->unkC != 0 ? pad->unkC[(unsigned char)i] : (unsigned char)i;
    return (pad->unk18 & (1 << b)) != 0 && (pad->unk14 & (1 << b)) == 0;
}
inline bool fn_released(Struct_80029550* pad, int i) {
    // NON-MATCHING: first draft
    int b = pad->unkC != 0 ? pad->unkC[(unsigned char)i] : (unsigned char)i;
    return (pad->unk18 & (1 << b)) == 0 && (pad->unk14 & (1 << b)) != 0;
}

// 0x80244088
Struct_80244088::Struct_80244088()
    : unk39C(0.0f), unk3A0(0.0f), unk3A4(0.0f), unk3A8(0.0f), unk3AC(0.0f), unk3B0(0.0f),
      unk3B4(0.0f), unk3B8(0.0f, 0.0f), unk3C0(0.0f, 0.0f), unk3C8(false),
      unk3C9(false), unk3CC(0.0f), unk3D0(0.0f), unk3D4(0.0f), unk3D8(0.0f),
      unk3DC(0.0f, 0.0f, 0.0f), unk3E8(0.0f) {
    // NON-MATCHING: first draft
    unk3F0 = unk3F4 = unk3F8 = 0.0f;
    unk3C8 = false;
    unk3C9 = false;
    unk3FC = 0;
    unk400 = unk404 = unk408 = 0.0f;
    unk410 = true;
    unk411 = false;
    unk414 = 0.0f;
}

// Works out the trench's bounds from the quadrant the player starts in
// 0x80244198
void Struct_80244088::fn_80244198() {
    Struct_80031DC8_Matrix m = fn_object()->unk6C->unk10;
    Struct_80007C74 pos = m.unk30;
    if (pos.x > 0.0f) {
        unk3C9 = true;
        if (pos.z > 0.0f) {
            unk3B8 = Struct_802466C0_Vec2(unk3B4, unk3B0);
            unk3C0 = Struct_802466C0_Vec2(unk3B0, unk3B4);
            unk3C8 = false;
        } else {
            unk3B8 = Struct_802466C0_Vec2(unk3B0, -unk3B4);
            unk3C0 = Struct_802466C0_Vec2(unk3B4, -unk3B0);
            unk3C8 = true;
        }
    } else {
        unk3C9 = false;
        if (pos.z > 0.0f) {
            unk3B8 = Struct_802466C0_Vec2(-unk3B0, unk3B4);
            unk3C0 = Struct_802466C0_Vec2(-unk3B4, unk3B0);
            unk3C8 = false;
        } else {
            unk3B8 = Struct_802466C0_Vec2(-unk3B4, -unk3B0);
            unk3C0 = Struct_802466C0_Vec2(-unk3B0, -unk3B4);
            unk3C8 = true;
        }
    }
}

// 0x8024433C
Struct_80244088::~Struct_80244088() {
}

// Makes the player's part from its data
// 0x802443C0
Struct_80244088* fn_802443C0(Struct_80243F34* o, Struct_802443C0_Data* data) {
    Struct_80244088* p = static_cast<Struct_80244088*>(fn_800959F4(sizeof(Struct_80244088), 0));
    fn_80248614(p);
    p->fn_vt10(o);
    p->fn_800BEBE8(data, true);
    p->unk39C = data->unkC4;
    p->unk3A0 = data->unkC8;
    p->fn_8024750C(data->unkCC);
    p->unk3D4 = p->fn_800BF968(0, true, p->unk150);
    p->unk3AC = 4.0f * p->fn_800BF968(1, true, p->unk150) + 1.0f;
    p->unk408 = p->fn_800BF968(2, true, p->unk150);
    p->fn_80244724(0);
    fn_802485E4(lbl_804E6770);
    return p;
}

// 0x802444C0
void Struct_80244088::fn_vt0C() {
    this->~Struct_80244088();
    fn_80095A24(this);
}

// Takes the arena's and the trench's sizes from the Clamu
// 0x80244504
bool Struct_80244088::fn_vt14() {
    bool r = Struct_800BE874::fn_vt14();
    Struct_8024E434* clamu = fn_findClamu(fn_object());
    unk3A8 = clamu->unk1A0;
    unk3A4 = clamu->unk1D4;
    unk3D0 = clamu->unk1C0;
    unk3B0 = clamu->unk1E0;
    unk3B4 = clamu->unk1DC;
    unk3D8 = clamu->unk1E8;
    fn_80244710();
    return r;
}

// 0x8024458C
void Struct_80244088::fn_8024458C() {
    Struct_8024E434* clamu = fn_findClamu(fn_object());
    float r = clamu->unk1A4;
    Struct_80031DC8_Matrix m = fn_object()->unk6C->unk10;
    Struct_80007C74 pos = m.unk30;
    Struct_802466C0_Vec2 out;
    Struct_802466C0_Vec2 dir;
    Struct_802466C0_Vec2 origin;
    Struct_802466C0_Vec2 from;
    float dist;
    dir.x = pos.x;
    dir.y = pos.z;
    from.x = from.y = 0.0f;
    origin.x = origin.y = 0.0f;
    fn_802466C0(r, &origin, &dir, &from, &out, &dist);
    float height = unk3D0;
    if (unk148 >= 0) {
        Struct_80007C74 aim = Struct_80007C74(0.0f, height, 0.0f) - pos;
        fn_80051B94(&aim);
    }
}

// 0x80244710
void Struct_80244088::fn_80244710() {
    unk40C = 0.5f + unk3D4;
}

// Switches the movement between walking (0) and standing (1)
// 0x80244724
void Struct_80244088::fn_80244724(int state) {
    if (state != unk4D8) {
        switch (state) {
            case 0:
                if (fn_object()->unk28->fn_vt4C() == 3) {
                    Struct_80031DC8* mover = fn_object()->unk28;
                    mover->fn_vt64(8);
                    mover->fn_vt54(0);
                }
                break;
            case 1:
                if (fn_object()->unk28->fn_vt4C() == 3) {
                    Struct_80031DC8* mover = fn_object()->unk28;
                    mover->fn_vt64(0x400);
                    mover->fn_vt54(0);
                }
                break;
        }
        unk4D8 = state;
    }
}

// 0x8024483C
void Struct_80244088::fn_vt2C(float dt) {
    fn_8024458C();
    if (unk410) {
        Struct_80031DC8_Matrix m = fn_object()->fn_matrix();
        Struct_80007C74 pos = m.unk30;
        pos.y += unk3A0;
        m.unk30.x = pos.x;
        m.unk30.y = pos.y;
        m.unk30.z = pos.z;
        m.unkC &= ~0x20000;
        RwFrameTransform(fn_object()->unk6C, &m, 0);
        unk3A0 = pos.y;
        unk410 = false;
    }
    switch (unk4D8) {
        case 0:
            fn_80244A84(dt);
            break;
        case 1:
            fn_80247530(dt);
            break;
    }
    fn_vt70(dt);
}

// The animations' names and flags
// 0x802449C4
void Struct_80244088::fn_vt58() {
    unk418[0].unk14 = 2;
    unk418[0].unk28 = "Idle";
    unk418[1].unk14 = 8;
    unk418[1].unk28 = "Hit";
    unk418[1].unk1C = 20.0f;
    unk418[2].unk14 = 2;
    unk418[2].unk28 = "Step_L";
    unk418[3].unk14 = 2;
    unk418[3].unk28 = "Step_R";
}

// 0x80244A64
void Struct_80244088::fn_vt5C(Struct_8001C9D4* s, const char* event) {
    Struct_800BE874::fn_vt5C(s, event);
}

// Steps the player on: its AI if no pad steers it, else from the pad
// 0x80244A84
void Struct_80244088::fn_80244A84(float dt) {
    // NON-MATCHING: first draft
    unk414 += dt;
    Struct_80021F3C* o = fn_object();
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(o->unk28);
    Struct_8024E434* clamu = fn_findClamu(o);
    if (unk148 < 0 && !clamu->unk290) {
        fn_80245B60(dt);
        return;
    }
    Struct_8010BFDC* view = lbl_804E6A20->fn_get(unk14C);
    Struct_80023FF8* camera = view != 0 ? view->fn_8010C1A0() : 0;
    Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
    if (pad != 0) {
        float x = (float)pad->fn_80029FFC(0) / 127.0f;
        float y = (float)pad->fn_80029FFC(1) / 127.0f;
        if (!clamu->unk290 && camera != 0) {
            RwMatrix* ltm = RwFrameGetLTM(camera->unk6C);
            Struct_80007C74 move(0.0f, 0.0f, 0.0f);
            Struct_80007C74 at(ltm->unk20.x, 0.0f, ltm->unk20.z);
            Struct_80007C74 right(ltm->unk0.x, 0.0f, ltm->unk0.z);
            fn_80051B94(&at);
            move += at * -y;
            fn_80051B94(&right);
            move += right * -x;
            move *= unk144;
            float speed = unk68.unkD4 * fn_80051E04(move);
            if (speed < unk144 / 10.0f) {
                speed = 0.0f;
            }
            if (speed > 1e-6f) {
                Struct_80031DC8_Matrix m = o->unk6C->unk10;
                Struct_80007C74 pos = m.unk30;
                const Struct_80007C74& step = move * dt;
                Struct_80007C74 next = pos + step * unk39C;
                fn_80051B94(&next);
                next *= unk3A8;
                next.y = unk3A0;
                fn_80245810(&next);
                Struct_80007C74 zero;
                zero.x = zero.y = zero.z = 0.0f;
                mover->fn_vt8C(&zero);
                Struct_80007C74 d = next - pos;
                mover->fn_vt118(&d, 0);
                mover->fn_vt54(2);
                fn_80247550(&pos, &next);
                unk411 = true;
            } else {
                mover->fn_vt54(0);
                fn_8024790C();
                unk411 = false;
            }
        }
        for (int i = 4; i <= 7; i++) {
            if (fn_pressed(pad, i)) {
                Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
                if (script != 0 && gmCallScript::BeginObject("OnButtonPressed", &script->unk18,
                                                             script->fn_8004724C(), true)) {
                    gmCallScript::Thread()->m_user = (int)o;
                    gmCallScript::AddParamInt(i - 4);
                    gmCallScript::End();
                }
            }
            if (fn_released(pad, i)) {
                Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
                if (script != 0 && gmCallScript::BeginObject("OnButtonReleased", &script->unk18,
                                                             script->fn_8004724C(), true)) {
                    gmCallScript::Thread()->m_user = (int)o;
                    gmCallScript::AddParamInt(i - 4);
                    gmCallScript::End();
                }
            }
        }
    } else {
        mover->fn_vt54(0);
        fn_8024790C();
        unk411 = false;
    }
}

// Keeps p inside the trench's two arms
// 0x80245810
const Struct_80007C74* Struct_80244088::fn_80245810(Struct_80007C74* p) {
    if (unk3C8 == 1) {
        if (p->x < unk3B8.x - unk3E8) {
            p->x = unk3B8.x - unk3E8;
        }
    } else if (p->x > unk3B8.x + unk3E8) {
        p->x = unk3B8.x + unk3E8;
    }
    if (unk3C9 == 1) {
        if (p->z < unk3B8.y - unk3E8) {
            p->z = unk3B8.y - unk3E8;
        }
    } else if (p->z > unk3B8.y + unk3E8) {
        p->z = unk3B8.y + unk3E8;
    }
    if (unk3C8 == 1) {
        if (p->x > unk3C0.x + unk3E8) {
            p->x = unk3C0.x + unk3E8;
        }
    } else if (p->x < unk3C0.x - unk3E8) {
        p->x = unk3C0.x - unk3E8;
    }
    if (unk3C9 == 1) {
        if (p->z > unk3C0.y + unk3E8) {
            p->z = unk3C0.y + unk3E8;
        }
    } else if (p->z < unk3C0.y - unk3E8) {
        p->z = unk3C0.y - unk3E8;
    }
    return p;
}

// Whether p is in the trench
// 0x80245938
bool Struct_80244088::fn_80245938(const Struct_80007C74* p) {
    // NON-MATCHING: first draft
    bool inX = true;
    bool inZ = true;
    if (unk3C8 == 1) {
        if (p->x < unk3B8.x) {
            inX = false;
        }
    } else if (p->x > unk3B8.x) {
        inX = false;
    }
    if (unk3C9 == 1) {
        if (p->z < unk3B8.y) {
            inX = false;
        }
    } else if (p->z > unk3B8.y) {
        inX = false;
    }
    if (unk3C8 == 1) {
        if (p->x > unk3C0.x) {
            inZ = false;
        }
    } else if (p->x < unk3C0.x) {
        inZ = false;
    }
    if (unk3C9 == 1) {
        if (p->z > unk3C0.y) {
            inZ = false;
        }
    } else if (p->z < unk3C0.y) {
        inZ = false;
    }
    return (inX || inZ) != 0;
}

// Whether p is within the player's reach
// 0x80245A44
Struct_80245A44_Result Struct_80244088::fn_80245A44(const Struct_80007C74* p) {
    Struct_80031DC8_Matrix m = fn_object()->unk6C->unk10;
    Struct_80007C74 pos = m.unk30;
    Struct_80245A44_Result r;
    r.unk0 = fn_object()->unk58;
    if (p->x < pos.x + unk3CC && p->x > pos.x - unk3CC && p->z < pos.z + unk3CC &&
        p->z > pos.z - unk3CC) {
        r.unk4 = true;
    }
    return r;
}

// The AI: runs to the point where the nearest pearl heading for the trench will reach it
// 0x80245B60
void Struct_80244088::fn_80245B60(float dt) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = fn_object();
    Struct_800331EC* mover = static_cast<Struct_800331EC*>(o->unk28);
    Struct_80031DC8_Matrix m = o->unk6C->unk10;
    Struct_80007C74 pos = m.unk30;
    Struct_8024E434* clamu = fn_findClamu(o);
    Struct_80009A94<Struct_8024F2A8_Pearl*> pearls = clamu->fn_80248734();
    if ((int)pearls.unk4 > 0) {
        float bestDist = 1000.0f;
        bool found = false;
        Struct_8024F2A8_Pearl* best = 0;
        Struct_80026CAC bestHandle;
        Struct_80026CAC prevHandle;
        bool second = false;
        float bx = 0.0f;
        float bz = 0.0f;
        float px = 0.0f;
        float pz = 0.0f;
        for (int i = 0; i < (int)pearls.unk4; i++) {
            Struct_8024F2A8_Pearl* pearl = pearls[i];
            Struct_80031DC8_Matrix pm = fn_getObject(pearl->unk18)->unk6C->unk10;
            Struct_802466C0_Vec2 origin(0.0f, 0.0f);
            Struct_802466C0_Vec2 dir(pearl->unk0.x, pearl->unk0.z);
            Struct_802466C0_Vec2 at(pm.unk30.x, pm.unk30.z);
            Struct_802466C0_Vec2 out;
            float dist;
            fn_802466C0(unk3A8, &at, &dir, &origin, &out, &dist);
            Struct_80007C74 p(out.x, unk3A0, out.y);
            if (fn_80245938(&p) && dist < bestDist) {
                prevHandle = bestHandle;
                found = true;
                best = pearl;
                bestDist = dist;
                px = bx;
                pz = bz;
                bx = out.x;
                bz = out.y;
                bestHandle = pearl->unk18;
            }
        }
        if (bestHandle.unk0 != prevHandle.unk0) {
            if (sqrtf(bx * bx + bz * bz) != sqrtf(px * px + pz * pz) &&
                sqrtf(px * px + pz * pz) > 0.0f) {
                second = true;
            }
        }
        if (found) {
            if ((bestHandle.unk0 != unk3FC.unk0 || best->unk3C == 1) && unk414 > 2.0f) {
                if (fn_randRange(0.0f, 1.0f) > unk3D4) {
                    if (second) {
                        bx = px;
                        bz = pz;
                    }
                    unk414 = 0.0f;
                }
            }
            Struct_80007C74 next(bx, unk3A0, bz);
            const Struct_80007C74& step = (next - pos) * dt;
            next = pos + step * unk3AC;
            fn_80051B94(&next);
            next *= unk3A8;
            next.y = unk3A0;
            fn_80245810(&next);
            Struct_80007C74 zero;
            zero.x = zero.y = zero.z = 0.0f;
            mover->fn_vt8C(&zero);
            Struct_80007C74 d = next - pos;
            mover->fn_vt118(&d, 0);
            mover->fn_vt54(2);
            fn_80247550(&pos, &next);
            unk411 = true;
        } else {
            fn_8024790C();
            unk411 = false;
        }
    }
}

// 0x802466C0
void fn_802466C0(float r, const Struct_802466C0_Vec2* origin, Struct_802466C0_Vec2* dir,
                 const Struct_802466C0_Vec2* from, Struct_802466C0_Vec2* out, float* dist) {
    // NON-MATCHING: first draft
    dir->fn_normalize();
    Struct_802466C0_Vec2 way = *dir;
    float lenSq = way.fn_lengthSq();
    Struct_802466C0_Vec2 d = *from - *origin;
    float t = d.x * way.x + d.y * way.y;
    float h = sqrtf(t * t + (r * r - d.fn_lengthSq()));
    float s = t - h;
    Struct_802466C0_Vec2 a = way * h;
    Struct_802466C0_Vec2 b = *origin + way * s;
    *out = b + a * 2.0f;
    *dist = s * sqrtf(lenSq) + 2.0f * (h * sqrtf(lenSq));
}

// Hits back the pearls close to the player
// 0x80246B34
void Struct_80244088::fn_80246B34() {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = fn_object();
    Struct_80031DC8_Matrix m = o->unk6C->unk10;
    Struct_80007C74 pos = m.unk30;
    Struct_8024E434* clamu = fn_findClamu(o);
    bool hit = false;
    Struct_80009A94<Struct_8024F2A8_Pearl*> pearls = clamu->fn_80248734();
    if ((int)pearls.unk4 > 0) {
        for (int i = 0; i < (int)pearls.unk4; i++) {
            Struct_8024F2A8_Pearl* pearl = pearls[i];
            Struct_80021F3C* obj = fn_getObject(pearl->unk18);
            Struct_80031DC8_Matrix objMatrix = obj->unk6C->unk10;
            Struct_80007C74 objPos = objMatrix.unk30;
            float d1 = sqrtf((objPos - pos).fn_lengthSq());
            float d2 =
                0.3f + sqrtf((objPos - Struct_80007C74(0.0f, clamu->unk1C0, 0.0f)).fn_lengthSq());
            if (d1 < clamu->unk1F8 + (clamu->unk1A0 - clamu->unk1A4) && d2 < clamu->unk1A0) {
                fn_80245A44(&objPos);
                Struct_80007C74 center(0.0f, unk3D0, 0.0f);
                Struct_80007C74 v = center;
                v -= pos;
                Struct_80007C74 dir = fn_8024737C(&objPos);
                v.x += dir.x;
                v.z += dir.z;
                fn_80051B94(&v);
                v *= clamu->unk26C;
                v *= unk3D8;
                v.y = 0.0f;
                pearl->unkC.y = clamu->unk1C0;
                pearl->unk0 = v;
                pearl->unk3D = false;
                pearl->unk2C = false;
                pearl->unk3C = true;
                pearl->unk21 = true;
                pearl->unk24 = 0.0f;
                pearl->unk3E = true;
                pearl->unk28 = fn_object()->fn_80061590();
                if (obj != 0) {
                    if (!pearl->unk44) {
                        fn_80248364(Struct_8009A2A8("OnSuccessfulSmack"), obj);
                        pearl->unk44 = true;
                    }
                    hit = true;
                }
            }
        }
        unk68.fn_8001CE00(o->unk30);
        unk418[1].unkC = 1.0f;
        unk68.fn_8001CE54();
    }
    if (!hit) {
        fn_80248364(Struct_8009A2A8("OnUnsuccessfulSmack"), o);
    }
}

// The direction a pearl at p is hit: away from the player
// 0x8024737C
Struct_80007C74 Struct_80244088::fn_8024737C(Struct_80007C74* p) {
    Struct_80031DC8_Matrix m = fn_object()->unk6C->unk10;
    Struct_80007C74 pos = m.unk30;
    Struct_80007C74 d = *p - pos;
    d *= unk3A4;
    return d;
}

// 0x80247480
void Struct_80244088::fn_80247480(Struct_80021F3C* other) {
    unk68.fn_8001CE00(fn_object()->unk30);
    unk418[1].unkC = 1.0f;
    unk68.fn_8001CE54();
    fn_80248364(Struct_8009A2A8("OnBotPearlSmack"), other);
}

// 0x80247504
int Struct_80244088::fn_80247504() {
    return unk148;
}

// 0x8024750C
void Struct_80244088::fn_8024750C(float reach) {
    unk3CC = reach;
    fn_8024458C();
}

// 0x80247530
void Struct_80244088::fn_80247530(float dt) {
    fn_8024790C();
}

// Plays the step animation the move's direction calls for
// 0x80247550
void Struct_80244088::fn_80247550(const Struct_80007C74* from, Struct_80007C74* to) {
    // NON-MATCHING: first draft
    Struct_8001DA18* e = fn_object()->unk30;
    float move = to->x - from->x;
    if (0.0f != move) {
        Struct_802466C0_Vec2 p(to->x, to->z);
        if ((p - unk3B8).fn_length() > 0.5f && (p - unk3C0).fn_length() > 0.5f) {
            bool right = move > 0.0f ? true : false;
            bool stepR = false;
            bool stepL = false;
            if (unk3C8 == 1) {
                if (right == 1) {
                    stepR = true;
                }
                if (right == 0) {
                    stepL = true;
                }
            }
            if (unk3C8 == 0) {
                if (right == 0) {
                    stepR = true;
                }
                if (right == 1) {
                    stepL = true;
                }
            }
            if (stepR) {
                if (unk418[1].unk4 != 0) {
                    if (fn_phase(unk418[1].unk4) > 0.97f) {
                        unk68.fn_8001CE00(e);
                        unk418[2].unkC = 1.0f;
                        unk68.fn_8001CE54();
                    }
                } else {
                    unk68.fn_8001CE00(e);
                    unk418[2].unkC = 1.0f;
                    unk68.fn_8001CE54();
                }
            } else if (stepL) {
                if (unk418[1].unk4 != 0) {
                    if (fn_phase(unk418[1].unk4) > 0.97f) {
                        unk68.fn_8001CE00(e);
                        unk418[3].unkC = 1.0f;
                        unk68.fn_8001CE54();
                    }
                } else {
                    unk68.fn_8001CE00(e);
                    unk418[3].unkC = 1.0f;
                    unk68.fn_8001CE54();
                }
            }
        } else {
            fn_8024790C();
        }
    } else {
        fn_8024790C();
    }
}

// Plays the idle animation once a smack is over
// 0x8024790C
void Struct_80244088::fn_8024790C() {
    Struct_8001DA18* e = fn_object()->unk30;
    if (unk418[1].unk4 != 0) {
        if (fn_phase(unk418[1].unk4) > 0.97f) {
            unk68.fn_8001CE00(e);
            unk418[0].unkC = 1.0f;
            unk68.fn_8001CE54();
        }
    } else {
        unk68.fn_8001CE00(e);
        unk418[0].unkC = 1.0f;
        unk68.fn_8001CE54();
    }
}

// The player's part of an object of type 0x7E (0 if it isn't one)
inline Struct_80244088* fn_player(Struct_80021F3C* o) {
    // NON-MATCHING: first draft
    if (o == 0) {
        return 0;
    }
    if (o->fn_vt44() != 0x7Eu) {
        return 0;
    }
    return static_cast<Struct_80244088*>(o->unk34);
}

// MOP_Player_SetScriptedState(standing)
// 0x802479A4
int fn_802479A4(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    GM_CHECK_INT_PARAM(standing, 0);
    Struct_80244088* part = fn_player(static_cast<Struct_80021F3C*>(a_thread->ThisUser_NoChecks()));
    if (part == 0) {
        return GM_EXCEPTION;
    }
    if (standing) {
        part->fn_80244724(1);
    } else {
        part->fn_80244724(0);
    }
    return GM_OK;
}

// ...GetPadIndex()
// 0x80247B50
int fn_80247B50(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_80244088* part = fn_player(static_cast<Struct_80021F3C*>(a_thread->ThisUser_NoChecks()));
    if (part == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(part->unk148);
    return GM_OK;
}

// SmackPearl()
// 0x80247C30
int fn_80247C30(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_80244088* part = fn_player(static_cast<Struct_80021F3C*>(a_thread->ThisUser_NoChecks()));
    if (part == 0) {
        return GM_EXCEPTION;
    }
    part->fn_80246B34();
    return GM_OK;
}

// SetCollisionRectangleLength(length)
// 0x80247CD4
int fn_80247CD4(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    Struct_80244088* part = fn_player(static_cast<Struct_80021F3C*>(a_thread->ThisUser_NoChecks()));
    if (part == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_FLOAT_PARAM(length, 0);
    part->fn_8024750C(length);
    return GM_OK;
}

// GetCollisionRectangleLength()
// 0x80247DE4
int fn_80247DE4(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_80244088* part = fn_player(static_cast<Struct_80021F3C*>(a_thread->ThisUser_NoChecks()));
    if (part == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushFloat(part->unk3CC);
    return GM_OK;
}

// ResolveTrenchRestrictions()
// 0x80247EC4
int fn_80247EC4(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_80244088* part = fn_player(static_cast<Struct_80021F3C*>(a_thread->ThisUser_NoChecks()));
    if (part == 0) {
        return GM_EXCEPTION;
    }
    part->fn_80244198();
    return GM_OK;
}

// GetMovementState()
// 0x80247F68
int fn_80247F68(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_80244088* part = fn_player(static_cast<Struct_80021F3C*>(a_thread->ThisUser_NoChecks()));
    if (part == 0) {
        return GM_EXCEPTION;
    }
    if (part->unk411) {
        a_thread->PushInt(1);
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// SetStartposLoc(position)
// 0x80248088
int fn_80248088(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_USER_PARAM(Struct_80007C74*, GM_VECTOR3, pos, 0);
    Struct_80244088* part = fn_player(static_cast<Struct_80021F3C*>(a_thread->ThisUser_NoChecks()));
    if (part == 0) {
        return GM_EXCEPTION;
    }
    part->unk3DC = *pos;
    return GM_OK;
}

// SetTrenchEdgeOffset(offset)
// 0x80248170
int fn_80248170(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    Struct_80244088* part = fn_player(static_cast<Struct_80021F3C*>(a_thread->ThisUser_NoChecks()));
    if (part == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_FLOAT_PARAM(offset, 0);
    part->unk3E8 = -offset;
    return GM_OK;
}

// GetTrenchEdgeOffset() (the Clamu player's)
// 0x80248284
int fn_80248284(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_80244088* part = fn_player(static_cast<Struct_80021F3C*>(a_thread->ThisUser_NoChecks()));
    if (part == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushFloat(part->unk3E8);
    return GM_OK;
}

// Calls the player object's script function, with other's script object
// 0x80248364
void Struct_80244088::fn_80248364(const Struct_8009A2A8& name, Struct_80021F3C* other) {
    Struct_8004729C* script = static_cast<Struct_8004729C*>(fn_object()->unk24);
    if (script != 0 && gmCallScript::BeginObject(name.unk0, &script->unk18,
                                                 script->fn_8004724C(), true)) {
        if (other != 0) {
            gmCallScript::AddParamUser(
                static_cast<Struct_8004729C*>(other->fn_80022D64())->fn_8004724C());
        }
        gmCallScript::Thread()->m_user = (int)fn_object();
        gmCallScript::End();
    }
}

// Registers the Clamu player's script functions
// 0x802485E4
void fn_802485E4(gmMachine* a_machine) {
    extern gmFunctionEntry lbl_803A0328[];
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_803A0328, 10);
}

// 0x80248614
Struct_80244088* fn_80248614(Struct_80244088* p) {
    return new (p) Struct_80244088;
}

// The pearls, copied
// 0x80248734
Struct_80009A94<Struct_8024F2A8_Pearl*> Struct_8024E434::fn_80248734() {
    return unk218;
}

// The Clamu player's animations
// 0x802487B8
Struct_8001C9D4* Struct_80244088::fn_vt54(int* count) {
    *count = 4;
    return unk418;
}

// Whether the pad steers it
// 0x802487C8
bool Struct_80244088::fn_vt48() {
    return unk4D8 == 0 && unk148 >= 0 && !fn_vt44();
}

gmFunctionEntry lbl_803A0328[] = {
    { "MOP_Player_SetScriptedState", fn_802479A4 },
    { "MOP_Player_GetPadIndex", fn_80247B50 },
    { "MOP_Player_SmackPearl", fn_80247C30 },
    { "MOP_Player_SetCollisionRectangleLength", fn_80247CD4 },
    { "MOP_Player_GetCollisionRectangleLength", fn_80247DE4 },
    { "MOP_Player_ResolveTrenchRestrictions", fn_80247EC4 },
    { "MOP_Player_GetMovementState", fn_80247F68 },
    { "MOP_Player_SetStartposLoc", fn_80248088 },
    { "MOP_Player_SetTrenchEdgeOffset", fn_80248170 },
    { "MOP_Player_GetTrenchEdgeOffset", fn_80248284 },
};
