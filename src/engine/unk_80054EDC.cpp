// The file name is made up (the original's isn't known).
// The cut scenes: a cut scene object's player, which streams the scene's file in shot by shot (each
// shot has a camera track, the actors' animations and paths, and timed events), makes the scene's
// set, actors, lights and effects, moves the camera and the actors, runs the events (showing and
// hiding objects and actors, linking objects to actors' bones, effects, fades, lights, fog and
// script calls), and tells the object's script when it begins and ends. Then the scripts'
// functions for playing a cut scene and asking how it ended. The names are made up.
// NON-MATCHING: most functions are 92-100%; the registers, the order of the struct copies and a
// few inlines are off in the rest. fn_vt2C is 98.9% (only register numbers in its file-header
// parsing differ); fn_8005ACB0 (the aligned matrix of the camera attach) and fn_80054F74 (the
// links loop) are the largest left; fn_8005C370 inlines fn_80057948 where the target calls it.
#include "engine/unk_80054C8C.h"
#include "engine/unk_80047788.h"
#include "engine/unk_80027490.h"
#include "engine/unk_80020014.h"
#include "engine/unk_800446B4.h"
#include "engine/unk_80063AFC.h"
#include "engine/unk_80062F18.h"
#include "engine/unk_80026928.h"
#include "engine/unk_8004C728.h"
#include "engine/unk_8006E550.h"
#include "engine/unk_8006D004.h"
#include "engine/unk_8002A6E8.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// The vectors here are left unset when made
inline Struct_80007C74::Struct_80007C74() {}


// RenderWare (only the parts used)
extern "C" {
RpClump* RpClumpForAllAtomics(RpClump* clump, RpAtomic* (*callback)(RpAtomic* a, void* data),
                              void* data);
bool RpClumpDestroy(RpClump* clump);
RwMatrix* RwMatrixTransform(RwMatrix* m, const RwMatrix* t, int combine);
RwFrame* RwFrameUpdateObjects(RwFrame* frame);
void fn_8032901C(RpAtomic* a);
void fn_803292AC(RpAtomic* a, float t);
void fn_80351788(RpClump* clump);
RpClump* fn_80351C54(void* data);
void fn_8037D44C(RtAnimInterpolator* interp, float time);
void fn_8037D860(RtAnimInterpolator* interp, float time);
RtAnimInterpInfo* fn_8037C88C(int type);
void fn_8032C154(RpHAnimHierarchy* h);
void fn_8032CA64(RpHAnimHierarchy* h);
int fn_8032C250(RpHAnimHierarchy* h, int id);
}

// The atomics' plugin data: flags, and the actor an atomic belongs to
extern int lbl_804E6940;
extern int lbl_804E6944;

// The world the cut scene is in, and the script machine
extern Struct_8005DF84* lbl_804E67C8;
extern gmMachine* lbl_804E6770;
// The cut scene playing (its object), whether one is, and whether the game's paused for one
extern Struct_80021F3C* lbl_804E6798;
extern bool lbl_804E6778;
extern bool lbl_804E6779;
extern bool lbl_804E6751;
// The screens (the game's own first)
extern Struct_8010D524* lbl_804E6A20;

// What draws the world for a camera (only the parts used): a flag the cut scenes set while they
// play
class Struct_8005583C_View : public Struct_8010BFDC {
public:
    int unk18;
    int unk1C;
    int unk20;
    unsigned char : 4;
    unsigned char unk24_08 : 1;
};

// A light object (only the parts used): its light's number
class Struct_8005583C_Light : public Struct_80021F3C {
public:
    int unk70;
    int unk74;
    unsigned char unk78;
};

// The camera object (only the parts used): its near and far clip planes, and its view
class Struct_8005583C_Camera : public Struct_80021F3C {
public:
    int unk70[(0x80 - 0x70) / 4];
    float unk80;
    float unk84;
    int unk88[(0xA0 - 0x88) / 4];
    void* unkA0;
};

// Others used
bool fn_800A1AB0(const char* font);
extern "C" void fn_800A3BB8(const unsigned short* text, const Struct_80007C74* pos, int x);
void* fn_80067D58(int* size, bool x);
void fn_80067E7C();
void* fn_8005D11C(void* data, const char* name);
extern "C" void fn_80176220(Struct_80176014* g, RpClump* clump, int x);
extern "C" void* fn_800AE368(RpClump* clump, const char* name);
extern "C" int fn_800AE10C(void* bone);
extern "C" void fn_800AC244(RpClump* clump, const char* name, float frame);
extern "C" void fn_8010C9A0(float t);
extern "C" bool fn_8010CE40();
extern "C" void fn_8010CC1C(Struct_8010BFDC* view, float t, const RwRGBAReal* colour, int x);
extern "C" bool fn_8010D39C(Struct_8010BFDC* view, RwRGBAReal* colour);

// The limits the camera's blend between keys is kept to
#pragma explicit_zero_data on
float lbl_804E55A8 = 0.0f;
#pragma explicit_zero_data off
float lbl_804E55AC = 1.0f;

// The resources the next cut scene's sound uses instead of its own
static void* lbl_804E67C0;
static int lbl_804E67C4;

void fn_80054EDC(void* data, int size) {
    lbl_804E67C0 = data;
    lbl_804E67C4 = size;
}

void fn_80054EE8() {
    lbl_804E67C0 = 0;
    lbl_804E67C4 = 0;
}

// Marks an atomic as the set's
RpAtomic* fn_80054EF8(RpAtomic* a, void*) {
    *(unsigned short*)((char*)a + lbl_804E6940 + 0x10) |= 0x20;
    return a;
}

// Starts an atomic's UV animations over, and moves them on by *dt
RpAtomic* fn_80054F10(RpAtomic* a, void*) {
    fn_8032901C(a);
    return a;
}

RpAtomic* fn_80054F40(RpAtomic* a, void* dt) {
    fn_803292AC(a, *(float*)dt);
    return a;
}

// d set to the point s of the way from a to b
static inline void fn_lerp(Struct_80007C74& d, const Struct_80007C74& a, const Struct_80007C74& b, float s) {
    d.x = s * (b.x - a.x) + a.x;
    d.y = s * (b.y - a.y) + a.y;
    d.z = s * (b.z - a.z) + a.z;
}

bool Struct_80054F74::fn_80054F74(float dt, unsigned int flags) {
    // NON-MATCHING: branch layout; register allocation (integer and float), stack layout (2 fewer instructions than the original)
    if (unk4 != 0 && unk10 != 0 && unk10->unk1 && unkC != 0) {
        unk0 += dt;
        if (unk0 > unk10->unk4.unkC) {
            unk10->unk1 = false;
            return false;
        }
        if (flags & 2) {
            return true;
        }
        if (flags & 1) {
            fn_80055588(unk0, false, flags);
        } else {
            if (dt) {
                fn_8037D44C(unkC->unk20, dt);
            }
            if (unk10->unk1C != 0 && dt) {
                RpClumpForAllAtomics(unk4, fn_80054F40, &dt);
            }
        }
        unk5B = true;
        bool had = unk58;
        Struct_80007C74 cur;
        Struct_80007C74 old(unk48.center);
        unk58 = false;
        if (fn_8005566C(unk0, &unk30, &unk3C)) {
            unk58 = true;
            Struct_80007C74 half = (unk3C - unk30) * 0.5f;
            cur = unk30 + half;
            unk48.center.x = cur.x;
            unk48.center.y = cur.y;
            unk48.center.z = cur.z;
            unk48.radius = sqrtf(half.fn_lengthSq());
        }
        if (unk60 != 0 && had) {
            unk60 = lbl_804E67C8->unk58->fn_8001EEA8(unk60, old, cur);
        }
        if (unk64 != 0) {
            unk64(this, 1);
        }
        if (unk28.unk0 != 0) {
            fn_8032CA64(unkC);
            unk5B = false;
        }
        Struct_80059E14_Link* link = unk28.unk0;
        while (link != 0) {
            Struct_80021F3C* o = fn_getObject(link->unk0);
            if (o != 0) {
              if (o->unk2C == 0) {
                RwMatrix bone = *(RwMatrix*)&fn_8032C22C(unkC)[link->unk4];
                RwMatrix m = *RwFrameGetLTM(unk4->unk4);
                RwMatrixTransform(&m, &bone, 1);
                if (o->unk5C != 0) {
                    Struct_80007C74 from(o->unk6C->unk10.unk30);
                    Struct_80007C74 to(m.unk30);
                    Struct_8006E550* was = o->unk60[0];
                    Struct_8006E550* room = lbl_804E67C8->unk58->fn_8001EEA8(was, from, to);
                    if (room != was) {
                        o->fn_80023250(&room, 1);
                    }
                }
                RwMatrixTransform(&o->unk6C->unk10, &m, 0);
                RwFrameUpdateObjects(o->unk6C);
              }
              link = link->unk10;
            } else {
                Struct_80059E14_Link* dead = link;
                if (link != 0) {
                    link = link->unk10;
                }
                fn_unlink(dead);
            }
        }
        return true;
    }
    return false;
}

// Sets an atomic's bounding sphere to its actor's
RpAtomic* fn_8005553C(RpAtomic* a, void* data) {
    Struct_80054F74* actor = (Struct_80054F74*)data;
    RwSphere* sphere = (RwSphere*)((char*)a + 0x2C);
    if (actor->unk58) {
        *sphere = actor->unk48;
        return a;
    }
    sphere->center.x = 0.0f;
    sphere->center.y = 0.0f;
    sphere->center.z = 0.0f;
    sphere->radius = 2000.0f;
    return a;
}

bool Struct_80054F74::fn_80055588(float t, bool step, unsigned int flags) {
    if (unk10 != 0 && unk10->unk1 && unkC != 0) {
        unk0 = t;
        if (!(flags & 2)) {
            fn_8037D860(unkC->unk20, t);
            if (unk10->unk1C != 0) {
                RpClumpForAllAtomics(unk4, fn_80054F10, unk10->unk1C);
                RpClumpForAllAtomics(unk4, fn_80054F40, &t);
            }
        }
        if (step) {
            return fn_80054F74(0.0f, flags);
        }
        return true;
    }
    return false;
}

