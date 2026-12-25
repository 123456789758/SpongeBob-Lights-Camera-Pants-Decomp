// The file name is made up (the original's isn't known).
// The collision parts: releasing one, and making one for an object, with a trigger or with the box,
// sphere or mesh its data asks for; keeping its collision object and the object's frame together,
// switching it on and off, and putting it in the world's collision world. Then the scripts' side:
// whether two parts touched, the scripts' collision functions (ICollideType, ICollideEnable,
// ICollideGetFloorName, ICollideIsInTrigger, ICollideIgnore, ICollideEnableGM), and telling an
// object's script when its collision object touches something (OnReact) or is crushed (OnSquash).
// The names are made up.
// NON-MATCHING: fn_80030B20..fn_vt20 match (but for 2); fn_80030BD8 (59%, its matrix copy is loaded
// whole into registers) and fn_80030538/fn_80030604/fn_vt14/fn_80031448/fn_80031734 (92-98%) don't.
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/objects/parts/unk_80031170.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/physics/unk_80013D40.h"
#include "engine/physics/unk_8001EBCC.h"
#include "engine/physics/unk_8000A5E0.h"
#include "engine/physics/unk_8000AB58.h"
#include "engine/physics/unk_8000B398.h"
#include "engine/physics/unk_8000B700.h"
#include "engine/physics/unk_8000B97C.h"
#include "engine/physics/unk_8000BE94.h"
#include "engine/objects/parts/unk_80039F30.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/memory/unk_8009597C.h"
#include "game/rendering/unk_800AD704.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <new>

// The scripts' type for objects
extern gmType lbl_804E6800;

inline Struct_80007C74::Struct_80007C74() {}

void Struct_80030D80::fn_vt0C() {
    if (unk14->unk4C != 0) {
        unk14->unk4C->fn_800145E8(unk14);
    }
    unk14->~Struct_80009DAC();
    this->~Struct_80030D80();
    fn_80095A24(this);
}

// A new collision part for o, with its collision object (a T, aligned to align) in the same block
// after it
template <class T>
static inline Struct_80030D80* fn_newPart(Struct_80021F3C* o, unsigned int align, bool touchScript) {
    void* mem = fn_800959F4(sizeof(Struct_80030D80) + sizeof(T) + align, 0);
    unsigned int at = ((unsigned int)mem + sizeof(Struct_80030D80) + align - 1) & ~(align - 1);
    Struct_80030D80* p = (Struct_80030D80*)mem;
    new (p) Struct_80030D80;
    T* c = (T*)at;
    new (c) T;
    p->fn_vt10(o);
    p->unk14 = c;
    c->unkC = p;
    if (touchScript) {
        c->unk14 = fn_80031734;
    }
    return p;
}

Struct_80030D80* fn_80030538(Struct_80021F3C* o) {
    // NON-MATCHING: register moves; register allocation (1 fewer instruction than the original)
    return fn_newPart<Struct_8000BE94>(o, 8, false);
}

// The data a collision part is made from: its group (0-9), its shape (a box, sphere, mesh or moving
// mesh), how it collides, its size, whether it's in the collision world, and its masks
struct Struct_80030604 {
    int unk0;
    int unk4;
    int unk8;
    int unkC;
    Struct_80007C74 unk10;
    unsigned char unk1C;
    unsigned char unk1D;
    unsigned char unk1E;
    int unk20;
    int unk24;
};

