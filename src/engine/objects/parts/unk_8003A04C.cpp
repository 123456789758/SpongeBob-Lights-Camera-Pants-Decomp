// The file name is made up (the original's isn't known).
// An object's movement part that follows key frames: it runs along the keys (looping, or there and
// back, waiting at each key), or goes to a key or a point along the path when a script says so
// (speeding up, slowing down and bouncing at the end), turning and scaling the object between the
// keys. Then the scripts' functions for it (IMoveFrameGoto and the rest). The names are made up.
#include "engine/objects/parts/unk_80039F30.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/math/unk_80093884.h"
#include "engine/math/unk_80007C74.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>
#include <new>

// What the object's data gives the part
struct Struct_8003A04C_Data {
    /* 0x00 */ int unk0;
    // Whether it loops (rather than going there and back), and whether it starts running
    /* 0x04 */ bool unk4;
    /* 0x05 */ bool unk5;
    /* 0x08 */ float unk8;
    /* 0x0C */ float unkC;
    /* 0x10 */ float unk10;
    /* 0x14 */ float unk14;
    /* 0x18 */ Struct_8003272C unk18;
};

// The object data's keys
struct Struct_8003A04C_Keys : public Struct_80022270_Chunk {
    /* 0x08 */ int unk8;
    /* 0x0C */ Struct_8003AF98_Key* unkC;
};

// 0x8003A04C
Struct_80031DC8* fn_8003A04C(Struct_80021F3C* o, Struct_80024768* data, Struct_80022270* objectData) {
    Struct_8003A240* p = (Struct_8003A240*)fn_800959F4(sizeof(Struct_8003A240), 0);
    new (p) Struct_8003A240;
    p->fn_vt10(o);
    if (data != 0) {
        Struct_8003A04C_Data* d = reinterpret_cast<Struct_8003A04C_Data*>(data);
        p->fn_vt84(d->unk8);
        p->fn_vt94(d->unkC);
        p->fn_vtAC(d->unk14);
        if (!d->unk4) {
            p->fn_vt64(0x40);
        }
        Struct_8003A04C_Keys* keys = static_cast<Struct_8003A04C_Keys*>(objectData->fn_findChunk(0xA0005));
        if (keys != 0) {
            p->fn_vt98(keys->unkC, keys->unk8);
        } else {
            p->fn_vt98(0, 0);
        }
        if (!d->unk5) {
            p->fn_vtA0(true);
        }
        p->fn_vtA8(d->unk10);
        p->fn_vt7C(&d->unk18);
    }
    return p;
}

// 0x8003A200
void Struct_8003A240::fn_vt0C() {
    if (unkC8 != 0) {
        fn_80095A24(unkC8);
    }
    Struct_80031DC8::fn_vt0C();
}

// 0x8003A240
Struct_8003A240::Struct_8003A240() {
    unk80 = 0.0f;
    unk90 = 0.0f;
    unk84 = -1.0f;
    unk88 = 0.0f;
    unk94 = 0.0f;
    unk8C = 0;
    unkC8 = 0;
    unkA8 = false;
    unk98 = 0.0f;
    unk9C = 0.0f;
    unkA0 = 0.0f;
    unkA4 = 1.0f;
    unkAC = 0.0f;
    unkB0 = -1.0f;
    unkB4 = -1.0f;
    unkB8 = 0.0f;
    unkA9 = true;
    unkBC = 0.0f;
    unkC0 = 0;
    unkC4 = false;
}

// 0x8003A2F0
void Struct_8003A240::fn_vt8C(float f) {
    float length;
    if (!fn_vt70(0x40)) {
        length = unk9C + unkA0;
    } else {
        length = 2.0f * unk9C;
    }
    unk98 = unkAC = length * f;
}

// 0x8003A370
void Struct_8003A240::fn_vt90(float f) {
    float length;
    if (!fn_vt70(0x40)) {
        length = unk9C + unkA0;
    } else {
        length = 2.0f * unk9C;
    }
    unkAC = length * f;
}

