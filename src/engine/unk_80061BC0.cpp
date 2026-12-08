// The file name is made up (the original's isn't known).
// The level being played (a system that makes the world and loads a level into it), the list of
// systems run each frame, and the waypoints things find their way along: setting them up from the
// level's data, finding the one nearest a point or with a name, an A* search over them, and a queue
// of the paths asked for, a few worked out each frame. The names are made up.
// NON-MATCHING: register numbering and scheduling in fn_800626D4 and fn_80062860, and a few
// instructions' order in the constructors/destructors.
#include "engine/unk_800604C0.h"
#include "engine/unk_80023FF8.h"
#include "engine/unk_80062F18.h"
#include "engine/unk_80020014.h"
#include "engine/unk_8002A6E8.h"
#include "engine/unk_80091848.h"
#include "engine/unk_8000C478.h"
#include <math.h>
#include <string.h>

extern "C" {
int stricmp(const char* a, const char* b);
void _rwFrameSyncDirty();
RwMatrix* RwFrameGetLTM(RwFrame* frame);
}

extern Struct_8010BFDC* lbl_804E6A18;
extern Struct_8010D524* lbl_804E6A20;
extern RwCamera* lbl_804E6754;
extern Struct_80021F3C* lbl_804E6798;
// Whether a model was drawn
extern int lbl_804E6A38;
// Whether the level being played is paused
extern bool lbl_804E6A1C;

// Starts drawing to the camera, and stops
void fn_800A1608(RwCamera* camera);
void fn_800A1610(bool update);
// Draws the world for a camera
extern "C" void fn_8010D110(Struct_8010BFDC* d, RwCamera* camera);
extern "C" void fn_80176448(Struct_80176014* g, RwCamera* camera, int frame);
extern "C" void fn_801764F0(Struct_80176014* g);

// What draws the world for a camera, with what it's drawing (only the parts used)
class Struct_800604C0_Drawer : public Struct_8010BFDC {
public:
    int unk18;
    int unk1C;
    int unk20;
};


// The level being played: makes the world and loads a level into it
class Struct_80061BC0 : public Struct_8002A6E8 {
public:
    Struct_80061BC0();
    virtual ~Struct_80061BC0();
    virtual bool fn_vt0C();
    virtual bool fn_vt10(float dt);
    virtual bool fn_vt14(float dt);
    virtual bool fn_vt18();
    virtual void fn_vt1C(bool b);
    virtual bool fn_vt24(const char* name);
    // Unloads it
    virtual void fn_vt28();
    // Makes the world
    virtual Struct_8005DF84* fn_vt2C();

    // Whether there's no room to start in
    bool unk18;
    Struct_8005DF84* unk1C;
};

// An iterator over the systems (the same as the sounds' Struct_80049D3C_Iter in unk_80047788.h; a
// shared iterator header is wanted)
struct Struct_80061FC8_Iter {
    Struct_80061FC8_Iter() {
        unk0 = 0;
        unk4 = 0;
    }
    Struct_80061FC8_Iter(Struct_80008A8C* head) {
        unk0 = static_cast<Struct_8002A6E8*>(head->unk0);
        unk4 = head;
    }
    // Through a copy of this (it keeps the iterators on the stack)
    Struct_80061FC8_Iter& operator=(const Struct_80061FC8_Iter& it) {
        Struct_80061FC8_Iter* p = this;
        p->unk0 = it.unk0;
        p->unk4 = it.unk4;
        return *p;
    }
    // Whether it isn't at the end
    bool fn_valid() { return unk4 != 0 && static_cast<Struct_80008A8C*>(unk0) != unk4; }
    void operator++() { unk0 = static_cast<Struct_8002A6E8*>(unk0->Struct_80008A8C::unk0); }
    Struct_8002A6E8* operator*() { return unk0; }

    Struct_8002A6E8* unk0;
    Struct_80008A8C* unk4;
};

// The systems run each frame
class Struct_80061FC8 {
public:
    Struct_80061FC8();
    virtual ~Struct_80061FC8();
    virtual void fn_vt0C();
    // Starts them all (taking out the ones that don't), steps them on, draws them and stops them
    virtual bool fn_vt10();
    virtual bool fn_vt14(float dt);
    virtual bool fn_vt18(float dt);
    virtual bool fn_vt1C();

    // The one with the given name, and adds one and takes one out
    Struct_8002A6E8* fn_8006202C(const char* name);
    bool fn_800620CC(Struct_8002A6E8* s, const Struct_8009A2A8& name);
    bool fn_80062118(Struct_8002A6E8* s);

    Struct_80068FE4 unk4;
};

Struct_80061BC0::Struct_80061BC0() {
    unk1C = 0;
    unk18 = false;
}