Struct_80030D80* fn_80030604(Struct_80021F3C* o, void* data, RwMatrix* m) {
    // NON-MATCHING: register moves, branch layout; register allocation (integer and float), stack layout (3 more instructions than the original)
    Struct_80030604* d = (Struct_80030604*)data;
    Struct_80030D80* p = 0;
    switch (d->unk8) {
    case 0: {
        p = fn_newPart<Struct_8000A5E0>(o, 8, true);
        Struct_8000A5E0* box = static_cast<Struct_8000A5E0*>(p->unk14);
        Struct_80007C74 extent(d->unk10);
        box->fn_8000A684(&extent);
        // Its center is half its height up
        p->unk8.y = d->unk10.y;
        p->unk8.x = 0.0f;
        p->unk8.z = 0.0f;
        Struct_80007C74 at(m->unk30.x + p->unk8.x, m->unk30.y + p->unk8.y, m->unk30.z + p->unk8.z);
        box->fn_80009ECC(&at);
        break;
    }
    case 1: {
        p = fn_newPart<Struct_8000B97C>(o, 8, true);
        Struct_8000B97C* sphere = static_cast<Struct_8000B97C*>(p->unk14);
        sphere->fn_8000BA20(d->unk10.x);
        p->unk8.y = d->unk10.y;
        p->unk8.x = 0.0f;
        p->unk8.z = 0.0f;
        Struct_80007C74 at(m->unk30.x + p->unk8.x, m->unk30.y + p->unk8.y, m->unk30.z + p->unk8.z);
        sphere->fn_80009ECC(&at);
        break;
    }
    case 2:
        p = fn_newPart<Struct_8000AB58>(o, 16, true);
        break;
    case 3:
        p = fn_newPart<Struct_8000B398>(o, 16, true);
        if (d->unk1E) {
            static_cast<Struct_8000B398*>(p->unk14)->unk130 = true;
        }
        break;
    }
    if (p == 0) {
        return 0;
    }
    int group = 0;
    int x = d->unk20;
    int y = d->unk24;
    switch (d->unk4) {
    case 0:
        group = 1;
        break;
    case 1:
        group = 2;
        break;
    case 2:
        group = 4;
        break;
    case 3:
        group = 8;
        break;
    case 4:
        group = 0x10;
        break;
    case 5:
        group = 0x20;
        break;
    case 6:
        group = 0x40;
        break;
    case 7:
        group = 0x80;
        break;
    case 8:
        group = 0x100;
        break;
    case 9:
        group = 0x200;
        break;
    }
    p->unk14->unk58 = group;
    p->unk14->unk5C = x;
    p->unk14->unk60 = y;
    switch (d->unkC) {
    case 0:
        p->unk14->unk10 = 0;
        break;
    case 1:
        p->unk14->unk10 = 1;
        break;
    case 2:
        p->unk14->unk10 = 2;
        break;
    case 3:
        p->unk14->unk10 = 3;
        break;
    case 4:
        p->unk14->unk10 = 4;
        break;
    default:
        p->unk14->unk10 = 0;
        break;
    }
    p->unk18 = d->unk1C != 0;
    return p;
}

// The offset of an atomic's collision plugin data
extern int lbl_804E6944;

// The collision data in an atomic's plugin data
struct Struct_804E6944 {
    int unk0;
    Struct_8000C478* unk4;
};

// The engine's transforms are laid out as RenderWare's matrices
static inline const Struct_80007BC8* fn_transform(const RwMatrix* m) {
    return reinterpret_cast<const Struct_80007BC8*>(m);
}

bool Struct_80030D80::fn_80030B20(const RwMatrix* m) {
    Struct_80009DAC* o = unk14;
    if (o->unk4C == 0) {
        switch (o->unk48) {
        case 3:
        case 5:
            static_cast<Struct_8000AB58*>(o)->fn_8000B188(fn_transform(m));
            break;
        default:
            Struct_80007C74 p(m->unk30.x + unk8.x, m->unk30.y + unk8.y, m->unk30.z + unk8.z);
            unk14->fn_80009ECC(&p);
            break;
        }
        return true;
    }
    return false;
}

bool Struct_80030D80::fn_80030BD8(RwMatrix* m, bool axes, bool noMove) {
    // NON-MATCHING: the original loads the whole matrix (into r21-r28 and the volatile
    // registers) before storing its copy; ours copies it two words at a time.
    if (unk14->unk4C == 0) {
        m->unkC &= ~0x20000;
        RwFrameTransform(unk4->unk6C, m, 0);
        return true;
    }
    if (axes) {
        // m's axes, at the frame's position
        RwMatrix t __attribute__((aligned(16)));
        t = *m;
        t.unkC &= ~0x20000;
        t.unk30 = unk4->unk6C->unk10.unk30;
        RwFrameTransform(unk4->unk6C, &t, 0);
    }
    Struct_80009DAC* o = unk14;
    switch (o->unk48) {
    case 5:
        return static_cast<Struct_8000B398*>(o)->fn_8000B640(fn_transform(m));
    }
    if (noMove) {
        return true;
    }
    Struct_80007C74 p(m->unk30.x + unk8.x, m->unk30.y + unk8.y, m->unk30.z + unk8.z);
    return o->fn_80009F0C(&p);
}

