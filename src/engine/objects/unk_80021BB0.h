#ifndef ENGINE_UNK_80021BB0_H
#define ENGINE_UNK_80021BB0_H

#include "engine/unk_types.h"
#include "engine/physics/unk_8001EBCC.h"
#include "engine/util/unk_8009A140.h"
#include "engine/files/unk_80063AFC.h"
#include "engine/rendering/unk_80304924.h"
#include "engine/math/unk_8030503C.h"
#include "engine/util/unk_80023FAC.h"
#include "engine/objects/unk_80023F8C.h"
#include "engine/objects/parts/unk_80046E6C.h"
#include "engine/objects/unk_8002CE84.h"
#include "engine/objects/unk_80042090.h"
#include "engine/objects/unk_80026CAC.h"

// The game objects (unk_80021D14.cpp and the units after it): the base every object is, the
// objects' groups, the handles they're looked up by, what makes each type, and the types (the
// camera, lights and the rest). Placeholder names throughout.

class Struct_8002EB70;
class Struct_80047DF8;

// A matrix copied in one piece
struct Struct_800331EC_Copy {
    /* 0x00 */ RwMatrixTag unk0;
};

// The matrix as the engine keeps it on the stack: 16-byte aligned, and copied as a plain struct
struct Struct_80031DC8_Matrix : public RwMatrixTag {
    Struct_80031DC8_Matrix() {}
    Struct_80031DC8_Matrix(const RwMatrixTag& m) : RwMatrixTag(m) {}
    // From the x of each row, then the y, then the z
    Struct_80031DC8_Matrix(float rx, float ux, float ax, float px, float ry, float uy, float ay, float py, float rz,
                           float uz, float az, float pz) {
        right.x = rx;
        up.x = ux;
        at.x = ax;
        pos.x = px;
        right.y = ry;
        up.y = uy;
        at.y = ay;
        pos.y = py;
        right.z = rz;
        up.z = uz;
        at.z = az;
        pos.z = pz;
        flags = 0;
        pad1 = 0;
        pad2 = 0;
        pad3 = 0;
    }
    Struct_80031DC8_Matrix& operator=(const RwMatrixTag& m) {
        *reinterpret_cast<Struct_800331EC_Copy*>(this) = reinterpret_cast<const Struct_800331EC_Copy&>(m);
        return *this;
    }
} __attribute__((aligned(16)));

// The same with its flags cleared when it's made
struct Struct_800331EC_Matrix : public Struct_80031DC8_Matrix {
    Struct_800331EC_Matrix() { flags = 0; }
    Struct_800331EC_Matrix& operator=(const RwMatrixTag& m) {
        *reinterpret_cast<Struct_800331EC_Copy*>(this) = reinterpret_cast<const Struct_800331EC_Copy&>(m);
        return *this;
    }
};

struct RwFrame {
    /* 0x00 */ int unk0[4];
    /* 0x10 */ RwMatrixTag unk10;
};

struct RpLight;
extern "C" {
RwFrame* RwFrameCreate();
bool RwFrameDestroy(RwFrame* frame);
RwFrame* RwFrameTransform(RwFrame* frame, const RwMatrixTag* m, int combine);
RwFrame* RwFrameTranslate(RwFrame* frame, const RwV3d* v, int combine);
RwFrame* RwFrameOrthoNormalize(RwFrame* frame);
RwMatrixTag* RwFrameGetLTM(RwFrame* frame);
}

class Struct_80021F3C;
class Struct_8005DF84;
class Struct_8006E550;
class gmMachine;
typedef int gmType;  // as gmVariable.h has it

// The scripts' machine (unk_8002096C.cpp), and the type the game objects have in scripts
// (unk_8006933C.cpp)
extern gmMachine* lbl_804E6770;
extern gmType lbl_804E6800;

class Struct_80042090;
class Struct_80031DC8;
class Struct_80030D80;
class Struct_8001DA18;

// An object's place in the tree of objects (unk_8002CED0.cpp): its parent, its children, and the
// bone of its parent's model it's attached to (by name)
class Struct_8002CF54 : public Struct_80023F8C, public Struct_80023FC0<Struct_8002CF54> {
public:
    Struct_8002CF54() {
        unk1C = 0;
        unk1E = -1;
        unk24 = 0;
    }
    virtual void fn_vt0C();
    virtual ~Struct_8002CF54();
    // Attaches it to its parent (and its children to it), and detaches them
    virtual bool fn_vt14();
    virtual void fn_vt18();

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
    void fn_8002D88C(const char* bone, RwMatrixTag* m);

    // Whether it's to be attached to its bone (1)
    /* 0x1C */ unsigned short unk1C;
    // The bone it's attached to, its name, and the frame that follows the bone
    /* 0x1E */ short unk1E;
    /* 0x20 */ Struct_8009A2A8 unk20;
    /* 0x24 */ RwFrame* unk24;
};

// A new one for o
Struct_8002CF54* fn_8002CF54(Struct_80021F3C* o);
struct Struct_80024768;
struct Struct_80022270_Chunk;
Struct_8004729C* fn_80046EA8(Struct_80021F3C* o, Struct_80024768* data, Struct_80022270_Chunk* chunk);
Struct_80023F8C* fn_80048B6C(void* x, Struct_80021F3C* o, void* data);

// A chunk of an object's data (they're kept in a list)
struct Struct_80022270_Chunk {
    // Its type
    /* 0x00 */ unsigned int unk0;
    /* 0x04 */ Struct_80022270_Chunk* unk4;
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