bool Struct_80054F74::fn_8005566C(float t, Struct_80007C74* pos, Struct_80007C74* at) {
    // NON-MATCHING: integer arithmetic; register allocation (integer and float) (1 fewer instruction than the original)
    Struct_800588BC_Anim* anim = unk10;
    if (anim != 0) {
        Struct_8005566C_Key* keys = anim->unk24;
        if (keys != 0) {
            int lo = 0;
            int hi = anim->unk20 - 1;
            if (t < keys[0].unk0) {
                *pos = keys[0].unk4;
                *at = anim->unk24[0].unk10;
                return true;
            }
            Struct_8005566C_Key* last = &keys[hi];
            if (t > last->unk0) {
                *pos = last->unk4;
                *at = anim->unk24[hi].unk10;
                return true;
            }
            while (hi >= lo) {
                int mid = (lo + hi) >> 1;
                Struct_8005566C_Key* k = &keys[mid];
                float t0 = k->unk0;
                if (t0 <= t && t <= k[1].unk0) {
                    float s = (t - t0) / (k[1].unk0 - t0);
                    fn_lerp(*pos, k->unk4, anim->fn_key(mid + 1)->unk4, s);
                    fn_lerp(*at, unk10->fn_key(mid)->unk10, unk10->fn_key(mid + 1)->unk10, s);
                    return true;
                }
                if (t < t0) {
                    hi = mid - 1;
                } else {
                    lo = mid + 1;
                }
            }
        }
    }
    return false;
}

Struct_8005583C::Struct_8005583C(Struct_80026928* o) : Struct_8002CE84(o, 0x10, 0) {
    // NON-MATCHING: loads and stores, integer arithmetic; register allocation (5 fewer instructions than the original)
    unk144 = 0;
    unk100 = 0;
    unk58 = 0;
    unk48 = 0;
    unk4C = 0;
    unk190 = 0;
    unk99 = false;
    unk50 = 0;
    unk54 = 0;
    unk194 = false;
    unk19C_argb[0] = 0;
    unk19C_argb[1] = 0;
    unk19C_argb[2] = 0;
    unk19C_argb[3] = 0xFF;
    unk198 = 1.0f;
    fn_80055B5C();
    fn_8005C630();
}

Struct_8005583C::~Struct_8005583C() {
    fn_80055B5C();
}

bool Struct_8005583C::fn_80055B5C() {
    // NON-MATCHING: register moves, comparisons, integer arithmetic, branch layout; register allocation (2 more instructions than the original)
    if (unk5C == 9) {
        Struct_80176014* g = fn_80176014();
        if (g->unkD14 == 0 && g->unkD04.unk4 > 1) {
            g->unkD04.unk4--;
        }
    }
    if (unk58 == 1 || unk58 == 2) {
        int status = 1;
        while (status == 1) {
            int x;
            status = unk28.fn_vt24(unk44, &x);
        }
    }
    unk28.fn_80099B60();
    if (unk50 != 0) {
        fn_80067E7C();
        unk50 = 0;
        unk54 = 0;
    }
    unk48 = 0;
    if (unk4C != 0) {
        delete[] unk4C;
        unk4C = 0;
    }
    unk58 = 0;
    unk5C = 0;
    unk68 = 0.0f;
    unk6C = 0.0f;
    unk70 = 0.0f;
    unk74 = 0.0f;
    unk78 = 1.0f;
    unk7C = 0.0f;
    unk80 = 0;
    unk84 = 0;
    unk88 = 0;
    unk8C = 0;
    unk98 = true;
    unk60 = false;
    unk64 = 2;
    unk148 = false;
    unk194 = false;
    if (lbl_804E6798 == Struct_80023F8C::unk4) {
        lbl_804E6798 = 0;
        Struct_80023F8C::unk4->unk50->fn_vt5C();
        {
            Struct_80021F3C* o = Struct_80023F8C::unk4;
            Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
            if (script != 0) {
                if (gmCallScript::BeginObject("OnEvent", &script->unk18, script->fn_8004724C(), true)) {
                    gmCallScript::Thread()->m_user = (int)o;
                    gmCallScript::AddParamString("End");
                    gmCallScript::End();
                }
            }
        }
        fn_80059764();
        gmMachine* machine = lbl_804E6770;
        if (machine != 0 && Struct_80023F8C::unk4 != 0 && Struct_80023F8C::unk4->unk24 != 0) {
            gmVariable v;
            v.SetUser(static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24)->fn_8004724C());
            machine->Signal(v, 0, 0);
        }
        fn_800592A8(8);
        Struct_8005583C_View* view = static_cast<Struct_8005583C_View*>(lbl_804E6A20->fn_first());
        if (view != 0) {
            view->unk24_08 = false;
        }
    }
    unk9C = 0;
    unkA0 = 0;
    unkD0.fn_clear();
    unkE0.fn_clear();
    for (unsigned int i = 0; i < unkF0.unk4; i++) {
        Struct_80054F74* actor = unkF0.unk0[i];
        if (actor != 0) {
            if (actor->unk4 != 0) {
                RpClumpDestroy(actor->unk4);
            }
            if (actor->unk64 != 0) {
                actor->unk64(actor, 0);
            }
            delete actor;
            unkF0.unk0[i] = 0;
        }
    }
    unkF0.fn_clear();
    unk104.fn_8009A2FC();
    if (unk100 != 0) {
        RpClumpDestroy(unk100);
    }
    unk100 = 0;
    unk108 = 0;
    unk10C = 0;
    unk110.fn_clear();
    Struct_800582B4_Shot* head = (Struct_800582B4_Shot*)&unk120;
    for (Struct_800582B4_Shot* s = unk120; s != head;) {
        Struct_800582B4_Shot* next = s->unk0;
        delete s;
        s = next;
    }
    unk120 = head;
    unk124 = head;
    unk128.fn_clear();
    for (unsigned int i = 0; i < unk180.unk4; i++) {
        unk180.unk0[i]->fn_8006454C();
        delete unk180.unk0[i];
    }
    unk180.fn_clear();
    for (unsigned int i = 0; i < unk170.unk4; i++) {
        delete unk170.unk0[i];
    }
    unk170.fn_clear();
    if (unk144 != 0) {
        unk144->unk54 = 0;
        unk144->unk58 = 0;
        unk144->fn_80047AB4(0.0f, false);
        unk144 = 0;
    }
    for (unsigned int i = 0; i < unk160.unk4; i++) {
        Struct_80021F3C* fx = fn_getObject(unk160.unk0[i]);
        if (fx != 0) {
            fx->fn_vt20();
        }
    }
    unk160.fn_clear();
    for (unsigned int i = 0; i < unk150.unk4; i++) {
        Struct_80021F3C* light = fn_getObject(unk150.unk0[i]);
        if (light != 0) {
            light->fn_vt20();
        }
    }
    unk150.fn_clear();
    unk130.fn_clear();
    unk190 = 0;
    if (unk99) {
        fn_8002084C("sbloading.fon");
        unk99 = false;
    }
    lbl_804E6778 = false;
    lbl_804E6779 = false;
    lbl_804E6751 = false;
    return true;
}

bool Struct_8005583C::fn_80056414(unsigned int flags, const char* names) {
    // NON-MATCHING: register moves, loads and stores, integer arithmetic; register allocation, stack layout (1 fewer instruction than the original)
    if (lbl_804E6798 == 0 && Struct_80023F8C::unk4->unk50->fn_vt54()) {
        fn_800679DC(0);
        lbl_804E6798 = Struct_80023F8C::unk4;
        unk5C = 1;
        unk9C = flags;
        unkA0 = 0;
        Struct_8004C728 parts;
        {
            Struct_8009A2A8 s(names);
            s.fn_8009A374(&parts, ',', true);
        }
        for (unsigned int i = 0; i < parts.unk4; i++) {
            Struct_80056414_Pair* pair = unk130.fn_add();
            Struct_8009A2A8& part = parts.unk0[i];
            int eq = part.fn_8009B318('=');
            pair->unk0 = part.fn_8009AC64(eq);
            pair->unk4 = part.fn_8009ADB4(eq + 1);
        }
        if (!fn_800A1AB0("sbloading.fon")) {
            unk99 = true;
            fn_80020510("sbloading.fon");
        }
        return true;
    }
    return false;
}

Struct_80054F74::Struct_80054F74(Struct_8005583C* player) {
    unk24 = player;
    unk28.unk4 = 0;
    unk28.unk0 = 0;
    unk4 = 0;
    unkC = 0;
    unk8 = 0;
    unk10 = 0;
    unk0 = 0.0f;
    unk5A = false;
    unk59 = false;
    unk58 = false;
    unk5B = true;
    Struct_8006E550* room = 0;
    if (unk24->Struct_80023F8C::unk4->unk5C != 0) {
        room = unk24->Struct_80023F8C::unk4->unk60[0];
    }
    unk60 = room;
    unk68 = 0;
    unk64 = 0;
    unk5C = 0.0f;
    unk20 = 0;
}

// A chunk's entry in the scene's file: where it is, how big, and the two sizes it's loaded with
struct Struct_8005660C_Chunk {
    int unk0;
    unsigned int unk4;
    unsigned int unk8;
    unsigned int unkC;
};

// The scene file's header
struct Struct_8005660C_Header {
    unsigned int unk0;
    unsigned int unk4;
    // How many actors, cameras and chunks there are, how long a shot takes at most, and where the
    // set's and the sound's names are
    unsigned int unk8;
    unsigned int unkC;
    unsigned int unk10;
    float unk14;
    unsigned int unk18;
    // The chunks, then the cameras, the sounds, the lights, the actors and the names
    Struct_8005660C_Chunk unk1C[1];
};

// The actors' entries in the scene's file
struct Struct_8005660C_Actor {
    unsigned int unk0;
    unsigned int unk4;
    float unk8;
    unsigned int unkC;
};

