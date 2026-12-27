// The file name is made up (the original's isn't known).
// The world: loading a level (its rooms, its packs of resources, its objects, the boot script and
// the sounds) and unloading it, making objects from their data (now, or later from data kept
// waiting) and letting go of them, finding rooms, objects, portals and groups by name, marking the
// objects whose models are shown, blending the fog between the camera's rooms, and stepping the
// world and the parts on its lists on each frame. Then picking the lights that shine from one
// direction, drawing the world (the fog, and the rooms the camera sees through its frustum), and
// showing and hiding the groups of rooms. Its hash tables' code (the templates in unk_80061688.h and
// unk_80061900.h) comes last. The names are made up.
#include "engine/world/unk_8005C3B0.h"
#include "engine/scripts/unk_8006D004.h"
#include "engine/world/unk_8006E550.h"
#include "engine/world/unk_800604C0.h"
#include "engine/cutscenes/unk_80054C8C.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/objects/parts/unk_80042014.h"
#include "engine/objects/unk_80027490.h"
#include "engine/sound/unk_80047788.h"
#include "engine/camera/unk_80023FF8.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/objects/parts/unk_8002EAFC.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/objects/parts/unk_80039F30.h"
#include "engine/rendering/unk_80062F18.h"
#include "game/rendering/unk_80175B84.h"
#include "engine/math/unk_80091848.h"
#include "engine/physics/unk_8000C478.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/files/unk_80097604.h"
#include "engine/files/unk_80098F50.h"
#include "game/rendering/unk_800AD704.h"
#include "game/rendering/unk_8010BC20.h"
#include "engine/camera/unk_8030B280.h"
#include "engine/world/unk_8035550C.h"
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
RwMatrixTag* RwFrameGetLTM(RwFrame* frame);
}

// Loads a script (true if it ran)
int fn_80069660(const char* name, bool b);
// Makes an object of the given type
Struct_80021F3C* fn_80026CAC(unsigned int type);
// Moves a frame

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

// 0x8005D11C
void* fn_8005D11C(void* x, const char* name) {
    Struct_8005DF84_Data* data = (Struct_8005DF84_Data*)x;
    int i = data->fn_8005D164(name);
    if (i != -1) {
        return &data->unk14[i];
    }
    return 0;
}

// 0x8005D164
int Struct_8005DF84_Data::fn_8005D164(const char* name) const {
    for (unsigned int i = 0; i < unk10; i++) {
        if (unk14[i].unk0 != 0 && stricmp(unk14[i].unk0, name) == 0) {
            return i;
        }
    }
    return -1;
}

