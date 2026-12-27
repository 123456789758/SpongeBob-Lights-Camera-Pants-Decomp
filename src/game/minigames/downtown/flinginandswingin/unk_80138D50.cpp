// Flingin' & Swingin': The list of anchors, the object of type 0x43: it keeps the handles of the
// objects it's given and picks one of them: by how far it is from a point, or by which way it lies
// from it, or the ones in the 8 directions around one. The file name and the names in it are made
// up.
#include "game/minigames/downtown/flinginandswingin/unk_80138D50.h"
#include "game/minigames/downtown/flinginandswingin/unk_8013A62C.h"
#include "game/minigames/downtown/flinginandswingin/unk_8013B6E4.h"
#include "engine/objects/parts/unk_80042014.h"
#include <alloca.h>
#include <stdlib.h>
#include <math.h>
#include <new>

// The first of the objects to pick from
#pragma explicit_zero_data on
int lbl_804E58E8 = 0;

// x, held to lo..hi (unlike fn_clamp it returns from each test)
static inline int fn_clampIndex(const int& x, const int& lo, const int& hi) {
    if (x < lo) {
        return lo;
    }
    if (x > hi) {
        return hi;
    }
    return x;
}
#pragma explicit_zero_data off

// The vector's default constructor, inline here as in the original
inline Struct_80007C74::Struct_80007C74() {}

// Scales v to length 1 (a zero one stays zero)
static inline void fn_normalize(Struct_80007C74& v) {
    float len = sqrtf(v.fn_lengthSq());
    if (len == 0.0f) {
        v.x = v.y = v.z = 0.0f;
    } else {
        v = v * (1.0f / len);
    }
}

// v as a unit vector
static inline Struct_80007C74 fn_normalized(Struct_80007C74 v) {
    fn_normalize(v);
    return v;
}

// a . b
static inline float fn_dot(const Struct_80007C74* a, const Struct_80007C74* b) {
    return a->x * b->x + a->y * b->y + a->z * b->z;
}

// 0x80138D50
// Puts two of the distances in order (the nearest first)
static int fn_80138D50(const void* a, const void* b) {
    const Struct_80138F34_Entry* x = static_cast<const Struct_80138F34_Entry*>(a);
    const Struct_80138F34_Entry* y = static_cast<const Struct_80138F34_Entry*>(b);
    if (x->unk4 < y->unk4) {
        return -1;
    }
    return x->unk4 > y->unk4;
}

// 0x80138D74
Struct_80138D74::Struct_80138D74(const Struct_80026CAC& h) : Struct_80027A14(h, 0) {
}

// 0x80138DD0
Struct_80138D74::~Struct_80138D74() {
}

// 0x80138E4C
// Sets it up from its data, and gives it the part that places the characters
bool Struct_80138D74::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_80027A14::fn_vt24(world, data);
    unk34 = fn_8013B74C(this, data);
    return true;
}

// 0x80138E98
void Struct_80138D74::fn_vt0C() {
    Struct_80021F3C::fn_vt0C();
}

// 0x80138EB8
// Adds h to the list
void Struct_80138D74::fn_80138EB8(const Struct_80026CAC& h) {
    if (unk70.unk4 >= unk70.unk8) {
        unk70.fn_grow(unk70.unk4 + 1, false);
    }
    new (&unk70.unk0[unk70.unk4]) Struct_80026CAC(h);
    unk70.unk4++;
}

// 0x80138F34
// Picks one of the list's objects: they're put in order of how far each is from pos, and the one
// pick of the way along (0 to 1) is taken
Struct_80026CAC Struct_80138D74::fn_80138F34(const Struct_80026CAC& exclude,
                                             const Struct_80007C74& pos, bool skipTaken, bool limit,
                                             float pick, float maxDist) {
    Struct_80138F34_Entry* entries =
        static_cast<Struct_80138F34_Entry*>(alloca(unk70.unk4 * sizeof(Struct_80138F34_Entry)));
    int n = 0;
    for (unsigned int i = 0; i < unk70.unk4; i++) {
        if (exclude.unk0 != unk70.unk0[i].unk0) {
            Struct_80021F3C* o = fn_getObject(unk70.unk0[i]);
            Struct_8013A62C* part = static_cast<Struct_8013A62C*>(o->unk34);
            if (o->unk38->unk2C_80 && (!skipTaken || !part->fn_8013B250())) {
                float dist = sqrtf((part->fn_8013B1EC() - pos).fn_lengthSq());
                if (!limit || !(dist > maxDist)) {
                    entries[n].unk0 = i;
                    entries[n].unk4 = dist;
                    n++;
                }
            }
        }
    }
    if (n == 0) {
        return Struct_80026CAC();
    }
    qsort(entries, n, sizeof(Struct_80138F34_Entry), fn_80138D50);
    int index = fn_clampIndex((int)(pick * n), lbl_804E58E8, n - 1);
    return unk70.unk0[entries[index].unk0];
}