void Struct_8005583C::fn_vt2C(float dt) {
    // NON-MATCHING: register allocation (integer and float), stack layout, offsets or constants
    int state = unk5C;
    if (state == 1) {
        if (Struct_80023F8C::unk4->Struct_8006440C::unk10) {
            if (unk28.fn_800999C8(static_cast<Struct_80026928*>(Struct_80023F8C::unk4)->unk78, 2)) {
                unk4C = new unsigned char[0x40];
                unk48 = (unsigned int*)(((unsigned int)unk4C + 0x1F) & ~0x1F);
                unk44 = unk28.fn_vt20(unk48, 0, 0x20);
                if (unk44 != 0) {
                    unk5C = 2;
                    return;
                }
            }
            fn_80055B5C();
        }
    } else if (state == 2) {
        int x;
        int status = unk28.fn_vt24(unk44, &x);
        if (status != 1) {
            if ((status == 2 || status == 3) && unk48[0] == 'CSR7') {
                unsigned int size = (unk48[1] + 0x1F) & ~0x1F;
                delete[] unk4C;
                unk4C = new unsigned char[size + 0x20];
                unk48 = (unsigned int*)(((unsigned int)unk4C + 0x1F) & ~0x1F);
                unk44 = unk28.fn_vt20(unk48, 0, size);
                unk5C = 3;
            } else {
                fn_80055B5C();
            }
        }
    } else if (state == 3) {
        int x;
        int status = unk28.fn_vt24(unk44, &x);
        if (status == 1) {
            return;
        }
        if (status == 2 || status == 3) {
            Struct_8005660C_Header* header = (Struct_8005660C_Header*)unk48;
            unk78 = header->unk14;
            unsigned int i;
            Struct_8005660C_Chunk* chunks = header->unk1C;
            Struct_8005660C_Chunk* chunk = chunks;
            for (i = 0; i < header->unk10; i++, chunk++) {
                Struct_80057C98_Chunk& c = unkD0.fn_add();
                c.unk0 = chunk->unk0;
                c.unk4 = (chunk->unk4 + 0x1F) & ~0x1F;
                c.unkC = (chunk->unk8 + 0x1F) & ~0x1F;
                c.unk10 = (chunk->unkC + 0x1F) & ~0x1F;
                c.unk8 = 0;
            }
            // (The chunks' order was checked here, in the debug build)
            for (i = 0; i < header->unk10 - 2; i++) {
            }
            unsigned long* cameras = (unsigned long*)&chunks[header->unk10];
            unsigned long* camera = cameras;
            for (i = 0; i < header->unkC; i++, camera++) {
                unkE0.fn_80009A94(*camera);
            }
            unsigned int* sounds = (unsigned int*)(cameras + header->unkC);
            unsigned int soundCount = sounds[0];
            unsigned int* soundNames = sounds + 2;
            unsigned int lightCount = soundNames[soundCount * 2];
            unsigned int* lights = soundNames + soundCount * 2 + 1;
            Struct_8005660C_Actor* actors = (Struct_8005660C_Actor*)(lights + lightCount);
            Struct_8005660C_Actor* actor = actors;
            char* names = (char*)(actors + header->unk8);
            for (i = 0; i < header->unk8; i++, actor++) {
                Struct_8009A2A8 name(names + actor->unk4);
                Struct_8009A2A8 which(names + actor->unkC);
                if (which.fn_length() == 0 || strcmp(fn_800581F8(name.unk0).unk0, which.unk0) == 0) {
                    unkF0.fn_80009A94(new Struct_80054F74(this));
                    unsigned int last = unkF0.unk4 - 1;
                    unkF0.unk0[last]->unk14 = names + actor->unk0;
                    unkF0.unk0[last]->unk18 = name;
                    unkF0.unk0[last]->unk5C = actor->unk8;
                    unkF0.unk0[last]->unk1C = which;
                }
            }
            unk110.fn_resize(unkF0.unk4);
            unk104 = names + header->unk18;
            if (soundCount == 1) {
                unk140 = names + sounds[3];
            } else if (soundCount > 1) {
                Struct_8009A2A8 key(names + sounds[1]);
                Struct_8009A2A8 swap;
                if (key.fn_length() != 0) {
                    swap = fn_800581F8(key.unk0);
                }
                for (unsigned int j = 0; j < soundCount; j++) {
                    Struct_8009A2A8 s(names + soundNames[j * 2]);
                    if (strcmp(s.unk0, swap.unk0) == 0) {
                        unk140 = names + soundNames[j * 2 + 1];
                        break;
                    }
                }
                if (unk140.fn_length() == 0) {
                    unk140 = names + sounds[3];
                }
            }
            Struct_8005DF84* world = Struct_80023F8C::unk4->unk50;
            if (world != 0) {
                for (unsigned int j = 0; j < lightCount && unk150.unk4 < 4; j++) {
                    Struct_80021F3C* light = world->fn_vt48(names + lights[j], 0, "zpw", false);
                    if (light != 0) {
                        if (!(light->unk54 & 0x20)) {
                            light->fn_vt20();
                        }
                        unk150.fn_80009A94(light->unk58);
                    }
                }
            }
            unk48 = 0;
            if (unk4C != 0) {
                delete[] unk4C;
                unk4C = 0;
            }
            {
                Struct_8004729C* script = static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24);
                if (script != 0) {
                    if (gmCallScript::BeginObject("OnEvent", &script->unk18, script->fn_8004724C(), true)) {
                        gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
                        gmCallScript::AddParamString("Begin");
                        gmCallScript::End();
                    }
                }
            }
            void* data;
            if (world != 0 && (data = world->unk14) != 0) {
                fn_80068914(true);
                for (unsigned int j = 0; j < unkF0.unk4; j++) {
                    void* pack = fn_8005D11C(data, unkF0.unk0[j]->unk14.unk0);
                    if (pack != 0) {
                        Struct_8006477C* r = new Struct_8006477C;
                        Struct_8006440C* t = new Struct_8006440C;
                        r->fn_80064964(pack);
                        t->fn_80064490(r);
                        t->fn_80064504();
                        unk170.fn_80009A94(r);
                        unk180.fn_80009A94(t);
                        unkF0.unk0[j]->unk20 = t;
                    }
                }
                fn_80068914(false);
                unk5C = 4;
                return;
            }
        }
        fn_80055B5C();
    } else if (state == 4) {
        unsigned int i;
        for (i = 0; i < unk170.unk4; i++) {
            unk170.unk0[i]->fn_80064AA8();
        }
        bool loaded = true;
        for (i = 0; i < unk180.unk4; i++) {
            if (!unk180.unk0[i]->unk10) {
                loaded = false;
            }
        }
        if (loaded) {
            for (unsigned int j = 0; j < unkF0.unk4; j++) {
                Struct_80054F74* actor = unkF0.unk0[j];
                void* data;
                if (actor->unk14.unk0 != 0 && actor->unk20 != 0 && (data = actor->unk20->fn_800646D0(actor->unk14.unk0)) != 0) {
                    actor->unk4 = fn_80351C54(data);
                    fn_80176220(fn_80176014(), actor->unk4, 0);
                    *(RwSphere**)((char*)actor->unk4 + lbl_804E6944) = &actor->unk48;
                    actor->unkC = fn_8002BE98(actor->unk4);
                    if (actor->unkC != 0) {
                        actor->unk8 = fn_8002BF78(actor->unk4);
                        if (actor->unk8 != 0) {
                            fn_8002BF04(actor->unk4, actor->unkC);
                        } else {
                            actor->unkC->unk0 |= 0x1000;
                        }
                    }
                }
            }
            fn_80057C00();
            unk5C = 5;
        }
    } else if (state == 5) {
        unk50 = fn_80067D58(&unk54, false);
        if (unk50 != 0) {
            if (lbl_804E67C0 != 0) {
                unk50 = lbl_804E67C0;
                unk54 = lbl_804E67C4;
            }
            unk5C = 6;
        }
    } else if (state == 6) {
        if (!fn_80057C98()) {
            fn_80055B5C();
        }
    } else if (state == 7) {
    } else if (state == 8) {
        if (lbl_804E6A20->fn_first() != 0) {
            if (fn_8010CE40()) {
                fn_80057980();
            }
        } else {
            fn_80057980();
        }
    } else if (state == 9) {
        if (!fn_80057C98()) {
            fn_80055B5C();
            return;
        }
        if (fn_loadedCount() != 0 && fn_shotCount() > 0 && !unk60) {
            float was = unk6C;
            unk6C = was + dt;
            if (unk98) {
                fn_800588BC(dt);
                fn_80059868(was, unk6C);
                if (unk144 != 0 && unk144->fn_isPlaying()) {
                    unk144->fn_80047BE8();
                }
                unk98 = false;
            } else {
                if (unk80 == unkE0.unk4 - 1) {
                    if (unk6C >= unk7C - 0.2f) {
                        fn_800592A8(4);
                    }
                    if (unk6C >= unk7C) {
                        fn_80059868(was, 3.4028235e38f);
                        fn_80055B5C();
                        return;
                    }
                }
                if (unk6C >= unk74) {
                    if (unk128.unk4 != 0) {
                        if (unk128.unk4 == unk128.unk0) {
                            fn_80095A24(unk128.unk4);
                            unk128.unk0 = 0;
                            unk128.unk4 = 0;
                        } else {
                            Struct_80057C98_Loaded* l = unk128.unk0;
                            unk128.unk0 = l->unk8;
                            unk128.unk0->unk4 = 0;
                            fn_80095A24(l);
                        }
                    }
                    if (fn_loadedCount() != 0) {
                        fn_800588BC(unk6C - unk74);
                        fn_80059868(was, unk6C);
                    } else {
                        if (unk144 != 0 && !unk144->fn_isPlaying()) {
                            unk144->fn_80047BA4();
                        }
                        unk98 = true;
                    }
                } else {
                    unsigned int flags;
                    fn_80058ED4(&flags);
                    Struct_800582B4_Shot* shot = unk120;
                    for (unsigned int i = 0; i < shot->unk20.unk4; i++) {
                        Struct_80054F74* actor = unkF0.unk0[shot->unk20.unk0[i].unk4];
                        if (actor != 0) {
                            actor->fn_80054F74(dt, flags);
                        }
                    }
                    fn_80059868(was, unk6C);
                }
            }
        }
        unk190 = 0;
        if (unk60 && unk64 != -1) {
            if (unk64 != 0) {
                unk64--;
            } else {
                // Shows the loading text in front of the camera
                Struct_80031DC8_Matrix m;
                m.unk3C = 0;
                fn_80057B60(&m);
                Struct_80007C74 at(m.unk20);
                Struct_80007C74 pos(m.unk30);
                pos += at * 0.2f;
                const unsigned short* text = 0;
                if (fn_8006E018("1000-230", &text, 0)) {
                    fn_800A1AB0("sbloading.fon");
                    fn_800A3BB8(text, &pos, 1);
                }
            }
        }
        if (lbl_804E67C8->fn_vt70(6, 0)) {
            fn_80057884(!unk60);
        }
        if (lbl_804E67C8->fn_vt70(0, 0)) {
            fn_80055B5C();
            unk190 = 1;
        } else if (lbl_804E67C8->fn_vt70(3, 0)) {
            fn_80055B5C();
            unk190 = 2;
        }
    }
}

bool Struct_8005583C::fn_8005775C() {
    // NON-MATCHING: register allocation
    if (unk5C == 9 && fn_shotCount() > 0) {
        if (unk100 != 0) {
            fn_80351788(unk100);
        }
        Struct_800582B4_Shot* shot = unk120;
        for (unsigned int i = 0; i < shot->unk20.unk4; i++) {
            Struct_80054F74* actor = unkF0.unk0[shot->unk20.unk0[i].unk4];
            if (actor != 0 && actor->unk4 != 0 && actor->unk10 != 0 && actor->unk10->unk0 &&
                !actor->unk59 && actor->unkC != 0) {
                if (actor->unk10->unk1 && actor->unk5B) {
                    fn_8032CA64(actor->unkC);
                }
                RpClumpForAllAtomics(actor->unk4, fn_8005553C, actor);
                fn_80351788(actor->unk4);
            }
        }
    }
    return true;
}

