#ifndef ENGINE_UNK_80021BB0_H
#define ENGINE_UNK_80021BB0_H

#include "engine/unk_types.h"
#include "engine/physics/unk_8001EBCC.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/util/unk_8009A140.h"
#include "engine/files/unk_80063AFC.h"

// The game objects (unk_80021BB0.cpp and the units after it): the base every object is, the
// objects' groups, the handles they're looked up by, what makes each type, and the types (the
// camera, lights and the rest). Placeholder names throughout.

// RenderWare (only the parts used)
// Its right, up and at axes and its position, each followed by a word (the first holds its flags)
struct RwMatrix {
    RwV3d unk0;
    unsigned int unkC;
    RwV3d unk10;
    unsigned int unk1C;
    RwV3d unk20;
    unsigned int unk2C;
    RwV3d unk30;
    unsigned int unk3C;
};

// The matrix as the engine keeps it on the stack: 16-byte aligned, and copied as a plain struct
typedef RwMatrix Struct_80031DC8_Matrix __attribute__((aligned(16)));

struct RwFrame {
    int unk0[4];
    RwMatrix unk10;
};

struct RpLight;
struct RwRGBAReal {
    float red;
    float green;
    float blue;
    float alpha;
};

extern "C" {
RwFrame* RwFrameCreate();
bool RwFrameDestroy(RwFrame* frame);
RwFrame* RwFrameTransform(RwFrame* frame, const RwMatrix* m, int combine);
RwFrame* RwFrameTranslate(RwFrame* frame, const RwV3d* v, int combine);
RwFrame* RwFrameOrthoNormalize(RwFrame* frame);
RwMatrix* RwFrameGetLTM(RwFrame* frame);
}

class Struct_80021F3C;
class gmMachine;
typedef int gmType;  // as gmVariable.h has it

// The scripts' machine (unk_80020014.cpp), and the type the game objects have in scripts
// (unk_8006933C.cpp)
extern gmMachine* lbl_804E6770;
extern gmType lbl_804E6800;

class Struct_80042090;
class Struct_80031DC8;
class Struct_80030D80;
class Struct_8001DA18;

// A part of an object: switched on and off, shown and hidden, and released (each part's type is
// made by its own unit)
class Struct_80023F8C {
public:
    Struct_80023F8C() { unk4 = 0; }
    Struct_80023F8C(Struct_80021F3C* o) { unk4 = o; }
    virtual ~Struct_80023F8C() {}
    // Releases it
    virtual void fn_vt0C() = 0;
    // Gives it to an object
    virtual void fn_vt10(Struct_80021F3C* o) { unk4 = o; }
    // Switches it on and off
    virtual bool fn_vt14() { return true; }
    virtual void fn_vt18() {}
    // Shows or hides it
    virtual void fn_vt1C(bool show) {}

    // The object it's a part of
    Struct_80021F3C* unk4;
};

// A part of an object that's updated while it's in a room (it's on one of the world's lists then)
class Struct_8002CE84_Base {
public:
    Struct_8002CE84_Base() {
        unk0 = -1;
        unk4 = 0;
    }
    int unk0;
    // When it was put on the list
    int unk4;
};

class Struct_8002CE84 : public Struct_8002CE84_Base,
                        public Struct_80023F8C,
                        public Struct_80008A8C {
public:
    Struct_8002CE84(Struct_80021F3C* o, unsigned int rooms, int x);
    virtual ~Struct_8002CE84();
    // Steps it on by dt
    virtual void fn_vt2C(float dt) = 0;
    // Switches it on
    virtual bool fn_vt14() { return true; }
    virtual void fn_vt34() {}
    // Sets a property from text (false if it has no such property)
    virtual bool fn_vt38(const char* name, const char* value) { return false; }

    int unk1C;
    int unk20;
    // Which rooms it's updated in: the ones the object's camera is in (4), its other rooms (2),
    // or any (1)
    unsigned int unk24;
};

template <class T>
struct Struct_80023FC0;

