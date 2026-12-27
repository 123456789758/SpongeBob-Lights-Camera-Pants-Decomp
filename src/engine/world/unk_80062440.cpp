// The file name is made up (the original's isn't known).
// The waypoints things find their way along: setting them up from the level's data, finding the one
// nearest a point or with a name, an A* search over them, and a queue of the paths asked for, a few
// worked out each frame. The names are made up.
#include "engine/world/unk_800604C0.h"
#include "engine/world/unk_8005C3B0.h"
#include <math.h>

// 0x80062440
Struct_80062440::Struct_80062440(Struct_8005DF84* world) : unk20(0x40), unk60(0x10) {
    unk4 = world;
    unk10 = 0;
    unk14 = 0;
    unk34 = 0;
    unk2C = 0;
    unk30 = 0;
}

// 0x800624F0
Struct_80062440::~Struct_80062440() {
    fn_80095A24(unk34);
}

// 0x800625B0
bool Struct_80062440::fn_vt0C(void* x) {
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
        int id = (unk1C[i].unk4 << 16) + unk1C[i].unk6;
        unk20.fn_80063274(unk1C[i].unk0, id);
    }
    return true;
}

// 0x800626D4
int Struct_80062440::fn_800626D4(const Struct_80007C74* p, Struct_8006E550* room,
                                 unsigned int sector, bool used) const {
    float bestDist = 3.4028235e38f;
    int best = -1;
    const Struct_80062440_Sector* sec;
    unsigned int j;
    unsigned int first;
    unsigned int n;
    unsigned int end = unk8;
    unsigned int s = 0;
    if (sector != -1) {
        end = sector >> 16;
        used = false;
        //! @bug: the range ends where it starts, so nothing is searched when a sector is given
        s = end;
    }
    for (; s < end; s++) {
        sec = &unkC[s];
        if (sec->unk0 || !used) {
            first = sec->unk4;
            n = sec->unk2;
            for (j = 0; j < n; j++) {
                if ((room == 0 || unk34[first + j].unk4 == room) && unk34[first + j].unk0) {
                    const Struct_80062440_Point* pt = &unk14[first + j];
                    float d = Struct_80007C74(pt->unk0 - p->x, pt->unk4 - p->y, pt->unk8 - p->z).fn_lengthSq();
                    if (d < bestDist) {
                        best = (s << 16) + first + j;
                        bestDist = d;
                    }
                }
            }
        }
    }
    return best;
}

// 0x80062820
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

// Puts a waypoint on the way to be looked at
static inline void fn_open(Struct_80062440_Info* info, unsigned short parent, float g, float h) {
    info->unkA = 1;
    info->unk8 = parent;
    info->unkC = g + h;
    info->unk10 = g;
    info->unk14 = h;
}

// 0x80062860
void Struct_80062440::fn_80062860(Struct_80062440_node* node) {
    unsigned short cur;
    unsigned int end;
    unsigned int i;
    unsigned int last;
    unsigned int k;
    unsigned int from;
    unsigned short next;
    Struct_80009A94<unsigned long>* path = new (unk60.fn_alloc()) Struct_80009A94<unsigned long>;
    path->fn_resize(0);
    node->unk10 = path;
    from = node->unk8;
    unsigned int to = node->unkC;
    if (from == -1 || to == -1 || from >> 16 != to >> 16) {
        return;
    }
    unsigned int sector = from >> 16;
    if (from == to) {
        path->fn_80009A94(from);
        return;
    }
    Struct_80062440_Sector* sec = &unkC[sector];
    unsigned int first = sec->unk4;
    end = first + sec->unk2;
    for (i = first; i < end; i++) {
        unk34[i].unkA = 0;
    }
    last = to & 0xFFFF;
    from &= 0xFFFF;
    Struct_80062440_Info* start = &unk34[from];
    fn_open(start, 0xFFFF, 0.0f, fn_distance(&unk14[from], &unk14[last]));
    unk38.fn_resize(0);
    unk38.fn_80009A94(from);
    for (;;) {
        if (unk38.unk4 == 0) {
            return;
        }
        unsigned int best = 0;
        float bestCost = unk34[unk38.unk0[0]].unkC;
        for (i = 1; i < unk38.unk4; i++) {
            float cost = unk34[unk38.unk0[i]].unkC;
            if (cost < bestCost) {
                best = i;
                bestCost = cost;
            }
        }
        cur = unk38.unk0[best];
        unk38.fn_removeAt(best);
        unk34[cur].unkA = 2;
        if (cur == last) {
            break;
        }
        for (i = 0; i < unk14[cur].unk10; i++) {
            unsigned int link = i + unk14[cur].unk12;
            next = unk2C[link];
            if (!unk34[next].unk0) {
                continue;
            }
            float g = unk34[cur].unk10 + unk30[link];
            if (unk34[next].unkA == 0) {
                fn_open(&unk34[next], cur, g, fn_distance(&unk14[next], &unk14[last]));
                unk38.fn_80009A94(next);
            } else if (g < unk34[next].unk10) {
                unk34[next].unk8 = cur;
                unk34[next].unk10 = g;
                unk34[next].unkC = g + unk34[next].unk14;
                if (unk34[next].unkA == 2) {
                    unk48.fn_resize(0);
                    unk48.fn_80009A94(next);
                    while (unk48.unk4 != 0) {
                        unsigned int top = unk48.unk4 - 1;
                        unsigned short c = unk48.unk0[top];
                        unk48.unk4--;
                        for (k = 0; k < unk14[c].unk10; k++) {
                            unsigned int l = k + unk14[c].unk12;
                            unsigned short m = unk2C[l];
                            if (unk34[m].unkA != 0) {
                                float mg = unk34[c].unk10 + unk30[l];
                                if (mg < unk34[m].unk10) {
                                    unk34[m].unk8 = c;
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
    for (unsigned int p = last; p != 0xFFFF; p = unk34[p].unk8) {
        n++;
    }
    path->fn_resize(n);
    for (; last != 0xFFFF; last = unk34[last].unk8) {
        path->unk0[--n] = (sector << 16) + last;
    }
}

// 0x80062F18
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

// 0x80062FBC
bool Struct_80062440::fn_vt14() {
    return true;
}

// 0x80062FC4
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

// 0x8006304C
void Struct_80062440::fn_8006304C(Struct_80062440_node* node) {
    if (node->unk0 == 0) {
        return;
    }
    node->unk0->unk4 = node->unk4;
    node->unk4->unk0 = node->unk0;
    node->unk4 = 0;
    node->unk0 = 0;
}

// Destroys a path's list, if there is one
static inline void fn_destroy(Struct_80009A94<unsigned long>* p) {
    if (p != 0) {
        p->~Struct_80009A94();
    }
}

// 0x8006307C
void Struct_80062440::fn_8006307C(Struct_80062440_node* node) {
    if (node->unk10 != 0) {
        fn_destroy(node->unk10);
        unk60.fn_free(node->unk10);
        node->unk10 = 0;
    }
}
