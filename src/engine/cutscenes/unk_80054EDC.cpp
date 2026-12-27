// The file name is made up (the original's isn't known).
// The cut scenes: a cut scene object's player, which streams the scene's file in shot by shot (each
// shot has a camera track, the actors' animations and paths, and timed events), makes the scene's
// set, actors, lights and effects, moves the camera and the actors, runs the events (showing and
// hiding objects and actors, linking objects to actors' bones, effects, fades, lights, fog and
// script calls), and tells the object's script when it begins and ends. Then the scripts'
// functions for playing a cut scene and asking how it ended. The names are made up.
#include "engine/cutscenes/unk_80054C8C.h"
#include "engine/sound/unk_80047788.h"
#include "engine/objects/unk_80027490.h"
#include "engine/text/unk_80020014.h"
#include "game/rendering/unk_80175B84.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/files/unk_80063AFC.h"
#include "engine/rendering/unk_80062F18.h"
#include "engine/cutscenes/unk_80026928.h"
#include "engine/sound/unk_8004C728.h"
#include "engine/world/unk_8006E550.h"
#include "engine/camera/unk_8004EB88.h"
#include "engine/scripts/unk_8006D004.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "game/rendering/unk_800AD704.h"
#include "game/rendering/unk_8010BC20.h"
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
RwMatrixTag* RwMatrixTransform(RwMatrixTag* m, const RwMatrixTag* t, int combine);
RwFrame* RwFrameUpdateObjects(RwFrame* frame);
void RpDMorphAtomicSetAnimation(RpAtomic* a);
void RpDMorphAtomicAddTime(RpAtomic* a, float t);
void fn_80351788(RpClump* clump);
RpClump* fn_80351C54(void* data);
void RtAnimInterpolatorAddAnimTime(RtAnimInterpolator* interp, float time);
void RtAnimInterpolatorSetCurrentTime(RtAnimInterpolator* interp, float time);
RtAnimInterpolatorInfo* fn_8037C88C(int type);
void fn_8032C154(RpHAnimHierarchy* h);
void RpHAnimHierarchyUpdateMatrices(RpHAnimHierarchy* h);
int RpHAnimIDGetIndex(RpHAnimHierarchy* h, int id);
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

// A light object (only the parts used): its light's number
class Struct_8005583C_Light : public Struct_80021F3C {
public:
    /* 0x70 */ int unk70;
    /* 0x74 */ int unk74;
    /* 0x78 */ unsigned char unk78;
};

// Others used
bool fn_800A1AB0(const char* font);
extern "C" void fn_800A3BB8(const unsigned short* text, const Struct_80007C74* pos, int x);
void* fn_80067D58(int* size, bool x);
void fn_80067E7C();
void* fn_8005D11C(void* data, const char* name);

// The limits the camera's blend between keys is kept to
#pragma explicit_zero_data on
float lbl_804E55A8 = 0.0f;
#pragma explicit_zero_data off
float lbl_804E55AC = 1.0f;

// The resources the next cut scene's sound uses instead of its own
static void* lbl_804E67C0;
static int lbl_804E67C4;

// 0x80054EDC
void fn_80054EDC(void* data, int size) {
    lbl_804E67C0 = data;
    lbl_804E67C4 = size;
}

// 0x80054EE8
void fn_80054EE8() {
    lbl_804E67C0 = 0;
    lbl_804E67C4 = 0;
}

// 0x80054EF8
// Marks an atomic as the set's
RpAtomic* fn_80054EF8(RpAtomic* a, void*) {
    *(unsigned short*)((char*)a + lbl_804E6940 + 0x10) |= 0x20;
    return a;
}

// 0x80054F10
// Starts an atomic's UV animations over, and moves them on by *dt
RpAtomic* fn_80054F10(RpAtomic* a, void*) {
    RpDMorphAtomicSetAnimation(a);
    return a;
}

// 0x80054F40
RpAtomic* fn_80054F40(RpAtomic* a, void* dt) {
    RpDMorphAtomicAddTime(a, *(float*)dt);
    return a;
}

// d set to the point s of the way from a to b
static inline void fn_lerp(Struct_80007C74& d, const Struct_80007C74& a, const Struct_80007C74& b, float s) {
    d.x = s * (b.x - a.x) + a.x;
    d.y = s * (b.y - a.y) + a.y;
    d.z = s * (b.z - a.z) + a.z;
}

// Moves link on to the next one (staying at the end once there)
static inline void fn_nextLink(Struct_80054F74_Links::Node*& link) {
    if (link != 0) {
        link = link->next;
    }
}

// Goes through an actor's links
struct Struct_80054F74_LinkIter {
    Struct_80054F74_LinkIter(Struct_80054F74* actor) { unk0 = actor->unk28.unk0; }
    void fn_next() { fn_nextLink(unk0); }

    /* 0x00 */ Struct_80054F74_Links::Node* unk0;
};

// Removes link from actor, moving link on to the next one
static inline void fn_removeLink(Struct_80054F74* actor, Struct_80054F74_Links::Node*& link) {
    Struct_80054F74_Links::Node* dead = link;
    if (dead != 0) {
        fn_nextLink(link);
        actor->unk28.fn_remove(dead);
    }
}

// The room an object's in
static inline Struct_8006E550* fn_roomOf(Struct_80021F3C* o) { return o->unk60[0]; }

// The point t of the way from a to b
static inline Struct_80007C74 fn_between(const Struct_80007C74& a, const Struct_80007C74& b, float t) {
    Struct_80007C74 d = b - a;
    return a + d * t;
}

// 0x80054F74
bool Struct_80054F74::fn_80054F74(float dt, unsigned int flags) {
    if (unk4 != 0 && unk10 != 0 && unk10->unk1 && unkC != 0) {
        unk0 += dt;
        if (unk0 > unk10->unk4.duration) {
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
                RtAnimInterpolatorAddAnimTime(unkC->unk20, dt);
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
            // (the difference is worked out a second time, as in the original)
            cur = fn_between(unk30, unk3C, 0.5f);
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
            RpHAnimHierarchyUpdateMatrices(unkC);
            unk5B = false;
        }
        Struct_80054F74_Links::Node* link = unk28.unk0;
        while (link != 0) {
            Struct_80021F3C* o = fn_getObject(link->value.unk0);
            if (o != 0) {
              if (o->unk2C == 0) {
                RwMatrixTag bone;
                bone = *(RwMatrixTag*)&fn_8032C22C(unkC)[link->value.unk4];
                RwMatrixTag m;
                m = *RwFrameGetLTM(static_cast<RwFrame*>(unk4->object.parent));
                RwMatrixTransform(&m, &bone, 1);
                if (o->unk5C != 0) {
                    Struct_80007C74 from(o->unk6C->unk10.pos);
                    Struct_80007C74 to(m.pos);
                    Struct_8006E550* was = fn_roomOf(o);
                    Struct_8006E550* room = lbl_804E67C8->unk58->fn_8001EEA8(was, from, to);
                    if (room != was) {
                        o->fn_80023250(&room, 1);
                    }
                }
                RwMatrixTransform(&o->unk6C->unk10, &m, 0);
                RwFrameUpdateObjects(o->unk6C);
              }
              fn_nextLink(link);
            } else {
                fn_removeLink(this, link);
            }
        }
        return true;
    }
    return false;
}