// A node in a list: the list it's in, and the next and previous nodes
template <class T>
struct Struct_80023FAC {
    Struct_80023FAC() {
        unk0 = 0;
        unk4 = 0;
        unk8 = 0;
    }
    // The next one (0 at the end)
    T* fn_80023FAC() { return static_cast<T*>(unk4); }
    // Takes it out of the list it's in
    void fn_remove() {
        if (unk0 != 0) {
            if (unk8 != 0) {
                unk8->unk4 = unk4;
            }
            if (unk4 != 0) {
                unk4->unk8 = unk8;
            }
            if (static_cast<Struct_80023FC0<T>*>(unk0)->unkC == this) {
                static_cast<Struct_80023FC0<T>*>(unk0)->unkC = unk4;
            }
            if (static_cast<Struct_80023FC0<T>*>(unk0)->unk10 == this) {
                static_cast<Struct_80023FC0<T>*>(unk0)->unk10 = unk8;
            }
        }
        unk4 = 0;
        unk8 = 0;
        unk0 = 0;
    }

    Struct_80023FAC* unk0;
    Struct_80023FAC* unk4;
    Struct_80023FAC* unk8;
};

// A node with a list of its own (the first and last nodes in it)
template <class T>
struct Struct_80023FC0 : public Struct_80023FAC<T> {
    Struct_80023FC0() {
        unkC = 0;
        unk10 = 0;
    }
    // Takes n out of the list it's in, and adds it at the end of this one
    void fn_add(Struct_80023FAC<T>* n) {
        if (n->unk0 != 0) {
            n->fn_remove();
        }
        n->unk8 = unk10;
        n->unk4 = 0;
        if (n->unk8 != 0) {
            n->unk8->unk4 = n;
        } else {
            unkC = n;
        }
        unk10 = n;
        n->unk0 = this;
    }
    // The first one (0 if there are none)
    T* fn_80023FC0() { return static_cast<T*>(unkC); }

    Struct_80023FAC<T>* unkC;
    Struct_80023FAC<T>* unk10;
};

// An object's place in the tree of objects (unk_8002CED0.cpp): its parent, its children, and the
// bone of its parent's model it's attached to (by name)
class Struct_8002CF54 : public Struct_80023F8C, public Struct_80023FC0<Struct_8002CF54> {
public:
    Struct_8002CF54() {
        unk1C = 0;
        unk1E = -1;
        unk24 = 0;
    }
    virtual ~Struct_8002CF54();
    virtual void fn_vt0C();
    // Attaches it to its parent (and its children to it), and detaches them
    virtual bool fn_vt14();
    virtual void fn_vt18();

    // The object
    Struct_80021F3C* fn_80023F9C() { return Struct_80023F8C::unk4; }
    // The parent (0 if none)
    Struct_8002CF54* fn_parent() { return static_cast<Struct_8002CF54*>(Struct_80023FAC<Struct_8002CF54>::unk0); }

    // Makes child one of its children (attached to the bone with the given name, if any)
    void fn_8002D240(Struct_8002CF54* child, const char* bone);
    // Takes it out of its parent's children
    void fn_8002D3D4();
    // Frees all its children's objects
    void fn_8002D590();
    // The index of the bone with the given name in its object's model (-1 if none)
    int fn_8002D820(const char* bone);
    // The matrix of the bone with the given name (identity if none)
    void fn_8002D88C(const char* bone, RwMatrix* m);

    // Whether it's to be attached to its bone (1)
    unsigned short unk1C;
    // The bone it's attached to, its name, and the frame that follows the bone
    short unk1E;
    Struct_8009A2A8 unk20;
    RwFrame* unk24;
};

// A new one for o
Struct_8002CF54* fn_8002CF54(Struct_80021F3C* o);
struct Struct_80024768;
struct Struct_80022270_Chunk;
Struct_80023F8C* fn_80046EA8(Struct_80021F3C* o, Struct_80024768* data, Struct_80022270_Chunk* chunk);
Struct_80023F8C* fn_80048B6C(void* x, Struct_80021F3C* o, void* data);