// 0x8003A3EC
void Struct_8003A240::fn_vtA0(bool b) {
    unkA8 = b;
}

// Makes m o's transform
static inline void fn_place(Struct_80021F3C* o, RwMatrixTag* m) {
    m->flags &= ~0x20000;
    RwFrameTransform(o->unk6C, m, 0);
}

// 0x8003A3F4
void Struct_8003A240::fn_8003A3F4(const RwMatrixTag* m) {
    if (unk8C == 0) {
        return;
    }
    Struct_80031DC8_Matrix first;
    first.flags = 0;
    fn_80093DFC(&first, &unkC8[0].unkC);
    first.pos = unkC8[0].unk0;
    Struct_80031DC8_Matrix t;
    t.flags = 0;
    fn_80094AF4((Struct_80007BC8*)&t, (Struct_80007BC8*)&first, (const Struct_80007BC8*)m);
    for (int i = 0; i < unk8C; i++) {
        Struct_80031DC8_Matrix k;
        k.flags = 0;
        fn_80093DFC(&k, &unkC8[i].unkC);
        k.pos = unkC8[i].unk0;
        fn_800951F8(&k, &t);
        fn_80096AAC(&unkC8[i].unkC, &k, 1);
        unkC8[i].unk0 = k.pos;
    }
    Struct_800331EC_Matrix f;
    f = Struct_80023F8C::unk4->unk6C->unk10;
    fn_80093DFC(&f, &unkC8[0].unkC);
    f.pos = unkC8[0].unk0;
    fn_place(Struct_80023F8C::unk4, &f);
}

