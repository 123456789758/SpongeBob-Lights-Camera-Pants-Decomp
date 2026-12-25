// The file name is made up (the original's isn't known).
// An object's effect part: it makes its effect from the object's resource when it's switched on (a
// beam between two objects, or a mesh played where the object is), moves the beam's ends with the
// objects and changes its width over time, frees the object once a mesh played once is done, tints
// a mesh, and draws the effect when its bounding sphere is in view. Then the scripts' functions for
// it (IFxMeshSetOneShot, IFxP2PSetWidthStart, IFxP2PSetWidthEnd, IFxP2PSetParams). The names are
// made up.
// NON-MATCHING: the factory's ctor-result register, and the stack frame and register allocation in fn_80043930 (about 99.6% overall).
#include "engine/objects/parts/unk_80042FC0.h"
#include "game/effects/unk_800A6384.h"
#include "game/rendering/unk_80175B84.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/memory/unk_8009597C.h"
#include <math.h>
#include <string.h>
#include "gmThread.h"
#include "gmMachine.h"
#include <new>

struct RwCamera;

extern "C" {
RwV3d* RwV3dTransformPoint(RwV3d* out, const RwV3d* p, const RwMatrix* m);
int RwCameraFrustumTestSphere(const RwCamera* camera, const Struct_80042090_Sphere* sphere);
float fn_80309598(float x);
}
// Moves a frame to p
void fn_800AD704(RwFrame* frame, const RwV3d* p);
// Puts a clump on a frame (returning the one it was on)
RwFrame* fn_800AE094(RpClump* clump, RwFrame* frame);
// Tints an atomic (with the colour data, or not if it's 0)
RpAtomic* fn_800AE6AC(RpAtomic* a, void* data);

// The scripts' vector type
extern gmType GM_VECTOR3;

// Whether the game's paused
extern bool lbl_804E6751;

// What the object's data gives the part
struct Struct_800432BC_Init {
    int unk0;
    // The effect's resource, and whether it's shown
    const char* unk4;
    unsigned char unk8;
    // Its type, then for a beam the names of the objects at its ends and where on them, and for
    // a mesh whether it plays once
    int unkC;
    union {
        struct {
            const char* unk10;
            const char* unk14;
            RwV3d unk18;
            RwV3d unk24;
        } beam;
        struct {
            bool unk10;
            float unk14;
        } mesh;
    };
};

Struct_80042090* fn_800431AC(Struct_80021F3C* o, Struct_80024768* data) {
    // NON-MATCHING: register moves; register allocation (1 more instruction than the original)
    Struct_80043244* p = new (fn_800959F4(sizeof(Struct_80043244), 0)) Struct_80043244(0);
    if (!p->fn_800432BC(o, data)) {
        p->~Struct_80043244();
        fn_80095A24(p);
        p = 0;
    }
    return p;
}

Struct_80043244::Struct_80043244(Struct_80021F3C* o) : Struct_80042090(o, 4) {
    unk3C = -1;
    unk40 = 0;
    unk44 = 0.0f;
    unk48 = 0.0f;
    unk5C = 0;
}

bool Struct_80043244::fn_800432BC(Struct_80021F3C* o, Struct_80024768* data) {
    const Struct_800432BC_Init* d = reinterpret_cast<const Struct_800432BC_Init*>(data);
    fn_vt10(o);
    unk2C_80 = d->unk8 != 0;
    unk3C = o->fn_80064600(d->unk4);
    if (d->unkC == 1) {
        Struct_800432BC_Beam* beam = new (fn_800959F4(sizeof(Struct_800432BC_Beam), 0)) Struct_800432BC_Beam;
        beam->unkC = d->beam.unk18;
        beam->unk18 = d->beam.unk24;
        beam->unk24 = d->beam.unk10;
        if (beam->unk24 != 0 && beam->unk24[0] == '\0') {
            beam->unk24 = 0;
        }
        beam->unk28 = d->beam.unk14;
        if (beam->unk28 != 0 && beam->unk28[0] == '\0') {
            beam->unk28 = 0;
        }
        unk5C = beam;
    } else if (d->unkC == 2) {
        Struct_800432BC_Mesh* mesh = new (fn_800959F4(sizeof(Struct_800432BC_Mesh), 0)) Struct_800432BC_Mesh;
        mesh->unk4 = d->mesh.unk10;
        mesh->unk8 = d->mesh.unk14;
        unk5C = mesh;
    } else {
        return false;
    }
    return true;
}

