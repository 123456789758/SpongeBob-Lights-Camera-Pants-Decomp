// The file name is made up (the original's isn't known).
// The world: loading a level (its rooms, its packs of resources, its objects, the boot script and
// the sounds) and unloading it, making objects from their data (now, or later from data kept
// waiting) and letting go of them, finding rooms, objects, portals and groups by name, marking the
// objects whose models are shown, blending the fog between the camera's rooms, and stepping the
// world and the parts on its lists on each frame. Then picking the players' handles, drawing the
// world (the fog, and the rooms the camera sees through its frustum), showing and hiding the groups
// of rooms, and its hash tables of objects by name and of the parts updated this frame. The names
// are made up.
// NON-MATCHING: nearly all of it matches; what's left is register numbering and scheduling in fn_vt68,
// fn_vt4C/fn_vt50, fn_8005E97C, fn_8005FA44, fn_8005F56C and the hash tables' fn_80061750/fn_800617B0.
#include "engine/unk_8005C3B0.h"
#include "engine/unk_8006D004.h"
#include "engine/unk_8006E550.h"
#include "engine/unk_800604C0.h"
#include "engine/unk_80054C8C.h"
#include "engine/unk_80021BB0.h"
#include "engine/unk_80042014.h"
#include "engine/unk_80047788.h"
#include "engine/unk_80023FF8.h"
#include "engine/unk_8002A6E8.h"
#include "engine/unk_8002EAFC.h"
#include "engine/unk_80030B20.h"
#include "engine/unk_80039F30.h"
#include "engine/unk_80062F18.h"
#include "engine/unk_80020014.h"
#include "engine/unk_80091848.h"
#include "engine/unk_8000C478.h"
#include "engine/unk_8009597C.h"
#include "engine/unk_80097604.h"
#include "engine/unk_80098F50.h"
#include <math.h>
#include <string.h>

inline Struct_80007C74::Struct_80007C74() {}

inline Struct_80022270_Chunk* Struct_8005DF84_Data::fn_findChunk(unsigned int type) {
    for (Struct_80022270_Chunk* c = unk4; c != 0; c = c->unk4) {
        if (c->unk0 == type) {
            return c;
        }
    }
    return 0;
}

extern "C" {
int stricmp(const char* a, const char* b);
void _rwFrameSyncDirty();
RwMatrix* RwFrameGetLTM(RwFrame* frame);
}

// Loads a script (true if it ran)
int fn_80069660(const char* name, bool b);
// Makes an object of the given type
Struct_80021F3C* fn_80026CAC(unsigned int type);
// Moves a frame
void fn_800AD7AC(RwFrame* frame, RwMatrix* m, int combine);

extern Struct_8010D524* lbl_804E6A20;
extern Struct_80021F3C* lbl_804E6798;

Struct_8005DF84* lbl_804E67C8;
bool lbl_804E67CC;
// The frustum the world was last drawn through
Struct_80093398* lbl_804E67D0;

// The objects are kept in the world's list by their first two words
static inline Struct_80008A8C* fn_link(Struct_80021F3C* o) {
    return static_cast<Struct_80021F3C_Base*>(o);
}
static inline Struct_80021F3C* fn_object(Struct_80008A8C* l) {
    return static_cast<Struct_80021F3C*>(static_cast<Struct_80021F3C_Base*>(l));
}

void* fn_8005D11C(void* x, const char* name) {
    Struct_8005DF84_Data* data = (Struct_8005DF84_Data*)x;
    int i = data->fn_8005D164(name);
    if (i != -1) {
        return &data->unk14[i];
    }
    return 0;
}

int Struct_8005DF84_Data::fn_8005D164(const char* name) const {
    for (unsigned int i = 0; i < unk10; i++) {
        if (unk14[i].unk0 != 0 && stricmp(unk14[i].unk0, name) == 0) {
            return i;
        }
    }
    return -1;
}

Struct_8005DF84::Struct_8005DF84() : unk80(0x100), unk148(0x40) {
    // NON-MATCHING: offsets or constants
    unk58 = 0;
    unk5C = 0;
    unk60 = 0;
    unk64 = 0;
    lbl_804E67C8 = this;
    unk4 = false;
    unk10 = 0;
    unk14 = 0;
    unk1C = 0;
    unk20 = 0;
    unk8 = 0;
    unkC = 0;
    unk28 = 0;
    unk24 = 0;
    unk154 = 0.0f;
    unk158 = 0.0f;
    unk160 = 0;
    unk15C = 0;
    unk34 = 0;
    unk2C = false;
    unk30 = 0;
    unk130 = 0;
    unk134 = 0.0f;
}

Struct_8005DF84_Pending::~Struct_8005DF84_Pending() {
    for (Node* n = unk0; n != 0;) {
        Node* next = n->unk8;
        fn_80095A24(n);
        n = next;
    }
    unk4 = 0;
    unk0 = 0;
}

Struct_8005DF84::~Struct_8005DF84() {
    if (unk5C != 0) {
        delete unk5C;
        unk5C = 0;
    }
    if (unk58 != 0) {
        delete unk58;
        unk58 = 0;
    }
    if (unk60 != 0) {
        delete unk60;
        unk60 = 0;
    }
    if (unk64 != 0) {
        delete unk64;
        unk64 = 0;
    }
    if (unk30 != 0) {
        delete[] unk30;
        unk30 = 0;
    }
    lbl_804E67C8 = 0;
    lbl_804E67CC = false;
}

void Struct_8005DF84::fn_vt0C() {
    fn_vt14();
    delete this;
}

static bool fn_8005FA44();