void Struct_80030D80::fn_80030D80() {
    Struct_80009DAC* c = unk14;
    Struct_80021F3C* o = unk4;
    switch (c->unk48) {
    case 5:
        fn_800AD7AC(o->unk6C, reinterpret_cast<const RwMatrix*>(&static_cast<Struct_8000B398*>(c)->unkA0), 0);
        break;
    default:
        RwV3d p;
        p.x = c->unk30.x - unk8.x;
        p.y = c->unk30.y - unk8.y;
        p.z = c->unk30.z - unk8.z;
        fn_800AD704(o->unk6C, &p);
        break;
    }
    o->fn_vt48();
}

bool Struct_80030D80::fn_vt14() {
    // NON-MATCHING: the mesh and the collision data are in each other's registers.
    // The collision data of the object's model
    Struct_8000C478* data = 0;
    Struct_80042090* model = unk4->unk38;
    if (model != 0) {
        void* atomic = model->fn_vt58();
        if (atomic != 0) {
            data = ((Struct_804E6944*)((char*)atomic + lbl_804E6944))->unk4;
        }
    }
    Struct_80009DAC* o = unk14;
    switch (o->unk48) {
    case 3:
    case 5: {
        Struct_8000AB58* mesh = static_cast<Struct_8000AB58*>(o);
        if (data != 0) {
            mesh->fn_8000B118(data);
            mesh->fn_8000B188(fn_transform(RwFrameGetLTM(unk4->unk6C)));
            unk8 = mesh->unk120;
        } else {
            unk4->fn_8002294C();
            return false;
        }
        break;
    }
    }
    if (unk18 && unk4->unk5C != 0) {
        // The object's room is the key
        unk4->unk50->unk58->fn_80014234(unk14, (unsigned int)unk4->unk60[0], false);
    }
    return true;
}

void Struct_80030D80::fn_vt18() {
    if (unk14->unk4C != 0) {
        unk14->unk4C->fn_800145E8(unk14);
    }
    Struct_80009DAC* o = unk14;
    switch (o->unk48) {
    case 2:
        static_cast<Struct_8000B700*>(o)->fn_8000B7C0(0);
        break;
    case 3:
    case 5:
        static_cast<Struct_8000AB58*>(o)->fn_8000B118(0);
        break;
    }
}

bool Struct_80030D80::fn_vt20(bool in) {
    if (in == unk18) {
        return true;
    }
    Struct_80021F3C* o = unk4;
    if (o == 0 || o->unk5C == 0) {
        return false;
    }
    unsigned int key = (unsigned int)o->unk60[0];
    Struct_80009DAC* c = unk14;
    Struct_8001ED98* world = o->unk50->unk58;
    if (in) {
        unk18 = true;
        if (c->unk4C == 0) {
            fn_80030B20(RwFrameGetLTM(o->unk6C));
            // Put somewhere free near it (if it's a sphere or a box), else where it is
            Struct_80007C74 pad(1.0f, 2.0f, 1.0f);
            if (!world->fn_80014390(c, &pad, key)) {
                world->fn_80014234(c, key, false);
            }
        }
    } else {
        unk18 = false;
        if (c->unk4C != 0) {
            world->fn_800145E8(c);
        }
    }
    return true;
}

bool fn_80031170(Struct_80030D80* a, Struct_80030D80* b) {
    if (a->unk14 != 0 && b != 0 && b->unk14 != 0) {
        for (Struct_8000A0B4* c = a->unk14->fn_8000A0B4(); c != 0; c = c->unk2C) {
            if (c->unk0.unk24 == b->unk14 || c->unk28 == b->unk14) {
                return true;
            }
        }
    }
    return false;
}

// The object's collision part
static inline Struct_80030D80* fn_collisionPart(Struct_80021F3C* o) {
    return o->unk2C;
}