// The slot a handle points at: its object, its generation, and the next free slot
struct Struct_80026ADC {
    // The object, if the slot is still the generation's
    Struct_80021F3C* fn_get(unsigned short generation) { return unk4 == generation ? unk0 : 0; }

    Struct_80021F3C* unk0;
    unsigned short unk4;
    unsigned short unk6;
};

// The slots
extern Struct_80009A94<Struct_80026ADC> lbl_803ABC94;

// A handle to an object: its slot's generation (a slot's handles go stale when its object is freed)
// and the slot
union Struct_80026CAC {
    Struct_80026CAC() { unk0 = 0; }
    // A handle to o
    Struct_80026CAC(Struct_80021F3C* o);
    Struct_80026CAC(const Struct_80021F3C& o);
    // Makes it a handle to o (or to nothing), and whether it's a handle to o
    Struct_80026CAC& operator=(Struct_80021F3C* o);
    bool operator==(Struct_80021F3C* o) const;
    // Whether it's the same handle as h
    bool operator==(const Struct_80026CAC& h) const { return unk0 == h.unk0; }
    // The object, looked up in the slot table (0 if it's been freed): what fn_getObject does,
    // through the slot's own method. Where this is used, the original's code reads the slot before
    // the call's other arguments.
    Struct_80021F3C* fn_get() const { return lbl_803ABC94.unk0[unk0s.unk2].fn_get(unk0s.unk0); }

    unsigned int unk0;
    // Its generation and its slot
    struct {
        unsigned short unk0;
        unsigned short unk2;
    } unk0s;
};

// The object h is a handle to (0 if that's been freed)
inline Struct_80021F3C* fn_getObject(const Struct_80026CAC& h) {
    const Struct_80026ADC& slot = lbl_803ABC94.unk0[h.unk0s.unk2];
    return slot.unk4 == h.unk0s.unk0 ? slot.unk0 : 0;
}
// The same, through a copy of the handle (the code differs)
inline Struct_80021F3C* fn_getObjectCopy(const Struct_80026CAC& handle) {
    Struct_80026CAC h = handle;
    return fn_getObject(h);
}
// The object h is a handle to, as a T (0 if it's been freed)
template <class T>
inline T* fn_deref(const Struct_80026CAC& handle) {
    Struct_80026CAC h(handle);
    T* o = static_cast<T*>(fn_getObject(h));
    return o != 0 ? o : 0;
}

// A chunk of an object's data (they're kept in a list)
struct Struct_80022270_Chunk {
    // Its type
    unsigned int unk0;
    Struct_80022270_Chunk* unk4;
};

// What an object is made from
struct Struct_80022270 {
    // The chunk of the given type (0 if there isn't one)
    Struct_80022270_Chunk* fn_findChunk(unsigned int type) {
        for (Struct_80022270_Chunk* c = unk4; c != 0; c = c->unk4) {
            if (c->unk0 == type) {
                return c;
            }
        }
        return 0;
    }

    int unk0;
    Struct_80022270_Chunk* unk4;
    RwMatrix unk8;
    const char* unk48;
    const char* unk4C;
    // The group it's put in, and the pack of resources it's made from
    const char* unk50;
    unsigned int unk54;
    int unk58[2];
    // Its type's own data follows
};

class Struct_80021D14;

// What a game object is first: its link in the world's list of objects, and the next object in
// its chain of the world's objects by name
class Struct_80021F3C_Base : public Struct_80008A8C {
public:
    Struct_80021F3C* unk8;
};

// A game object
class Struct_80021F3C : public Struct_80021F3C_Base, public Struct_8006440C {
public:
    Struct_80021F3C(const Struct_80026CAC& h, int type);
    virtual ~Struct_80021F3C();
    // Frees it
    virtual void fn_vt20();
    // Sets it up in world from data
    virtual bool fn_vt24(Struct_8005DF84* world, Struct_80022270* data);
    // Puts its parts on the world's lists and takes them off
    virtual void fn_vt28();
    virtual void fn_vt2C();
    // Loads it and unloads it
    virtual bool fn_vt30();
    virtual bool fn_vt34();
    virtual void fn_vt0C();
    virtual void fn_vt10();
    // Shows or hides it
    virtual void fn_vt40(bool show);
    // Its type
    virtual unsigned int fn_vt44() { return 0; }
    virtual void fn_vt48();