bool Struct_8005DF84::fn_vt10(const char* name) {
    // NON-MATCHING: register moves; register allocation (1 fewer instruction than the original)
    Struct_80099910 file;
    unsigned int i;
    fn_vt14();
    unk4 = true;
    Struct_8009A2A8 level(name);
    level = level.fn_8009B6A0();
    level.fn_8009B90C(0);
    level.fn_8009AE88();
    Struct_8010D524* drawers = lbl_804E6A20;
    drawers->fn_8010D7FC();
    Struct_8010BFDC* drawer = drawers->fn_8010D5BC();
    unk58 = fn_vt6C();
    unk58->fn_8001F934();
    unk60 = new Struct_8002EE6C;
    unk64 = new Struct_800489D8;
    Struct_8009A2A8 sounds(name);
    sounds.fn_8009B90C("sounds");
    lbl_804E6758->fn_vt0C(sounds.fn_8009B6A0().unk0);
    if (!file.fn_800999C8(name, true)) {
        return false;
    }
    unk10 = fn_80097680(&file, name);
    if (unk10 == 0) {
        return false;
    }
    file.fn_80099B60();
    Struct_8005DF84_Data* data = (Struct_8005DF84_Data*)fn_80097834(level.unk0);
    if (data == 0) {
        return false;
    }
    if (data->unk0 != 0xA0001) {
        return false;
    }
    unk14 = data;
    if (unk14->unk8 != 0x32) {
        return false;
    }
    unk18 = unk14->unk2C;
    if (unk18.fn_length() > 0) {
        fn_8006DDC0(unk18.unk0);
    }
    fn_8005FA44();
    if (unk14->unk28 != 0) {
        fn_80069660(unk14->unk28, true);
    }
    unk8C.fn_resize(unk14->unk10);
    for (i = 0; i < unk14->unk10; i++) {
        unk8C.unk0[i] = 0;
    }
    unk9C.unk8 = &unkD8;
    unk28 = 0;
    unk2C = false;
    unk30 = new int[unk14->unk38];
    memset(unk30, 0, unk14->unk38 * sizeof(int));
    unk34 = 0;
    unk1C = unk14->unk18;
    unk20 = new Struct_8006E550*[unk1C];
    for (i = 0; i < unk1C; i++) {
        unk20[i] = fn_vt3C(unk14->unk1C[i]);
        if (unk20[i] == 0) {
            return false;
        }
    }
    Struct_80022270_Chunk* c = data->fn_findChunk(0xA0008);
    if (c != 0) {
        unk5C = new Struct_80062440(this);
        unk5C->fn_vt0C(c);
    }
    for (i = 0; i < unk14->unk30; i++) {
        Struct_80022270* o = unk14->unk34[i];
        if (o->unk0 != 0xA0003) {
            return false;
        }
        if (o->unk58[0] & 1) {
            fn_80060224(o);
        } else {
            fn_vt40(o, true, false);
        }
    }
    Struct_80021F3C* camera = fn_8005E4E0(unk14->unk24);
    if (camera != 0 && (camera->unk54 & 8)) {
        drawer->fn_8010C3A8(static_cast<Struct_80023FF8*>(camera), true, 0.0f);
    } else {
        camera = drawer->fn_8010C1A0();
    }
    if (camera == 0) {
        return false;
    }
    fn_800604C0();
    fn_800977BC(unk10);
    unk8 = 0;
    unk130 = 0;
    unk134 = 0.0f;
    return true;
}

bool Struct_8005DF84::fn_vt14() {
    // NON-MATCHING: register allocation
    unsigned int i;
    unk38.fn_resize(0);
    unk24 = 0;
    if (!unk4) {
        return true;
    }
    {
        _rwFrameSyncDirty();
        lbl_804E6A20->fn_8010D7FC();
        Struct_80008A8C* head = &unk78;
        for (Struct_80008A8C* l = unk78.unk0; l != head; l = unk78.unk0) {
            fn_object(l)->fn_vt20();
        }
        if (unk20 != 0) {
            for (i = 0; i < unk1C; i++) {
                if (unk20[i] != 0) {
                    unk20[i]->fn_vt20();
                }
            }
            delete[] unk20;
            unk20 = 0;
        }
        for (i = 0; i < unkE8.unk4; i++) {
            Struct_8006440C* r = unkE8.unk0[i];
            r->fn_8006454C();
            r->~Struct_8006440C();
            fn_80095A24(r);
        }
        unkE8.fn_resize(0);
        if (unk30 != 0) {
            delete[] unk30;
            unk30 = 0;
        }
        unk2C = false;
        unk28 = 0;
        unk34 = 0;
        unk48.fn_resize(0);
        if (unk58 != 0) {
            delete unk58;
            unk58 = 0;
        }
        if (unk60 != 0) {
            delete unk60;
            unk60 = 0;
        }
        if (unk64 != 0) {
            delete unk64;
            unk64 = 0;
        }
        for (i = 0; i < unk8C.unk4; i++) {
            if (unk8C.unk0[i] != 0) {
                delete unk8C.unk0[i];
                unk8C.unk0[i] = 0;
            }
        }
        unk8C.fn_resize(0);
        if (unk10 != 0) {
            fn_80097724(unk10);
            unk10 = 0;
        }
        fn_8006DF34(unk18.unk0);
        lbl_804E6758->fn_vt10();
        unk4 = false;
        lbl_804E67CC = false;
    }
    return true;
}

Struct_8006E550* Struct_8005DF84::fn_vt3C(Struct_80022270_Chunk* data) {
    if (data->unk0 == 0xA0002) {
        return new Struct_8006E550(this, static_cast<Struct_8006E550_Data*>(data));
    }
    return 0;
}

Struct_8006E550* Struct_8005DF84::fn_8005DF84(const char* name) const {
    for (unsigned int i = 0; i < unk1C; i++) {
        if (strcmp(unk20[i]->unk2C->unk8, name) == 0) {
            return unk20[i];
        }
    }
    return 0;
}

int Struct_8005DF84::fn_8005E000() {
    if (unk38.unk4 != 0) {
        return unk38.unk0[0];
    }
    return -1;
}

Struct_8006E550* Struct_8005DF84::fn_8005E020(const char* name) {
    for (unsigned int i = 0; i < unk1C; i++) {
        if (strcmp(unk20[i]->unk2C->unk8, name) == 0) {
            Struct_8006E550* room = unk20[i];
            if ((room->unk24 & 4) == 4) {
                bool added;
                if (unk38.fn_find(i) == -1) {
                    unk38.fn_80009A94(i);
                    added = true;
                } else {
                    added = false;
                }
                if (added) {
                    room->fn_8006CA64("notplayable");
                    room->unk24 |= 8;
                }
                return room;
            }
        }
    }
    return 0;
}

Struct_8001EBCC_Portal* Struct_8005DF84::fn_8005E16C(const char* name) const {
    // NON-MATCHING: register allocation
    for (unsigned int i = 0; i < unk1C; i++) {
        Struct_8006E550_Data* data = unk20[i]->unk2C;
        for (unsigned int j = 0; j < data->unk40; j++) {
            Struct_8001EBCC_Portal* p = data->unk44[j];
            if (stricmp(p->unk24, name) == 0) {
                return p;
            }
        }
    }
    return 0;
}