// 0x8003A614
void Struct_8003A240::fn_vt2C(float dt) {
    float was = unk98;
    Struct_80031DC8::fn_vt2C(dt);
    if (unk8C < 2 || unk9C < 0.001f) {
        unkC4 = true;
        return;
    }
    Struct_80031DC8_Matrix m = Struct_80023F8C::unk4->unk6C->unk10;
    fn_80096AAC(&unk40, &m, 1);
    unk50 = m.pos;
    // Whether it's on the way back from the last key to the first
    bool back = false;
    float pos;
    if (unkA8) {
        // Going somewhere
        float left = fabsf(unk98 - unkAC);
        if (left > 0.001f || unkC0 != 0) {
            float stop = -1.0f;
            if (unkB4 > 0.0f) {
                float t = unkB8 / unkB4;
                stop = unkB8 * t - 0.5f * (t * (unkB4 * t));
            }
            if (left > stop) {
                if (unkB8 < unk90) {
                    if (unkB0 > 0.0f) {
                        unkB8 += unkB0 * dt;
                    } else {
                        unkB8 = unk90;
                    }
                }
                if (unkB8 > unk90) {
                    unkB8 = unk90;
                }
            } else {
                unkB8 -= unkB4 * dt;
                if (unkB8 < 0.0f) {
                    unkB8 = 0.0f;
                }
            }
            float prev = unk98;
            if (prev < unkAC) {
                unk98 = unkB8 * dt + prev;
                if (unk98 >= unkAC) {
                    unk98 = unkAC;
                    if (unkC0 != 0 && unkBC > 0.001f) {
                        unkB8 *= -unkBC;
                        unkC0--;
                        unk98 = unk98 - 0.01f;
                    } else {
                        unkB8 = 0.0f;
                    }
                }
            } else {
                unk98 = prev - unkB8 * dt;
                if (unk98 <= unkAC) {
                    unk98 = unkAC;
                    if (unkC0 != 0 && unkBC > 0.001f) {
                        unkB8 *= -unkBC;
                        unkC0--;
                        unk98 += 0.01f;
                    } else {
                        unkB8 = 0.0f;
                    }
                }
            }
        } else {
            unkAC = unk98;
            unkB8 = 0.0f;
            if (!unkA9) {
                unkA9 = true;
                fn_8006CA64("DONE");
            }
        }
        pos = unk98;
        if (fn_vt70(0x40)) {
            if (pos > unk9C) {
                pos = 2.0f * unk9C - pos;
            }
        } else if (pos > unk9C) {
            pos = pos - unk9C;
            back = true;
        }
    } else {
        // Running along the path
        if (!unkA9) {
            unkA9 = true;
            fn_8006CA64("DONE");
        }
        float step = dt;
        if (unk88 > 0.001f) {
            unk88 -= dt;
            if (unk88 < 0.0f) {
                step = -unk88;
            } else {
                return;
            }
        }
        float prev = unk98;
        unk98 = unk90 * step + prev;
        if (fn_vt70(0x40)) {
            // There and back
            unk98 = fmod(unk98, 2.0f * unk9C);
            if (prev > unk98 && unk84 > 0.0f) {
                unk88 = unk84;
                unk98 = 0.0f;
            }
            pos = unk98;
            if (pos > unk9C) {
                if (prev < unk9C && unk84 > 0.0f) {
                    unk88 = unk84;
                    pos = unk9C;
                }
                pos = 2.0f * unk9C - pos;
            }
            // Stops at each key it passes
            if (unk84 > 0.0f) {
                if (prev > unk9C) {
                    prev = 2.0f * unk9C - prev;
                }
                int now = -1;
                int then = -1;
                for (int i = 1; i < unk8C; i++) {
                    if (now < 0) {
                        if (now < 0 && unkC8[i].unk28 > pos - 0.001f) {
                            now = i;
                        }
                        if (then < 0 && unkC8[i].unk28 > prev - 0.001f) {
                            then = i;
                        }
                    }
                }
                if (now != then) {
                    if (unk98 > unk9C) {
                        pos = unkC8[now].unk28;
                    } else {
                        pos = unkC8[then].unk28;
                    }
                    unk88 = unk84;
                }
            }
        } else {
            // Looping
            unk98 = fmod(unk98, unk9C + unkA0);
            if (prev > unk98 && unk84 > 0.0f) {
                unk88 = unk84;
                unk98 = 0.0f;
            }
            pos = unk98;
            if (pos > unk9C) {
                if (prev < unk9C && unk84 > 0.0f) {
                    unk88 = unk84;
                    pos = unk9C;
                }
                back = true;
                pos = pos - unk9C;
            }
            if (unk84 > 0.0f && unk98 < unk9C) {
                int now = -1;
                int then = -1;
                for (int i = 1; i < unk8C; i++) {
                    if (now < 0) {
                        if (now < 0 && unkC8[i].unk28 > pos - 0.001f) {
                            now = i;
                        }
                        if (then < 0 && unkC8[i].unk28 > prev - 0.001f) {
                            then = i;
                        }
                    }
                }
                if (now != then) {
                    pos = unkC8[then].unk28;
                    unk88 = unk84;
                }
            }
        }
    }
    if (!unkC4 || !(fabsf(unk98 - was) < 0.001f)) {
        // The keys it's between, and how far from the first
        int from = 0;
        int to = 0;
        float t;
        if (back) {
            to = 0;
            t = pos / unkA0;
            from = unk8C - 1;
        } else {
            for (int i = 1; i < unk8C; i++) {
                if (unkC8[i].unk28 > pos - 0.001f) {
                    from = i - 1;
                    to = i;
                    break;
                }
            }
            float start = unkC8[from].unk28;
            t = (pos - start) / (unkC8[to].unk28 - start);
        }
        if (unk94 > 0.0001f) {
            float s = t;
            t = (1.0f - cosf(3.14159f * t)) / 2.0f;
            t *= unk94;
            t += s * (1.0f - unk94);
        }
        const Struct_8003B1E8_Key* b = &unkC8[to];
        const Struct_8003B1E8_Key* a = &unkC8[from];
        RwV3d p;
        p.x = t * (b->unk0.x - a->unk0.x) + a->unk0.x;
        p.y = t * (b->unk0.y - a->unk0.y) + a->unk0.y;
        p.z = t * (b->unk0.z - a->unk0.z) + a->unk0.z;
        RtQuat q;
        fn_800973CC(&q, &a->unkC, &b->unkC, t);
        fn_80093DFC(&m, &q);
        m.pos = p;
        const RwV3d* sa;
        const RwV3d* sb;
        sb = &unkC8[to].unk1C;
        sa = &unkC8[from].unk1C;
        float sx = t * (sb->x - sa->x) + sa->x;
        float sy = t * (sb->y - sa->y) + sa->y;
        float sz = t * (sb->z - sa->z) + sa->z;
        m.right.x *= sx;
        m.right.y *= sx;
        m.right.z *= sx;
        m.up.x *= sy;
        m.up.y *= sy;
        m.up.z *= sy;
        m.at.x *= sz;
        m.at.y *= sz;
        m.at.z *= sz;
        Struct_80030D80* collision = Struct_80023F8C::unk4->unk2C;
        if (collision != 0) {
            if (unk98 != was) {
                collision->fn_80030BD8(&m, false, false);
            }
        } else {
            fn_place(Struct_80023F8C::unk4, &m);
        }
        unkC4 = true;
    }
}