void Struct_8005583C::fn_80057884(bool pause) {
    unk60 = pause;
    if (unk60 && unk144 != 0 && !unk144->fn_isPlaying()) {
        unk144->fn_80047BA4();
    }
    if (!unk60 && unk144 != 0 && unk144->fn_isPlaying()) {
        unk144->fn_80047BE8();
    }
    lbl_804E6751 = pause;
}

void Struct_8005583C::fn_80057948() {
    fn_800592A8(1);
    unk5C = 8;
}

void Struct_8005583C::fn_80057980() {
    // NON-MATCHING: register moves; register allocation (1 more instruction than the original)
    gmMachine* machine = lbl_804E6770;
    if (machine != 0 && Struct_80023F8C::unk4 != 0 && Struct_80023F8C::unk4->unk24 != 0) {
        gmVariable v;
        v.SetUser(static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24)->fn_8004724C());
        machine->Signal(v, 0, 0);
    }
    unk74 = 0.0f;
    unk6C = 0.0f;
    unk70 = 0.0f;
    unk98 = false;
    fn_800588BC(0.0f);
    fn_80058ED4(0);
    fn_80059500();
    fn_800592A8(2);
    Struct_8005583C_View* view = static_cast<Struct_8005583C_View*>(lbl_804E6A20->fn_first());
    if (view != 0) {
        view->unk24_08 = true;
    }
    unsigned int lights = -1;
    unsigned char* id = (unsigned char*)&lights;
    unsigned int n = unk150.unk4;
    for (unsigned int i = 0; i < n && i < 4; i++) {
        Struct_80021F3C* light = fn_getObject(unk150.unk0[i]);
        if (light != 0) {
            *id = static_cast<Struct_8005583C_Light*>(light)->unk78;
        }
        id++;
    }
    Struct_80176014* g = fn_80176014();
    if (g->unkD14 == 0) {
        g->unkD04.fn_80009A94(lights);
    }
    unk5C = 9;
    if (unk144 != 0) {
        unk144->fn_80047BE8();
    }
    lbl_804E6778 = true;
    lbl_804E6779 = true;
}

// Turns v round
static inline void fn_negate(RwV3d* v) {
    Struct_80007C74 n(-v->x, -v->y, -v->z);
    v->x = n.x;
    v->y = n.y;
    v->z = n.z;
}

void Struct_8005583C::fn_80057B60(RwMatrix* m) {
    fn_80093DFC(m, &unkBC);
    fn_negate(&m->unk20);
    fn_negate(&m->unk0);
    m->unk30.x = unkB0.x;
    m->unk30.y = unkB0.y;
    m->unk30.z = unkB0.z;
}

bool Struct_8005583C::fn_80057C00() {
    void* data;
    if (unk104.fn_length() != 0 && (data = Struct_80023F8C::unk4->fn_800646D0(unk104.unk0)) != 0) {
        unk100 = fn_80351C54(data);
        RpClump* set = unk100;
        if (set != 0) {
            fn_80176220(fn_80176014(), set, 0);
            RpClumpForAllAtomics(unk100, fn_80054EF8, 0);
            return true;
        }
    }
    return false;
}

// The cut scene's sound telling it it's ended (3) or been freed (0)
void fn_8005C370(Struct_800477D4* s, void* data, int x);

bool Struct_8005583C::fn_80057C98() {
    // NON-MATCHING: loads and stores, integer arithmetic; register allocation (1 more instruction than the original)
    bool done = false;
    switch (unk58) {
    case 0: {
        unsigned int i = unk84;
        if (i < unkD0.unk4) {
            if (fn_loadedCount() == 0) {
                fn_chunk(i)->unk8 = (unsigned char*)unk50;
            } else {
                unsigned int firstIndex = unk128.unk0->unk0;
                Struct_80057C98_Chunk* last = &unkD0.unk0[unk128.unk4->unk0];
                if (fn_chunk(firstIndex)->unk8 <= last->unk8) {
                    fn_chunk(i)->unk8 = last->unk8 + last->unk4;
                    Struct_80057C98_Chunk* c = &unkD0.unk0[unk84];
                    if (c->unk8 + c->unk4 > (unsigned char*)unk50 + unk54) {
                        c->unk8 = (unsigned char*)unk50;
                        c = &unkD0.unk0[unk84];
                        if (c->unk8 + c->unk4 > fn_chunk(firstIndex)->unk8) {
                            done = true;
                            break;
                        }
                    }
                } else {
                    fn_chunk(i)->unk8 = last->unk8 + last->unk4;
                    Struct_80057C98_Chunk* c = &unkD0.unk0[unk84];
                    if (c->unk8 + c->unk4 > fn_chunk(firstIndex)->unk8) {
                        done = true;
                        break;
                    }
                }
            }
            Struct_80057C98_Chunk* c = &unkD0.unk0[unk84];
            unk44 = unk28.fn_vt20(c->unk8, c->unk0, c->unkC);
            unk58 = 1;
        } else {
            done = true;
        }
        break;
    }
    case 1:
    case 2: {
        int x;
        int status = unk28.fn_vt24(unk44, &x);
        if (status == 1 || (status != 2 && status != 3)) {
            break;
        }
        if (unk58 == 1) {
            if (((unsigned int*)unkD0.unk0[unk84].unk8)[1] != 0) {
                float length = fn_800582B4(unk84);
                unk8C = unk84 + (unsigned int)ceilf(length / unk78) - 1;
                unk88++;
            }
            Struct_80057C98_Chunk* c = &unkD0.unk0[unk84];
            unk94 = c->unk8 + c->unkC;
            unk90 = 0;
            c = &unkD0.unk0[unk84];
            c->unk4 = c->unkC;
        } else {
            unk90++;
        }
        Struct_800582B4_Shot* shot = unk124;
        unsigned int offset = 0;
        unsigned int size = 0;
        unsigned int* table = 0;
        while (unk90 < shot->unk20.unk4) {
            Struct_800582B4_Track* t = &shot->unk20.unk0[unk90];
            if (t->unk8) {
                unsigned int* data = (unsigned int*)unkD0.unk0[unk84].unk8;
                if (data[1] != 0) {
                    table = (unsigned int*)((char*)data + data[1]);
                } else {
                    table = data + 2;
                }
                table += shot->unkC;
                offset = table[t->unk0];
                size = table[shot->unk1C + t->unk0];
                if (offset != 0) {
                    break;
                }
            }
            unk90++;
        }
        if (unk90 < shot->unk20.unk4) {
            if (size & 0x1F) {
                size = ((size >> 5) + 1) << 5;
            }
            unk44 = unk28.fn_vt20(unk94, offset + unkD0.unk0[unk84].unk0, size);
            table[shot->unk20.unk0[unk90].unk0] = unk94 - fn_chunk(unk84)->unk8;
            fn_chunk(unk84)->unk4 += size;
            unk94 += size;
            unk58 = 2;
            break;
        }
        Struct_80057C98_Loaded* l = (Struct_80057C98_Loaded*)fn_800959F4(sizeof(Struct_80057C98_Loaded), 0);
        l->unk0 = unk84;
        if (unk128.unk4 == 0) {
            unk128.unk4 = l;
            unk128.unk0 = l;
            l->unk8 = 0;
            l->unk4 = 0;
        } else {
            unk128.unk4->unk8 = l;
            l->unk4 = unk128.unk4;
            l->unk8 = 0;
            unk128.unk4 = l;
        }
        if (unk84 == unk8C && unk88 < unkE0.unk4) {
            unk84 = unkE0.unk0[unk88];
        } else {
            unk84++;
        }
        unk58 = 0;
        break;
    }
    }
    if (done && unk5C == 6) {
        Struct_8005DF84* world = Struct_80023F8C::unk4->unk50;
        world->fn_vt58(0);
        if (unk140.fn_length() != 0) {
            unk144 = Struct_80023F8C::unk4->unk50->unk64->fn_80048FD4(unk140, false, 0.0f);
        }
        if (unk144 != 0) {
            unk144->unk54 = fn_8005C370;
            unk144->unk58 = this;
            unk5C = 7;
            unk144->fn_80047BA4();
        } else {
            fn_80057948();
        }
    }
    return unk58 != 3;
}

const Struct_8009A2A8& Struct_8005583C::fn_800581F8(const char* name) {
    if (*name == '\0') {
        return Struct_8009A2A8::fn_empty();
    }
    for (unsigned int i = 0; i < unk130.unk4; i++) {
        if (strcmp(unk130.unk0[i].unk0.unk0, name) == 0 || unk130.unk0[i].unk0.fn_length() == 0) {
            return unk130.unk0[i].unk4;
        }
    }
    return Struct_8009A2A8::fn_empty();
}

// A shot's entries in the scene's file
struct Struct_800582B4_Data {
    int unk0;
    int unk4;
    unsigned int unk8;
    unsigned int unkC;
    unsigned int unk10;
    unsigned int unk14;
    unsigned int unk18;
    unsigned int unk1C;
    unsigned int unk20[1];
};

