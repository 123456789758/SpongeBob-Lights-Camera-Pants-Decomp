#ifndef ENGINE_UNK_80029550_H
#define ENGINE_UNK_80029550_H

#include "engine/unk_types.h"
#include "engine/util/unk_8009C08C.h"

// A rumble curve: how long it lasts, and its keys (a time and a strength each)
struct Struct_8002A578_Key {
    /* 0x00 */ float unk0;
    /* 0x04 */ float unk4;
};

class Struct_8002A578 {
public:
    // The time of the i'th key
    const float& fn_time(int i) const { return unk4[i].unk0; }
    // The key before t, by a binary search (the last if t is before the first or after the last,
    // -1 if it isn't found)
    int fn_findKey(float t) const {
        int lo = 0;
        int hi = unk4.unk4 - 1;
        if (t < fn_time(0)) {
            return hi;
        }
        if (t > fn_time(hi)) {
            return hi;
        }
        while (hi >= lo) {
            int mid = (lo + hi) >> 1;
            if (fn_time(mid) <= t && t <= fn_time(mid + 1)) {
                return mid;
            }
            if (t < fn_time(mid)) {
                hi = mid - 1;
            } else {
                lo = mid + 1;
            }
        }
        return -1;
    }
    // 0x8002A578
    // The strength at time t (the curve loops)
    float fn_8002A578(float t) {
        t = fmod(t, unk0);
        int i = fn_findKey(t);
        int j = i + 1;
        float into;
        float span;
        if (j == (int)unk4.unk4) {
            // Round from the last key to the first
            j = 0;
            if (t <= fn_time(0)) {
                into = t + (unk0 - fn_time(i));
                span = (unk0 - fn_time(i)) + fn_time(i);
            } else {
                into = t - fn_time(i);
                span = (unk0 - fn_time(i)) + fn_time(i);
            }
        } else {
            into = t - fn_time(i);
            span = fn_time(j) - fn_time(i);
        }
        float f = 0.0f == span ? 1.0f : into / span;
        const Struct_8002A578_Key* keys = unk4.unk0;
        const Struct_8002A578_Key& next = keys[j];
        return fn_lerp(keys[i].unk4, next.unk4, f);
    }

    /* 0x00 */ float unk0;
    /* 0x04 */ Struct_80009A94<Struct_8002A578_Key> unk4;
};

// A recorded change of the buttons: the buttons held, and when
struct Struct_80029550_Record {
    /* 0x00 */ unsigned int unk0;
    /* 0x04 */ float unk4;
};

// A rumble motor: the curve it's playing and how far in it is
struct Struct_80029550_Motor {
    /* 0x00 */ Struct_8002A578* unk0;
    /* 0x04 */ float unk4;
    /* 0x08 */ int unk8;
};

// A controller pad (unk_80029550.cpp): its buttons (and their pressures), sticks, a cursor the
// d-pad moves, two rumble motors, and recording the buttons to pad.xml and playing them back
class Struct_80029550 {
public:
    Struct_80029550();
    ~Struct_80029550();
    // Turns flag 2 on or off (and lets go of the latched buttons)
    void fn_8002967C(bool on);
    // Starts a frame, and updates it (after the hardware has been read)
    void fn_800296B8(float dt);
    void fn_800297E4(float dt);
    // Sets an axis, a flag, and a button (and its pressure)
    void fn_8002992C(int axis, signed char value);
    void fn_80029938(unsigned int flag, bool on);
    void fn_80029968(int button, bool down, unsigned char pressure);
    // Recording (0 a frame, 1 start, 2 stop and save, 3 whether it's on) and loading and playing
    // back (0 a frame, 1 start, 2 whether it's on)
    bool fn_800299A0(int cmd);
    bool fn_80029BEC(const char* name);
    bool fn_80029E10(int cmd);
    // Sets a motor's rumble strength (that doesn't fade)
    void fn_setRumble(unsigned char motor, float strength) {
        unk40[motor] = strength;
        unk48[motor] = 0.0f;
    }
    // Plays a rumble curve on a motor
    bool fn_80029F74(Struct_8002A578* curve, int motor);
    // Latches a button (through the button map, if there is one)
    void fn_80029FB4(unsigned char button, bool on);
    // An axis' value (-127 to 127; the sticks with the cursor added)
    signed char fn_80029FFC(int axis);
    // Resets the cursor's speed, and moves the cursor
    void fn_8002A2B0();
    void fn_8002A2BC(float dt);

    // The cursor and its speed
    /* 0x00 */ float unk0[2];
    /* 0x08 */ float unk8;
    // The button map (0 for none)
    /* 0x0C */ const unsigned char* unkC;
    /* 0x10 */ int unk10;
    // The buttons held last frame and this frame, and the latched ones
    /* 0x14 */ unsigned int unk14;
    /* 0x18 */ unsigned int unk18;
    /* 0x1C */ unsigned int unk1C;
    /* 0x20 */ unsigned char unk20[19];
    /* 0x33 */ signed char unk33[8];
    /* 0x3C */ unsigned int unk3C;
    // The rumble strengths, and how fast they fade
    /* 0x40 */ float unk40[2];
    /* 0x48 */ float unk48[2];
    // Playing back and recording
    /* 0x50 */ bool unk50;
    /* 0x51 */ bool unk51;
    /* 0x54 */ int unk54;
    /* 0x58 */ unsigned int unk58;
    /* 0x5C */ Struct_80009A94<Struct_80029550_Record> unk5C;
    /* 0x70 */ Struct_8009C0AC unk70;
    /* 0x90 */ Struct_80029550_Motor unk90[2];
};

// The bit button has on pad (through pad's map, if it has one)
inline unsigned char fn_mapped(const Struct_80029550* pad, unsigned char button) {
    return pad->unkC != 0 ? pad->unkC[button] : button;
}
// Whether button has just been pressed
inline bool fn_justPressed(const Struct_80029550* pad, int button) {
    unsigned char i = pad->unkC != 0 ? pad->unkC[button] : button;
    return (pad->unk18 & (1 << i)) != 0 && (pad->unk14 & (1 << i)) == 0;
}

#endif