void Struct_80043244::fn_vt0C() {
    if (unk5C != 0) {
        fn_80095A24(unk5C);
    }
    this->~Struct_80043244();
    fn_80095A24(this);
}

void Struct_80043244::fn_vt2C(float dt) {
    if (lbl_804E6751) {
        return;
    }
    if (unk40 != 0 && unk2C_80) {
        fn_80043930(dt);
        unk40->fn_vt14(dt);
        if (unk2C_08 && unk40 != 0 && unk40->fn_vt10() == 2) {
            RpClump* clump = static_cast<Struct_800A6F80*>(unk40)->unk8;
            if (clump != 0) {
                RpClumpForAllAtomics(clump, fn_800AE6AC, unk34);
            }
        }
    }
}

// Whether s is outside the frustum (0), inside it (1) or crossing it (2)
static inline int fn_inFrustum(const Struct_80093398* f, const Struct_80042090_Sphere* s) {
    float radius = s->unkC;
    int n = 6;
    bool crossing = false;
    while (n-- != 0) {
        const Struct_8000DCDC& p = f->unk4[n];
        float d = p.unk0.x * s->unk0.x + p.unk0.y * s->unk0.y + p.unk0.z * s->unk0.z - p.unkC;
        if (d < -radius) {
            return 0;
        }
        if (d < radius) {
            crossing = true;
        }
    }
    if (crossing) {
        return 2;
    }
    return 1;
}

bool Struct_80043244::fn_vt44() {
    if (unk40 != 0 && unk2C_80) {
        bool seen = false;
        Struct_80175B84* view = fn_80176014();
        const Struct_80093398* f = view->unkF0 != 0 ? &view->unk54 : 0;
        if (f != 0) {
            if (fn_inFrustum(f, &unk4C) != 0) {
                seen = true;
            }
        } else if (RwCameraFrustumTestSphere(view->unk50, &unk4C)) {
            seen = true;
        }
        if (seen) {
            unk40->fn_vt18();
        }
    }
    return true;
}

bool Struct_80043244::fn_vt14() {
    if (unk40 == 0) {
        Struct_800A62A4* resource =
            unk3C != -1 ? static_cast<Struct_800A62A4*>(Struct_80023F8C::unk4->fn_800646AC(unk3C)) : 0;
        if (resource != 0) {
            unk40 = resource->fn_vt0C();
        } else {
            return false;
        }
    }
    if (unk40->fn_vt10() == 1) {
        Struct_800432BC_Beam* beam = static_cast<Struct_800432BC_Beam*>(unk5C);
        if (beam->unk0 != 1) {
            fn_vt18();
            return false;
        }
        Struct_80021F3C* o = Struct_80023F8C::unk4->unk50->fn_8005E4E0(beam->unk24);
        if (o != 0) {
            beam->unk4[0] = o->unk58;
        }
        o = Struct_80023F8C::unk4->unk50->fn_8005E4E0(beam->unk28);
        if (o != 0) {
            beam->unk4[1] = o->unk58;
        }
        fn_80043930(0.0f);
    } else {
        if (unk40->fn_vt10() == 2) {
            Struct_800432BC_Mesh* mesh = static_cast<Struct_800432BC_Mesh*>(unk5C);
            if (mesh->unk0 != 2) {
                fn_vt18();
                return false;
            }
            Struct_800A6F80* effect = static_cast<Struct_800A6F80*>(unk40);
            if (effect->unk8 != 0) {
                RwFrameDestroy(fn_800AE094(effect->unk8, Struct_80023F8C::unk4->unk6C));
            }
            effect->unk0 = mesh->unk8;
            if (mesh->unk4) {
                effect->unk3E = true;
            }
        } else {
            fn_vt18();
            return false;
        }
    }
    return true;
}

void Struct_80043244::fn_vt18() {
    if (unk40 != 0) {
        if (unk40->fn_vt10() == 2) {
            Struct_800A6F80* effect = static_cast<Struct_800A6F80*>(unk40);
            if (effect->unk8 != 0) {
                RwFrame* frame = RwFrameCreate();
                fn_800AE094(effect->unk8, frame);
            }
        }
        delete unk40;
        unk40 = 0;
    }
}

// Moves value on to a key's value (taking the key out once it's there)
static inline float fn_moveTo(Struct_80009A94<Struct_80043FD0_Key>& keys, unsigned int& i, float value, float dt) {
    const Struct_80043FD0_Key& k = keys.unk0[i];
    float to = k.unk0;
    float now = dt * k.unk4 + value;
    if ((value < to && now >= to) || (value > to && now <= to)) {
        now = to;
        unsigned int n = keys.unk4;
        unsigned int at = i--;
        if (at < n) {
            memmove(&keys.unk0[at], &keys.unk0[at + 1], (n - (at + 1)) * sizeof(Struct_80043FD0_Key));
            keys.unk4--;
        }
    }
    return now;
}