float Struct_8005583C::fn_800582B4(int i) {
    // NON-MATCHING: register moves, integer arithmetic, branch layout; register allocation (integer and float), stack layout (1 fewer instruction than the original)
    Struct_800582B4_Shot* shot = new Struct_800582B4_Shot;
    shot->unk4 = unk124;
    shot->unk0 = (Struct_800582B4_Shot*)&unk120;
    unk124->unk0 = shot;
    unk124 = shot;
    Struct_800582B4_Data* data = (Struct_800582B4_Data*)fn_chunk(i)->unk8;
    unsigned int* entries = data->unk20;
    char* names = (char*)data + data->unk1C;
    shot->unk1C = 0;
    shot->unk20.fn_resize(data->unk8);
    unsigned int j;
    for (j = 0; j < data->unk8; j++) {
        unsigned int* e = (unsigned int*)((char*)fn_chunk(i)->unk8 + entries[j]);
        const char* name = names + e[0];
        shot->unk20.unk0[j].unk0 = 0;
        shot->unk20.unk0[j].unk4 = 0;
        Struct_8009A2A8 which;
        if (e[1] == 1) {
            shot->unk20.unk0[j].unk0 = shot->unk1C;
        } else {
            which = fn_800581F8(name);
            for (unsigned int k = 0; k < e[1]; k++) {
                Struct_8009A2A8 s(names + e[2 + k]);
                if (s.fn_length() == 0 || strcmp(s.unk0, which.unk0) == 0) {
                    shot->unk20.unk0[j].unk0 = shot->unk1C + k;
                    break;
                }
            }
        }
        for (unsigned int k = 0; k < unkF0.unk4; k++) {
            if (strcmp(unkF0.unk0[k]->unk18.unk0, name) == 0 &&
                strcmp(unkF0.unk0[k]->unk1C.unk0, which.unk0) == 0) {
                shot->unk20.unk0[j].unk4 = k;
                break;
            }
        }
        shot->unk20.unk0[j].unk8 = e[1] > 1;
        shot->unk1C += e[1];
    }
    shot->unkC = data->unkC;
    unsigned int* cameras = entries + j;
    shot->unk8 = 0;
    Struct_8009A2A8 camera(names + data->unk14);
    if (camera.fn_length() != 0) {
        const Struct_8009A2A8& swap = fn_800581F8(camera.unk0);
        for (unsigned int k = 0; k < shot->unkC; k++) {
            Struct_8009A2A8 s(names + cameras[k * 2]);
            if (strcmp(s.unk0, swap.unk0) == 0) {
                shot->unk8 = k;
                break;
            }
        }
    }
    float length = *(float*)&cameras[shot->unk8 * 2 + 1];
    if (length > 3.4028235e38f) {
        length = 3.4028235e38f;
    }
    unsigned int count = shot->unkC;
    shot->unk14 = data->unk10;
    shot->unk10 = 0;
    Struct_8009A2A8 sound(names + data->unk18);
    if (sound.fn_length() != 0) {
        Struct_8009A2A8 swap(fn_800581F8(sound.unk0));
        unsigned int* sounds = cameras + count * 2;
        for (unsigned int k = 0; k < shot->unk14; k++) {
            Struct_8009A2A8 s(names + sounds[k]);
            if (strcmp(s.unk0, swap.unk0) == 0) {
                shot->unk10 = k;
                break;
            }
        }
    }
    unsigned int* events = (unsigned int*)((char*)fn_chunk(i)->unk8 +
                                           (cameras + count * 2)[shot->unk10 + shot->unk14]);
    unsigned int n = *events++;
    shot->unk30.fn_resize(n);
    for (j = 0; j < n; j++) {
        shot->unk30.unk0[j].unk0 = *(float*)&events[0];
        shot->unk30.unk0[j].unk4 = names + events[1];
        events += 2;
    }
    shot->unk18 = length;
    return length;
}

// An actor's animation data in a shot
struct Struct_800588BC_Data {
    int unk0;
    unsigned int unk4;
    int unk8;
    int unkC;
    int unk10;
    int unk14;
    int unk18;
    int unk1C;
    float unk20;
    int unk24[1];
};

// The UV animations' data: how many, then each one's key count and keys
struct Struct_800588BC_UV {
    unsigned int unk0;
    struct Entry {
        int unk0;
        void* unk4;
    }* unk4;
};

bool Struct_8005583C::fn_800588BC(float t) {
    // NON-MATCHING: branch layout; register allocation (integer and float) (2 fewer instructions than the original)
    unsigned int chunk = unk128.unk0->unk0;
    unsigned int* data = (unsigned int*)fn_chunk(chunk)->unk8;
    unsigned int* table;
    unsigned int offset = data[1];
    if (offset != 0) {
        if (unk128.unk0->unk0 != 0) {
            unk80++;
            Struct_800582B4_Shot* old = unk120;
            if (old == (Struct_800582B4_Shot*)&unk120) {
                old = 0;
            } else {
                old->unk0->unk4 = old->unk4;
                old->unk4->unk0 = old->unk0;
            }
            delete old;
            unk70 = unk74;
        }
        unk7C = unk74 + unk120->unk18;
        table = (unsigned int*)((char*)fn_chunk(chunk)->unk8 + offset);
    } else {
        table = data + 2;
    }
    Struct_800582B4_Shot* shot = unk120;
    unk108 = (float*)(fn_chunk(chunk)->unk8 + table[shot->unk8]);
    unk10C = (Struct_80058ED4_Key*)(unk108 + 3);
    unsigned int* anims = table + shot->unkC;
    unsigned int i;
    for (i = 0; i < shot->unk20.unk4; i++) {
        Struct_800588BC_Anim* anim = &unk110.unk0[shot->unk20.unk0[i].unk4];
        anim->unk1 = false;
        anim->unk1C = 0;
        anim->unk20 = 0;
        anim->unk24 = 0;
        unsigned int offset = anims[shot->unk20.unk0[i].unk0];
        if (offset == 0) {
            anim->unk0 = false;
            continue;
        }
        Struct_800588BC_Data* d = (Struct_800588BC_Data*)(unkD0.unk0[chunk].unk8 + offset);
        anim->unk0 = true;
        if (d->unk4 & 2) {
            anim->unk1 = true;
            int* frames = d->unk24;
            anim->unk4.unk0 = fn_8037C88C(d->unk10);
            anim->unk4.unk4 = d->unk14;
            anim->unk4.unk8 = 0;
            anim->unk4.unkC = d->unk20;
            anim->unk4.unk10 = frames;
            anim->unk4.unk14 = 0;
            int* f = frames;
            for (unsigned int k = 0; k < (unsigned int)d->unk14; k++) {
                if (*f < 0) {
                    *f = 0;
                } else {
                    *f = (int)frames + *f;
                }
                f = (int*)((char*)f + d->unk1C);
            }
        }
        if (d->unk4 & 4) {
            Struct_800588BC_UV* uv = (Struct_800588BC_UV*)((char*)d + d->unk8);
            unsigned int n = uv->unk0;
            uv->unk4 = (Struct_800588BC_UV::Entry*)(uv + 1);
            char* keys = (char*)(uv->unk4 + n);
            int index = 0;
            for (unsigned int k = 0; k < n; k++) {
                uv->unk4[k].unk4 = keys + index * 0x14;
                index += uv->unk4[k].unk0;
            }
            anim->unk1C = uv;
        }
        if (d->unk4 & 8) {
            int* path = (int*)((char*)d + d->unkC);
            anim->unk20 = path[1];
            anim->unk24 = (Struct_8005566C_Key*)(path + 2);
        }
    }
    unk68 = unk74;
    float end = unk7C;
    float next = unk68 + unk78;
    if (next < end) {
        end = next;
    }
    unk74 = end;
    unsigned int flags;
    fn_80058ED4(&flags);
    for (i = 0; i < shot->unk20.unk4; i++) {
        int index = shot->unk20.unk0[i].unk4;
        Struct_80054F74* actor = unkF0.unk0[index];
        if (actor == 0) {
            continue;
        }
        Struct_800588BC_Anim* anim = &unk110.unk0[index];
        if (actor->unk4 != 0 && actor->unkC != 0) {
            actor->unk10 = anim;
            actor->unk0 = 0.0f;
            if (actor->unk10->unk1) {
                if (actor->unkC->unk4 == fn_8037CE58(&actor->unk10->unk4)) {
                    if (fn_8037CF68(actor->unkC->unk20, &actor->unk10->unk4) && actor->unk8 == 0) {
                        fn_8032C154(actor->unkC);
                    }
                } else {
                    actor->unk10->unk1 = false;
                }
            }
            if (actor->unk10->unk1C != 0) {
                RpClumpForAllAtomics(actor->unk4, fn_80054F10, actor->unk10->unk1C);
                actor->unk5A = true;
            } else if (actor->unk5A) {
                actor->unk5A = false;
                RpClumpForAllAtomics(actor->unk4, fn_80054F10, 0);
            }
        }
        unkF0.unk0[shot->unk20.unk0[i].unk4]->fn_80055588(t, true, flags);
    }
    return true;
}

// d set to s
static inline void fn_copyQuat(RtQuat& d, const RtQuat& s) {
    d.imag.x = s.imag.x;
    d.imag.y = s.imag.y;
    d.imag.z = s.imag.z;
    d.real = s.real;
}

bool Struct_8005583C::fn_80058ED4(unsigned int* flags) {
    // NON-MATCHING: register allocation (integer and float), stack layout
    if (flags != 0) {
        *flags = 0;
    }
    if (unk108 != 0) {
        float t = unk6C - unk68;
        if (t > unk108[1]) {
            return false;
        }
        Struct_80058ED4_Key* keys = unk10C;
        int lo = 0;
        int hi = ((int*)unk108)[2] - 1;
        if (t < keys[0].unk4) {
            return false;
        }
        if (t > keys[hi].unk4) {
            return false;
        }
        int mid;
        while (hi >= lo) {
            mid = (lo + hi) >> 1;
            if (keys[mid].unk4 <= t && t <= keys[mid + 1].unk4) {
                break;
            }
            if (t < keys[mid].unk4) {
                hi = mid - 1;
            } else {
                lo = mid + 1;
            }
        }
        Struct_80058ED4_Key* a = &keys[mid];
        Struct_80058ED4_Key* b = &keys[mid + 1];
        if (flags != 0) {
            *flags = a->unk0;
        }
        unkA4 = unkB0;
        if (!(a->unk0 & 2)) {
            Struct_80007C74 pa(a->unk8);
            RtQuat qa;
            fn_copyQuat(qa, a->unk14);
            float rollA = 360.0f * (3.0518509e-05f * a->unk2);
            float u = t - a->unk4;
            Struct_80007C74 pb(b->unk8);
            RtQuat qb;
            fn_copyQuat(qb, b->unk14);
            float rollB = 360.0f * (3.0518509e-05f * b->unk2);
            float s = fn_clamp(u / (b->unk4 - a->unk4), lbl_804E55A8, lbl_804E55AC);
            fn_lerp(unkB0, pa, pb, s);
            fn_800973CC(&unkBC, &qa, &qb, s);
            unkCC = s * (rollB - rollA) + rollA;
            unkCC = 0.017453292f * unkCC;
        }
    }
    Struct_80021F3C* camera = fn_getObject(unk14C);
    if (camera != 0) {
        Struct_80031DC8_Matrix m;
        m.unk3C = 0;
        fn_80057B60(&m);
        static_cast<Struct_80023FF8*>(camera)->fn_80024A28(unkCC);
        if (camera->unk5C != 0) {
            Struct_8006E550* was = camera->unk60[0];
            Struct_8006E550* room = lbl_804E67C8->unk58->fn_8001EEA8(was, unkA4, unkB0);
            if (was != room) {
                camera->fn_80023250(&room, 1);
            }
        }
        RwFrameTransform(camera->unk6C, &m, 0);
    }
    return true;
}

// Fades the screen with the given colour over t
static inline void fn_fade(Struct_8010BFDC* view, float t, float a) {
    RwRGBAReal c;
    c.red = 0.0f;
    c.green = 0.0f;
    c.blue = 0.0f;
    c.alpha = a;
    fn_8010CC1C(view, t, &c, 0);
}