    // Releases each part
    void fn_800228B4();
    void fn_80022900();
    void fn_8002294C();
    void fn_80022998();
    void fn_800229E4();
    void fn_80022A30();
    void fn_80022A7C();
    void fn_80022AC8();
    void fn_80022B14();
    // Sets a part
    void fn_80022B60(Struct_80031DC8* p);
    void fn_80022C0C(Struct_8001DA18* p);
    void fn_80022CB8(Struct_8002CE84* p);
    // Its handle, its model part and its tree of parts
    const Struct_80026CAC& fn_80061590() const { return unk58; }
    Struct_80042090* fn_80061598() const { return unk38; }
    Struct_8002CF54* fn_80061588() const { return unk3C; }
    // Its frame's matrix
    const RwMatrix& fn_matrix() const { return unk6C->unk10; }
    void fn_set24(Struct_80023F8C* p) {
        fn_800228B4();
        unk24 = p;
        if (unk24 != 0) {
            if (unk10) {
                unk24->fn_vt14();
            }
            if ((unk4C & 2) == 2) {
                unk24->fn_vt1C(true);
            }
        }
    }
    void fn_set3C(Struct_8002CF54* p) {
        fn_80022A7C();
        unk3C = p;
        if (unk3C != 0) {
            if (unk10) {
                unk3C->fn_vt14();
            }
            if ((unk4C & 2) == 2) {
                unk3C->fn_vt1C(true);
            }
        }
    }
    void fn_set44(Struct_80023F8C* p) {
        fn_80022B14();
        unk44 = p;
        if (unk44 != 0) {
            if (unk10) {
                unk44->fn_vt14();
            }
            if ((unk4C & 2) == 2) {
                unk44->fn_vt1C(true);
            }
        }
    }
    // Gets a part (making it if there isn't one)
    Struct_80023F8C* fn_80022D64();
    Struct_8002CF54* fn_80022E30();
    Struct_80023F8C* fn_80022EF4();
    // Takes it off the world's list of objects being updated, and puts it on
    bool fn_80022FC8(bool update);
    bool fn_80023128(bool update);
    // Sets the rooms it's in
    bool fn_80023250(Struct_8006E550* const* rooms, int count);
    // Puts p on the list, if it's updated in the rooms it's in
    bool fn_80023528(Struct_8002CE84* p, Struct_80008A8C* list);
    void fn_addPart(Struct_8002CE84* p, Struct_80008A8C* list) {
        p->Struct_8002CE84_Base::unk4 = unk50->unk130;
        p->Struct_80008A8C::unk4 = list->unk4;
        p->Struct_80008A8C::unk0 = list;
        list->unk4->unk0 = p;
        list->unk4 = p;
    }
    // Takes p off its list, unless it's still updated in the rooms it's in
    bool fn_80023698(Struct_8002CE84* p);
    // Whether it's in a room its camera is in, and in its other rooms (only loaded ones if loaded)
    bool fn_80023760(bool loaded);
    bool fn_80023800(bool loaded);
    void fn_80023934(bool b);
    void fn_80023B6C(bool on, const unsigned char* rgba);

    Struct_80023F8C* unk24;
    // Its movement, collision and animation parts
    Struct_80031DC8* unk28;
    Struct_80030D80* unk2C;
    Struct_8001DA18* unk30;
    // Its mode part (a camera's mode, a cut scene's player)
    Struct_8002CE84* unk34;
    Struct_80042090* unk38;
    Struct_8002CF54* unk3C;
    Struct_80023F8C* unk40;
    Struct_80023F8C* unk44;
    Struct_8009A2A8 unk48;
    // Whether it's loaded (1), shown (2) and on the world's list (4) (set as its resources load)
    volatile unsigned int unk4C;
    Struct_8005DF84* unk50;
    unsigned int unk54;
    Struct_80026CAC unk58;
    int unk5C;
    Struct_8006E550* unk60[2];
    Struct_80021D14* unk68;
    RwFrame* unk6C;
};