bool Struct_80043244::fn_80043930(float dt) {
    // NON-MATCHING: float loads and stores; float register allocation, stack layout (3 more instructions than the original)
    unk44 += dt;
    if (unk40->fn_vt10() == 1) {
        Struct_800432BC_Beam* data = static_cast<Struct_800432BC_Beam*>(unk5C);
        Struct_800A76D8* beam = static_cast<Struct_800A76D8*>(unk40);
        Struct_80021F3C* from = data->unk24 != 0 ? fn_getObject(data->unk4[0]) : 0;
        Struct_80021F3C* to = data->unk28 != 0 ? fn_getObject(data->unk4[1]) : 0;
        if (from == 0 || to == 0) {
            return false;
        }
        RwV3d a;
        RwV3d b;
        RwV3dTransformPoint(&a, &data->unkC, RwFrameGetLTM(from->unk6C));
        RwV3dTransformPoint(&b, &data->unk18, RwFrameGetLTM(to->unk6C));
        beam->fn_800A76D8(&a);
        beam->fn_800A7704(&b);
        RwV3d mid;
        mid.x = 0.5f * (b.x - a.x) + a.x;
        mid.y = 0.5f * (b.y - a.y) + a.y;
        mid.z = 0.5f * (b.z - a.z) + a.z;
        float length = sqrtf((Struct_80007C74(a) - b).fn_lengthSq());
        fn_800AD704(Struct_80023F8C::unk4->unk6C, &mid);
        unk4C.unk0 = mid;
        unk4C.unkC = 0.5f * length;
        for (unsigned int i = 0; i < unk60.unk4; i++) {
            switch (unk60.unk0[i].unk8) {
            case 1:
                beam->unk6C = fn_moveTo(unk60, i, beam->unk6C, dt);
                break;
            case 2:
                beam->unk70 = fn_moveTo(unk60, i, beam->unk70, dt);
                break;
            }
        }
    } else if (unk40->fn_vt10() == 2) {
        Struct_800432BC_Mesh* data = static_cast<Struct_800432BC_Mesh*>(unk5C);
        Struct_800A6F80* mesh = static_cast<Struct_800A6F80*>(unk40);
        RwMatrix* m = RwFrameGetLTM(Struct_80023F8C::unk4->unk6C);
        float x = m->unk0.z * m->unk0.z + m->unk0.x * m->unk0.x + m->unk0.y * m->unk0.y;
        float y = m->unk10.z * m->unk10.z + m->unk10.x * m->unk10.x + m->unk10.y * m->unk10.y;
        float z = m->unk20.z * m->unk20.z + m->unk20.x * m->unk20.x + m->unk20.y * m->unk20.y;
        float largest = x > y ? x : y;
        largest = largest > z ? largest : z;
        float scale = fn_80309598(largest);
        unk4C.unkC = scale * mesh->unkC.radius;
        unk4C.unk0.x = m->unk30.x;
        unk4C.unk0.y = m->unk30.y;
        unk4C.unk0.z = m->unk30.z;
        if (data->unk4 && unk44 >= mesh->fn_800A6F80()) {
            // Played once: the world frees the object
            Struct_8005DF84* world = Struct_80023F8C::unk4->unk50;
            Struct_80026CAC h(Struct_80023F8C::unk4);
            if (world->unk100.fn_find(h) == -1) {
                world->unk100.fn_80009A94(h);
            }
            unk2C_80 = false;
            return false;
        }
    }
    return true;
}

void Struct_80043244::fn_vt4C(bool on, const unsigned char* rgba) {
    if (unk40 != 0 && unk40->fn_vt10() == 2) {
        Struct_80042090::fn_vt4C(on, rgba);
        RpClump* clump = static_cast<Struct_800A6F80*>(unk40)->unk8;
        if (clump != 0) {
            RpClumpForAllAtomics(clump, fn_800AE6AC, on ? const_cast<unsigned char*>(rgba) : 0);
        }
    }
}

void Struct_80043244::fn_80043FD0(float width, float time) {
    if (unk40->fn_vt10() == 1) {
        Struct_800A76D8* beam = static_cast<Struct_800A76D8*>(unk40);
        Struct_80043FD0_Key& k = fn_newKey();
        k.unk8 = 2;
        k.unk0 = width;
        k.unk4 = (width - beam->unk70) / time;
    }
}

