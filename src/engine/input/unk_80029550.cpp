// The file name is made up (the original's isn't known).
// A controller pad: its buttons (and their pressures), sticks, a cursor the d-pad moves, two rumble
// motors that play curves, and recording the buttons to pad.xml and playing them back. The names
// are made up.
#include "engine/input/unk_80029550.h"
#include "engine/util/unk_8009A140.h"
#include "engine/files/unk_80098F50.h"
#include "engine/files/unk_8009EB0C.h"
#include <stdio.h>

// The motors, and the range of the cursor axes
#pragma explicit_zero_data on
static int lbl_804E5480 = 0;
#pragma explicit_zero_data off
static int lbl_804E5484 = 1;
static float lbl_804E5488 = -1.0f;
static float lbl_804E548C = 1.0f;
static float lbl_804E5490 = -1.0f;
static float lbl_804E5494 = 1.0f;

// A 2D vector
struct Struct_8002A2BC {
    Struct_8002A2BC() { x = y = 0.0f; }
    Struct_8002A2BC(float x, float y) : x(x), y(y) {}
    ~Struct_8002A2BC() {}
    void fn_set(float nx, float ny) {
        x = nx;
        y = ny;
    }
    const float& operator[](int i) const { return (&x)[i]; }
    /* 0x00 */ float x;
    /* 0x04 */ float y;
};

// 0x80029550
Struct_80029550::Struct_80029550() {
    unk3C = 0x3C;
    unk18 = 0;
    unk14 = 0;
    memset(unk20, 0, sizeof(unk20));
    memset(unk33, 0, sizeof(unk33));
    unkC = 0;
    unk10 = 0;
    for (int i = 0; i < 2; i++) {
        unk40[i] = 0.0f;
        unk48[i] = 0.0f;
    }
    unk50 = false;
    unk51 = false;
    for (int i = 0; i < 2; i++) {
        unk90[i].unk0 = 0;
        unk90[i].unk4 = 0.0f;
    }
    unk0[0] = unk0[1] = 0.0f;
    unk8 = 10.0f;
    unk1C = 0;
}

// 0x80029618
Struct_80029550::~Struct_80029550() {}

// 0x8002967C
void Struct_80029550::fn_8002967C(bool on) {
    fn_80029938(2, on);
    unk1C = 0;
}

// 0x800296B8
void Struct_80029550::fn_800296B8(float dt) {
    unk14 = unk18;
    fn_8002A2BC(dt);
    unk18 = 0;
    for (int i = 0; i < 19; i++) {
        unk20[i] = 0;
    }
    for (int i = 0; i < 8; i++) {
        unk33[i] = 0;
    }
    // The rumble fades
    for (int i = 0; i < 2; i++) {
        unk40[i] -= unk48[i] * dt;
        if (unk40[i] < 0.0f) {
            unk40[i] = 0.0f;
            unk48[i] = 0.0f;
        }
    }
}

// 0x800297E4
void Struct_80029550::fn_800297E4(float dt) {
    if (unk50) {
        fn_80029E10(0);
    } else if (unk51) {
        fn_800299A0(0);
    }
    for (unsigned int i = 0; i < 2; i++) {
        Struct_80029550_Motor& m = unk90[i];
        if (m.unk0 != 0) {
            float strength = 0.0f;
            m.unk4 += dt;
            if (m.unk4 > m.unk0->unk0) {
                m.unk0 = 0;
            } else {
                strength = m.unk0->fn_8002A578(m.unk4);
            }
            fn_setRumble(i, strength);
        }
    }
    // A latched button stays held for one frame, then is let go
    if (unk1C != 0) {
        for (int i = 0; i < 19; i++) {
            unsigned int bit = 1 << i;
            if (unk1C & bit) {
                if (unk18 & bit) {
                    unk18 ^= bit;
                    unk14 &= ~bit;
                } else {
                    unk1C &= ~bit;
                }
            }
        }
    }
}