Struct_80021F3C* Struct_8005DF84::fn_vt40(Struct_80022270* data, bool place, bool x) {
    if (unk80.fn_80061B14(data->unk48) != 0) {
        return 0;
    }
    Struct_80021F3C* o = fn_80026CAC(data->unk58[1]);
    if (o == 0) {
        return 0;
    }
    if (!o->fn_vt24(this, data)) {
        o->fn_vt20();
        return 0;
    }
    if (x) {
        o->unk11 = true;
    }
    Struct_80008A8C* l = fn_link(o);
    l->unk4 = &unk78;
    l->unk0 = unk78.unk0;
    unk78.unk0->unk4 = l;
    unk78.unk0 = l;
    unk80.fn_800619C4(o);
    if (place) {
        Struct_8006E550* room = fn_8005DF84(data->unk4C);
        if (room != 0) {
            o->fn_80023250(&room, 1);
        } else {
            Struct_80021F3C* parent = fn_8005E4E0(data->unk4C);
            if (parent != 0) {
                parent->fn_80022E30()->fn_8002D240(o->fn_80022E30(), "");
            } else if (strcmp(data->unk4C, "zpw") == 0) {
                o->fn_80023128(true);
            } else {
                o->fn_vt20();
                return 0;
            }
        }
    }
    fn_8005F1F8(o, data->unk50);
    return o;
}

void Struct_8005DF84::fn_vt44(Struct_80021F3C* o) {
    Struct_80008A8C* l = fn_link(o);
    l->unk0->unk4 = l->unk4;
    l->unk4->unk0 = l->unk0;
    unsigned int i = unk48.fn_find(o);
    if (i != -1) {
        unk48.fn_eraseOrdered(i);
    }
    unk80.fn_80061A94(o);
}

Struct_80021F3C* Struct_8005DF84::fn_8005E4E0(const char* name) {
    return unk80.fn_80061B14(name);
}

void Struct_8005DF84::fn_8005E50C(Struct_80009A94<Struct_80021F3C*>* out, unsigned int mask) {
    for (Struct_80008A8C* l = unk78.unk0; l != &unk78; l = l->unk0) {
        Struct_80021F3C* o = fn_object(l);
        if (o->unk54 & mask) {
            out->fn_80009A94(o);
        }
    }
}

Struct_80021F3C* Struct_8005DF84::fn_vt48(const char* from, const char* name, const char* parent,
                                          bool children) {
    Struct_80022270* data = fn_8005EB00(from);
    if (data != 0) {
        return fn_8005E97C(data, name, parent, children);
    }
    return 0;
}

// The data an object made from a pack's resources is given
struct Struct_8005E620_Data : public Struct_80022270 {
    void* unk60;
    int unk64;
    int unk68;
};

// The same with the more a model's kind has
struct Struct_8005E620_Data2 : public Struct_8005E620_Data {
    int unk6C;
    int unk70;
    int unk74;
};

// A model's data: its kind, its resources and how it's drawn
struct Struct_8005E620_Model {
    int unk0;
    void* unk4;
    bool unk8;
    bool unk9;
    bool unkA;
    bool unkB;
    bool unkC;
    bool unkD;
    int unk10;
    int unk14;
    int unk18;
};

// The same for a kind with no more to say
struct Struct_8005E620_Plain {
    int unk0;
    void* unk4;
    bool unk8;
    bool unk9;
};

struct Struct_8005E620_Extra {
    ~Struct_8005E620_Extra() {}

    const char* unk0;
    bool unk4;
    bool unk5;
    bool unk6;
    bool unk7;
    float unk8;
};