Struct_80061BC0::~Struct_80061BC0() {
    fn_vt28();
}

bool Struct_80061BC0::fn_vt0C() {
    fn_vt28();
    return true;
}

bool Struct_80061BC0::fn_vt10(float dt) {
    unk1C->fn_vt64(dt);
    return true;
}

bool Struct_80061BC0::fn_vt14(float dt) {
    // NON-MATCHING: register allocation
    if (static_cast<Struct_800604C0_Drawer*>(lbl_804E6A18)->unk20 < 0) {
        return true;
    }
    RwCamera* camera = lbl_804E6754;
    fn_800A1608(camera);
    Struct_80023FF8* game = lbl_804E6A18->fn_8010C1A0();
    if (game != 0) {
        game->fn_vt4C(camera);
    }
    fn_80176448(fn_80176014(), camera, unk1C->unk8);
    _rwFrameSyncDirty();
    fn_8010D110(lbl_804E6A18, camera);
    unk1C->fn_vt68();
    fn_801764F0(fn_80176014());
    fn_800A1610(1);
    return true;
}

bool Struct_80061BC0::fn_vt18() {
    fn_vt28();
    return true;
}

bool Struct_80061BC0::fn_vt24(const char* name) {
    fn_vt28();
    unk1C = fn_vt2C();
    if (!unk1C->fn_vt10(name)) {
        unk1C->fn_vt0C();
        unk1C = 0;
        return false;
    }
    unk1C->fn_vt18();
    unk1C->fn_vt20("A");
    unk1C->fn_vt20("B");
    unk1C->fn_vt28();
    const char* room = unk1C->unk14->unk20;
    if (room != 0 && *room != '\0') {
        unk18 = false;
        unk1C->fn_8005E020(unk1C->unk14->unk20);
    } else {
        unk18 = true;
    }
    return true;
}

void Struct_80061BC0::fn_vt28() {
    if (unk1C != 0) {
        unk1C->fn_vt0C();
        unk1C = 0;
    }
}

void Struct_80061BC0::fn_vt1C(bool b) {
    lbl_804E6A1C = b;
}

Struct_8005DF84* Struct_80061BC0::fn_vt2C() {
    return new Struct_8005DF84;
}

// NON-MATCHING: instruction order; register allocation, offsets or constants
Struct_80061FC8::Struct_80061FC8() {}

Struct_80061FC8::~Struct_80061FC8() {}

Struct_8002A6E8* Struct_80061FC8::fn_8006202C(const char* name) {
    Struct_80061FC8_Iter it;
    for (it = Struct_80061FC8_Iter(&unk4); it.fn_valid(); ++it) {
        if (strcmp((*it)->unk14.unk0, name) == 0) {
            return *it;
        }
    }
    return 0;
}

bool Struct_80061FC8::fn_800620CC(Struct_8002A6E8* s, const Struct_8009A2A8& name) {
    s->unk4 = unk4.unk4;
    s->unk0 = &unk4;
    unk4.unk4->unk0 = s;
    unk4.unk4 = s;
    s->unk10 = this;
    s->unk14 = name;
    return true;
}

bool Struct_80061FC8::fn_80062118(Struct_8002A6E8* s) {
    if (s->unk10 == this) {
        s->unk0->unk4 = s->unk4;
        s->unk4->unk0 = s->unk0;
        s->unk10 = 0;
        return true;
    }
    return false;
}

bool Struct_80061FC8::fn_vt10() {
    // NON-MATCHING: loads and stores; register allocation (1 fewer instruction than the original)
    fn_vt0C();
    bool ok = true;
    Struct_80061FC8_Iter it;
    for (it = Struct_80061FC8_Iter(&unk4); it.fn_valid();) {
        if (!(*it)->fn_vt0C()) {
            (*it)->fn_vt18();
            ok = false;
            Struct_8002A6E8* s = *it;
            ++it;
            fn_80068FC8(s);
        } else {
            ++it;
        }
    }
    return ok;
}

bool Struct_80061FC8::fn_vt14(float dt) {
    Struct_80061FC8_Iter it;
    for (it = Struct_80061FC8_Iter(&unk4); it.fn_valid();) {
        Struct_8002A6E8* s = *it;
        ++it;
        if (s->unkC) {
            s->fn_vt10(dt);
        }
    }
    return true;
}

bool Struct_80061FC8::fn_vt18(float dt) {
    Struct_80061FC8_Iter it;
    for (it = Struct_80061FC8_Iter(&unk4); it.fn_valid(); ++it) {
        if ((*it)->unkD) {
            (*it)->fn_vt14(dt);
        }
    }
    return true;
}