// q copied into out
static inline void fn_copyQuat(RtQuat* out, const RtQuat* q) {
    out->imag.x = q->imag.x;
    out->imag.y = q->imag.y;
    out->imag.z = q->imag.z;
    out->real = q->real;
}

// 0x8003AF98
void Struct_8003A240::fn_vt98(Struct_8003AF98_Key* keys, int count) {
    unkC8 = (Struct_8003B1E8_Key*)fn_800959F4(count * sizeof(Struct_8003B1E8_Key), 0);
    for (int i = 0; i < count; i++) {
        fn_copyQuat(&unkC8[i].unkC, &keys[i].unkC);
        unkC8[i].unk0 = keys[i].unk0;
        unkC8[i].unk1C = keys[i].unk1C;
        fn_8003B1E8(&unkC8[i]);
    }
    Struct_800331EC_Matrix m;
    m = Struct_80023F8C::unk4->unk6C->unk10;
    if (count != 0) {
        fn_80093DFC(&m, &unkC8[0].unkC);
        m.pos = unkC8[0].unk0;
        float s = unkC8[0].unk1C.x;
        m.right.x *= s;
        m.right.y *= s;
        m.right.z *= s;
        s = unkC8[0].unk1C.y;
        m.up.x *= s;
        m.up.y *= s;
        m.up.z *= s;
        s = unkC8[0].unk1C.z;
        m.at.x *= s;
        m.at.y *= s;
        m.at.z *= s;
        fn_place(Struct_80023F8C::unk4, &m);
    }
}

// The distance from a to b
static inline float fn_distanceBetween(Struct_80007C74 a, const Struct_80007C74& b) {
    a -= b;
    return sqrtf(a.fn_lengthSq());
}

// The angle between two axes
static inline float fn_angle(const RwV3d& a, const RwV3d& b) {
    float d = a.x * b.x + a.y * b.y + a.z * b.z;
    if (d > 1.0f) {
        d = 1.0f;
    }
    return acos(d);
}