// ICollideType(): whether the object has a collision part
int fn_800311F4(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0) {
        if (o->unk2C != 0) {
            a_thread->PushInt(1);
        } else {
            a_thread->PushInt(0);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// ICollideEnable(on = 1): puts the object's collision object in the collision world, or takes it
// out
int fn_80031294(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0) {
        int on = a_thread->ParamInt(0, 1);
        Struct_80030D80* p = fn_collisionPart(o);
        if (p != 0 && p->fn_vt20(on != 0)) {
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// ICollideGetFloorName(): the name of the object the object stands on ("zpw" if that isn't an
// object)
int fn_80031344(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0) {
        Struct_80030D80* p = fn_collisionPart(o);
        if (p != 0) {
            Struct_80009DAC* floor = p->unk14->unk78;
            if (floor != 0) {
                Struct_80030D80* f = floor->unkC;
                if (f != 0) {
                    a_thread->PushNewString(f->unk4->unk48.unk0);
                } else {
                    a_thread->PushNewString("zpw");
                }
            }
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// ICollideIsInTrigger(trigger): whether the object is in the trigger object's trigger
int fn_80031448(gmThread* a_thread) {
    // NON-MATCHING: instruction order; register allocation, offsets or constants
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, t, 0);
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && t != 0) {
        Struct_80030D80* tp = fn_collisionPart(t);
        Struct_80030D80* p = fn_collisionPart(o);
        if (p != 0 && tp != 0) {
            Struct_8000BE94* trigger = static_cast<Struct_8000BE94*>(tp->unk14);
            if (trigger->unk48 == 4) {
                if (trigger->unkA4.fn_find(p->unk14) != -1) {
                    a_thread->PushInt(1);
                } else {
                    a_thread->PushInt(0);
                }
                return GM_OK;
            }
        }
    }
    return GM_EXCEPTION;
}

// ICollideIgnore(other, ignore = 1): makes the object's collision object ignore the other's (or
// stop ignoring it); with no arguments, it stops ignoring every one
int fn_800315A0(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    Struct_80030D80* p = fn_collisionPart(o);
    if (o != 0 && p != 0) {
        if (GM_NUM_PARAMS == 0) {
            p->unk14->fn_8000A278();
        } else {
            GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, other, 0);
            int ignore = a_thread->ParamInt(1, 1);
            if (other != 0) {
                Struct_80030D80* q = fn_collisionPart(other);
                if (q != 0) {
                    p->unk14->fn_8000A180(q->unk14, ignore != 0);
                }
            }
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// ICollideEnableGM(on = 1): whether the object's script hears of its collisions
int fn_8003168C(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    int on = a_thread->ParamInt(0, 1);
    if (o != 0) {
        Struct_80030D80* p = fn_collisionPart(o);
        if (p != 0) {
            p->unk19 = on != 0;
        }
    }
    return GM_OK;
}

gmFunctionEntry lbl_803937A8[] = {
    {"ICollideType", fn_800311F4},
    {"ICollideEnable", fn_80031294},
    {"ICollideGetFloorName", fn_80031344},
    {"ICollideIsInTrigger", fn_80031448},
    {"ICollideIgnore", fn_800315A0},
    {"ICollideEnableGM", fn_8003168C},
};

void fn_80031708(gmMachine* a_machine, int a_type) {
    a_machine->RegisterTypeLibrary(a_type, lbl_803937A8, 6);
}

void fn_80031734(Struct_80009DAC* self, Struct_80009DAC* other, int touch, const Struct_8000A870* hit) {
    // NON-MATCHING: instruction order; register allocation
    switch (touch) {
    case 0: {
        // OnSquash()
        Struct_80030D80* p = self->unkC;
        if (p != 0 && p->unk19) {
            Struct_80021F3C* o = p->unk4;
            Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
            if (script != 0) {
                if (gmCallScript::BeginObject("OnSquash", &script->unk18, script->fn_8004724C(), true)) {
                    gmCallScript::Thread()->m_user = (int)o;
                    gmCallScript::End();
                }
            }
        }
        break;
    }
    case 1: {
        // OnReact(other, normal x, y, z, how far along)
        Struct_80030D80* p = self->unkC;
        if (p != 0 && p->unk19 && (other->unkC == 0 || other->unkC->unk19)) {
            Struct_80021F3C* o = p->unk4;
            if (o != 0) {
                Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
                if (script != 0) {
                    if (gmCallScript::BeginObject("OnReact", &script->unk18, script->fn_8004724C(),
                                                  true)) {
                        gmCallScript::Thread()->m_user = (int)o;
                        if (other->unkC != 0 && other->unkC->unk4 != 0) {
                            Struct_8004729C* s =
                                static_cast<Struct_8004729C*>(other->unkC->unk4->fn_80022D64());
                            gmCallScript::AddParamUser(s->fn_8004724C());
                        } else {
                            gmCallScript::AddParamNull();
                        }
                        if (hit != 0) {
                            gmCallScript::AddParamFloat(hit->unk0.x);
                            gmCallScript::AddParamFloat(hit->unk0.y);
                            gmCallScript::AddParamFloat(hit->unk0.z);
                            gmCallScript::AddParamFloat(hit->unk18);
                        }
                        gmCallScript::End();
                    }
                }
            }
        }
        break;
    }
    }
}

Struct_80030D80::~Struct_80030D80() {}