// A group of objects (freed when the last one leaves it)
class Struct_80021D14 : public Struct_80008A8C {
public:
    Struct_80021D14(const Struct_8009A2A8& name);
    ~Struct_80021D14() {
        if (unk0 != 0) {
            unk0->unk4 = unk4;
            unk4->unk0 = unk0;
        }
    }
    // Adds o, and takes it out
    bool fn_80021D68(Struct_80021F3C* o);
    bool fn_80021E2C(Struct_80021F3C* o);

    Struct_80009A94<Struct_80021F3C*> unk8;
    Struct_8009A2A8 unk18;
};

// Frees the handle of o
void fn_80026E04(Struct_80021F3C* o);

// Makes a game object of one type
class Struct_80021628 {
public:
    virtual Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) { return 0; }
};

void fn_80026ADC();
void fn_80026B68();
// Sets what makes the objects of a type
bool fn_80026C30(int type, Struct_80021628* maker);

// A camera's mode, as its data gives it
struct Struct_80024768 {
    // Which mode (or for other parts' data, which kind)
    int unk0;
    int unk4[3];
    // What it looks at (mode 0 only)
    Struct_80024768* unk10;
};

// The parts objects are given by their data's kinds (each made by its own unit)
Struct_80031DC8* fn_8003CB24(Struct_80021F3C* o, Struct_80024768* data);
Struct_80031DC8* fn_8003A04C(Struct_80021F3C* o, Struct_80024768* data, Struct_80022270* objectData);
Struct_80031DC8* fn_80033064(Struct_80021F3C* o, Struct_80024768* data);
Struct_80031DC8* fn_8004038C(Struct_80021F3C* o, Struct_80024768* data);
Struct_80031DC8* fn_800DC2D4(Struct_80021F3C* o, Struct_80024768* data);
Struct_80042090* fn_8011B6DC(Struct_80021F3C* o, Struct_80024768* data);
Struct_80042090* fn_8004273C(Struct_80021F3C* o, Struct_80024768* data);
Struct_80042090* fn_80044B78(Struct_80021F3C* o, Struct_80024768* data);
Struct_80042090* fn_800431AC(Struct_80021F3C* o, Struct_80024768* data);
Struct_80030D80* fn_80030604(Struct_80021F3C* o, void* data, RwMatrix* m);
Struct_80023F8C* fn_8002EC4C(Struct_80021F3C* o, void* data);
void fn_8002FAB0(void* x, Struct_80023F8C* p);

// Where o's frame is, as RenderWare's vector
inline const RwV3d& fn_position(const Struct_80021F3C* o) {
    return o->unk6C->unk10.unk30;
}
// The same as the engine's vector, and the way the frame faces (its "at" vector)
inline const Struct_80007C74& fn_posOf(const Struct_80021F3C* o) {
    return reinterpret_cast<const Struct_80007C74&>(o->unk6C->unk10.unk30);
}
inline const Struct_80007C74& fn_facing(const Struct_80021F3C* o) {
    return reinterpret_cast<const Struct_80007C74&>(o->unk6C->unk10.unk20);
}

// Makes m the identity
inline void fn_identity(RwMatrix* m) {
    m->unk0.x = 1.0f;
    m->unk10.x = 0.0f;
    m->unk20.x = 0.0f;
    m->unk30.x = 0.0f;
    m->unk0.y = 0.0f;
    m->unk10.y = 1.0f;
    m->unk20.y = 0.0f;
    m->unk30.y = 0.0f;
    m->unk0.z = 0.0f;
    m->unk10.z = 0.0f;
    m->unk20.z = 1.0f;
    m->unk30.z = 0.0f;
    m->unkC = 0;
    m->unk1C = 0;
    m->unk2C = 0;
    m->unk3C = 0;
}

#endif