// 0x8002992C
void Struct_80029550::fn_8002992C(int axis, signed char value) {
    unk33[axis] = value;
}

// 0x80029938
void Struct_80029550::fn_80029938(unsigned int flag, bool on) {
    if (on) {
        unk3C |= flag;
        return;
    }
    unsigned int mask = 0xFFFFFFFF;
    mask ^= flag;
    unk3C &= mask;
}

// 0x80029968
void Struct_80029550::fn_80029968(int button, bool down, unsigned char pressure) {
    unsigned int bit = 1 << button;
    if (!down) {
        unk18 &= ~bit;
    } else {
        unk18 |= bit;
    }
    unk20[button] = pressure;
}

// The document's root element
static inline Struct_8009F0C0* fn_root(const Struct_8009F1C0& doc) {
    return doc.unk0;
}

// 0x800299A0
bool Struct_80029550::fn_800299A0(int cmd) {
    if (cmd == 0) {
        // A change of the buttons is recorded with when it happened
        if (unk18 ^ unk14) {
            Struct_80029550_Record& r = unk5C.fn_add();
            r.unk4 = unk70.fn_elapsed();
            r.unk0 = unk18;
        }
        return true;
    } else if (cmd == 1) {
        unk51 = true;
        unk5C.fn_clear();
        unk70.fn_restart();
        return true;
    } else if (cmd == 2) {
        if (unk51) {
            Struct_8009F1C0 doc;
            Struct_8009F0C0* root = fn_root(doc);
            root->fn_8009EFA8("Pad");
            for (unsigned int i = 0; i < unk5C.unk4; i++) {
                Struct_8009F0C0* e = root->fn_8009F144();
                e->fn_8009EFA8("Buttons");
                char buf[128];
                sprintf(buf, "%f", unk5C.unk0[i].unk4);
                e->unk8.fn_8009EB7C("Time", buf);
                sprintf(buf, "%08x", unk5C.unk0[i].unk0);
                e->unk8.fn_8009EB7C("Flags", buf);
            }
            Struct_80098F50 file;
            if (file.fn_80098FF4("pad.xml", 0xE)) {
                doc.fn_800A0100(&file);
            }
            unk5C.fn_clear();
            unk51 = false;
            return true;
        }
    } else if (cmd == 3) {
        return unk51;
    }
    return false;
}

// 0x80029BEC
bool Struct_80029550::fn_80029BEC(const char* name) {
    if (unk50) {
        return false;
    }
    Struct_80099910 file;
    if (file.fn_800999C8(name, true)) {
        Struct_8009F1C0 doc;
        if (doc.fn_8009F884(&file)) {
            unk5C.fn_resize(0);
            Struct_8009F0C0* root = doc.unk0;
            if (strcmp(root->unk14.unk0, "Pad") == 0) {
                for (Struct_8009F0C0* e = root->fn_800A0220(); e != 0; e = e->fn_8009F0C0()) {
                    if (strcmp(e->unk14.unk0, "Buttons") == 0) {
                        Struct_8009A2A8 time(e->unk8.fn_8009EB0C("Time"));
                        Struct_8009A2A8 flags(e->unk8.fn_8009EB0C("Flags"));
                        Struct_80029550_Record& r = unk5C.fn_add();
                        sscanf(time.unk0, "%f", &r.unk4);
                        sscanf(flags.unk0, "%x", &r.unk0);
                    }
                }
                return true;
            }
        }
    }
    return false;
}

// 0x80029E10
bool Struct_80029550::fn_80029E10(int cmd) {
    if (cmd == 0) {
        unk14 = 0;
        unk18 = 0;
        memset(unk33, 0, sizeof(unk33));
        if (unk54 < (int)unk5C.unk4) {
            unk14 = unk18 = unk58;
            long long now = fn_8009C08C();
            Struct_80029550_Record& r = unk5C.unk0[unk54];
            if (r.unk4 < unk70.unk0 * (now - unk70.unk10)) {
                unk58 = unk18 = r.unk0;
                unk54++;
            }
        } else {
            unk5C.fn_clear();
            unk50 = false;
            unk3C &= ~0x40;
        }
    } else if (cmd == 1) {
        unk50 = true;
        unk54 = 0;
        unk58 = 0;
        unk70.fn_restart();
        unk14 = unk18 = 0;
        unk3C |= 0x40;
        return true;
    } else if (cmd == 2) {
        return unk50;
    }
    return false;
}