// Fades the screen from its colour
static inline void fn_fadeFromClear(Struct_8010BFDC* view, float t) {
    RwRGBAReal c;
    c.red = 0.0f;
    c.green = 0.0f;
    c.blue = 0.0f;
    c.alpha = 0.0f;
    if (fn_8010D39C(view, &c)) {
        c.alpha = 0.0f;
    }
    fn_8010CC1C(view, t, &c, 0);
}

static inline void fn_fadeFrom(Struct_8010BFDC* view, float t) {
    fn_fadeFromClear(view, t);
}

bool Struct_8005583C::fn_800592A8(int fade) {
    if (fade != unkA0) {
        Struct_8010BFDC* view = lbl_804E6A20->fn_first();
        if (view != 0) {
            switch (fade) {
            case 1:
                if (unk9C & 1) {
                    fn_fade(view, 0.2f, 1.0f);
                }
                break;
            case 2:
                if (unk9C & 2) {
                    fn_fade(view, 0.0f, 1.0f);
                    fn_fadeFrom(view, 0.2f);
                }
                break;
            case 4:
                if (unk9C & 4) {
                    fn_fade(view, 0.2f, 1.0f);
                }
                break;
            case 8:
                if (unk9C & 8) {
                    fn_fade(view, 0.0f, 1.0f);
                    fn_fadeFrom(view, 0.2f);
                } else if (unk9C & 4) {
                    fn_fade(view, 0.0f, 1.0f);
                }
                break;
            default:
                return false;
            }
            unkA0 = fade;
            return true;
        }
    }
    return false;
}

// The camera's data as it's made
struct Struct_80059500_Data {
    unsigned int unk0;
    int unk4;
    RwMatrix unk8;
    const char* unk48;
    const char* unk4C;
    const char* unk50;
    int unk54;
    int unk58;
    int unk5C;
    int unk60;
    float unk64;
    float unk68;
    float unk6C;
    float unk70;
    float unk74;
    const char* unk78;
    bool unk7C;
};

bool Struct_8005583C::fn_80059500() {
    Struct_80021F3C* o = Struct_80023F8C::unk4;
    Struct_8009A2A8 room;
    if (o->unk5C != 0) {
        room = *(const char**)((char*)o->unk60[0]->unk2C + 8);
    } else {
        room = "zpw";
    }
    Struct_80059500_Data data;
    data.unk0 = 0xA0003;
    data.unk4 = 0;
    data.unk48 = "__cutscene";
    data.unk4C = room.unk0;
    data.unk50 = "";
    data.unk54 = -1;
    data.unk58 = 0;
    data.unk5C = 3;
    Struct_80031DC8_Matrix m;
    m.unkC = 0;
    fn_80057B60(&m);
    memcpy(&data.unk8, &m, sizeof(data.unk8));
    data.unk60 = 0;
    data.unk64 = 60.0f;
    data.unk68 = 0.0f;
    data.unk6C = 0.0f;
    data.unk70 = static_cast<Struct_80026928*>(o)->unk70;
    data.unk74 = static_cast<Struct_80026928*>(o)->unk74;
    data.unk78 = "";
    data.unk7C = false;
    Struct_80021F3C* camera = o->unk50->fn_vt40((Struct_80022270*)&data, true, false);
    if (camera != 0) {
        unk14C = camera;
        Struct_80023FF8* c = static_cast<Struct_80023FF8*>(fn_getObject(unk14C));
        c->fn_80024768(-1, 0, 0.0f);
        lbl_804E6A20->fn_first()->fn_8010C3A8(c, false, 0.0f);
        return true;
    }
    return false;
}

bool Struct_8005583C::fn_80059764() {
    // NON-MATCHING: register allocation
    Struct_80021F3C* camera = fn_getObject(unk14C);
    if (camera != 0) {
        if (static_cast<Struct_8005583C_Camera*>(camera)->unkA0 != 0) {
            fn_8010C9A0(0.0f);
        }
        camera->fn_vt20();
        unk14C.unk0 = 0;
        return true;
    }
    unk14C.unk0 = 0;
    return false;
}

// The name an effect made by a cut scene gets
Struct_8009A2A8 Struct_8005583C::fn_80059810(const Struct_8009A2A8& name) {
    return "TMP_" + name.fn_8009B800();
}

bool Struct_8005583C::fn_80059868(float t0, float t1) {
    // NON-MATCHING: register allocation
    Struct_800582B4_Shot* shot = unk120;
    for (unsigned int i = 0; i < shot->unk30.unk4; i++) {
        Struct_800582B4_Event event = shot->unk30.unk0[i];
        float when = event.unk0 + unk70;
        if (when >= t0 && when < t1) {
            fn_8005ACB0(shot->unk30.unk0[i].unk4.unk0);
        }
    }
    return true;
}

// m turned by the given angle (in degrees) about its x, y and z axes
static inline void fn_rotateX(RwMatrix& m, float deg) {
    float a = 0.017453292f * deg;
    float s = sin(a);
    float c = cos(a);
    float ux = m.unk10.x;
    float uy = m.unk10.y;
    float uz = m.unk10.z;
    m.unk10.x = ux * c + m.unk20.x * s;
    m.unk20.x = ux * -s + m.unk20.x * c;
    m.unk10.y = uy * c + m.unk20.y * s;
    m.unk20.y = uy * -s + m.unk20.y * c;
    m.unk10.z = uz * c + m.unk20.z * s;
    m.unk20.z = uz * -s + m.unk20.z * c;
}

static inline void fn_rotateY(RwMatrix& m, float deg) {
    float a = 0.017453292f * deg;
    float s = sin(a);
    float c = cos(a);
    float rx = m.unk0.x;
    float ry = m.unk0.y;
    float rz = m.unk0.z;
    m.unk0.x = rx * c + m.unk20.x * -s;
    m.unk20.x = rx * s + m.unk20.x * c;
    m.unk0.y = ry * c + m.unk20.y * -s;
    m.unk20.y = ry * s + m.unk20.y * c;
    m.unk0.z = rz * c + m.unk20.z * -s;
    m.unk20.z = rz * s + m.unk20.z * c;
}

static inline void fn_rotateZ(RwMatrix& m, float deg) {
    float a = 0.017453292f * deg;
    float s = sin(a);
    float c = cos(a);
    float rx = m.unk0.x;
    float ry = m.unk0.y;
    float rz = m.unk0.z;
    m.unk0.x = rx * c + m.unk10.x * s;
    m.unk10.x = rx * -s + m.unk10.x * c;
    m.unk0.y = ry * c + m.unk10.y * s;
    m.unk10.y = ry * -s + m.unk10.y * c;
    m.unk0.z = rz * c + m.unk10.z * s;
    m.unk10.z = rz * -s + m.unk10.z * c;
}

// Sets m to the identity rotation
static inline void fn_identity(RwMatrix& m) {
    m.unk0.x = 1.0f;
    m.unk0.y = 0.0f;
    m.unk0.z = 0.0f;
    m.unk10.x = 0.0f;
    m.unk10.y = 1.0f;
    m.unk10.z = 0.0f;
    m.unk20.x = 0.0f;
    m.unk20.y = 0.0f;
    m.unk20.z = 1.0f;
    m.unk30.x = 0.0f;
    m.unk30.y = 0.0f;
    m.unk30.z = 0.0f;
    m.unkC = 0;
    m.unk1C = 0;
    m.unk2C = 0;
    m.unk3C = 0;
}

void Struct_8005583C::fn_80059940(const char* args) {
    // NON-MATCHING: float register allocation, stack layout
    int len = strlen(args);
    if (*args != '(' || args[len - 1] != ')') {
        return;
    }
    Struct_8009A2A8 s(args + 1, len - 2);
    Struct_8004C728 parts;
    s.fn_8009A374(&parts, ',', true);
    if (parts.unk4 != 1 && parts.unk4 != 4 && parts.unk4 != 7) {
        return;
    }
    Struct_8009A2A8 name(fn_80059810(parts.unk0[0]));
    Struct_80021F3C* fx = Struct_80023F8C::unk4->unk50->fn_vt48(name.unk0, 0, "zpw", false);
    if (fx != 0) {
        unk160.fn_80009A94(fx->unk58);
        if (parts.unk4 > 3) {
            float z = atof(parts.unk0[3].unk0);
            float y = atof(parts.unk0[2].unk0);
            Struct_80007C74 pos(atof(parts.unk0[1].unk0), y, z);
            float rz = 0.0f;
            float ry = 0.0f;
            float rx = 0.0f;
            if (parts.unk4 > 6) {
                rz = atof(parts.unk0[6].unk0);
                ry = atof(parts.unk0[5].unk0);
                rx = atof(parts.unk0[4].unk0);
            }
            Struct_80031DC8_Matrix m;
            fn_identity(m);
    fn_rotateX(m, rx);
    fn_rotateY(m, ry);
    fn_rotateZ(m, rz);
            m.unk30.x = pos.x;
            m.unk30.y = pos.y;
            m.unk30.z = pos.z;
            if (fx->unk5C != 0) {
                Struct_80007C74 from(fx->unk6C->unk10.unk30);
                Struct_8006E550* was = fx->unk60[0];
                Struct_8006E550* room = lbl_804E67C8->unk58->fn_8001EEA8(was, from, pos);
                if (room != was) {
                    fx->fn_80023250(&room, 1);
                }
            }
            m.unkC &= ~0x20000;
            RwFrameTransform(fx->unk6C, &m, 0);
        }
    }
}

void Struct_8005583C::fn_80059E14(const char* args) {
    // NON-MATCHING: integer arithmetic, branch layout; register allocation (2 more instructions than the original)
    int len = strlen(args);
    if (*args != '(' || args[len - 1] != ')') {
        return;
    }
    Struct_8009A2A8 s(args + 1, len - 2);
    Struct_8004C728 parts;
    s.fn_8009A374(&parts, ',', true);
    if (parts.unk4 != 1 && parts.unk4 != 3 && parts.unk4 != 4) {
        return;
    }
    Struct_8009A2A8 name(fn_80059810(parts.unk0[0]));
    Struct_80021F3C* fx = Struct_80023F8C::unk4->unk50->fn_vt48(name.unk0, 0, "zpw", false);
    if (fx != 0) {
        unk160.fn_80009A94(fx->unk58);
        Struct_80054F74* actor;
        void* bone;
        if (parts.unk4 > 2 && (actor = fn_8005C2D4(parts.unk0[1].unk0)) != 0 && actor->unk4 != 0 &&
            (bone = fn_800AE368(actor->unk4, parts.unk0[2].unk0)) != 0) {
            Struct_80059E14_Link* link = actor->fn_addLink();
            link->unk0 = fx->unk58;
            link->unk4 = fn_8032C250(actor->unkC, fn_800AE10C(bone));
            if (parts.unk4 > 3) {
                link->unk8 = parts.unk0[3];
            }
        }
    }
}