// 0x8003B1E8
void Struct_8003A240::fn_8003B1E8(Struct_8003B1E8_Key* key) {
    if (unk8C != 0) {
        // Along from the last key
        Struct_8003B1E8_Key* last = &unkC8[unk8C - 1];
        Struct_80007C74 lastPos = last->unk0;
        RtQuat from;
        fn_copyQuat(&from, &last->unkC);
        Struct_80007C74 pos = key->unk0;
        RtQuat to;
        fn_copyQuat(&to, &key->unkC);
        float d = fn_distanceBetween(pos, lastPos);
        if (d < 0.001f) {
            Struct_80031DC8_Matrix ma;
            ma.flags = 0;
            fn_80093DFC(&ma, &from);
            Struct_80031DC8_Matrix mb;
            mb.flags = 0;
            fn_80093DFC(&mb, &to);
            float turn = fn_angle(ma.at, mb.at);
            float right = fn_angle(ma.right, mb.right);
            float up = fn_angle(ma.up, mb.up);
            if (turn < right) {
                turn = right;
            }
            if (turn < up) {
                turn = up;
            }
            turn /= unkA4;
            if (turn > 0.0f) {
                unk9C += turn;
            } else {
                unk9C += fn_distanceBetween(key->unk1C, unkC8[unk8C - 1].unk1C);
            }
        } else {
            unk9C += d;
        }
        // And back to the first
        Struct_8003B1E8_Key* first = unkC8;
        Struct_80007C74 firstPos = first->unk0;
        fn_copyQuat(&from, &first->unkC);
        Struct_80007C74 endPos = key->unk0;
        fn_copyQuat(&to, &key->unkC);
        d = fn_distanceBetween(endPos, firstPos);
        if (d < 0.001f) {
            Struct_80031DC8_Matrix ma;
            ma.flags = 0;
            fn_80093DFC(&ma, &from);
            Struct_80031DC8_Matrix mb;
            mb.flags = 0;
            fn_80093DFC(&mb, &to);
            float turn = fn_angle(ma.at, mb.at);
            float right = fn_angle(ma.right, mb.right);
            float up = fn_angle(ma.up, mb.up);
            if (turn < right) {
                turn = right;
            }
            if (turn < up) {
                turn = up;
            }
            turn /= unkA4;
            if (turn > 0.0f) {
                unkA0 = turn;
            } else {
                unkA0 = fn_distanceBetween(key->unk1C, unkC8->unk1C);
            }
        } else {
            unkA0 = d;
        }
    }
    key->unk28 = unk9C;
    unk8C++;
}

// 0x8003B99C
void Struct_8003A240::fn_8003B99C() {
    int count = unk8C;
    if (count != 0) {
        unk9C = 0.0f;
        unk8C = 0;
        for (int i = 0; i < count; i++) {
            fn_8003B1E8(&unkC8[i]);
        }
    }
}

// The scripts' functions (on objects with this part)