bool Struct_80061FC8::fn_vt1C() {
    // NON-MATCHING: offsets or constants
    bool ok = true;
    Struct_80061FC8_Iter it;
    for (it = Struct_80061FC8_Iter(&unk4); it.fn_valid(); ++it) {
        if (!(*it)->fn_vt18()) {
            ok = false;
        }
    }
    unk4.unk0 = &unk4;
    unk4.unk4 = &unk4;
    return ok;
}

Struct_80062440::Struct_80062440(Struct_8005DF84* world) : unk20(0x40), unk64(0x10, 0x10) {
    unk60 = 0;
    unk4 = world;
    unk10 = 0;
    unk14 = 0;
    unk34 = 0;
    unk2C = 0;
    unk30 = 0;
}

Struct_80062440::~Struct_80062440() {
    // NON-MATCHING: integer arithmetic, branch layout (2 fewer instructions than the original)
    fn_80095A24(unk34);
    unk60 = 0;
    unk64.fn_80095B54();
}

bool Struct_80062440::fn_vt0C(void* x) {
    // NON-MATCHING: loads and stores, integer arithmetic; register allocation (2 fewer instructions than the original)
    Struct_80062440_Data* data = (Struct_80062440_Data*)x;
    unk8 = data->unk8;
    unk10 = data->unkA;
    unk18 = data->unkC;
    unkC = data->unk10;
    unk14 = data->unk14;
    unk1C = data->unk18;
    unk2C = data->unk1C;
    unk30 = data->unk20;
    unk34 = (Struct_80062440_Info*)fn_800959F4(unk10 * sizeof(Struct_80062440_Info), 0);
    for (unsigned int i = 0; i < unk10; i++) {
        unk34[i].unk0 = true;
        unk34[i].unk4 = unk4->fn_8005DF84(unk14[i].unkC);
    }
    for (unsigned int i = 0; i < unk18; i++) {
        Struct_80062440_Name* n = &unk1C[i];
        int id = n->unk4 * 0x10000 + n->unk6;
        unk20.fn_80063274(n->unk0, id);
    }
    return true;
}

int Struct_80062440::fn_800626D4(const Struct_80007C74* p, Struct_8006E550* room,
                                 unsigned int sector, bool used) {
    // NON-MATCHING: loads and stores; register allocation (6 more instructions than the original)
    float bestDist = 3.4028235e38f;
    int best = -1;
    unsigned int end = unk8;
    unsigned int s = 0;
    if (sector != -1) {
        end = sector >> 16;
        used = false;
        s = end;
    }
    for (; s < end; s++) {
        Struct_80062440_Sector* sec = &unkC[s];
        if (sec->unk0 || !used) {
            unsigned int first = sec->unk4;
            unsigned int n = sec->unk2;
            int id = (s << 16) + first;
            for (unsigned int j = 0; j < n; j++, id++) {
                if ((room == 0 || unk34[first + j].unk4 == room) && unk34[first + j].unk0) {
                    Struct_80062440_Point* pt = &unk14[first + j];
                    float d = Struct_80007C74(pt->unk0 - p->x, pt->unk4 - p->y, pt->unk8 - p->z).fn_lengthSq();
                    if (d < bestDist) {
                        best = id;
                        bestDist = d;
                    }
                }
            }
        }
    }
    return best;
}

int Struct_80062440::fn_80062820(const char* name) {
    int* id = unk20.fn_800631BC(name);
    if (id != 0) {
        return *id;
    }
    return -1;
}

// How far apart two waypoints are (across, ignoring height)
static inline float fn_distance(const Struct_80062440_Point* a, const Struct_80062440_Point* b) {
    return fabsf(a->unk0 - b->unk0) + fabsf(a->unk4 - b->unk4);
}