void Struct_8005583C::fn_8005A09C(const char* args) {
    // NON-MATCHING: comparisons, branch layout; register allocation (3 fewer instructions than the original)
    int len = strlen(args);
    if (*args != '(' || args[len - 1] != ')') {
        return;
    }
    Struct_8009A2A8 s(args + 1, len - 2);
    Struct_8004C728 parts;
    s.fn_8009A374(&parts, ',', true);
    if (parts.unk4 == 0 || parts.unk4 > 3) {
        return;
    }
    for (unsigned int i = 0; i < unkF0.unk4; i++) {
        Struct_80054F74* actor = unkF0.unk0[i];
        if (actor == 0 || (parts.unk4 >= 2 && strcmp(actor->unk18.unk0, parts.unk0[1].unk0) != 0)) {
            continue;
        }
        RpClump* clump = unkF0.unk0[i]->unk4;
        if (clump != 0) {
            void* bone = 0;
            int id = 0;
            if (parts.unk4 > 2 && (bone = fn_800AE368(clump, parts.unk0[2].unk0)) != 0) {
                id = fn_8032C250(unkF0.unk0[i]->unkC, fn_800AE10C(bone));
            }
            if (parts.unk4 < 3 || bone != 0) {
                for (Struct_80059E14_Link* link = unkF0.unk0[i]->unk28.unk0; link != 0; link = link->unk10) {
                    if (strcmp(link->unk8.unk0, parts.unk0[0].unk0) == 0 && (bone == 0 || id == link->unk4)) {
                        unkF0.unk0[i]->fn_unlink(link);
                        break;
                    }
                }
            }
        }
        if (parts.unk4 > 1) {
            break;
        }
    }
}

void Struct_8005583C::fn_8005A30C(const char* args) {
    int len = strlen(args);
    if (*args != '(' || args[len - 1] != ')') {
        return;
    }
    Struct_8009A2A8 s(args + 1, len - 2);
    Struct_8004C728 parts;
    s.fn_8009A374(&parts, ',', true);
    if (parts.unk4 != 1 && parts.unk4 != 2 && parts.unk4 != 5) {
        return;
    }
    float t = 0.0f;
    if (parts.unk4 > 1) {
        t = atof(parts.unk0[1].unk0);
    }
    RwRGBAReal c;
    c.red = 0.0f;
    c.green = 0.0f;
    c.blue = 0.0f;
    c.alpha = 1.0f;
    if (parts.unk4 == 5) {
        c.red = atof(parts.unk0[2].unk0);
        c.green = atof(parts.unk0[3].unk0);
        c.blue = atof(parts.unk0[4].unk0);
    }
    Struct_8010BFDC* view = lbl_804E6A20->fn_first();
    if (view != 0) {
        if (stricmp(parts.unk0[0].unk0, "in") == 0) {
            fn_8010CC1C(view, 0.0f, &c, 0);
            fn_fadeFrom(view, t);
        } else if (stricmp(parts.unk0[0].unk0, "out") == 0) {
            fn_8010CC1C(view, t, &c, 0);
        }
    }
}

// The cut scene's light with the given number (counting from 1; 0 if none)
static inline Struct_80021F3C* fn_light(Struct_8005583C* p, const char* n) {
    unsigned int i = atoi(n);
    if (i != 0 && i <= p->unk150.unk4) {
        return fn_getObject(p->unk150.unk0[i - 1]);
    }
    return 0;
}

void Struct_8005583C::fn_8005A540(const char* args) {
    // NON-MATCHING: register moves, integer arithmetic, the original makes a call that ours inlines, branch layout; register allocation (integer and float), stack layout (6 fewer instructions than the original)
    int len = strlen(args);
    if (*args != '(' || args[len - 1] != ')') {
        return;
    }
    Struct_8009A2A8 s(args + 1, len - 2);
    Struct_8004C728 parts;
    s.fn_8009A374(&parts, ',', true);
    if (parts.unk4 != 4) {
        return;
    }
    unsigned int n = atoi(parts.unk0[0].unk0);
    Struct_80021F3C* light;
    if (n != 0 && n <= unk150.unk4 && (light = fn_getObject(unk150.unk0[n - 1])) != 0) {
        Struct_80031DC8_Matrix m = light->unk6C->unk10;
        float x = atof(parts.unk0[1].unk0);
        float y = atof(parts.unk0[2].unk0);
        m.unk30.z = atof(parts.unk0[3].unk0);
        m.unk30.x = x;
        m.unkC &= ~0x20000;
        m.unk30.y = y;
        RwFrameTransform(light->unk6C, &m, 0);
        for (unsigned int i = 0; i < unk160.unk4; i++) {
            Struct_80021F3C* fx = fn_getObject(unk160.unk0[i]);
            if (fx != 0) {
                fx->fn_vt48();
            }
        }
    }
}

void Struct_8005583C::fn_8005A820(const char* args) {
    // NON-MATCHING: register moves, integer arithmetic, the original makes a call that ours inlines, branch layout; float register allocation, stack layout (6 fewer instructions than the original)
    int len = strlen(args);
    if (*args != '(' || args[len - 1] != ')') {
        return;
    }
    Struct_8009A2A8 s(args + 1, len - 2);
    Struct_8004C728 parts;
    s.fn_8009A374(&parts, ',', true);
    if (parts.unk4 != 4) {
        return;
    }
    unsigned int n = atoi(parts.unk0[0].unk0);
    Struct_80021F3C* light;
    if (n != 0 && n <= unk150.unk4 && (light = fn_getObject(unk150.unk0[n - 1])) != 0) {
        Struct_80031DC8_Matrix m = light->unk6C->unk10;
        float px = m.unk30.x;
        float py = m.unk30.y;
        float pz = m.unk30.z;
        float rx = atof(parts.unk0[1].unk0);
        float ry = atof(parts.unk0[2].unk0);
        float rz = atof(parts.unk0[3].unk0);
        fn_identity(m);
        fn_rotateX(m, rx);
        fn_rotateY(m, ry);
        fn_rotateZ(m, rz);
        m.unkC &= ~0x20000;
        m.unk30.x = px;
        m.unk30.y = py;
        m.unk30.z = pz;
        RwFrameTransform(light->unk6C, &m, 0);
    }
}

// Sets a light's color
bool Struct_8005583C::fn_setLightColor(const char* args) {
    int len = strlen(args);
    if (*args != '(' || args[len - 1] != ')') {
        return false;
    }
    Struct_8009A2A8 s(args + 1, len - 2);
    Struct_8004C728 parts;
    s.fn_8009A374(&parts, ',', true);
    if (parts.unk4 != 4) {
        return false;
    }
    Struct_80021F3C* light = fn_light(this, parts.unk0[0].unk0);
    if (light != 0) {
        float b = atof(parts.unk0[3].unk0);
        float g = atof(parts.unk0[2].unk0);
        RwRGBAReal c;
        c.red = atof(parts.unk0[1].unk0);
        c.green = g;
        c.blue = b;
        c.alpha = 1.0f;
        static_cast<Struct_80027490*>(light)->fn_800277B0(&c);
        return true;
    }
    return false;
}

// Sets a light's radius (and tells the effects attached to the camera)
bool Struct_8005583C::fn_setLightRadius(const char* args) {
    int len = strlen(args);
    if (*args != '(' || args[len - 1] != ')') {
        return false;
    }
    Struct_8009A2A8 s(args + 1, len - 2);
    Struct_8004C728 parts;
    s.fn_8009A374(&parts, ',', true);
    if (parts.unk4 != 2) {
        return false;
    }
    Struct_80021F3C* light = fn_light(this, parts.unk0[0].unk0);
    if (light != 0) {
        static_cast<Struct_80027490*>(light)->fn_80027780(atof(parts.unk0[1].unk0));
        for (unsigned int i = 0; i < unk160.unk4; i++) {
            Struct_80021F3C* fx = fn_getObject(unk160.unk0[i]);
            if (fx != 0) {
                fx->fn_vt48();
            }
        }
        return true;
    }
    return false;
}

// Sets the camera's near and far clip planes
void Struct_8005583C::fn_setDrawDistance(const char* args) {
    int len = strlen(args);
    if (*args != '(' || args[len - 1] != ')') {
        return;
    }
    Struct_8009A2A8 s(args + 1, len - 2);
    Struct_8004C728 parts;
    s.fn_8009A374(&parts, ',', true);
    if (parts.unk4 != 2) {
        return;
    }
    float nearZ = atof(parts.unk0[0].unk0);
    float farZ = atof(parts.unk0[1].unk0);
    if (nearZ > 0.0f && nearZ < farZ) {
        Struct_80021F3C* camera = fn_getObject(unk14C);
        if (camera != 0) {
            static_cast<Struct_8005583C_Camera*>(camera)->unk80 = nearZ;
            static_cast<Struct_8005583C_Camera*>(camera)->unk84 = farZ;
        }
    }
}

// Turns the fog on, with its color and distance
void Struct_8005583C::fn_enableFog(const char* args) {
    int len = strlen(args);
    if (*args != '(' || args[len - 1] != ')') {
        return;
    }
    Struct_8009A2A8 s(args + 1, len - 2);
    Struct_8004C728 parts;
    s.fn_8009A374(&parts, ',', true);
    if (parts.unk4 != 4) {
        return;
    }
    float r = atof(parts.unk0[0].unk0);
    float g = atof(parts.unk0[1].unk0);
    float b = atof(parts.unk0[2].unk0);
    unk194 = true;
    unk19C_argb[1] = (int)(255.0f * r);
    unk19C_argb[2] = (int)(255.0f * g);
    unk19C_argb[3] = (int)(255.0f * b);
    unk19C_argb[0] = (int)255.0f;
    unk198 = atof(parts.unk0[3].unk0);
}