// 0x8003BA20
// IMoveFrameSetFrame(key = 1): puts it at a key
int fn_8003BA20(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 2)) {
        int key = a_thread->ParamInt(0, 1);
        static_cast<Struct_8003A240*>(o->unk28)->fn_vt88(key - 1);
        a_thread->PushInt(1);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8003BB18
// IMoveFrameSetFactor(f = 1): puts it at a point along the path
int fn_8003BB18(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 2)) {
        float f = a_thread->ParamFloat(0, 1.0f);
        static_cast<Struct_8003A240*>(o->unk28)->fn_vt8C(f);
        a_thread->PushInt(1);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8003BC38
// IMoveFrameGoto(key = 1, speed, accel = -1, decel = -1, bounce = 0, bounces = 0): sends it to a key,
// and returns its handle (signalled GOTO, then DONE when it gets there)
int fn_8003BC38(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 2)) {
        Struct_8003A240* p = static_cast<Struct_8003A240*>(o->unk28);
        int key = a_thread->ParamInt(0, 1);
        float speed = a_thread->ParamFloat(1, p->unk90);
        float accel = a_thread->ParamFloat(2, -1.0f);
        float decel = a_thread->ParamFloat(3, -1.0f);
        float bounce = a_thread->ParamFloat(4, 0.0f);
        int bounces = a_thread->ParamInt(5, 0);
        p->fn_vtA4(key - 1);
        p->unk90 = speed;
        p->unkB0 = accel;
        p->unkB4 = decel;
        p->unkBC = bounce;
        p->unkC0 = bounces;
        p->fn_8006CA64("GOTO");
        p->unkA9 = false;
        a_thread->PushUser(p->fn_8006CA14());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8003BF98
// IMoveFrameGotoFactor(f = 0, speed, accel = -1, decel = -1, bounce = 0, bounces = 0): sends it to a
// point along the path
int fn_8003BF98(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 2)) {
        Struct_8003A240* p = static_cast<Struct_8003A240*>(o->unk28);
        float f = a_thread->ParamFloat(0, 0.0f);
        float speed = a_thread->ParamFloat(1, p->unk90);
        float accel = a_thread->ParamFloat(2, -1.0f);
        float decel = a_thread->ParamFloat(3, -1.0f);
        float bounce = a_thread->ParamFloat(4, 0.0f);
        int bounces = a_thread->ParamInt(5, 0);
        p->fn_vt90(f);
        p->unk90 = speed;
        p->unkB0 = accel;
        p->unkB4 = decel;
        p->unkBC = bounce;
        p->unkC0 = bounces;
        p->fn_8006CA64("GOTO");
        p->unkA9 = false;
        a_thread->PushUser(p->fn_8006CA14());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8003C320
// IMoveFrameStop(time = 0): stops it over time
int fn_8003C320(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 2)) {
        float time = a_thread->ParamFloat(0, 0.0f);
        Struct_8003A240* p = static_cast<Struct_8003A240*>(o->unk28);
        if (!p->unkA8) {
            p->unkA8 = true;
            p->unkB8 = p->unk90;
            p->unkAC = p->unk9C;
            if (p->unk98 > p->unk9C) {
                if (p->fn_vt70(0x40)) {
                    p->unk98 = fmod(p->unk98, 2.0f * p->unk9C);
                    p->unkAC = 0.0f;
                } else {
                    p->unk98 = 0.0f;
                }
            }
        }
        if (p->unkB8 > 0.001f) {
            if (p->unkAC > p->unk98) {
                p->unkAC = p->unkB8 * time + p->unk98;
                if (p->unkAC > p->unk9C) {
                    p->unkAC = p->unk9C;
                }
            } else {
                p->unkAC = p->unk98 - p->unkB8 * time;
                if (p->unkAC < 0.0f) {
                    p->unkAC = 0.0f;
                }
            }
            p->unkB4 = p->unkB8 / time;
        } else {
            p->unkAC = p->unk98;
            p->unkB8 = 0.0f;
        }
        p->fn_8006CA64("STOP");
        p->unkA9 = false;
        a_thread->PushUser(p->fn_8006CA14());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8003C574
// IMoveFrameStart(speed = 1, ease = 1, loop = 1, wait = 0): starts it running along the path
int fn_8003C574(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 2)) {
        float speed = a_thread->ParamFloat(0, 1.0f);
        float ease = a_thread->ParamFloat(1, 1.0f);
        int loop = a_thread->ParamInt(2, 1);
        float wait = a_thread->ParamFloat(3, 0.0f);
        Struct_8003A240* p = static_cast<Struct_8003A240*>(o->unk28);
        p->unkA8 = false;
        p->unk90 = speed;
        p->unk94 = ease;
        p->fn_vt58(0x40);
        if (loop == 0) {
            p->fn_vt54(0x40);
        }
        p->unk84 = wait;
        p->fn_8006CA64("START");
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8003C7D8
// IMoveFrameSetSpeed(speed = 1)
int fn_8003C7D8(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 2)) {
        float speed = a_thread->ParamFloat(0, 1.0f);
        static_cast<Struct_8003A240*>(o->unk28)->fn_vt84(speed);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8003C8C8
// IMoveFrameSetRotSpeed(degrees = 1)
int fn_8003C8C8(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && fn_80032788(o, 2)) {
        float degrees = a_thread->ParamFloat(0, 1.0f);
        static_cast<Struct_8003A240*>(o->unk28)->fn_vtAC(degrees);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

gmFunctionEntry lbl_80393A80[] = {
    {"IMoveFrameSetFrame", fn_8003BA20},
    {"IMoveFrameSetFactor", fn_8003BB18},
    {"IMoveFrameGoto", fn_8003BC38},
    {"IMoveFrameGotoFactor", fn_8003BF98},
    {"IMoveFrameStop", fn_8003C320},
    {"IMoveFrameStart", fn_8003C574},
    {"IMoveFrameSetSpeed", fn_8003C7D8},
    {"IMoveFrameSetRotSpeed", fn_8003C8C8},
};

// 0x8003C9B8
void fn_8003C9B8(gmMachine* a_machine, int a_type) {
    a_machine->RegisterTypeLibrary(a_type, lbl_80393A80, 8);
}