// Makes m the identity
static inline void fn_identity(RwMatrix* m) {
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

Struct_80021F3C* Struct_8005DF84::fn_vt4C(const char* pack, const char* name, const char* parent) {
    // NON-MATCHING: instruction order; register allocation, stack layout
    int i = lbl_804E67C8->unk14->fn_8005D164(pack);
    if (i < 0) {
        return 0;
    }
    Struct_8005E620_Data data;
    RwMatrix m;
    Struct_8005E620_Extra extra;
    Struct_8005E620_Plain model;
    data.unk4 = 0;
    data.unk0 = 0xA0003;
    fn_identity(&m);
    memcpy(&data.unk8, &m, sizeof(RwMatrix));
    data.unk48 = "";
    data.unk4C = "";
    data.unk50 = 0;
    data.unk58[0] = 3;
    data.unk58[1] = 1;
    extra.unk0 = "";
    extra.unk4 = true;
    extra.unk5 = false;
    extra.unk6 = false;
    extra.unk7 = true;
    extra.unk8 = 1.0f;
    data.unk54 = i;
    Struct_8006477C* r = fn_8005F4CC(i);
    data.unk60 = &model;
    model.unk4 = (void*)r->unk34->unk0;
    model.unk8 = false;
    model.unk9 = false;
    model.unk0 = 1;
    data.unk64 = 0;
    data.unk68 = 0;
    return fn_8005E97C(&data, name, parent, false);
}

Struct_80021F3C* Struct_8005DF84::fn_vt50(const char* pack, const char* name, const char* parent) {
    // NON-MATCHING: instruction order; register allocation, stack layout
    int i = lbl_804E67C8->unk14->fn_8005D164(pack);
    if (i < 0) {
        return 0;
    }
    Struct_8005E620_Data2 data;
    RwMatrix m;
    Struct_8005E620_Model model;
    data.unk4 = 0;
    data.unk0 = 0xA0003;
    fn_identity(&m);
    memcpy(&data.unk8, &m, sizeof(RwMatrix));
    data.unk48 = "";
    data.unk4C = "";
    data.unk50 = 0;
    data.unk58[0] = 3;
    data.unk58[1] = 7;
    data.unk6C = 0;
    data.unk70 = 0;
    data.unk74 = 0;
    model.unkA = true;
    model.unkB = true;
    model.unkC = false;
    model.unkD = false;
    model.unk10 = 0;
    model.unk14 = 5;
    model.unk18 = 2;
    data.unk54 = i;
    Struct_8006477C* r = fn_8005F4CC(i);
    data.unk60 = &model;
    model.unk4 = (void*)r->unk34->unk0;
    model.unk8 = true;
    model.unk9 = false;
    model.unk0 = 2;
    data.unk64 = 0;
    data.unk68 = 0;
    return fn_8005E97C(&data, name, parent, false);
}

Struct_80021F3C* Struct_8005DF84::fn_8005E97C(Struct_80022270* data, const char* name,
                                              const char* parent, bool children) {
    // NON-MATCHING: register moves, branch layout; register allocation (2 more instructions than the original)
    if (data == 0) {
        return 0;
    }
    Struct_8009A2A8 made;
    const char* oldName = data->unk48;
    const char* oldParent = data->unk4C;
    if (name == 0) {
        static int count = 0;
        count++;
        made.fn_8009B4D8("__object%d", count);
        data->unk48 = made.unk0;
    } else {
        data->unk48 = name;
    }
    if (parent != 0) {
        data->unk4C = parent;
    }
    Struct_80021F3C* o = fn_vt40(data, true, true);
    if (o != 0) {
        if (children) {
            for (Struct_8005DF84_Pending::Node* n = unkE0.unk0; n != 0; n = n ? n->unk8 : 0) {
                Struct_80022270* child = n->unk0;
                if (strcmp(child->unk4C, oldName) == 0) {
                    if (name == 0) {
                        fn_8005E97C(child, 0, data->unk48, true);
                    } else {
                        fn_8005E97C(child, child->unk48, data->unk48, true);
                    }
                }
            }
        }
        o->fn_80064594();
    }
    data->unk48 = oldName;
    data->unk4C = oldParent;
    return o;
}

Struct_80022270* Struct_8005DF84::fn_8005EB00(const char* name) {
    // NON-MATCHING: instruction order
    Struct_8005DF84_Pending::Node* n = unkE0.unk0;
    while (n != 0) {
        Struct_80022270* data = n->unk0;
        if (strcmp(data->unk48, name) == 0) {
            return data;
        }
        if (n != 0) {
            n = n->unk8;
        }
    }
    return 0;
}

bool Struct_8005DF84::fn_vt54() {
    return true;
}

// Adds h to the list (false if it's there already)
static inline bool fn_800613EC(Struct_80009A94<Struct_80026CAC>* list, const Struct_80026CAC& h) {
    if (list->fn_find(h) == -1) {
        list->fn_80009A94(h);
        return true;
    }
    return false;
}

void Struct_8005DF84::fn_8005EB80(Struct_80021F3C* o) {
    Struct_80042090* model = o->fn_80061598();
    if (model != 0 && fn_800613EC(&unk138, o->fn_80061590())) {
        model->fn_800615A0(false);
    }
    Struct_8002CF54* tree = o->fn_80061588();
    if (tree != 0) {
        for (Struct_8002CF54* c = tree->fn_80023FC0(); c != 0; c = c->fn_80023FAC()) {
            if (c->fn_80023F9C() != 0) {
                fn_8005EB80(c->fn_80023F9C());
            }
        }
    }
}

// What the parts marked are updated with
#pragma explicit_zero_data on
static const int* lbl_804E55D8 = 0;
static const int* lbl_804E55DC = 0;
static const int* lbl_804E55E0 = 0;
#pragma explicit_zero_data off

bool Struct_8005DF84::fn_vt58(unsigned int mask) {
    if (lbl_804E6798 == 0) {
        return false;
    }
    unk64->fn_80049D3C(true);
    unk138.fn_resize(0);
    unk148.fn_80061884();
    for (Struct_80008A8C* l = unk78.unk0; l != &unk78; l = l->unk0) {
        Struct_80021F3C* o = fn_object(l);
        if (o->unk54 & mask) {
            if (o->unk34 != 0) {
                Struct_8002CE84* p = o->unk34;
                unk148.fn_800617B0(p, lbl_804E55D8);
            }
            if (o->unk28 != 0) {
                Struct_8002CE84* p = o->unk28;
                unk148.fn_800617B0(p, lbl_804E55DC);
            }
            if (o->unk30 != 0) {
                Struct_8002CE84* p = o->unk30;
                unk148.fn_800617B0(p, lbl_804E55E0);
            }
            fn_8005EB80(o);
        }
    }
    return true;
}

bool Struct_8005DF84::fn_vt5C() {
    unk64->fn_8004A040();
    unk148.fn_80061884();
    for (unsigned int i = 0; i < unk138.unk4; i++) {
        Struct_80021F3C* o = fn_getObject(unk138.unk0[i]);
        if (o != 0 && o->unk38 != 0) {
            Struct_80042090* m = o->unk38;
            m->unk2C_80 = m->unk2C_40;
        }
    }
    unk138.fn_clear();
    return true;
}

Struct_80021D14* Struct_8005DF84::fn_8005F140(const char* name) {
    if (name == 0 || *name == '\0') {
        return 0;
    }
    Struct_80049D3C_Iter<Struct_80021D14> it;
    for (it.fn_begin(&unkF8); it.fn_valid(); ++it) {
        if (strcmp((*it)->unk18.unk0, name) == 0) {
            return *it;
        }
    }
    return 0;
}

bool Struct_8005DF84::fn_8005F1F8(Struct_80021F3C* o, const char* name) {
    // NON-MATCHING: register moves, branch layout (3 fewer instructions than the original)
    if (name == 0 || *name == '\0') {
        if (o->unk68 != 0) {
            o->unk68->fn_80021E2C(o);
        }
    } else {
        Struct_80021D14* g = fn_8005F140(name);
        if (g == 0 || o->unk68 != g) {
            if (o->unk68 != 0) {
                o->unk68->fn_80021E2C(o);
            }
            if (g == 0) {
                g = new Struct_80021D14(Struct_8009A2A8(name));
                g->unk4 = &unkF8;
                g->unk0 = unkF8.unk0;
                unkF8.unk0->unk4 = g;
                unkF8.unk0 = g;
            }
            g->fn_80021D68(o);
        }
    }
    return true;
}

void Struct_8005DF84::fn_vt60() {
    // NON-MATCHING: register allocation
    Struct_80049D3C_Iter<Struct_8006477C> it;
    for (it.fn_begin(&unkD8); it.fn_valid();) {
        Struct_8006477C* r = *it;
        ++it;
        r->fn_80064AA8();
    }
    for (unsigned int i = 0; i < unk38.unk4;) {
        Struct_8006E550* room = unk20[unk38.unk0[i]];
        if (room->fn_vt38()) {
            room->fn_8006CA64("playable");
            room->fn_8006EC4C(8);
            unk38.fn_removeAt(i);
        } else {
            i++;
        }
    }
}

Struct_8006477C* Struct_8005DF84::fn_8005F4CC(unsigned int i) {
    if (i < unk8C.unk4) {
        Struct_8006477C* r = unk8C.unk0[i];
        if (r == 0) {
            r = new Struct_8006477C(&unk14->unk14[i]);
            unk8C.unk0[i] = r;
            r->unk8 = &unkD8;
        }
        return r;
    }
    return &unk9C;
}

void Struct_8005DF84::fn_8005F56C(float dt, Struct_8006E550* room) {
    // NON-MATCHING: instruction order; register allocation (integer and float)
    if (room != unk15C) {
        bool blending = false;
        if (unk24 != 0) {
            if (unk158 != 0.0f && unk160 == room) {
                unk15C = room;
                blending = true;
                unk154 = unk158 - unk154;
            }
            unk160 = unk24;
        }
        if (!blending) {
            unk15C = room;
            unk154 = 0.0f;
            if (unk24 != 0) {
                unk158 = 2.0f;
            } else {
                unk158 = 0.0f;
            }
        }
    }
    if (0.0f != unk158) {
        unk154 += dt;
        if (unk154 >= unk158) {
            unk158 = 0.0f;
            unk154 = 0.0f;
        }
    }
    Struct_8010BFDC* drawer = lbl_804E6A20->fn_first();
    Struct_80023FF8* camera = drawer != 0 ? drawer->fn_8010C1A0() : 0;
    if (camera == 0) {
        return;
    }
    if (unk158 != 0.0f) {
        float t = unk154 / unk158;
        Struct_8006E550* to = unk15C;
        Struct_8006E550* from = unk160;
        unsigned int colours[2] = {0, 0};
        float fars[2] = {0.0f, 0.0f};
        int toOn = to->unk58;
        colours[0] = to->unk5C;
        colours[1] = from->unk5C;
        fars[0] = to->unk60;
        fars[1] = from->unk60;
        int fromOn = from->unk58;
        bool done = false;
        unk168 = toOn != 0 || fromOn != 0;
        if (fromOn != 0 && toOn == 0) {
            done = true;
            unk164 = fars[1] * (1.0f - t) + camera->unk84 * t;
            unk16C = colours[1];
        } else if (fromOn == 0 && toOn != 0) {
            done = true;
            unk164 = fars[0] * t + camera->unk84 * (1.0f - t);
            unk16C = colours[0];
        }
        if (!done) {
            unsigned int rb = colours[1] & 0xFF00FF;
            unsigned int ag = (colours[1] >> 8) & 0xFF00FF;
            unsigned int k = 256.0f * t;
            unk16C = (((k * ((colours[0] & 0xFF00FF) - rb)) >> 8) + rb) & 0xFF00FF |
                     ((((k * (((colours[0] >> 8) & 0xFF00FF) - ag)) >> 8) + ag) << 8) & 0xFF00FF00;
            unk164 = fars[0] * t + fars[1] * (1.0f - t);
        }
    } else {
        unk168 = unk15C->unk58;
        unk16C = unk15C->unk5C;
        unk164 = unk15C->unk60;
    }
}

Struct_8001ED98* Struct_8005DF84::fn_vt6C() {
    return new Struct_8001ED98((Struct_8001EBCC_World*)this);
}

bool Struct_8005DF84::fn_8005F8B8(Struct_80021F3C* o, Struct_8006E550* room, RwMatrix* m) {
    o->fn_80022FC8(false);
    fn_800AD7AC(o->unk6C, m, 0);
    Struct_80031DC8* p = o->unk28;
    if (p != 0 && p->fn_vt4C() == 2) {
        static_cast<Struct_8003A240*>(p)->fn_8003A3F4(m);
    }
    Struct_80030D80* c = o->unk2C;
    bool in = false;
    if (c != 0 && c->unk14->unk4C != 0) {
        unk58->fn_800145E8(c->unk14);
        in = true;
    }
    if (in) {
        c->fn_80030B20(m);
        if (o->unk10) {
            int kind = c->unk14->unk48;
            if (kind == 1 || kind == 0) {
                Struct_80007C74 pad(0.5f, 2.0f, 0.5f);
                if (!unk58->fn_80014390(c->unk14, &pad, (unsigned int)room)) {
                    Struct_80007C74 big(10.0f, 20.0f, 10.0f);
                    if (!unk58->fn_80014390(c->unk14, &big, (unsigned int)room)) {
                        for (;;) {
                        }
                    }
                }
            } else {
                unk58->fn_80014234(c->unk14, (unsigned int)room, false);
            }
        }
    } else {
        o->fn_80023250(&room, 1);
    }
    return true;
}

void Struct_8005DF84::fn_vt64(float dt) {
    if (unk2C) {
        return;
    }
    float t = 1000.0f * (unk134 + dt);
    float ms = floor(t);
    unk134 = 0.001f * (t - ms);
    unk130 += (unsigned int)(0.01f + ms);
    fn_vt60();
    fn_8005FB9C(dt);
    for (unsigned int i = 0; i < unk1C; i++) {
        unk20[i]->fn_8006EC4C(1);
    }
    unkC = unk8;
}

// Loads the boot script (once)
static bool fn_8005FA44() {
    // NON-MATCHING: branch layout; register allocation (1 fewer instruction than the original)
    if (!lbl_804E67CC && fn_80069660("boot.gm", true)) {
        lbl_804E67CC = true;
    }
    return lbl_804E67CC;
}

void Struct_8005DF84::fn_8005FB9C(float dt) {
    // NON-MATCHING: register allocation
    Struct_8010BFDC* drawer = lbl_804E6A20->fn_first();
    Struct_80023FF8* camera = drawer != 0 ? drawer->fn_8010C1A0() : 0;
    if (camera != 0 && camera->unk5C != 0) {
        Struct_8006E550* room = camera->unk60[0];
        fn_8005F56C(dt, room);
        if (unk24 != room) {
            room->fn_8006F0F0(++unk28);
            for (unsigned int i = 0; i < unk1C; i++) {
                if (unk28 == unk20[i]->unk64) {
                    unk20[i]->fn_8006F178();
                } else {
                    unk20[i]->fn_8006F208();
                }
            }
            unk24 = room;
        }
    }
    unk60->fn_8002F1D4();
    if (unk5C != 0) {
        unk5C->fn_vt10(dt);
    }
    if (lbl_804E6798 != 0) {
        Struct_8005583C* cut = static_cast<Struct_8005583C*>(lbl_804E6798->unk34);
        if (cut != 0) {
            cut->fn_vt2C(dt);
            unk168 = cut->unk194;
            if (unk168 != 0) {
                unk16C = cut->unk19C;
                unk164 = cut->unk198;
            }
        }
        fn_vt7C(dt, &unk110);
        fn_vt7C(dt, &unk118);
        fn_vt7C(dt, &unk120);
        fn_vt7C(dt, &unk128);
    } else {
        fn_vt78(dt, &unk110);
        fn_vt78(dt, &unk118);
        fn_vt78(dt, &unk120);
        fn_vt78(dt, &unk128);
    }
    unk58->fn_80014084();
    unk58->fn_80016304();
    unk58->fn_80014060();
    if (unk64 != 0) {
        unk64->fn_80048CC4(dt);
    }
    for (unsigned int i = 0; i < unk100.unk4; i++) {
        Struct_80021F3C* o = fn_getObject(unk100.unk0[i]);
        if (o != 0) {
            o->fn_vt20();
        }
    }
    unk100.fn_resize(0);
}

// Steps on the parts on a list that are due: the ones for the rooms they're in (and not too often)
int Struct_8005DF84::fn_vt78(float dt, Struct_80008A8C* list) {
    // NON-MATCHING: branch layout; register allocation (integer and float) (1 more instruction than the original)
    int n = 0;
    Struct_80049D3C_Iter<Struct_8002CE84> it;
    for (it.fn_begin(list); it.fn_valid(); ++it) {
        Struct_8002CE84* p = *it;
        bool step = true;
        if ((p->unk24 & 8) != 0 && p->Struct_80023F8C::unk4->unk38 != 0 &&
            p->Struct_80023F8C::unk4->unk38->unk30 - unkC <= 0) {
            step = false;
        }
        unsigned int interval = p->unk1C;
        if (step && interval != 0) {
            unsigned int wait = p->Struct_8002CE84_Base::unk0;
            bool due;
            if (wait == 0) {
                p->Struct_8002CE84_Base::unk0 = interval;
                due = true;
            } else {
                p->Struct_8002CE84_Base::unk0 = wait - 1;
                due = false;
            }
            step = due;
        }
        if (step) {
            float dt = 0.001f * (unk130 - p->Struct_8002CE84_Base::unk4);
            p->Struct_8002CE84_Base::unk4 = unk130;
            dt = dt > 0.33333f ? 0.33333f : dt;
            dt = 0.005f > dt ? 0.005f : dt;
            p->fn_vt2C(dt);
            n++;
        }
    }
    return n;
}

int Struct_8005DF84::fn_vt7C(float dt, Struct_80008A8C* list) {
    // NON-MATCHING: branch layout; register allocation (integer and float) (1 more instruction than the original)
    int n = 0;
    Struct_80049D3C_Iter<Struct_8002CE84> it;
    for (it.fn_begin(list); it.fn_valid(); ++it) {
        Struct_8002CE84* p = *it;
        if (unk148.fn_80061750(p) != 0) {
            continue;
        }
        bool step = true;
        if ((p->unk24 & 8) != 0 && p->Struct_80023F8C::unk4->unk38 != 0 &&
            p->Struct_80023F8C::unk4->unk38->unk30 - unkC <= 0) {
            step = false;
        }
        unsigned int interval = p->unk1C;
        if (step && interval != 0) {
            unsigned int wait = p->Struct_8002CE84_Base::unk0;
            bool due;
            if (wait == 0) {
                p->Struct_8002CE84_Base::unk0 = interval;
                due = true;
            } else {
                p->Struct_8002CE84_Base::unk0 = wait - 1;
                due = false;
            }
            step = due;
        }
        if (step) {
            float dt = 0.001f * (unk130 - p->Struct_8002CE84_Base::unk4);
            p->Struct_8002CE84_Base::unk4 = unk130;
            dt = dt > 0.33333f ? 0.33333f : dt;
            dt = 0.005f > dt ? 0.005f : dt;
            p->fn_vt2C(dt);
            n++;
        }
    }
    return n;
}

bool Struct_8005DF84::fn_80060224(Struct_80022270* data) {
    // NON-MATCHING: branch layout (1 more instruction than the original)
    Struct_8005DF84_Pending::Node* n =
        (Struct_8005DF84_Pending::Node*)fn_800959F4(sizeof(Struct_8005DF84_Pending::Node), 0);
    n->unk0 = data;
    if (unkE0.unk4 == 0) {
        unkE0.unk4 = n;
        unkE0.unk0 = n;
        n->unk8 = 0;
        n->unk4 = 0;
    } else {
        unkE0.unk4->unk8 = n;
        n->unk4 = unkE0.unk4;
        n->unk8 = 0;
        unkE0.unk4 = n;
    }
    if (data->unk58[0] & 2) {
        return true;
    }
    Struct_8006477C* r = fn_8005F4CC(data->unk54);
    const char* parent = data->unk4C;
    while (parent != 0) {
        Struct_8006E550* room = fn_8005DF84(parent);
        if (room != 0) {
            room->fn_8006EE38(r);
            return true;
        }
        if (strcmp(parent, "zpw") == 0) {
            Struct_8006440C* user = (Struct_8006440C*)fn_800959F4(sizeof(Struct_8006440C), 0);
            if (user != 0) {
                new (user) Struct_8006440C;
            }
            user->fn_80064490(r);
            fn_80068914(true);
            user->fn_80064504();
            fn_80068914(false);
            unkE8.fn_80009A94(user);
            return true;
        }
        Struct_80022270* p = fn_8005EB00(parent);
        parent = p != 0 ? p->unk4C : 0;
    }
    Struct_8005DF84_Pending::Node* last = unkE0.unk4;
    if (last != 0) {
        if (last == unkE0.unk0) {
            fn_80095A24(last);
            unkE0.unk0 = 0;
            unkE0.unk4 = 0;
        } else {
            unkE0.unk4 = last->unk4;
            unkE0.unk4->unk8 = 0;
            fn_80095A24(last);
        }
    }
    return false;
}

extern Struct_8010BFDC* lbl_804E6A18;
extern RwCamera* lbl_804E6754;
// Whether a model was drawn
extern int lbl_804E6A38;

// Starts drawing to the camera, and stops
void fn_800A1608(RwCamera* camera);
void fn_800A1610(bool update);
// Draws the world for a camera
extern "C" void fn_8010D110(Struct_8010BFDC* d, RwCamera* camera);
extern "C" void fn_80176448(Struct_80176014* g, RwCamera* camera, int frame);
extern "C" void fn_801764F0(Struct_80176014* g);

// A game object with a player's data (only the parts used)
class Struct_800604C0_Object : public Struct_80021F3C {
public:
    int unk70;
    signed char* unk74;
};

// What draws the world for a camera, with what it's drawing (only the parts used)
class Struct_800604C0_Drawer : public Struct_8010BFDC {
public:
    int unk18;
    int unk1C;
    int unk20;
};

// RenderWare's camera with its frustum planes
struct RwFrustumPlane {
    Struct_8000DCDC unk0;
    unsigned char unk10[4];
};
struct Struct_800604C0_Camera : public RwCamera {
    int unk80[(0x94 - 0x80) / 4];
    RwFrustumPlane unk94[6];
};

// The renderer's state (only the parts used): the frustum the world is drawn in, and the fog
class Struct_800604C0_Render {
public:
    int unk0[0x54 / 4];
    Struct_80093398 unk54;
    int unkF0;
    int unkF4;
    int unkF8;
    float unkFC;
    unsigned int unk100;
};

static inline Struct_800604C0_Render* fn_render() {
    return (Struct_800604C0_Render*)fn_80176014();
}

void Struct_8005DF84::fn_800604C0() {
    // NON-MATCHING: register allocation
    unsigned int i;
    unk68.fn_resize(0);
    for (i = 0; i < unk48.unk4; i++) {
        Struct_800604C0_Object* o = static_cast<Struct_800604C0_Object*>(unk48.unk0[i]);
        if ((o->unk54 & 0x20) != 0 && o->unk74 != 0 && o->unk74[1] == 1 && unk68.unk4 < 2) {
            unk68.fn_80009A94(o->unk58);
        }
    }
    for (i = 0; i < unk1C; i++) {
        unk20[i]->fn_8006F360();
    }
}

void Struct_8005DF84::fn_vt68() {
    // NON-MATCHING: float loads and stores, ours makes a call that the original inlines; register allocation (integer and float), stack layout (2 fewer instructions than the original)
    unk8++;
    Struct_80023FF8* camera = lbl_804E6A18 != 0 ? lbl_804E6A18->fn_8010C1A0() : 0;
    if (camera != 0) {
        fn_render()->unkF8 = unk168;
        if (unk168 != 0) {
            float far = unk164;
            unsigned int colour = unk16C;
            Struct_800604C0_Render* r = fn_render();
            r->unk100 = colour;
            r->unkFC = far;
        }
    }
    Struct_800604C0_Drawer* drawer = static_cast<Struct_800604C0_Drawer*>(lbl_804E6A18);
    camera = drawer->fn_8010C1A0();
    Struct_8005583C* cut = 0;
    if (lbl_804E6798 != 0) {
        cut = static_cast<Struct_8005583C*>(lbl_804E6798->unk34);
    }
    if (camera != 0) {
        lbl_804E67D0 = 0;
        if (camera->unk5C == 1 || cut != 0) {
            fn_800609CC(&unk48, true);
        }
        Struct_800604C0_Camera* rw = (Struct_800604C0_Camera*)lbl_804E6754;
        if (camera->unk5C == 1 && (cut == 0 || cut->unk5C != 9 || cut->unk100 == 0)) {
            Struct_8006E550* room = camera->unk60[0];
            RwMatrix* m = RwFrameGetLTM(rw->unk4);
            Struct_80007C74 pos(m->unk30.x, m->unk30.y, m->unk30.z);
            Struct_80007C74 right(-m->unk0.x, -m->unk0.y, -m->unk0.z);
            Struct_80007C74 up(m->unk10.x, m->unk10.y, m->unk10.z);
            Struct_80007C74 at(m->unk20.x, m->unk20.y, m->unk20.z);
            Struct_8000DCDC planes[6];
            planes[0] = rw->unk94[1].unk0;
            planes[1] = rw->unk94[0].unk0;
            planes[2] = rw->unk94[4].unk0;
            planes[3] = rw->unk94[2].unk0;
            planes[4] = rw->unk94[3].unk0;
            planes[5] = rw->unk94[5].unk0;
            Struct_80093398 frustum;
            frustum.fn_80092544(&pos, &at, &right, &up, planes, true);
            fn_render()->unk54 = frustum;
            fn_render()->unkF0 = 1;
            room->fn_vt34(&frustum, 0);
            fn_render()->unkF0 = 0;
        }
    }
    if (cut != 0 && cut->unk5C == 9 && drawer->unk20 == 0) {
        cut->fn_8005775C();
    }
    if (unk168 != 0) {
        fn_render()->unkF8 = 0;
    }
}

void Struct_8005DF84::fn_800609CC(Struct_80009A94<Struct_80021F3C*>* objects, bool b) {
    // NON-MATCHING: comparisons; register allocation
    for (unsigned int i = 0; i < objects->unk4; i++) {
        Struct_80042090* m = objects->unk0[i]->unk38;
        if (m != 0) {
            bool draw = false;
            if (m->unk2C_80 && m->unk30 != unk8) {
                draw = true;
            }
            if (draw) {
                lbl_804E6A38 = 0;
                m->fn_vt44();
                if (lbl_804E6A38 != 0) {
                    m->unk30 = unk8;
                }
            }
        }
    }
}

// The index of the group with the given name (-1 if none)
inline int Struct_8005DF84::fn_findGroup(const char* name) {
    for (unsigned int i = 0; i < unk14->unk38; i++) {
        if (stricmp(name, unk14->unk3C[i].unk0) == 0) {
            return i;
        }
    }
    return -1;
}

// How many groups are shown
inline int Struct_8005DF84::fn_groupsShown() {
    int n = 0;
    for (unsigned int i = 0; i < unk14->unk38; i++) {
        if (unk30[i] != 0) {
            n++;
        }
    }
    return n;
}

bool Struct_8005DF84::fn_vt18() {
    if (unk2C) {
        return false;
    }
    unk2C = true;
    return true;
}

bool Struct_8005DF84::fn_vt1C(const char* name) {
    if (!unk2C) {
        return false;
    }
    int i = fn_findGroup(name);
    if (i == -1) {
        return false;
    }
    unk30[i] = 0;
    return true;
}

bool Struct_8005DF84::fn_vt20(const char* name) {
    if (!unk2C) {
        return false;
    }
    int i = fn_findGroup(name);
    if (i == -1) {
        return false;
    }
    unk30[i] = 1;
    return true;
}

bool Struct_8005DF84::fn_vt24() {
    if (!unk2C) {
        return false;
    }
    for (unsigned int i = 0; i < unk14->unk38; i++) {
        unk30[i] = 0;
    }
    return true;
}

bool Struct_8005DF84::fn_vt28() {
    // NON-MATCHING: register moves; register allocation
    if (!unk2C) {
        return false;
    }
    unk2C = false;
    unk34++;
    for (unsigned int i = 0; i < unk14->unk38; i++) {
        if (unk30[i] != 0) {
            Struct_8005DF84_Group* g = &unk14->unk3C[i];
            for (unsigned int j = 0; j < g->unk4; j++) {
                unk20[g->unk8[j]]->unk68 = unk34;
                unk20[g->unk8[j]]->fn_vt24();
            }
        }
    }
    for (unsigned int i = 0; i < unk1C; i++) {
        Struct_8006E550* room = unk20[i];
        if (unk34 != room->unk68) {
            room->fn_vt28();
        }
    }
    unk24 = 0;
    return true;
}

bool Struct_8005DF84::fn_vt2C(const char* name) {
    if (unk2C) {
        return false;
    }
    int i = fn_findGroup(name);
    if (i == -1) {
        return false;
    }
    if (unk30[i] != 0) {
        return true;
    }
    if (fn_groupsShown() >= 2 && !fn_vt34()) {
        return false;
    }
    if (fn_groupsShown() >= 2) {
        return false;
    }
    Struct_8005DF84_Group* g = &unk14->unk3C[i];
    if (g != 0) {
        for (unsigned int j = 0; j < g->unk4; j++) {
            Struct_8006E550* room = unk20[g->unk8[j]];
            if (room != 0) {
                room->fn_vt24();
            }
        }
    }
    unk30[i] = 1;
    unk24 = 0;
    return true;
}

bool Struct_8005DF84::fn_vt30(const char* name) {
    // NON-MATCHING: register allocation
    if (unk2C) {
        return false;
    }
    int i = fn_findGroup(name);
    if (i == -1) {
        return false;
    }
    if (unk30[i] == 0) {
        return false;
    }
    unk30[i] = 0;
    unk34++;
    for (unsigned int k = 0; k < unk14->unk38; k++) {
        if (unk30[k] != 0) {
            Struct_8005DF84_Group* g = &unk14->unk3C[k];
            for (unsigned int j = 0; j < g->unk4; j++) {
                Struct_8006E550* room = unk20[g->unk8[j]];
                if (room != 0) {
                    room->unk68 = unk34;
                }
            }
        }
    }
    for (unsigned int k = 0; k < unk1C; k++) {
        Struct_8006E550* room = unk20[k];
        if (unk34 != room->unk68) {
            room->fn_vt28();
        }
    }
    unk24 = 0;
    return true;
}

bool Struct_8005DF84::fn_vt34() {
    // NON-MATCHING: register allocation
    if (unk2C) {
        return false;
    }
    if (fn_groupsShown() < 2) {
        return false;
    }
    Struct_8010BFDC* drawer = lbl_804E6A20->fn_first();
    Struct_80023FF8* camera = drawer != 0 ? drawer->fn_8010C1A0() : 0;
    if (camera != 0 && camera->unk60[0] != 0) {
        unsigned int k;
        for (k = 0; k < unk1C; k++) {
            if (unk20[k] == camera->unk60[0]) {
                break;
            }
        }
        if (k < unk1C) {
            for (unsigned int i = 0; i < unk14->unk38; i++) {
                if (unk30[i] != 0) {
                    Struct_8005DF84_Group* g = &unk14->unk3C[i];
                    bool in = false;
                    for (unsigned int j = 0; j < g->unk4; j++) {
                        if (k == g->unk8[j]) {
                            in = true;
                            break;
                        }
                    }
                    if (!in) {
                        return fn_vt30(unk14->unk3C[i].unk0);
                    }
                }
            }
        }
    }
    return false;
}

bool Struct_8005DF84::fn_vt38(const char* name) {
    if (unk2C) {
        return false;
    }
    int i = fn_findGroup(name);
    if (i == -1) {
        return false;
    }
    for (unsigned int j = 0; j < unk14->unk38; j++) {
        if (j != i && unk30[j] != 0) {
            fn_vt30(unk14->unk3C[j].unk0);
        }
    }
    return true;
}

Struct_80061688::Struct_80061688(unsigned int size) {
    // NON-MATCHING: comparisons
    unk8 = size;
    unk0 = new Entry*[size];
    for (unsigned int i = unk8; i-- != 0;) {
        unk0[i] = 0;
    }
    unk4 = 0;
}

Struct_80061688::~Struct_80061688() {
    fn_80061884();
    delete[] unk0;
}

const int** Struct_80061688::fn_80061750(Struct_8002CE84* const& key) {
    // NON-MATCHING: instruction order; register allocation, offsets or constants
    Struct_8002CE84* k = key;
    Entry** p = &unk0[(unk8 - 1) & ((unsigned int)k >> 3)];
    while (*p != 0) {
        Entry* e = *p;
        int diff = (unsigned int)e->unk0 - (unsigned int)k;
        if (diff == 0) {
            return &e->unk4;
        }
        if (diff > 0) {
            return 0;
        }
        p = &e->unk8;
    }
    return 0;
}

bool Struct_80061688::fn_800617B0(Struct_8002CE84* const& key, const int* const& value) {
    // NON-MATCHING: register moves; register allocation (1 fewer instruction than the original)
    Struct_8002CE84* k = key;
    Entry** p = &unk0[(unk8 - 1) & ((unsigned int)k >> 3)];
    while (*p != 0) {
        Entry* e = *p;
        int diff = (unsigned int)k - (unsigned int)e->unk0;
        if (diff == 0) {
            return false;
        }
        if (diff < 0) {
            break;
        }
        p = &e->unk8;
    }
    Entry* e = (Entry*)fn_800959F4(sizeof(Entry), 0);
    const int* v = value;
    e->unk0 = key;
    e->unk4 = v;
    e->unk8 = *p;
    *p = e;
    unk4++;
    return true;
}

void Struct_80061688::fn_80061884() {
    // NON-MATCHING: comparisons
    for (unsigned int i = unk8; i-- != 0;) {
        Entry* e = unk0[i];
        while (e != 0) {
            Entry* next = e->unk8;
            fn_80095A24(e);
            e = next;
        }
        unk0[i] = 0;
    }
    unk4 = 0;
}

Struct_80061900::Struct_80061900(unsigned int size) {
    // NON-MATCHING: comparisons
    unk8 = size;
    unk0 = new Struct_80021F3C*[size];
    for (unsigned int i = unk8; i-- != 0;) {
        unk0[i] = 0;
    }
    unk4 = 0;
}

Struct_80061900::~Struct_80061900() {
    delete[] unk0;
}


Struct_80021F3C* Struct_80061900::fn_800619C4(Struct_80021F3C* o) {
    Struct_80021F3C** p = &unk0[(unk8 - 1) & fn_hash(o->unk48.unk0)];
    for (; *p != 0; p = &(*p)->unk8) {
        int c = strcmp(o->unk48.unk0, (*p)->unk48.unk0);
        if (c == 0) {
            return *p;
        }
        if (c < 0) {
            break;
        }
    }
    o->unk8 = *p;
    *p = o;
    unk4++;
    return 0;
}

Struct_80021F3C* Struct_80061900::fn_80061A94(Struct_80021F3C* o) {
    Struct_80021F3C** p = &unk0[(unk8 - 1) & fn_hash(o->unk48.unk0)];
    for (; *p != 0; p = &(*p)->unk8) {
        if (o == *p) {
            *p = o->unk8;
            unk4--;
            return o;
        }
    }
    return 0;
}

Struct_80021F3C* Struct_80061900::fn_80061B14(const char* const& name) {
    for (Struct_80021F3C* o = unk0[(unk8 - 1) & fn_hash(name)]; o != 0; o = o->unk8) {
        int c = strcmp(o->unk48.unk0, name);
        if (c == 0) {
            return o;
        }
        if (c > 0) {
            return 0;
        }
    }
    return 0;
}