// 0x8005D1EC
Struct_8005DF84::Struct_8005DF84() : unk80(0x100), unk148(0x40) {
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

// 0x8005D398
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

// 0x8005D5D4
void Struct_8005DF84::fn_vt0C() {
    fn_vt14();
    delete this;
}

bool fn_8005FA44();

// The viewports
static inline Struct_8010D524* fn_drawers() {
    return lbl_804E6A20;
}

// 0x8005D62C
bool Struct_8005DF84::fn_vt10(const char* name) {
    Struct_80099910 file;
    unsigned int i;
    fn_vt14();
    unk4 = true;
    Struct_8009A2A8 level(name);
    level = level.fn_8009B6A0();
    level.fn_8009B90C(0);
    level.fn_8009AE88();
    Struct_8010D524* drawers = fn_drawers();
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
    Struct_80062440_Data* waypoints = (Struct_80062440_Data*)data->fn_findChunk(0xA0008);
    if (waypoints != 0) {
        unk5C = new Struct_80062440(this);
        unk5C->fn_vt0C(waypoints);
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

// 0x8005DC18
bool Struct_8005DF84::fn_vt14() {
    unsigned int i;
    unk38.fn_resize(0);
    unk24 = 0;
    if (!unk4) {
        return true;
    }
    {
        _rwFrameSyncDirty();
        lbl_804E6A20->fn_8010D7FC();
        for (Struct_80008A8C* l = unk78.unk0; l != &unk78; l = unk78.unk0) {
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

// 0x8005DF14
Struct_8006E550* Struct_8005DF84::fn_vt3C(Struct_80022270_Chunk* data) {
    if (data->unk0 == 0xA0002) {
        return new Struct_8006E550(this, static_cast<Struct_8006E550_Data*>(data));
    }
    return 0;
}

// 0x8005DF84
Struct_8006E550* Struct_8005DF84::fn_8005DF84(const char* name) const {
    for (unsigned int i = 0; i < unk1C; i++) {
        if (strcmp(unk20[i]->unk2C->unk8, name) == 0) {
            return unk20[i];
        }
    }
    return 0;
}

// 0x8005E000
int Struct_8005DF84::fn_8005E000() {
    if (unk38.unk4 != 0) {
        return unk38.unk0[0];
    }
    return -1;
}

// 0x8005E020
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

// What room is made from
static inline Struct_8006E550_Data* fn_dataOf(const Struct_8006E550* room) {
    return room->unk2C;
}

// 0x8005E16C
Struct_8001EBCC_Portal* Struct_8005DF84::fn_8005E16C(const char* name) const {
    Struct_8006E550_Data* data;
    for (unsigned int i = 0; i < unk1C; i++) {
        data = fn_dataOf(unk20[i]);
        for (unsigned int j = 0; j < data->unk40; j++) {
            Struct_8001EBCC_Portal* p = data->unk44[j];
            if (stricmp(p->unk24, name) == 0) {
                return p;
            }
        }
    }
    return 0;
}

// 0x8005E204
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

// 0x8005E3FC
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

// 0x8005E4E0
Struct_80021F3C* Struct_8005DF84::fn_8005E4E0(const char* name) {
    return unk80.fn_80061B14(name);
}

// 0x8005E50C
void Struct_8005DF84::fn_8005E50C(Struct_80009A94<Struct_80021F3C*>* out, unsigned int mask) {
    for (Struct_80008A8C* l = unk78.unk0; l != &unk78; l = l->unk0) {
        Struct_80021F3C* o = fn_object(l);
        if (o->unk54 & mask) {
            out->fn_80009A94(o);
        }
    }
}

// 0x8005E5AC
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
    /* 0x60 */ void* unk60;
    /* 0x64 */ int unk64;
    /* 0x68 */ int unk68;
};

// The same with the more a model's kind has
struct Struct_8005E620_Data2 : public Struct_8005E620_Data {
    /* 0x6C */ int unk6C;
    /* 0x70 */ int unk70;
    /* 0x74 */ int unk74;
};

// A model's data: its kind, its resources and how it's drawn
struct Struct_8005E620_Model {
    /* 0x00 */ int unk0;
    /* 0x04 */ void* unk4;
    /* 0x08 */ bool unk8;
    /* 0x09 */ bool unk9;
    /* 0x0A */ bool unkA;
    /* 0x0B */ bool unkB;
    /* 0x0C */ bool unkC;
    /* 0x0D */ bool unkD;
    /* 0x10 */ int unk10;
    /* 0x14 */ int unk14;
    /* 0x18 */ int unk18;
};

// The same for a kind with no more to say
struct Struct_8005E620_Plain {
    /* 0x00 */ int unk0;
    /* 0x04 */ void* unk4;
    /* 0x08 */ bool unk8;
    /* 0x09 */ bool unk9;
};

struct Struct_8005E620_Extra {
    ~Struct_8005E620_Extra() {}

    /* 0x00 */ const char* unk0;
    /* 0x04 */ bool unk4;
    /* 0x05 */ bool unk5;
    /* 0x06 */ bool unk6;
    /* 0x07 */ bool unk7;
    /* 0x08 */ float unk8;
};

// The data of the level being played
static inline Struct_8005DF84_Data* fn_level() {
    return lbl_804E67C8->unk14;
}

// 0x8005E620
Struct_80021F3C* Struct_8005DF84::fn_vt4C(const char* pack, const char* name, const char* parent) {
    int i = fn_level()->fn_8005D164(pack);
    if (i < 0) {
        return 0;
    }
    Struct_8005E620_Data data;
    RwMatrixTag m;
    Struct_8005E620_Extra extra;
    Struct_8005E620_Plain model;
    data.unk0 = 0xA0003;
    data.unk4 = 0;
    fn_identity(&m);
    memcpy(&data.unk8, &m, sizeof(RwMatrixTag));
    data.unk48 = "";
    data.unk4C = "";
    data.unk50 = 0;
    data.unk54 = i;
    data.unk58[0] = 3;
    data.unk58[1] = 1;
    extra.unk0 = "";
    extra.unk4 = true;
    extra.unk5 = false;
    extra.unk6 = false;
    extra.unk7 = true;
    extra.unk8 = 1.0f;
    model.unk4 = (void*)fn_8005F4CC(i)->unk34->unk0;
    model.unk8 = false;
    model.unk9 = false;
    model.unk0 = 1;
    data.unk60 = &model;
    data.unk64 = 0;
    data.unk68 = 0;
    return fn_8005E97C(&data, name, parent, false);
}

// 0x8005E7C0
Struct_80021F3C* Struct_8005DF84::fn_vt50(const char* pack, const char* name, const char* parent) {
    int i = fn_level()->fn_8005D164(pack);
    if (i < 0) {
        return 0;
    }
    Struct_8005E620_Data2 data;
    RwMatrixTag m;
    Struct_8005E620_Model model;
    data.unk0 = 0xA0003;
    data.unk4 = 0;
    fn_identity(&m);
    memcpy(&data.unk8, &m, sizeof(RwMatrixTag));
    data.unk48 = "";
    data.unk4C = "";
    data.unk50 = 0;
    data.unk54 = i;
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
    model.unk4 = (void*)fn_8005F4CC(i)->unk34->unk0;
    model.unk8 = true;
    model.unk9 = false;
    model.unk0 = 2;
    data.unk60 = &model;
    data.unk64 = 0;
    data.unk68 = 0;
    return fn_8005E97C(&data, name, parent, false);
}

struct Struct_8005DF84_PendingIter {
    Struct_8005DF84_PendingIter(const Struct_80207C28_List<Struct_80022270*>& l) : unk0(l.unk0) {}
    bool fn_valid() const { return unk0 != 0; }
    Struct_80022270* const& operator*() const { return unk0->value; }
    void operator++() {
        if (unk0 != 0) {
            unk0 = unk0->next;
        }
    }

    /* 0x00 */ Struct_80207C28_List<Struct_80022270*>::Node* unk0;
};

// 0x8005E97C
Struct_80021F3C* Struct_8005DF84::fn_8005E97C(Struct_80022270* data, const char* name,
                                              const char* parent, bool children) {
    if (data != 0) {
        Struct_8009A2A8 made;
        const char* oldName = data->unk48;
        const char* oldParent = data->unk4C;
        if (name != 0) {
            data->unk48 = name;
        } else {
            static int count = 0;
            made.fn_8009B4D8("__object%d", count++);
            data->unk48 = made.unk0;
        }
        if (parent != 0) {
            data->unk4C = parent;
        }
        Struct_80021F3C* o = fn_vt40(data, true, true);
        if (o != 0) {
            if (children) {
                for (Struct_8005DF84_PendingIter it(unkE0); it.fn_valid(); ++it) {
                    Struct_80022270* child = *it;
                    if (strcmp(child->unk4C, oldName) == 0) {
                        if (name != 0) {
                            fn_8005E97C(child, child->unk48, data->unk48, true);
                        } else {
                            fn_8005E97C(child, 0, data->unk48, true);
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
    return 0;
}

// 0x8005EB00
Struct_80022270* Struct_8005DF84::fn_8005EB00(const char* name) const {
    Struct_80207C28_List<Struct_80022270*>::Node* n = unkE0.unk0;
    while (n != 0) {
        Struct_80022270* data = n->value;
        if (strcmp(data->unk48, name) == 0) {
            return data;
        }
        if (n != 0) {
            n = n->next;
        }
    }
    return 0;
}

// 0x8005EB78
bool Struct_8005DF84::fn_vt54() {
    return true;
}

// 0x8005EB80
void Struct_8005DF84::fn_8005EB80(Struct_80021F3C* o) {
    Struct_80042090* model = o->fn_80061598();
    if (model != 0 && unk138.fn_800613EC(o->fn_80061590())) {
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

// 0x8005EF38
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

// 0x8005F05C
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

// 0x8005F140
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

// 0x8005F1F8
bool Struct_8005DF84::fn_8005F1F8(Struct_80021F3C* o, const char* name) {
    if (name == 0 || *name == '\0') {
        if (o->unk68 != 0) {
            o->unk68->fn_80021E2C(o);
        }
        return true;
    }
    Struct_80021D14* g = fn_8005F140(name);
    if (g != 0 && o->unk68 == g) {
        return true;
    }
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
    return true;
}

// The i'th of the rooms
static inline Struct_8006E550* fn_roomAt(Struct_8006E550** rooms, int i) {
    return rooms[i];
}

// 0x8005F390
void Struct_8005DF84::fn_vt60() {
    Struct_8006E550* room;
    Struct_80049D3C_Iter<Struct_8006477C> it;
    for (it.fn_begin(&unkD8); it.fn_valid();) {
        Struct_8006477C* r = *it;
        ++it;
        r->fn_80064AA8();
    }
    for (unsigned int i = 0; i < unk38.unk4;) {
        room = fn_roomAt(unk20, unk38.unk0[i]);
        if (room->fn_vt38()) {
            room->fn_8006CA64("playable");
            room->fn_8006EC4C(8);
            unk38.fn_removeAt(i);
        } else {
            i++;
        }
    }
}

// 0x8005F4CC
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

// 0x8005F56C
void Struct_8005DF84::fn_8005F56C(float dt, Struct_8006E550* room) {
    if (room != unk15C) {
        bool blending = false;
        if (unk24 != 0) {
            if (unk158 && unk160 == room) {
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
    if (unk158) {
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
    if (unk158) {
        float t = unk154 / unk158;
        Struct_8006E550* to = unk15C;
        Struct_8006E550* from = unk160;
        unsigned int colours[2] = {0, 0};
        int toOn = to->unk58;
        colours[0] = to->unk5C;
        colours[1] = from->unk5C;
        float fars[2] = {0.0f, 0.0f};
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
            unsigned int stepRb = (k * ((colours[0] & 0xFF00FF) - rb)) >> 8;
            unsigned int stepAg = (k * (((colours[0] >> 8) & 0xFF00FF) - ag)) >> 8;
            unk16C = (stepRb + rb) & 0xFF00FF | ((stepAg + ag) << 8) & 0xFF00FF00;
            unk164 = fars[0] * t + fars[1] * (1.0f - t);
        }
    } else {
        unk168 = unk15C->unk58;
        unk16C = unk15C->unk5C;
        unk164 = unk15C->unk60;
    }
}

// 0x8005F870
Struct_8001ED98* Struct_8005DF84::fn_vt6C() {
    return new Struct_8001ED98((Struct_8001EBCC_World*)this);
}

// 0x8005F8B8
bool Struct_8005DF84::fn_8005F8B8(Struct_80021F3C* o, Struct_8006E550* room, RwMatrixTag* m) {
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

// 0x8005FA44
// Loads the boot script (once)
bool fn_8005FA44() {
    if (lbl_804E67CC) {
        return lbl_804E67CC;
    }
    if (fn_80069660("boot.gm", true)) {
        lbl_804E67CC = true;
    }
    return lbl_804E67CC;
}

// 0x8005FA98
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

// The stamp room got when it was last shown
static inline unsigned int fn_stampOf(const Struct_8006E550* room) {
    return room->unk64;
}

// The stamp room got when it was last in a group being shown
static inline unsigned int fn_groupStampOf(const Struct_8006E550* room) {
    return room->unk68;
}

// The room camera is in
static inline Struct_8006E550* fn_roomOf(const Struct_80023FF8* camera) {
    return camera->unk60[0];
}

// 0x8005FB9C
void Struct_8005DF84::fn_8005FB9C(float dt) {
    Struct_8010BFDC* drawer = lbl_804E6A20->fn_first();
    Struct_80023FF8* camera = drawer != 0 ? drawer->fn_8010C1A0() : 0;
    if (camera != 0 && camera->unk5C != 0) {
        Struct_8006E550* room = fn_roomOf(camera);
        fn_8005F56C(dt, room);
        if (unk24 != room) {
            room->fn_8006F0F0(++unk28);
            for (unsigned int i = 0; i < unk1C; i++) {
                if (unk28 == fn_stampOf(unk20[i])) {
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

// The shortest and the longest step of a part
static const float lbl_804E7CA0 = 0.005f;
static const float lbl_804E7CA4 = 0.33333f;

// 0x8005FEE0
// Steps on the parts on a list that are due: the ones for the rooms they're in (and not too often)
int Struct_8005DF84::fn_vt78(float dt, Struct_80008A8C* list) {
    int n = 0;
    Struct_80049D3C_Iter<Struct_8002CE84> it;
    for (it.fn_begin(list); it.fn_valid(); ++it) {
        Struct_8002CE84* p = *it;
        bool step = true;
        if ((p->unk24 & 8) != 0) {
            Struct_80042090* render = p->Struct_80023F8C::unk4->fn_80061598();
            if (render != 0 && render->unk30 - unkC <= 0) {
                step = false;
            }
        }
        if (step && p->unk1C != 0) {
            unsigned int interval = p->unk1C;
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
            unsigned int now = unk130;
            float dt = 0.001f * (now - p->Struct_8002CE84_Base::unk4);
            p->Struct_8002CE84_Base::unk4 = now;
            if (dt > lbl_804E7CA4) {
                dt = lbl_804E7CA4;
            }
            p->fn_vt2C(fn_larger<float>(lbl_804E7CA0, dt));
            n++;
        }
    }
    return n;
}

// 0x80060070
int Struct_8005DF84::fn_vt7C(float dt, Struct_80008A8C* list) {
    int n = 0;
    Struct_80049D3C_Iter<Struct_8002CE84> it;
    for (it.fn_begin(list); it.fn_valid(); ++it) {
        Struct_8002CE84* p = *it;
        if (unk148.fn_80061750(p) != 0) {
            continue;
        }
        bool step = true;
        if ((p->unk24 & 8) != 0) {
            Struct_80042090* render = p->Struct_80023F8C::unk4->fn_80061598();
            if (render != 0 && render->unk30 - unkC <= 0) {
                step = false;
            }
        }
        if (step && p->unk1C != 0) {
            unsigned int interval = p->unk1C;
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
            unsigned int now = unk130;
            float dt = 0.001f * (now - p->Struct_8002CE84_Base::unk4);
            p->Struct_8002CE84_Base::unk4 = now;
            if (dt > lbl_804E7CA4) {
                dt = lbl_804E7CA4;
            }
            p->fn_vt2C(fn_larger<float>(lbl_804E7CA0, dt));
            n++;
        }
    }
    return n;
}

// 0x80060224
bool Struct_8005DF84::fn_80060224(Struct_80022270* data) {
    unkE0.fn_pushBack(data);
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
            new (user) Struct_8006440C;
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
    unkE0.fn_popBack();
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

static inline int RpLightGetType(const RpLight* light) {
    return light->object.object.subType;
}

// The renderer's state (only the parts used): the frustum the world is drawn in, and the fog
class Struct_800604C0_Render {
public:
    /* 0x00 */ int unk0[0x54 / 4];
    /* 0x54 */ Struct_80093398 unk54;
    /* 0xF0 */ int unkF0;
    /* 0xF4 */ int unkF4;
    /* 0xF8 */ int unkF8;
    /* 0xFC */ float unkFC;
    /* 0x100 */ unsigned int unk100;
};

static inline Struct_800604C0_Render* fn_render() {
    return (Struct_800604C0_Render*)fn_80176014();
}

// 0x800604C0
void Struct_8005DF84::fn_800604C0() {
    Struct_80027490* light;
    unsigned int i;
    unk68.fn_resize(0);
    for (i = 0; i < unk48.unk4; i++) {
        light = static_cast<Struct_80027490*>(unk48.unk0[i]);
        if ((light->unk54 & 0x20) != 0 && light->unk74 != 0 && RpLightGetType(light->unk74) == 1 && unk68.unk4 < 2) {
            unk68.fn_80009A94(light->unk58);
        }
    }
    for (i = 0; i < unk1C; i++) {
        unk20[i]->fn_8006F360();
    }
}

// RenderWare's camera
static inline RwCamera* fn_rwCamera() {
    return lbl_804E6754;
}

// A frustum plane in the game's plane type
static inline const Struct_8000DCDC& fn_plane(const RwFrustumPlane& p) {
    return reinterpret_cast<const Struct_8000DCDC&>(p.plane);
}

// The room the camera's in
static inline Struct_8006E550* fn_roomOf(Struct_80023FF8* camera) {
    return camera->unk60[0];
}

// Sets the fog's colour and how far off it is
static inline void fn_setFog(unsigned int colour, float far) {
    Struct_800604C0_Render* r = fn_render();
    r->unk100 = colour;
    r->unkFC = far;
}

// Switches the renderer's fog on or off
static inline void fn_setFogOn(int on) {
    fn_render()->unkF8 = on;
}

// 0x800605DC
void Struct_8005DF84::fn_vt68() {
    unk8++;
    Struct_80023FF8* camera = lbl_804E6A18 != 0 ? lbl_804E6A18->fn_8010C1A0() : 0;
    if (camera != 0) {
        fn_setFogOn(unk168);
        if (unk168 != 0) {
            fn_setFog(unk16C, unk164);
        }
    }
    Struct_8010BFDC* drawer = lbl_804E6A18;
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
        if (camera->unk5C == 1 && (cut == 0 || cut->unk5C != 9 || cut->unk100 == 0)) {
            RwCamera* rw = fn_rwCamera();
            Struct_8006E550* room = fn_roomOf(camera);
            RwMatrixTag* m = RwFrameGetLTM(static_cast<RwFrame*>(rw->object.object.parent));
            Struct_80007C74 pos;
            Struct_80007C74 at;
            Struct_80007C74 right;
            Struct_80007C74 up;
            pos = m->pos;
            right = m->right;
            up = m->up;
            at = m->at;
            right.x = -right.x;
            right.y = -right.y;
            right.z = -right.z;
            Struct_8000DCDC planes[6];
            planes[0] = fn_plane(rw->frustumPlanes[1]);
            planes[1] = fn_plane(rw->frustumPlanes[0]);
            planes[2] = fn_plane(rw->frustumPlanes[4]);
            planes[3] = fn_plane(rw->frustumPlanes[2]);
            planes[4] = fn_plane(rw->frustumPlanes[3]);
            planes[5] = fn_plane(rw->frustumPlanes[5]);
            Struct_80093398 frustum;
            frustum.fn_80092544(&pos, &at, &right, &up, planes, true);
            Struct_800604C0_Render* render = fn_render();
            render->unk54 = frustum;
            render->unkF0 = 1;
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

static inline bool fn_needsDraw(const Struct_80042090* m, unsigned int frame) {
    return m->unk2C_80 && m->unk30 != frame;
}

// Draws one model, if it's due this frame
static inline void fn_drawModel(Struct_8005DF84* w, Struct_80042090* m) {
    if (m != 0 && fn_needsDraw(m, w->unk8)) {
        lbl_804E6A38 = 0;
        m->fn_vt44();
        if (lbl_804E6A38 != 0) {
            m->unk30 = w->unk8;
        }
    }
}

// 0x800609CC
void Struct_8005DF84::fn_800609CC(Struct_80009A94<Struct_80021F3C*>* objects, bool b) {
    for (unsigned int i = 0; i < objects->unk4; i++) {
        fn_drawModel(this, objects->unk0[i]->unk38);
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

// 0x80060A90
bool Struct_8005DF84::fn_vt18() {
    if (unk2C) {
        return false;
    }
    unk2C = true;
    return true;
}

// 0x80060AB4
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

// 0x80060B74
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

// 0x80060C34
bool Struct_8005DF84::fn_vt24() {
    if (!unk2C) {
        return false;
    }
    for (unsigned int i = 0; i < unk14->unk38; i++) {
        unk30[i] = 0;
    }
    return true;
}

// 0x80060C80
bool Struct_8005DF84::fn_vt28() {
    if (!unk2C) {
        return false;
    }
    unk2C = false;
    unk34++;
    unsigned int i;
    unsigned int j;
    for (i = 0; i < unk14->unk38; i++) {
        if (unk30[i] != 0) {
            Struct_8005DF84_Group* g = &unk14->unk3C[i];
            for (j = 0; j < g->unk4; j++) {
                unk20[g->unk8[j]]->unk68 = unk34;
                unk20[g->unk8[j]]->fn_vt24();
            }
        }
    }
    for (i = 0; i < unk1C; i++) {
        if (unk34 != fn_groupStampOf(unk20[i])) {
            unk20[i]->fn_vt28();
        }
    }
    unk24 = 0;
    return true;
}

// 0x80060DC4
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

// 0x80060F8C
bool Struct_8005DF84::fn_vt30(const char* name) {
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
        if (unk34 != fn_groupStampOf(unk20[k])) {
            unk20[k]->fn_vt28();
        }
    }
    unk24 = 0;
    return true;
}

// 0x80061140
bool Struct_8005DF84::fn_vt34() {
    if (unk2C) {
        return false;
    }
    if (fn_groupsShown() < 2) {
        return false;
    }
    Struct_8010BFDC* drawer = lbl_804E6A20->fn_first();
    Struct_80023FF8* camera = drawer != 0 ? drawer->fn_8010C1A0() : 0;
    if (camera != 0) {
        Struct_8006E550* room = fn_roomOf(camera);
        if (room != 0) {
            unsigned int k;
            for (k = 0; k < unk1C; k++) {
                if (unk20[k] == room) {
                    break;
                }
            }
            if (k < unk1C) {
                for (unsigned int i = 0; i < unk14->unk38; i++) {
                    if (unk30[i] != 0) {
                        bool in = false;
                        Struct_8005DF84_Group* g = &unk14->unk3C[i];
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
    }
    return false;
}

// 0x800612F4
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