void Struct_80062440::fn_80062860(Struct_80062440_node* node) {
    // NON-MATCHING: float arithmetic, branch layout; register allocation (integer and float)
    Struct_80009A94<unsigned long>* path = unk60;
    if (path != 0) {
        unk60 = *(Struct_80009A94<unsigned long>**)path;
    } else {
        path = (Struct_80009A94<unsigned long>*)unk64.fn_80095BC8();
    }
    if (path != 0) {
        new (path) Struct_80009A94<unsigned long>;
    }
    path->fn_resize(0);
    node->unk10 = path;
    unsigned int from = node->unk8;
    unsigned int to = node->unkC;
    if (from == -1 || to == -1) {
        return;
    }
    unsigned int sector = from >> 16;
    if (sector != to >> 16) {
        return;
    }
    if (from == to) {
        path->fn_80009A94(from);
        return;
    }
    Struct_80062440_Sector* sec = &unkC[sector];
    unsigned int first = sec->unk4;
    unsigned int end = first + sec->unk2;
    for (unsigned int i = first; i < end; i++) {
        unk34[i].unkA = 0;
    }
    to &= 0xFFFF;
    from &= 0xFFFF;
    Struct_80062440_Info* start = &unk34[from];
    start->unkA = 1;
    start->unk8 = 0xFFFF;
    float h = fn_distance(&unk14[from], &unk14[to]);
    start->unkC = 0.0f + h;
    start->unk10 = 0.0f;
    start->unk14 = h;
    unk38.fn_resize(0);
    unk38.fn_80009A94(from);
    for (;;) {
        if (unk38.unk4 == 0) {
            return;
        }
        unsigned int best = 0;
        float bestCost = unk34[unk38.unk0[0]].unkC;
        for (unsigned int i = 1; i < unk38.unk4; i++) {
            float c = unk34[unk38.unk0[i]].unkC;
            if (c < bestCost) {
                best = i;
                bestCost = c;
            }
        }
        unsigned short cur = unk38.unk0[best];
        unk38.fn_removeAt(best);
        unk34[cur].unkA = 2;
        if (cur == to) {
            break;
        }
        for (unsigned int i = 0; i < unk14[cur].unk10; i++) {
            unsigned int link = i + unk14[cur].unk12;
            unsigned short next = unk2C[link];
            Struct_80062440_Info* info = &unk34[next];
            if (!info->unk0) {
                continue;
            }
            float g = unk34[cur].unk10 + unk30[link];
            if (info->unkA == 0) {
                float d = fn_distance(&unk14[next], &unk14[to]);
                info->unkA = 1;
                info->unk8 = cur;
                info->unkC = g + d;
                info->unk10 = g;
                info->unk14 = d;
                unk38.fn_80009A94(next);
            } else if (g < info->unk10) {
                info->unk8 = cur;
                unk34[next].unk10 = g;
                unk34[next].unkC = g + unk34[next].unk14;
                if (unk34[next].unkA == 2) {
                    unk48.fn_resize(0);
                    unk48.fn_80009A94(next);
                    while (unk48.unk4 != 0) {
                        unsigned short c = unk48.unk0[unk48.unk4 - 1];
                        unk48.unk4--;
                        for (unsigned int k = 0; k < unk14[c].unk10; k++) {
                            unsigned int l = k + unk14[c].unk12;
                            unsigned short m = unk2C[l];
                            Struct_80062440_Info* mi = &unk34[m];
                            if (mi->unkA != 0) {
                                float mg = unk34[c].unk10 + unk30[l];
                                if (mg < mi->unk10) {
                                    mi->unk8 = c;
                                    unk34[m].unk10 = mg;
                                    unk34[m].unkC = mg + unk34[m].unk14;
                                    unk48.fn_80009A94(m);
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    // Found: the path, followed back from the end
    unsigned int n = 0;
    for (unsigned int p = to; p != 0xFFFF; p = unk34[p].unk8) {
        n++;
    }
    path->fn_resize(n);
    for (; to != 0xFFFF; to = unk34[to].unk8) {
        path->unk0[--n] = (sector << 16) + to;
    }
}

bool Struct_80062440::fn_vt10(float dt) {
    Struct_80062440_node* head = (Struct_80062440_node*)&unk58;
    for (int i = 0; unk58.unk0 != head && i < 2; i++) {
        Struct_80062440_node* node = unk58.unk0;
        if (node == head) {
            node = 0;
        } else {
            node->unk0->unk4 = node->unk4;
            node->unk4->unk0 = node->unk0;
            node->unk4 = 0;
            node->unk0 = 0;
        }
        fn_80062860(node);
    }
    return true;
}

bool Struct_80062440::fn_vt14() {
    return true;
}

void Struct_80062440::fn_80062FC4(Struct_80062440_node* node, bool now) {
    if (now) {
        fn_8006307C(node);
        fn_8006304C(node);
        fn_80062860(node);
    } else if (node->unk0 == 0) {
        fn_8006307C(node);
        node->unk4 = unk58.unk4;
        node->unk0 = (Struct_80062440_node*)&unk58;
        unk58.unk4->unk0 = node;
        unk58.unk4 = node;
    }
}

void Struct_80062440::fn_8006304C(Struct_80062440_node* node) {
    if (node->unk0 == 0) {
        return;
    }
    node->unk0->unk4 = node->unk4;
    node->unk4->unk0 = node->unk0;
    node->unk4 = 0;
    node->unk0 = 0;
}

void Struct_80062440::fn_8006307C(Struct_80062440_node* node) {
    // NON-MATCHING: branch layout (1 fewer instruction than the original)
    if (node->unk10 != 0) {
        node->unk10->~Struct_80009A94();
        Struct_80009A94<unsigned long>* list = node->unk10;
        if (list != 0) {
            *(Struct_80009A94<unsigned long>**)list = unk60;
            unk60 = list;
        }
        node->unk10 = 0;
    }
}