bool Struct_8005583C::fn_8005ACB0(const char* event) {
    // NON-MATCHING: float loads and stores, register moves, loads and stores, comparisons, float arithmetic, integer arithmetic, the original makes a call that ours inlines, branch layout; register allocation (integer and float), stack layout (7 fewer instructions than the original)
    Struct_8009A2A8 e(event);
    int open = e.fn_8009B318('(');
    if (open > 0) {
        Struct_8009A2A8 name(e.fn_8009AC64(open));
        Struct_8009A2A8 arg(e.fn_8009ADB4(open + 1));
        int close = arg.fn_8009B318(')');
        if (close >= 0) {
            arg = arg.fn_8009AC64(close);
        }
        arg.fn_8009AFB8();
        arg.fn_8009AF24();
        if (strcmp(name.unk0, "HideObject") == 0) {
            Struct_80021F3C* o = Struct_80023F8C::unk4->unk50->fn_8005E4E0(arg.unk0);
            if (o != 0) {
                o->fn_80023934(false);
            }
        } else if (strcmp(name.unk0, "ShowObject") == 0) {
            Struct_80021F3C* o = Struct_80023F8C::unk4->unk50->fn_8005E4E0(arg.unk0);
            if (o != 0) {
                o->fn_80023934(true);
            }
        } else if (strcmp(name.unk0, "HideActor") == 0) {
            Struct_80054F74* actor = fn_8005C2D4(arg.unk0);
            if (actor != 0) {
                actor->unk59 = true;
            }
        } else if (strcmp(name.unk0, "ShowActor") == 0) {
            Struct_80054F74* actor = fn_8005C2D4(arg.unk0);
            if (actor != 0) {
                actor->unk59 = false;
            }
        } else if (strcmp(name.unk0, "Zone") == 0) {
            Struct_80021F3C* camera = fn_getObject(unk14C);
            if (camera != 0 && camera->unk5C != 0) {
                Struct_8006E550* room = Struct_80023F8C::unk4->unk50->fn_8005DF84(arg.unk0);
                if (room != 0 && room != camera->unk60[0]) {
                    camera->fn_80023250(&room, 1);
                }
            }
        } else if (strcmp(name.unk0, "ZoneActor") == 0) {
            char actorName[128];
            char roomName[64];
            arg.fn_8009B1B8(',', ' ');
            if (sscanf(arg.unk0, "%s %s", actorName, roomName) == 2) {
                Struct_8006E550* room = Struct_80023F8C::unk4->unk50->fn_8005DF84(roomName);
                Struct_80054F74* actor = fn_8005C2D4(actorName);
                if (actor != 0 && room != 0) {
                    actor->unk60 = room;
                }
            }
        } else if (strcmp(name.unk0, "Link") == 0) {
            char objectName[128];
            char actorName[128];
            char boneName[128];
            arg.fn_8009B1B8(',', ' ');
            if (sscanf(arg.unk0, "%s %s %s", objectName, actorName, boneName) == 3) {
                Struct_80054F74* actor = fn_8005C2D4(actorName);
                Struct_80021F3C* o = Struct_80023F8C::unk4->unk50->fn_8005E4E0(objectName);
                void* bone;
                if (actor != 0 && actor->unk4 != 0 && (bone = fn_800AE368(actor->unk4, boneName)) != 0 &&
                    o != 0) {
                    Struct_80059E14_Link* link = actor->fn_addLink();
                    link->unk0 = o->unk58;
                    link->unk4 = fn_8032C250(actor->unkC, fn_800AE10C(bone));
                }
            }
        } else if (strcmp(name.unk0, "Unlink") == 0) {
            char objectName[128];
            char actorName[128];
            arg.fn_8009B1B8(',', ' ');
            if (sscanf(arg.unk0, "%s %s", objectName, actorName) == 2) {
                Struct_80054F74* actor = fn_8005C2D4(actorName);
                Struct_80021F3C* o = Struct_80023F8C::unk4->unk50->fn_8005E4E0(objectName);
                if (actor != 0 && o != 0) {
                    for (Struct_80059E14_Link* link = actor->unk28.unk0; link != 0; link = link->unk10) {
                        if (link->unk0.unk0 == o->unk58.unk0) {
                            actor->fn_unlink(link);
                            break;
                        }
                    }
                }
            }
        } else if (strcmp(name.unk0, "OnEvent") == 0) {
            {
                Struct_8004729C* script = static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24);
                if (script != 0) {
                    if (gmCallScript::BeginObject("OnEvent", &script->unk18, script->fn_8004724C(), true)) {
                        gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
                        gmCallScript::AddParamString(arg.unk0);
                        gmCallScript::End();
                    }
                }
            }
        } else if (strncmp(event, "SetUVAnimFrame", strlen("SetUVAnimFrame")) == 0) {
            const char* args = event + strlen("SetUVAnimFrame");
            char* comma;
            if (*args == '(' && (comma = strchr(args, ',')) != 0) {
                *comma = '\0';
                float frame = 0.033333335f * (float)atof(comma + 1);
                Struct_800582B4_Shot* shot = unk120;
                for (unsigned int i = 0; i < shot->unk20.unk4; i++) {
                    Struct_80054F74* actor = unkF0.unk0[shot->unk20.unk0[i].unk4];
                    if (actor != 0 && actor->unk4 != 0) {
                        fn_800AC244(actor->unk4, args + 1, frame);
                    }
                }
                *comma = ',';
            }
            return true;
        } else if (strncmp(event, "AttachCameraObject", strlen("AttachCameraObject")) == 0) {
            const char* args = event + strlen("AttachCameraObject");
            int len = strlen(args);
            if (*args == '(' && args[len - 1] == ')') {
                Struct_8009A2A8 s(args + 1, len - 2);
                Struct_8004C728 parts;
                s.fn_8009A374(&parts, ',', true);
                if (parts.unk4 == 2) {
                    Struct_80021F3C* o = Struct_80023F8C::unk4->unk50->fn_8005E4E0(parts.unk0[0].unk0);
                    if (o != 0 && o->Struct_8006440C::unk10) {
                        unk160.fn_80009A94(o->unk58);
                        Struct_80021F3C* camera = fn_getObject(unk14C);
                        if (camera != 0) {
                            camera->fn_80022E30()->fn_8002D240(o->fn_80022E30(), 0);
                            float z = atof(parts.unk0[1].unk0);
                            Struct_80031DC8_Matrix m = o->unk6C->unk10;
                            m.unkC &= ~0x20000;
                            m.unk30.x = 0.0f;
                            m.unk30.y = 0.0f;
                            m.unk30.z = z;
                            RwFrameTransform(o->unk6C, &m, 0);
                        }
                    }
                }
            }
            return true;
        } else if (strncmp(event, "CreateCSEffect", strlen("CreateCSEffect")) == 0) {
            fn_80059940(event + strlen("CreateCSEffect"));
            return true;
        } else if (strncmp(event, "AttachCSEffect", strlen("AttachCSEffect")) == 0) {
            fn_80059E14(event + strlen("AttachCSEffect"));
            return true;
        } else if (strncmp(event, "DetachCSEffect", strlen("DetachCSEffect")) == 0) {
            fn_8005A09C(event + strlen("DetachCSEffect"));
            return true;
        } else if (strncmp(event, "CSScreenFade", strlen("CSScreenFade")) == 0) {
            fn_8005A30C(event + strlen("CSScreenFade"));
            return true;
        } else if (strncmp(event, "SetLightPos", strlen("SetLightPos")) == 0) {
            fn_8005A540(event + strlen("SetLightPos"));
            return true;
        } else if (strncmp(event, "SetLightRot", strlen("SetLightRot")) == 0) {
            fn_8005A820(event + strlen("SetLightRot"));
            return true;
        } else if (strncmp(event, "SetLightColor", strlen("SetLightColor")) == 0) {
            fn_setLightColor(event + strlen("SetLightColor"));
            return true;
        } else if (strncmp(event, "SetLightRadius", strlen("SetLightRadius")) == 0) {
            fn_setLightRadius(event + strlen("SetLightRadius"));
            return true;
        } else if (strncmp(event, "SetDrawDistance", strlen("SetDrawDistance")) == 0) {
            fn_setDrawDistance(event + strlen("SetDrawDistance"));
            return true;
        } else if (strncmp(event, "EnableFog", strlen("EnableFog")) == 0) {
            fn_enableFog(event + strlen("EnableFog"));
            return true;
        } else if (strncmp(event, "DisableFog", strlen("DisableFog")) == 0) {
            const char* args = event + strlen("DisableFog");
            unk194 = false;
            return true;
        }
    }
    return true;
}

Struct_80054F74* Struct_8005583C::fn_8005C2D4(const char* name) {
    for (unsigned int i = 0; i < unkF0.unk4; i++) {
        if (unkF0.unk0[i] != 0 && strcmp(unkF0.unk0[i]->unk18.unk0, name) == 0) {
            return unkF0.unk0[i];
        }
    }
    return 0;
}

void fn_8005C370(Struct_800477D4* s, void* data, int x) {
    // NON-MATCHING: float loads and stores, register moves, loads and stores, comparisons, integer arithmetic, branch layout; register allocation, stack layout (30 more instructions than the original)
    Struct_8005583C* p = (Struct_8005583C*)data;
    if (x == 3) {
        p->fn_80057948();
    } else if (x == 0) {
        p->unk144 = 0;
    }
}

// The scripts' functions for cut scene objects

// The game objects' type in the scripts
extern gmType lbl_804E6800;

// A cut scene object's player (0 if o isn't a cut scene object)
static inline Struct_8005583C* fn_player(Struct_80021F3C* o) {
    if (o != 0 && o->fn_vt44() == 8) {
        return static_cast<Struct_8005583C*>(o->unk34);
    }
    return 0;
}

// CutScenePlay(flags, names): plays the object's cut scene, with flags a string of four '0's and
// '1's (all set by default) and names a list of "name=other" swaps; whether it started
int fn_8005C3B0(gmThread* a_thread) {
    // NON-MATCHING: comparisons
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_STRING_PARAM(flags, 0);
    GM_CHECK_STRING_PARAM(names, 1);
    Struct_8005583C* player = fn_player((Struct_80021F3C*)a_thread->ThisUser_NoChecks());
    if (player != 0) {
        unsigned int f = 15;
        if (flags != 0 && strlen(flags) == 4) {
            f = 0;
            if (flags[0] == '1') {
                f |= 1;
            }
            if (flags[1] == '1') {
                f |= 2;
            }
            if (flags[2] == '1') {
                f |= 4;
            }
            if (flags[3] == '1') {
                f |= 8;
            }
        }
        a_thread->PushInt(player->fn_80056414(f, names) != 0);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// GetPlaybackEndStatus(): how the object's cut scene ended (0 if it isn't a cut scene object)
int fn_8005C53C(gmThread* a_thread) {
    // NON-MATCHING: comparisons
    Struct_8005583C* player = fn_player((Struct_80021F3C*)a_thread->ThisUser_NoChecks());
    if (player != 0) {
        a_thread->PushInt(player->unk190);
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

gmFunctionEntry lbl_80394388[] = {
    {"CutScenePlay", fn_8005C3B0},
    {"GetPlaybackEndStatus", fn_8005C53C},
};

void Struct_8005583C::fn_8005C630() {
    lbl_804E6770->RegisterTypeLibrary(lbl_804E6800, lbl_80394388, 2);
}