void Struct_80043244::fn_8004409C(const char* from, const char* to, const RwV3d* a, const RwV3d* b) {
    if (unk40->fn_vt10() == 1) {
        Struct_800432BC_Beam* beam = static_cast<Struct_800432BC_Beam*>(unk5C);
        beam->unk4[0].unk0 = 0;
        beam->unk4[1].unk0 = 0;
        beam->unk24 = 0;
        beam->unk28 = 0;
        Struct_80021F3C* o;
        if (from != 0 && from[0] != '\0' && (o = Struct_80023F8C::unk4->unk50->fn_8005E4E0(from)) != 0) {
            beam->unk4[0] = Struct_80026CAC(o);
            beam->unk24 = from;
        }
        if (to != 0 && to[0] != '\0' && (o = Struct_80023F8C::unk4->unk50->fn_8005E4E0(to)) != 0) {
            beam->unk4[1] = Struct_80026CAC(o);
            beam->unk28 = to;
        }
        beam->unkC = *a;
        beam->unk18 = *b;
    }
}

// The scripts' functions (on objects with an effect part)

// The object's effect part (0 if it has none)
static inline Struct_80043244* fn_effectPart(Struct_80021F3C* o) {
    if (o != 0) {
        Struct_80042090* r = reinterpret_cast<Struct_80042090*>(o->unk38);
        if (r != 0 && r->fn_vt40() == 3) {
            return static_cast<Struct_80043244*>(reinterpret_cast<Struct_80042090*>(o->unk38));
        }
    }
    return 0;
}

// IFxMeshSetOneShot(on = 1): whether the mesh plays once (then the object's freed)
int fn_800441C0(gmThread* a_thread) {
    Struct_80043244* p = fn_effectPart((Struct_80021F3C*)a_thread->ThisUser_NoChecks());
    if (p != 0) {
        int on = a_thread->ParamInt(0, 1);
        if (p->unk40->fn_vt10() == 2) {
            Struct_800A6F80* mesh = static_cast<Struct_800A6F80*>(p->unk40);
            bool b = on != 0;
            static_cast<Struct_800432BC_Mesh*>(p->unk5C)->unk4 = b;
            mesh->unk3E = b;
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// IFxP2PSetWidthStart(width, time): changes the beam's width at its start over time
int fn_800442CC(gmThread* a_thread) {
    Struct_80043244* p = fn_effectPart((Struct_80021F3C*)a_thread->ThisUser_NoChecks());
    if (p != 0) {
        GM_CHECK_NUM_PARAMS(2);
        GM_CHECK_FLOAT_PARAM(width, 0);
        GM_CHECK_FLOAT_PARAM(time, 1);
        p->fn_widthStart(width, time);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// IFxP2PSetWidthEnd(width, time): changes the beam's width at its end over time
int fn_800444C0(gmThread* a_thread) {
    Struct_80043244* p = fn_effectPart((Struct_80021F3C*)a_thread->ThisUser_NoChecks());
    if (p != 0) {
        GM_CHECK_NUM_PARAMS(2);
        GM_CHECK_FLOAT_PARAM(width, 0);
        GM_CHECK_FLOAT_PARAM(time, 1);
        p->fn_80043FD0(width, time);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// IFxP2PSetParams(from, to, a, b): sets the beam's ends (the objects named, at a and b on them)
int fn_800446B4(gmThread* a_thread) {
    Struct_80043244* p = fn_effectPart((Struct_80021F3C*)a_thread->ThisUser_NoChecks());
    if (p != 0) {
        GM_CHECK_NUM_PARAMS(4);
        GM_CHECK_STRING_PARAM(from, 0);
        GM_CHECK_STRING_PARAM(to, 1);
        GM_CHECK_USER_PARAM(RwV3d*, GM_VECTOR3, a, 2);
        GM_CHECK_USER_PARAM(RwV3d*, GM_VECTOR3, b, 3);
        p->fn_8004409C(from, to, a, b);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

gmFunctionEntry lbl_80393E28[] = {
    {"IFxMeshSetOneShot", fn_800441C0},
    {"IFxP2PSetWidthStart", fn_800442CC},
    {"IFxP2PSetWidthEnd", fn_800444C0},
    {"IFxP2PSetParams", fn_800446B4},
};

void fn_800448C8(gmMachine* a_machine, int a_type) {
    a_machine->RegisterTypeLibrary(a_type, lbl_80393E28, 4);
}