    /* 0x00 */ int unk0;
    /* 0x04 */ Struct_80022270_Chunk* unk4;
    /* 0x08 */ RwMatrixTag unk8;
    /* 0x48 */ const char* unk48;
    /* 0x4C */ const char* unk4C;
    // The group it's put in, and the pack of resources it's made from
    /* 0x50 */ const char* unk50;
    /* 0x54 */ unsigned int unk54;
    /* 0x58 */ int unk58[2];
    // Its type's own data follows
};

class Struct_80021D14;

// What a game object is first: its link in the world's list of objects, and the next object in
// its chain of the world's objects by name
class Struct_80021F3C_Base : public Struct_80008A8C {
public:
    /* 0x08 */ Struct_80021F3C* unk8;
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
    // 0x80023FF0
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
    // 0x80061590
    // Its handle, its model part and its tree of parts
    const Struct_80026CAC& fn_80061590() const { return unk58; }
    // 0x80061598
    Struct_80042090* fn_80061598() const { return unk38; }
    // 0x80061588
    Struct_8002CF54* fn_80061588() const { return unk3C; }
    // Its frame's matrix
    const RwMatrixTag& fn_matrix() const { return unk6C->unk10; }
    void fn_set24(Struct_8004729C* p) {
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
    Struct_8004729C* fn_80022D64();
    Struct_8002CF54* fn_80022E30();
    Struct_80047DF8* fn_80022EF4();
    // Takes it off the world's list of objects being updated, and puts it on
    bool fn_80022FC8(bool update);
    bool fn_80023128(bool update);
    // Sets the rooms it's in
    bool fn_80023250(Struct_8006E550* const* rooms, int count);
    // Puts p on the list, if it's updated in the rooms it's in
    bool fn_80023528(Struct_8002CE84* p, Struct_80008A8C* list);
    void fn_addPart(Struct_8002CE84* p, Struct_80008A8C* list);
    // Takes p off its list, unless it's still updated in the rooms it's in
    bool fn_80023698(Struct_8002CE84* p);
    // Whether it's in a room its camera is in, and in its other rooms (only loaded ones if loaded)
    bool fn_80023760(bool loaded);
    bool fn_80023800(bool loaded);
    void fn_80023934(bool b);
    void fn_80023B6C(bool on, unsigned char* rgba);

    /* 0x24 */ Struct_8004729C* unk24;
    // Its movement, collision and animation parts
    /* 0x28 */ Struct_80031DC8* unk28;
    /* 0x2C */ Struct_80030D80* unk2C;
    /* 0x30 */ Struct_8001DA18* unk30;
    // Its mode part (a camera's mode, a cut scene's player)
    /* 0x34 */ Struct_8002CE84* unk34;
    /* 0x38 */ Struct_80042090* unk38;
    /* 0x3C */ Struct_8002CF54* unk3C;
    /* 0x40 */ Struct_8002EB70* unk40;
    /* 0x44 */ Struct_80023F8C* unk44;
    /* 0x48 */ Struct_8009A2A8 unk48;
    // Whether it's loaded (1), shown (2) and on the world's list (4) (set as its resources load)
    /* 0x4C */ volatile unsigned int unk4C;
    /* 0x50 */ Struct_8005DF84* unk50;
    /* 0x54 */ unsigned int unk54;
    /* 0x58 */ Struct_80026CAC unk58;
    /* 0x5C */ int unk5C;
    /* 0x60 */ Struct_8006E550* unk60[2];
    /* 0x68 */ Struct_80021D14* unk68;
    /* 0x6C */ RwFrame* unk6C;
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

    /* 0x08 */ Struct_80009A94<Struct_80021F3C*> unk8;
    /* 0x18 */ Struct_8009A2A8 unk18;
};

// Frees the handle of o
void fn_80026E04(Struct_80021F3C* o);

// Makes a game object of one type
class Struct_80021628 {
public:
    // 0x80021628
    virtual Struct_80021F3C* fn_vt08(const Struct_80026CAC& h) { return 0; }
};

void fn_80026ADC();
void fn_80026B68();
// Sets what makes the objects of a type
bool fn_80026C30(int type, Struct_80021628* maker);

// A camera's mode, as its data gives it
struct Struct_80024768 {
    // Which mode (or for other parts' data, which kind)
    /* 0x00 */ int unk0;
    /* 0x04 */ int unk4[3];
    // What it looks at (mode 0 only)
    /* 0x10 */ Struct_80024768* unk10;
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
Struct_80030D80* fn_80030604(Struct_80021F3C* o, void* data, const RwMatrixTag* m);
Struct_8002EB70* fn_8002EC4C(Struct_80021F3C* o, void* data);
void fn_8002FAB0(void* x, Struct_80023F8C* p);

// Where o's frame is, as RenderWare's vector
inline const RwV3d& fn_position(const Struct_80021F3C* o) {
    return o->unk6C->unk10.pos;
}
// The same as the engine's vector, and the way the frame faces (its "at" vector)
inline const Struct_80007C74& fn_posOf(const Struct_80021F3C* o) {
    return reinterpret_cast<const Struct_80007C74&>(o->unk6C->unk10.pos);
}
inline const Struct_80007C74& fn_facing(const Struct_80021F3C* o) {
    return reinterpret_cast<const Struct_80007C74&>(o->unk6C->unk10.at);
}

// Makes m the identity
inline void fn_identity(RwMatrixTag* m) {
    m->right.x = 1.0f;
    m->up.x = 0.0f;
    m->at.x = 0.0f;
    m->pos.x = 0.0f;
    m->right.y = 0.0f;
    m->up.y = 1.0f;
    m->at.y = 0.0f;
    m->pos.y = 0.0f;
    m->right.z = 0.0f;
    m->up.z = 0.0f;
    m->at.z = 1.0f;
    m->pos.z = 0.0f;
    m->flags = 0;
    m->pad1 = 0;
    m->pad2 = 0;
    m->pad3 = 0;
}

#endif