// 0x80139244
// Picks the object of the list (within maxDist of pos) that's most in the direction dir; with
// sideFirst the first one on the side dir leans to counts before any that isn't
Struct_80026CAC Struct_80138D74::fn_80139244(const Struct_80026CAC& exclude,
                                             const Struct_80007C74& pos,
                                             const Struct_80007C74& dir, bool sideFirst,
                                             bool skipTaken, float maxDist) {
    Struct_80026CAC best;
    best.unk0 = 0;  // (cleared a second time, as the original does)
    float bestAngle = 6.2831855f;
    bool foundSide = false;
    bool leansRight;
    if (fn_dot(dir, Struct_80007C74(1.0f, 0.0f, 0.0f)) >= 0.0f) {
        leansRight = true;
    } else {
        leansRight = false;
    }
    for (unsigned int i = 0; i < unk70.unk4; i++) {
        if (exclude.unk0 != unk70.unk0[i].unk0) {
            Struct_80021F3C* const o = fn_getObject(unk70.unk0[i]);
            Struct_8013A62C* part = static_cast<Struct_8013A62C*>(o->unk34);
            if (o->unk38->unk2C_80 && (!skipTaken || !part->fn_8013B250())) {
                float dist = sqrtf((part->fn_8013B1EC() - pos).fn_lengthSq());
                if (!(dist > 0.25f + maxDist)) {
                    Struct_80007C74 v = fn_normalized(part->fn_8013B1EC() - pos);
                    float angle = acosf(fn_dot(dir, v));
                    if (sideFirst) {
                        float side = fn_dot(v, Struct_80007C74(1.0f, 0.0f, 0.0f));
                        bool sameSide;
                        if ((leansRight && side >= 0.0f) || (!leansRight && side < 0.0f)) {
                            sameSide = true;
                        } else {
                            sameSide = false;
                        }
                        if (!foundSide && sameSide) {
                            bestAngle = angle;
                            foundSide = true;
                            best = o;
                        } else if ((!foundSide || sameSide) && angle < bestAngle) {
                            bestAngle = angle;
                            best = o;
                        }
                    } else if (angle < bestAngle) {
                        bestAngle = angle;
                        best = o;
                    }
                }
            }
        }
    }
    return best;
}

// 0x80139718
// Finds the objects around h about dist away: the first one in each of the 8 directions (up to the
// right, up, up to the left, left, down to the left, down, down to the right, right)
void Struct_80138D74::fn_80139718(const Struct_80026CAC& h, Struct_80026CAC* around, float dist) {
    Struct_80021F3C* const self = fn_getObject(h);
    Struct_80007C74 here = static_cast<Struct_8013A62C*>(self->unk34)->fn_8013B1EC();
    for (unsigned int i = 0; i < unk70.unk4; i++) {
        if (h.unk0 != unk70.unk0[i].unk0) {
            Struct_80021F3C* const o = fn_getObject(unk70.unk0[i]);
            Struct_8013A62C* part = static_cast<Struct_8013A62C*>(o->unk34);
            if (self->unk38->unk2C_80 && !part->fn_8013B250()) {
                Struct_80007C74 d = part->fn_8013B1EC();
                d -= here;
                float len = sqrtf(d.fn_lengthSq());
                if (len > dist - 0.2f && len < dist + 0.2f) {
                    fn_normalize(d);
                    if (fn_dot(&Struct_80007C74(0.5f, 0.8625f, 0.0f), &d) > 0.9f) {
                        around[0] = o;
                    } else if (fn_dot(&Struct_80007C74(0.0f, 1.0f, 0.0f), &d) > 0.9f) {
                        around[1] = o;
                    } else if (fn_dot(&Struct_80007C74(-0.5f, 0.8625f, 0.0f), &d) > 0.9f) {
                        around[2] = o;
                    } else if (fn_dot(&Struct_80007C74(-1.0f, 0.0f, 0.0f), &d) > 0.9f) {
                        around[3] = o;
                    } else if (fn_dot(&Struct_80007C74(-0.5f, -0.8625f, 0.0f), &d) > 0.9f) {
                        around[4] = o;
                    } else if (fn_dot(&Struct_80007C74(0.0f, -1.0f, 0.0f), &d) > 0.9f) {
                        around[5] = o;
                    } else if (fn_dot(&Struct_80007C74(0.5f, -0.8625f, 0.0f), &d) > 0.9f) {
                        around[6] = o;
                    } else if (fn_dot(&Struct_80007C74(1.0f, 0.0f, 0.0f), &d) > 0.9f) {
                        around[7] = o;
                    }
                }
            }
        }
    }
}

// 0x80139C40
// Whether h is no farther than maxDist from pos
bool Struct_80138D74::fn_80139C40(const Struct_80026CAC& h, const Struct_80007C74& pos,
                                  float maxDist) {
    if (h.unk0 == 0) {
        return false;
    }
    Struct_8013A62C* part = static_cast<Struct_8013A62C*>(fn_getObject(h)->unk34);
    float len = sqrtf((part->fn_8013B1EC() - pos).fn_lengthSq());
    return len <= maxDist;
}

// 0x80139DFC
// Finds the object in the list with that number
Struct_80026CAC Struct_80138D74::fn_80139DFC(unsigned int number) {
    for (unsigned int i = 0; i < unk70.unk4; i++) {
        Struct_80021F3C* const o = fn_getObject(unk70.unk0[i]);
        if (number == static_cast<Struct_8013A62C*>(o->unk34)->fn_8013B258()) {
            return Struct_80026CAC(o);
        }
    }
    return Struct_80026CAC();
}