// 0x8005553C
// Sets an atomic's bounding sphere to its actor's
RpAtomic* fn_8005553C(RpAtomic* a, void* data) {
    Struct_80054F74* actor = (Struct_80054F74*)data;
    RwSphere* sphere = &a->worldBoundingSphere;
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

// 0x80055588
bool Struct_80054F74::fn_80055588(float t, bool step, unsigned int flags) {
    if (unk10 != 0 && unk10->unk1 && unkC != 0) {
        unk0 = t;
        if (!(flags & 2)) {
            RtAnimInterpolatorSetCurrentTime(unkC->unk20, t);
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

// 0x8005566C
bool Struct_80054F74::fn_8005566C(float t, Struct_80007C74* pos, Struct_80007C74* at) const {
    if (unk10 != 0) {
        Struct_800588BC_Anim* anim = unk10;
        Struct_8005566C_Key* keys = anim->unk24;
        if (keys != 0) {
            int lo = 0;
            int hi = anim->unk20 - 1;
            if (t < keys[0].unk0) {
                *pos = keys[0].unk4;
                *at = anim->unk24[0].unk10;
                return true;
            }
            if (t > anim->fn_key(hi)->unk0) {
                *pos = anim->fn_key(hi)->unk4;
                *at = anim->fn_key(hi)->unk10;
                return true;
            }
            while (hi >= lo) {
                int mid = (lo + hi) >> 1;
                Struct_8005566C_Key* k = anim->fn_key(mid);
                float t0 = k->unk0;
                if (t0 <= t && t <= k[1].unk0) {
                    float s = (t - t0) / (k[1].unk0 - t0);
                    fn_lerp(*pos, k->unk4, anim->fn_key(mid + 1)->unk4, s);
                    fn_lerp(*at, unk10->unk24[mid].unk10, unk10->unk24[mid + 1].unk10, s);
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

// 0x8005583C
Struct_8005583C::Struct_8005583C(Struct_80026928* o) : Struct_8002CE84(o, 0x10, 0) {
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

// 0x800559C0
Struct_8005583C::~Struct_8005583C() {
    fn_80055B5C();
}

// Destroys the actor's clump, and tells whoever's watching it that it's going
inline Struct_80054F74::~Struct_80054F74() {
    if (unk4 != 0) {
        RpClumpDestroy(unk4);
    }
    if (unk64 != 0) {
        unk64(this, 0);
    }
}

// The script of an object
static inline Struct_8004729C* fn_scriptOf(Struct_80021F3C* o) { return o->unk24; }
// The script machine
static inline gmMachine* fn_machine() { return lbl_804E6770; }

// Has callback called with data when s ends
static inline void fn_setCallback(Struct_800477D4* s, void (*callback)(Struct_800477D4*, void*, int), void* data) {
    s->unk54 = callback;
    s->unk58 = data;
}

void fn_8005C370(Struct_800477D4* s, void* data, int x);

// 0x80055B5C
bool Struct_8005583C::fn_80055B5C() {
    if (unk5C == 9) {
        Struct_80175B84* g = fn_80176014();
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
            Struct_8004729C* script = fn_scriptOf(o);
            if (script != 0) {
                if (gmCallScript::BeginObject("OnEvent", &script->unk18, script->fn_8004724C(), true)) {
                    gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
                    gmCallScript::AddParamString("End");
                    gmCallScript::End();
                }
            }
        }
        fn_80059764();
        gmMachine* machine = fn_machine();
        if (machine != 0 && Struct_80023F8C::unk4 != 0 && Struct_80023F8C::unk4->unk24 != 0) {
            gmVariable v;
            v.SetUser(Struct_80023F8C::unk4->unk24->fn_8004724C());
            machine->Signal(v, 0, 0);
        }
        fn_800592A8(8);
        Struct_8010BFDC* view = lbl_804E6A20->fn_first();
        if (view != 0) {
            view->unk24_3 = false;
        }
    }
    unk9C = 0;
    unkA0 = 0;
    unkD0.fn_clear();
    unkE0.fn_clear();
    unsigned int i;
    for (i = 0; i < unkF0.unk4; i++) {
        if (unkF0.unk0[i] != 0) {
            delete unkF0.unk0[i];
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
    unk120.fn_clear();
    unk128.fn_clear();
    // The sounds are stopped before they're deleted
    for (i = 0; i < unk180.unk4; i++) {
        unk180.unk0[i]->fn_8006454C();
        delete unk180.unk0[i];
    }
    unk180.fn_clear();
    for (i = 0; i < unk170.unk4; i++) {
        delete unk170.unk0[i];
    }
    unk170.fn_clear();
    if (unk144 != 0) {
        fn_setCallback(unk144, 0, 0);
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

// 0x80056414
bool Struct_8005583C::fn_80056414(unsigned int flags, const char* names) {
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
            int eq = parts.unk0[i].fn_8009B318('=');
            pair->unk0 = parts.unk0[i].fn_8009AC64(eq);
            int value = eq + 1;
            pair->unk4 = parts.unk0[i].fn_8009ADB4(value);
        }
        if (!fn_800A1AB0("sbloading.fon")) {
            unk99 = true;
            fn_80020510("sbloading.fon");
        }
        return true;
    }
    return false;
}

Struct_80054F74::Struct_80054F74(Struct_8005583C* player) : unk24(player) {
    unk4 = 0;
    unkC = 0;
    unk8 = 0;
    unk10 = 0;
    unk0 = 0.0f;
    unk5A = false;
    unk59 = false;
    unk58 = false;
    unk5B = true;
    Struct_80021F3C* o = unk24->Struct_80023F8C::unk4;
    unk60 = o->unk5C != 0 ? o->unk60[0] : 0;
    unk68 = 0;
    unk64 = 0;
    unk5C = 0.0f;
    unk20 = 0;
}

// A chunk's entry in the scene's file: where it is, how big, and the two sizes it's loaded with
struct Struct_8005660C_Chunk {
    /* 0x00 */ int unk0;
    /* 0x04 */ unsigned int unk4;
    /* 0x08 */ unsigned int unk8;
    /* 0x0C */ unsigned int unkC;
};

// The scene file's header
struct Struct_8005660C_Header {
    /* 0x00 */ unsigned int unk0;
    /* 0x04 */ unsigned int unk4;
    // How many actors, cameras and chunks there are, how long a shot takes at most, and where the
    // set's and the sound's names are
    /* 0x08 */ unsigned int unk8;
    /* 0x0C */ unsigned int unkC;
    /* 0x10 */ unsigned int unk10;
    /* 0x14 */ float unk14;
    /* 0x18 */ unsigned int unk18;
    // The chunks, then the cameras, the sounds, the lights, the actors and the names
    /* 0x1C */ Struct_8005660C_Chunk unk1C[1];
};

// The actors' entries in the scene's file
struct Struct_8005660C_Actor {
    /* 0x00 */ unsigned int unk0;
    /* 0x04 */ unsigned int unk4;
    /* 0x08 */ float unk8;
    /* 0x0C */ unsigned int unkC;
};

// The list's i'th actor
static inline Struct_80054F74* fn_actorAt(const Struct_80009A94<Struct_80054F74*>& list, unsigned int i) {
    Struct_80054F74* actor = list[i];
    return actor;
}

// A world's data
static inline void* fn_dataOf(Struct_8005DF84* world) {
    return world->unk14;
}

// The world an object is in
static inline Struct_8005DF84* fn_world(Struct_80021F3C* o) {
    return o->unk50;
}

// 0x8005660C
void Struct_8005583C::fn_vt2C(float dt) {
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
            Struct_8005660C_Chunk* chunks;
            Struct_8005660C_Chunk* chunk;
            unsigned long* camera;
            Struct_8005660C_Actor* actor;
            unsigned int i;
            Struct_8005660C_Header* header;
            unsigned int* sounds;
            unsigned int* soundNames;
            unsigned int soundCount;
            unsigned int* lights;
            unsigned long* cameras;
            Struct_8005660C_Actor* actors;
            unsigned int lightCount;
            char* names;
            header = (Struct_8005660C_Header*)unk48;
            unk78 = header->unk14;
            chunks = header->unk1C;
            chunk = chunks;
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
            cameras = (unsigned long*)&chunks[header->unk10];
            camera = cameras;
            for (unsigned int k = 0; k < header->unkC; k++, camera++) {
                unkE0.fn_80009A94(*camera);
            }
            sounds = (unsigned int*)(cameras + header->unkC);
            soundCount = sounds[0];
            soundNames = sounds + 2;
            lightCount = soundNames[soundCount * 2];
            lights = soundNames + soundCount * 2 + 1;
            actors = (Struct_8005660C_Actor*)(lights + lightCount);
            actor = actors;
            names = (char*)(actors + header->unk8);
            for (unsigned int j = 0; j < header->unk8; actor++, j++) {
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
                unk140 = names + soundNames[1];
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
                    unk140 = names + soundNames[1];
                }
            }
            Struct_8005DF84* world = fn_world(Struct_80023F8C::unk4);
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
                Struct_8004729C* script = fn_scriptOf(Struct_80023F8C::unk4);
                if (script != 0) {
                    if (gmCallScript::BeginObject("OnEvent", &script->unk18, script->fn_8004724C(), true)) {
                        gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
                        gmCallScript::AddParamString("Begin");
                        gmCallScript::End();
                    }
                }
            }
            void* data;
            if (world != 0 && (data = fn_dataOf(world)) != 0) {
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
                Struct_80054F74* actor = fn_actorAt(unkF0, j);
                void* data;
                if (actor->unk14.unk0 != 0 && actor->unk20 != 0 && (data = actor->unk20->fn_800646D0(actor->unk14.unk0)) != 0) {
                    actor->unk4 = fn_80351C54(data);
                    fn_80176014()->fn_80176220(actor->unk4, 0);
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
        // nothing to do (the original tests for it all the same)
    } else if (state == 8) {
        Struct_8010BFDC* view = lbl_804E6A20->fn_first();
        if (view != 0) {
            if (fn_8010CE40(view)) {
                fn_80057980();
            }
        } else {
            fn_80057980();
        }
    } else if (state == 9) {
        if (!fn_80057C98()) {
            fn_80055B5C();
        } else if (unk128.fn_count() != 0 && fn_shotCount() > 0 && !unk60) {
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
                    unk128.fn_popFront();
                    if (unk128.fn_count() != 0) {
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
                    Struct_800582B4_Shot* shot = unk120.fn_first();
                    for (unsigned int i = 0; i < shot->unk20.unk4; i++) {
                        Struct_80054F74* actor = unkF0.unk0[shot->unk20[i].unk4];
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
                m.flags = 0;
                fn_80057B60(&m);
                Struct_80007C74 at(m.at);
                Struct_80007C74 pos(m.pos);
                at *= 0.2f;
                pos += at;
                const unsigned short* text = 0;
                if (fn_8006E018("1000-230", &text, 0)) {
                    fn_800A1AB0("sbloading.fon");
                    fn_800A3BB8(text, &pos, 1);
                }
            }
        }
        if (lbl_804E67C8->fn_vt70(6, false)) {
            fn_80057884(!unk60);
        }
        if (lbl_804E67C8->fn_vt70(0, false)) {
            fn_80055B5C();
            unk190 = 1;
        } else if (lbl_804E67C8->fn_vt70(3, false)) {
            fn_80055B5C();
            unk190 = 2;
        }
    }
}

// 0x8005775C
bool Struct_8005583C::fn_8005775C() {
    if (unk5C == 9 && fn_shotCount() > 0) {
        if (unk100 != 0) {
            fn_80351788(unk100);
        }
        Struct_800582B4_Shot* shot = unk120.fn_first();
        for (int i = 0; i < shot->unk20.unk4; i++) {
            Struct_80054F74* actor = fn_actorAt(unkF0, shot->unk20.unk0[i].unk4);
            if (actor != 0 && actor->unk4 != 0 && actor->unk10 != 0 && actor->unk10->unk0 &&
                !actor->unk59 && actor->unkC != 0) {
                if (actor->unk10->unk1 && actor->unk5B) {
                    RpHAnimHierarchyUpdateMatrices(actor->unkC);
                }
                RpClumpForAllAtomics(actor->unk4, fn_8005553C, actor);
                fn_80351788(actor->unk4);
            }
        }
    }
    return true;
}

// 0x80057884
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

// 0x80057948
void Struct_8005583C::fn_80057948() {
    fn_800592A8(1);
    unk5C = 8;
}

// 0x80057980
void Struct_8005583C::fn_80057980() {
    gmMachine* const machine = lbl_804E6770;
    if (machine != 0 && Struct_80023F8C::unk4 != 0 && Struct_80023F8C::unk4->unk24 != 0) {
        gmVariable v;
        v.SetUser(Struct_80023F8C::unk4->unk24->fn_8004724C());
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
    Struct_8010BFDC* view = lbl_804E6A20->fn_first();
    if (view != 0) {
        view->unk24_3 = true;
    }
    Struct_800AAD20 lights;
    lights.unk0 = -1;
    for (unsigned int i = 0; i < unk150.unk4 && i < 4; i++) {
        Struct_80021F3C* light = fn_getObject(unk150.unk0[i]);
        if (light != 0) {
            lights.unk0b[i] = static_cast<Struct_8005583C_Light*>(light)->unk78;
        }
    }
    Struct_80175B84* g = fn_80176014();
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

// 0x80057B60
void Struct_8005583C::fn_80057B60(RwMatrixTag* m) {
    fn_80093DFC(m, &unkBC);
    fn_negate(&m->at);
    fn_negate(&m->right);
    m->pos.x = unkB0.x;
    m->pos.y = unkB0.y;
    m->pos.z = unkB0.z;
}

// 0x80057C00
bool Struct_8005583C::fn_80057C00() {
    void* data;
    if (unk104.fn_length() != 0 && (data = Struct_80023F8C::unk4->fn_800646D0(unk104.unk0)) != 0) {
        unk100 = fn_80351C54(data);
        RpClump* set = unk100;
        if (set != 0) {
            fn_80176014()->fn_80176220(set, 0);
            RpClumpForAllAtomics(unk100, fn_80054EF8, 0);
            return true;
        }
    }
    return false;
}

// The cut scene's sound telling it it's ended (3) or been freed (0)
void fn_8005C370(Struct_800477D4* s, void* data, int x);

// Where chunk i's tracks are (its own table, or the one after its header)
static inline unsigned int* fn_tableOf(Struct_8005583C* p, const unsigned int& i) {
    if (((unsigned int*)p->fn_chunk(i)->unk8)[1] != 0) {
        return (unsigned int*)(p->fn_chunk(i)->unk8 + ((unsigned int*)p->fn_chunk(i)->unk8)[1]);
    }
    return (unsigned int*)(p->fn_chunk(i)->unk8 + 8);
}

// 0x80057C98
bool Struct_8005583C::fn_80057C98() {
    Struct_800582B4_Shot* shot;
    bool done = false;
    switch (unk58) {
    case 0: {
        if (unk84 < unkD0.unk4) {
            if (unk128.fn_count() == 0) {
                fn_chunk(unk84)->unk8 = (unsigned char*)unk50;
            } else {
                unsigned int firstIndex = unk128.unk0->value;
                unsigned int lastIndex = unk128.unk4->value;
                if (fn_chunk(firstIndex)->unk8 <= fn_chunk(lastIndex)->unk8) {
                    fn_chunk(unk84)->unk8 = fn_chunk(lastIndex)->unk8 + fn_chunk(lastIndex)->unk4;
                    Struct_80057C98_Chunk* c = &unkD0[unk84];
                    if (c->unk8 + c->unk4 > (unsigned char*)unk50 + unk54) {
                        c->unk8 = (unsigned char*)unk50;
                        c = &unkD0[unk84];
                        if (c->unk8 + c->unk4 > fn_chunk(firstIndex)->unk8) {
                            done = true;
                            break;
                        }
                    }
                } else {
                    fn_chunk(unk84)->unk8 = fn_chunk(lastIndex)->unk8 + fn_chunk(lastIndex)->unk4;
                    Struct_80057C98_Chunk* c = &unkD0[unk84];
                    if (c->unk8 + c->unk4 > fn_chunk(firstIndex)->unk8) {
                        done = true;
                        break;
                    }
                }
            }
            Struct_80057C98_Chunk* c = &unkD0[unk84];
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
            if (((unsigned int*)unkD0[unk84].unk8)[1] != 0) {
                float length = fn_800582B4(unk84);
                unk8C = unk84 - 1 + (unsigned int)ceilf(length / unk78);
                unk88++;
            }
            Struct_80057C98_Chunk* c = &unkD0[unk84];
            unk94 = c->unk8 + c->unkC;
            unk90 = 0;
            c = &unkD0[unk84];
            c->unk4 = c->unkC;
        } else {
            unk90++;
        }
        shot = unk120.unk4;
        unsigned int offset = 0;
        unsigned int size = 0;
        unsigned int* table = 0;
        while (unk90 < shot->unk20.unk4) {
            Struct_800582B4_Track* t = &shot->unk20[unk90];
            if (t->unk8) {
                table = fn_tableOf(this, unk84) + shot->unkC;
                offset = table[t->unk0];
                unsigned int* sizes = table + shot->unk1C;
                size = sizes[t->unk0];
                if (offset != 0) {
                    break;
                }
            }
            unk90++;
        }
        if (unk90 < shot->unk20.unk4) {
            if (size & 0x1F) {
                size >>= 5;
                size++;
                size <<= 5;
            }
            unk44 = unk28.fn_vt20(unk94, offset + unkD0[unk84].unk0, size);
            table[shot->unk20[unk90].unk0] = unk94 - fn_chunk(unk84)->unk8;
            fn_chunk(unk84)->unk4 += size;
            unk94 += size;
            unk58 = 2;
            break;
        }
        unk128.fn_pushBack(unk84);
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
            fn_setCallback(unk144, fn_8005C370, this);
            unk5C = 7;
            unk144->fn_80047BA4();
        } else {
            fn_80057948();
        }
    }
    return unk58 != 3;
}

// 0x800581F8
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
    /* 0x00 */ int unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ unsigned int unk8;
    /* 0x0C */ unsigned int unkC;
    /* 0x10 */ unsigned int unk10;
    /* 0x14 */ unsigned int unk14;
    /* 0x18 */ unsigned int unk18;
    /* 0x1C */ unsigned int unk1C;
    /* 0x20 */ unsigned int unk20[1];
};

// A camera a shot can be filmed by
struct Struct_800582B4_Camera {
    /* 0x0 */ unsigned int unk0; // where its name is
    /* 0x4 */ float unk4;        // how long it films for
};

// The smaller of the two
static inline float fn_min(float a, float b) {
    return a < b ? a : b;
}

// How long camera i of cameras films for
static inline float fn_cameraLength(const Struct_800582B4_Camera* cameras, unsigned int i) {
    return cameras[i].unk4;
}

// An event of a shot in the scene's file
struct Struct_800582B4_FileEvent {
    /* 0x0 */ float unk0;        // when it is
    /* 0x4 */ unsigned int unk4; // where its text is
};

// 0x800582B4
float Struct_8005583C::fn_800582B4(int i) {
    Struct_800582B4_Shot* shot = new Struct_800582B4_Shot;
    shot->unk4 = unk120.unk4;
    shot->unk0 = unk120.fn_end();
    unk120.unk4->unk0 = shot;
    unk120.unk4 = shot;
    Struct_800582B4_Data* data = (Struct_800582B4_Data*)fn_chunk(i)->unk8;
    unsigned int j;
    char* base = (char*)fn_chunk(i)->unk8;
    char* names = base + data->unk1C;
    unsigned int* entries = data->unk20;
    shot->unk1C = 0;
    shot->unk20.fn_resize(data->unk8);
    for (j = 0; j < data->unk8; j++) {
        unsigned int* e = (unsigned int*)(fn_chunk(i)->unk8 + entries[j]);
        const char* name = names + e[0];
        unsigned int* choices = e + 2;
        shot->unk20[j].unk0 = 0;
        shot->unk20[j].unk4 = 0;
        Struct_8009A2A8 which;
        if (e[1] == 1) {
            shot->unk20[j].unk0 = shot->unk1C;
        } else {
            which = fn_800581F8(name);
            for (unsigned int k = 0; k < e[1]; k++) {
                Struct_8009A2A8 s(names + choices[k]);
                if (s.fn_length() == 0 || strcmp(s.unk0, which.unk0) == 0) {
                    shot->unk20[j].unk0 = shot->unk1C + k;
                    break;
                }
            }
        }
        for (unsigned int k = 0; k < unkF0.unk4; k++) {
            if (strcmp(unkF0.unk0[k]->unk18.unk0, name) == 0 &&
                strcmp(unkF0.unk0[k]->unk1C.unk0, which.unk0) == 0) {
                shot->unk20[j].unk4 = k;
                break;
            }
        }
        shot->unk20[j].unk8 = e[1] > 1;
        shot->unk1C += e[1];
    }
    Struct_800582B4_Camera* cameras = (Struct_800582B4_Camera*)(entries + data->unk8);
    shot->unkC = data->unkC;
    shot->unk8 = 0;
    Struct_8009A2A8 camera(names + data->unk14);
    if (camera.fn_length() != 0) {
        const Struct_8009A2A8& swap = fn_800581F8(camera.unk0);
        for (unsigned int k = 0; k < shot->unkC; k++) {
            Struct_8009A2A8 s(names + cameras[k].unk0);
            if (strcmp(s.unk0, swap.unk0) == 0) {
                shot->unk8 = k;
                break;
            }
        }
    }
    float length = fn_min(3.4028235e38f, fn_cameraLength(cameras, shot->unk8));
    unsigned int* sounds = (unsigned int*)(cameras + shot->unkC);
    shot->unk14 = data->unk10;
    shot->unk10 = 0;
    Struct_8009A2A8 sound(names + data->unk18);
    if (sound.fn_length() != 0) {
        Struct_8009A2A8 swap(fn_800581F8(sound.unk0));
        for (unsigned int k = 0; k < shot->unk14; k++) {
            Struct_8009A2A8 s(names + sounds[k]);
            if (strcmp(s.unk0, swap.unk0) == 0) {
                shot->unk10 = k;
                break;
            }
        }
    }
    unsigned int* events = (unsigned int*)(fn_chunk(i)->unk8 + (sounds + shot->unk14)[shot->unk10]);
    unsigned int n = events[0];
    shot->unk30.fn_resize(n);
    Struct_800582B4_FileEvent* list = (Struct_800582B4_FileEvent*)(events + 1);
    for (j = 0; j < n; j++) {
        shot->unk30.unk0[j].unk0 = list[j].unk0;
        shot->unk30.unk0[j].unk4 = names + list[j].unk4;
    }
    shot->unk18 = length;
    return length;
}

// An actor's animation data in a shot
struct Struct_800588BC_Data {
    /* 0x00 */ int unk0;
    /* 0x04 */ unsigned int unk4;
    /* 0x08 */ int unk8;
    /* 0x0C */ int unkC;
    /* 0x10 */ int unk10;
    /* 0x14 */ int unk14;
    /* 0x18 */ int unk18;
    /* 0x1C */ int unk1C;
    /* 0x20 */ float unk20;
    /* 0x24 */ int unk24[1];
};

// The UV animations' data: how many, then each one's key count and keys
struct Struct_800588BC_UV {
    /* 0x00 */ unsigned int unk0;
    /* 0x04 */ struct Entry {
        /* 0x00 */ int unk0;
        /* 0x04 */ void* unk4;
    }* unk4;
};

// 0x800588BC
bool Struct_8005583C::fn_800588BC(float t) {
    unsigned int chunk = unk128.unk0->value;
    unsigned int* data = (unsigned int*)fn_chunk(chunk)->unk8;
    unsigned int* table;
    Struct_80054F74* actor;
    unsigned int i;
    unsigned int offset = data[1];
    if (offset != 0) {
        if (unk128.unk0->value != 0) {
            unk80++;
            Struct_800582B4_Shot* old = unk120.unk0;
            if (old == unk120.fn_end()) {
                old = 0;
            } else {
                old->unk0->unk4 = old->unk4;
                old->unk4->unk0 = old->unk0;
            }
            if (old != 0) {
                delete old;
            }
            unk70 = unk74;
        }
        unk7C = unk74 + unk120.unk0->unk18;
        table = (unsigned int*)(fn_chunk(chunk)->unk8 + offset);
    } else {
        table = data + 2;
    }
    Struct_800582B4_Shot* shot = unk120.fn_first();
    unk108 = (float*)(fn_chunk(chunk)->unk8 + table[shot->unk8]);
    unk10C = (Struct_80058ED4_Key*)(unk108 + 3);
    unsigned int* anims = table + shot->unkC;
    for (i = 0; i < shot->unk20.unk4; i++) {
        Struct_800588BC_Anim* anim = &unk110[shot->unk20[i].unk4];
        anim->unk1 = false;
        anim->unk1C = 0;
        anim->unk20 = 0;
        anim->unk24 = 0;
        unsigned int offset = anims[shot->unk20[i].unk0];
        if (offset == 0) {
            anim->unk0 = false;
            continue;
        }
        Struct_800588BC_Data* d = (Struct_800588BC_Data*)(unkD0[chunk].unk8 + offset);
        anim->unk0 = true;
        if (d->unk4 & 2) {
            anim->unk1 = true;
            int* frames = d->unk24;
            anim->unk4.interpInfo = fn_8037C88C(d->unk10);
            anim->unk4.numFrames = d->unk14;
            anim->unk4.flags = 0;
            anim->unk4.duration = d->unk20;
            anim->unk4.pFrames = frames;
            anim->unk4.customData = 0;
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
            unsigned int k;
            unsigned int n = uv->unk0;
            uv->unk4 = (Struct_800588BC_UV::Entry*)(uv + 1);
            char* keys = (char*)(uv->unk4 + n);
            int index = 0;
            for (k = 0; k < n; k++) {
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
    unk74 = fn_lesser(unk68 + unk78, unk7C);
    unsigned int flags;
    fn_80058ED4(&flags);
    for (i = 0; i < shot->unk20.unk4; i++) {
        int index = shot->unk20[i].unk4;
        actor = unkF0[index];
        if (actor == 0) {
            continue;
        }
        Struct_800588BC_Anim* anim = &unk110[index];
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
        unkF0.unk0[shot->unk20[i].unk4]->fn_80055588(t, true, flags);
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

// Puts o in the room it's in after moving from one point to another
static inline void fn_moveRoom(Struct_80021F3C* o, const Struct_80007C74& from, const Struct_80007C74& to) {
    if (o->unk5C != 0) {
        Struct_8006E550* was = o->unk60[0];
        Struct_8006E550* room = lbl_804E67C8->unk58->fn_8001EEA8(was, from, to);
        if (was != room) {
            o->fn_80023250(&room, 1);
        }
    }
}

// x, kept between lo and hi
static inline float fn_limit(const float& x, const float& lo, const float& hi) {
    if (x < lo) {
        return lo;
    }
    if (x > hi) {
        return hi;
    }
    return x;
}

// 0x80058ED4
bool Struct_8005583C::fn_80058ED4(unsigned int* flags) {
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
            float ta = a->unk4;
            float u = t - ta;
            Struct_80007C74 pb(b->unk8);
            RtQuat qb;
            fn_copyQuat(qb, b->unk14);
            float rollB = 360.0f * (3.0518509e-05f * b->unk2);
            float s = u / (b->unk4 - ta);
            s = fn_limit(s, lbl_804E55A8, lbl_804E55AC);
            fn_lerp(unkB0, pa, pb, s);
            fn_800973CC(&unkBC, &qa, &qb, s);
            unkCC = s * (rollB - rollA) + rollA;
            unkCC = 0.017453292f * unkCC;
        }
    }
    Struct_80021F3C* camera = fn_getObject(unk14C);
    if (camera != 0) {
        Struct_80031DC8_Matrix m;
        m.flags = 0;
        fn_80057B60(&m);
        static_cast<Struct_80023FF8*>(camera)->fn_80024A28(unkCC);
        fn_moveRoom(camera, unkA4, unkB0);
        RwFrameTransform(camera->unk6C, &m, 0);
    }
    return true;
}

// Sets a colour
static inline void fn_setColour(RwRGBAReal* c, float r, float g, float b, float a) {
    c->red = r;
    c->green = g;
    c->blue = b;
    c->alpha = a;
}

// Fades the screen with the given colour over t
static inline void fn_fade(Struct_8010BFDC* view, float t, float a) {
    RwRGBAReal c;
    fn_setColour(&c, 0.0f, 0.0f, 0.0f, a);
    fn_8010CC1C(view, t, &c, 0);
}

// Fades the screen from its colour
static inline void fn_fadeFromClear(Struct_8010BFDC* view, float t) {
    RwRGBAReal c;
    fn_setColour(&c, 0.0f, 0.0f, 0.0f, 0.0f);
    if (fn_8010D39C(view, &c)) {
        c.alpha = 0.0f;
    }
    fn_8010CC1C(view, t, &c, 0);
}

static inline void fn_fadeFrom(Struct_8010BFDC* view, float t) {
    fn_fadeFromClear(view, t);
}

// 0x800592A8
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
    /* 0x00 */ unsigned int unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ RwMatrixTag unk8;
    /* 0x48 */ const char* unk48;
    /* 0x4C */ const char* unk4C;
    /* 0x50 */ const char* unk50;
    /* 0x54 */ int unk54;
    /* 0x58 */ int unk58;
    /* 0x5C */ int unk5C;
    /* 0x60 */ int unk60;
    /* 0x64 */ float unk64;
    /* 0x68 */ float unk68;
    /* 0x6C */ float unk6C;
    /* 0x70 */ float unk70;
    /* 0x74 */ float unk74;
    /* 0x78 */ const char* unk78;
    /* 0x7C */ bool unk7C;
};

// 0x80059500
bool Struct_8005583C::fn_80059500() {
    Struct_80026928* o = static_cast<Struct_80026928*>(Struct_80023F8C::unk4);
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
    m.flags = 0;
    fn_80057B60(&m);
    memcpy(&data.unk8, &m, sizeof(data.unk8));
    data.unk60 = 0;
    data.unk64 = 60.0f;
    data.unk68 = 0.0f;
    data.unk6C = 0.0f;
    data.unk70 = o->unk70;
    data.unk74 = o->unk74;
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

// 0x80059764
bool Struct_8005583C::fn_80059764() {
    Struct_80023FF8* camera = static_cast<Struct_80023FF8*>(fn_getObject(unk14C));
    if (camera != 0) {
        if (camera->unkA0 != 0) {
            camera->unkA0->fn_8010C9A0(0.0f);
        }
        camera->fn_vt20();
        unk14C.unk0 = 0;
        return true;
    }
    unk14C.unk0 = 0;
    return false;
}

// 0x80059810
// The name an effect made by a cut scene gets
Struct_8009A2A8 Struct_8005583C::fn_80059810(const Struct_8009A2A8& name) {
    return "TMP_" + name.fn_8009B800();
}

// 0x80059868
bool Struct_8005583C::fn_80059868(float t0, float t1) {
    Struct_800582B4_Shot* shot = unk120.fn_first();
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
static inline void fn_rotateX(RwMatrixTag& m, float deg) {
    float a = 0.017453292f * deg;
    float s = sinf(a);
    float c = cosf(a);
    float x = m.up.x;
    m.up.x = m.up.x * c + m.at.x * s;
    m.at.x = x * -s + m.at.x * c;
    float y = m.up.y;
    m.up.y = m.up.y * c + m.at.y * s;
    m.at.y = y * -s + m.at.y * c;
    float z = m.up.z;
    m.up.z = m.up.z * c + m.at.z * s;
    m.at.z = z * -s + m.at.z * c;
}

static inline void fn_rotateY(RwMatrixTag& m, float deg) {
    float a = 0.017453292f * deg;
    float s = sinf(a);
    float c = cosf(a);
    float x = m.right.x;
    m.right.x = m.right.x * c + m.at.x * -s;
    m.at.x = x * s + m.at.x * c;
    float y = m.right.y;
    m.right.y = m.right.y * c + m.at.y * -s;
    m.at.y = y * s + m.at.y * c;
    float z = m.right.z;
    m.right.z = m.right.z * c + m.at.z * -s;
    m.at.z = z * s + m.at.z * c;
}

static inline void fn_rotateZ(RwMatrixTag& m, float deg) {
    float a = 0.017453292f * deg;
    float s = sinf(a);
    float c = cosf(a);
    float x = m.right.x;
    m.right.x = m.right.x * c + m.up.x * s;
    m.up.x = x * -s + m.up.x * c;
    float y = m.right.y;
    m.right.y = m.right.y * c + m.up.y * s;
    m.up.y = y * -s + m.up.y * c;
    float z = m.right.z;
    m.right.z = m.right.z * c + m.up.z * s;
    m.up.z = z * -s + m.up.z * c;
}

// Sets m to the identity rotation
static inline void fn_identity(RwMatrixTag& m) {
    m.right.x = 1.0f;
    m.up.x = 0.0f;
    m.at.x = 0.0f;
    m.pos.x = 0.0f;
    m.right.y = 0.0f;
    m.up.y = 1.0f;
    m.at.y = 0.0f;
    m.pos.y = 0.0f;
    m.right.z = 0.0f;
    m.up.z = 0.0f;
    m.at.z = 1.0f;
    m.pos.z = 0.0f;
    m.flags = 0;
    m.pad1 = 0;
    m.pad2 = 0;
    m.pad3 = 0;
}

// 0x80059940
void Struct_8005583C::fn_80059940(const char* args) {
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
            Struct_80007C74 pos(atof(parts.unk0[1].unk0), atof(parts.unk0[2].unk0), atof(parts.unk0[3].unk0));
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
            m.pos.x = pos.x;
            m.pos.y = pos.y;
            m.pos.z = pos.z;
            if (fx->unk5C != 0) {
                Struct_80007C74 from(fx->unk6C->unk10.pos);
                Struct_8006E550* was = fx->unk60[0];
                Struct_8006E550* room = lbl_804E67C8->unk58->fn_8001EEA8(was, from, pos);
                if (room != was) {
                    fx->fn_80023250(&room, 1);
                }
            }
            m.flags &= ~0x20000;
            RwFrameTransform(fx->unk6C, &m, 0);
        }
    }
}

// 0x80059E14
void Struct_8005583C::fn_80059E14(const char* args) {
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
            Struct_80054F74_Links::Node* link = actor->unk28.fn_add();
            link->value.unk0 = fx->unk58;
            link->value.unk4 = RpHAnimIDGetIndex(actor->unkC, fn_800AE10C(bone));
            if (parts.unk4 > 3) {
                link->value.unk8 = parts.unk0[3];
            }
        }
    }
}

// 0x8005A09C
void Struct_8005583C::fn_8005A09C(const char* args) {
    int len = strlen(args);
    if (*args != '(' || args[len - 1] != ')') {
        return;
    }
    Struct_8009A2A8 s(args + 1, len - 2);
    Struct_8004C728 parts;
    s.fn_8009A374(&parts, ',', true);
    if (parts.unk4 < 1 || parts.unk4 > 3) {
        return;
    }
    Struct_80054F74_Links::Node* link;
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
                id = RpHAnimIDGetIndex(unkF0[i]->unkC, fn_800AE10C(bone));
            }
            if (parts.unk4 < 3 || bone != 0) {
                for (link = unkF0.unk0[i]->unk28.unk0; link != 0; fn_nextLink(link)) {
                    if (strcmp(link->value.unk8.unk0, parts.unk0[0].unk0) == 0 &&
                        (bone == 0 || id == link->value.unk4)) {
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

// 0x8005A30C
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
    fn_setColour(&c, 0.0f, 0.0f, 0.0f, 1.0f);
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

// A number in a script's arguments
static inline float fn_float(const char* s) { return atof(s); }

inline void Struct_8005583C::fn_updateEffects() {
    for (unsigned int i = 0; i < unk160.unk4; i++) {
        Struct_80021F3C* fx = fn_getObject(unk160.unk0[i]);
        if (fx != 0) {
            fx->fn_vt48();
        }
    }
}

// 0x8005A540
void Struct_8005583C::fn_8005A540(const char* args) {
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
        float z = atof(parts.unk0[3].unk0);
        m.pos.x = x;
        m.pos.y = y;
        m.pos.z = z;
        m.flags &= ~0x20000;
        RwFrameTransform(light->unk6C, &m, 0);
        fn_updateEffects();
        return;
    }
}

// 0x8005A820
void Struct_8005583C::fn_8005A820(const char* args) {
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
        float px = m.pos.x;
        float py = m.pos.y;
        float pz = m.pos.z;
        float rx = atof(parts.unk0[1].unk0);
        float ry = atof(parts.unk0[2].unk0);
        float rz = atof(parts.unk0[3].unk0);
        fn_identity(m);
        fn_rotateX(m, rx);
        fn_rotateY(m, ry);
        fn_rotateZ(m, rz);
        m.pos.x = px;
        m.pos.y = py;
        m.pos.z = pz;
        m.flags &= ~0x20000;
        RwFrameTransform(light->unk6C, &m, 0);
        return;
    }
}

// Sets a light's color
inline bool Struct_8005583C::fn_setLightColor(const char* args) {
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
    unsigned int n = atoi(parts.unk0[0].unk0);
    Struct_80021F3C* light;
    if (n != 0 && n <= unk150.unk4 && (light = fn_findObject(unk150.unk0[n - 1])) != 0) {
        float b = fn_float(parts.unk0[3].unk0);
        float g = fn_float(parts.unk0[2].unk0);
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
    unsigned int n = atoi(parts.unk0[0].unk0);
    Struct_80021F3C* light;
    if (n != 0 && n <= unk150.unk4 && (light = fn_findObject(unk150.unk0[n - 1])) != 0) {
        static_cast<Struct_80027490*>(light)->fn_80027780(atof(parts.unk0[1].unk0));
        fn_updateEffects();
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
    if (0.0f < nearZ && nearZ < farZ) {
        Struct_80023FF8* camera = static_cast<Struct_80023FF8*>(fn_getObject(unk14C));
        if (camera != 0) {
            camera->unk80 = nearZ;
            camera->unk84 = farZ;
        }
    }
}

// Turns the fog on, with its color and distance
inline void Struct_8005583C::fn_enableFog(const char* args) {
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
    float r = fn_float(parts.unk0[0].unk0);
    float g = fn_float(parts.unk0[1].unk0);
    float b = fn_float(parts.unk0[2].unk0);
    unk194 = true;
    float scale = 255.0f;
    unk19C_argb[1] = (unsigned char)(scale * r);
    unk19C_argb[2] = (unsigned char)(scale * g);
    unk19C_argb[3] = (unsigned char)(scale * b);
    unk19C_argb[0] = (unsigned char)scale;
    unk198 = atof(parts.unk0[3].unk0);
}

// Attaches the object the arguments name to the camera
static inline void fn_attachCameraObject(Struct_8005583C* player, const char* args) {
    int len = strlen(args);
    if (*args == '(' && args[len - 1] == ')') {
        Struct_8009A2A8 s(args + 1, len - 2);
        Struct_8004C728 parts;
        s.fn_8009A374(&parts, ',', true);
        if (parts.unk4 != 2) {
            return;
        }
        Struct_80021F3C* o = player->Struct_80023F8C::unk4->unk50->fn_8005E4E0(parts.unk0[0].unk0);
        if (o != 0 && o->Struct_8006440C::unk10) {
            player->unk160.fn_80009A94(o->unk58);
            Struct_80021F3C* camera = fn_findObject(player->unk14C);
            if (camera != 0) {
                camera->fn_80022E30()->fn_8002D240(o->fn_80022E30(), 0);
                float z = atof(parts.unk0[1].unk0);
                Struct_80031DC8_Matrix m = o->fn_matrix();
                m.pos.x = 0.0f;
                m.pos.y = 0.0f;
                m.pos.z = z;
                m.flags &= ~0x20000;
                RwFrameTransform(o->unk6C, &m, 0);
            }
        }
    }
}

// SetUVAnimFrame(name,frame): shows every actor's named UV animation at that frame (30 a second)
static inline void fn_setUVAnimFrame(Struct_8005583C* player, const char* args) {
    char* comma;
    if (*args == '(' && (comma = strchr(args, ',')) != 0) {
        *comma = '\0';
        const char* anim = args + 1;
        float frame = 0.033333335f * (float)atof(comma + 1);
        Struct_800582B4_Shot* shot = player->unk120.fn_first();
        for (unsigned int i = 0; i < shot->unk20.unk4; i++) {
            Struct_80054F74* actor = player->fn_actors()[shot->unk20[i].unk4];
            if (actor != 0 && actor->unk4 != 0) {
                fn_800AC244(actor->unk4, anim, frame);
            }
        }
        *comma = ',';
    }
}

// 0x8005ACB0
bool Struct_8005583C::fn_8005ACB0(const char* event) {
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
            Struct_80023FF8* camera = static_cast<Struct_80023FF8*>(fn_getObject(unk14C));
            if (camera != 0 && camera->unk5C != 0) {
                Struct_8006E550* room = Struct_80023F8C::unk4->unk50->fn_8005DF84(arg.unk0);
                Struct_8006E550* was = camera->unk60[0];
                if (room != 0 && room != was) {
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
                    Struct_80054F74_Links::Node* link = actor->unk28.fn_add();
                    link->value.unk0 = o->unk58;
                    link->value.unk4 = RpHAnimIDGetIndex(actor->unkC, fn_800AE10C(bone));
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
                    for (Struct_80054F74_LinkIter it(actor); it.unk0 != 0; it.fn_next()) {
                        if (it.unk0->value.unk0.unk0 == o->unk58.unk0) {
                            actor->fn_unlink(it.unk0);
                            break;
                        }
                    }
                }
            }
        } else if (strcmp(name.unk0, "OnEvent") == 0) {
            {
                Struct_8004729C* script = fn_scriptOf(Struct_80023F8C::unk4);
                if (script != 0) {
                    if (gmCallScript::BeginObject("OnEvent", &script->unk18, script->fn_8004724C(), true)) {
                        gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
                        gmCallScript::AddParamString(arg.unk0);
                        gmCallScript::End();
                    }
                }
            }
        } else if (strncmp(event, "SetUVAnimFrame", strlen("SetUVAnimFrame")) == 0) {
            fn_setUVAnimFrame(this, event + strlen("SetUVAnimFrame"));
            return true;
        } else if (strncmp(event, "AttachCameraObject", strlen("AttachCameraObject")) == 0) {
            fn_attachCameraObject(this, event + strlen("AttachCameraObject"));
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

// 0x8005C2D4
Struct_80054F74* Struct_8005583C::fn_8005C2D4(const char* name) {
    for (unsigned int i = 0; i < unkF0.unk4; i++) {
        if (unkF0.unk0[i] != 0 && strcmp(unkF0.unk0[i]->unk18.unk0, name) == 0) {
            return unkF0.unk0[i];
        }
    }
    return 0;
}

// 0x8005C370
void fn_8005C370(Struct_800477D4* s, void* data, int x) {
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

// 0x8005C3B0
// CutScenePlay(flags, names): plays the object's cut scene, with flags a string of four '0's and
// '1's (all set by default) and names a list of "name=other" swaps; whether it started
int fn_8005C3B0(gmThread* a_thread) {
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

// 0x8005C53C
// GetPlaybackEndStatus(): how the object's cut scene ended (0 if it isn't a cut scene object)
int fn_8005C53C(gmThread* a_thread) {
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

// 0x8005C630
void Struct_8005583C::fn_8005C630() {
    lbl_804E6770->RegisterTypeLibrary(lbl_804E6800, lbl_80394388, 2);
}