// x kept between lo and hi
inline int fn_clampIndex(const int& x, const int& lo, const int& hi) {
    if (x < lo) {
        return lo;
    }
    if (x > hi) {
        return hi;
    }
    return x;
}

// 0x80029F74
bool Struct_80029550::fn_80029F74(Struct_8002A578* curve, int motor) {
    motor = fn_clampIndex(motor, lbl_804E5480, lbl_804E5484);
    unk90[motor].unk0 = curve;
    unk90[motor].unk4 = 0.0f;
    return true;
}

// 0x80029FB4
void Struct_80029550::fn_80029FB4(unsigned char button, bool on) {
    int i;
    if (unkC != 0) {
        i = unkC[button];
    } else {
        i = button;
    }
    unsigned int bit = 1 << i;
    unk1C &= ~bit;
    if (on) {
        unk1C |= bit;
    }
}

// 0x80029FFC
signed char Struct_80029550::fn_80029FFC(int axis) {
    switch (axis) {
    case 0:
    case 1: {
        // The main stick (with the cursor added), no longer than 1
        float x = unk33[0] / 127.0f;
        float y = unk33[1] / 127.0f;
        x += unk0[0];
        y += unk0[1];
        float len = sqrtf(x * x + y * y);
        if (len > 1.0f) {
            float inv = 1.0f / len;
            x *= inv;
            y *= inv;
        }
        if (axis == 0) {
            return 127.0f * x;
        }
        return 127.0f * y;
    }
    case 4: {
        float v = unk33[axis] / 127.0f;
        v += unk0[0];
        v = fn_clamp(v, lbl_804E5488, lbl_804E548C);
        return 127.0f * v;
    }
    case 5: {
        float v = unk33[axis] / 127.0f;
        v += unk0[1];
        v = fn_clamp(v, lbl_804E5490, lbl_804E5494);
        return 127.0f * v;
    }
    default:
        return unk33[axis];
    }
}

// 0x8002A2B0
void Struct_80029550::fn_8002A2B0() {
    unk8 = 10.0f;
}

// 0x8002A2BC
void Struct_80029550::fn_8002A2BC(float dt) {
    // Where the d-pad says the cursor should be
    Struct_8002A2BC to;
    if (unk18 & 0x800) {
        to.x -= 1.0f;
    }
    if (unk18 & 0x1000) {
        to.x += 1.0f;
    }
    if (unk18 & 0x400) {
        to.y += 1.0f;
    }
    if (unk18 & 0x200) {
        to.y -= 1.0f;
    }
    if (unk8 < 0.000001f) {
        unk0[0] = to.x;
        unk0[1] = to.y;
        return;
    }
    // Moves towards it at its speed, without passing it
    Struct_8002A2BC d;
    d.fn_set(to.x - unk0[0], to.y - unk0[1]);
    if (fabsf(d.x) > 0.000001f) {
        d.x /= fabsf(d.x);
    }
    if (fabsf(d.y) > 0.000001f) {
        d.y /= fabsf(d.y);
    }
    float speed = unk8;
    Struct_8002A2BC v(d.x * speed, d.y * speed);
    float mx = v.x * dt;
    float my = v.y * dt;
    unk0[0] += mx;
    unk0[1] += my;
    // It stops there on each axis
    for (int i = 0; i < 2; i++) {
        float& at = unk0[i];
        float way = d[i];
        if (way < 0.0f) {
            at = to[i] > at ? to[i] : at;
        } else if (way > 0.0f) {
            at = to[i] < at ? to[i] : at;
        }
    }
}
