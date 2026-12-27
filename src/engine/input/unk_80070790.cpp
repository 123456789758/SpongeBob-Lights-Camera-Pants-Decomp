// The file name is made up (the original's isn't known).
// The pads read through the hardware: reading them, their rumble motors, and scaling their sticks
// and triggers. The names are made up.
#include "engine/objects/unk_80021BB0.h"
#include "engine/scripts/unk_8006D004.h"
#include <dolphin/pad.h>
#include <string.h>

// The frame count
extern unsigned int lbl_804E6784;

// The pads' hardware state (as read, and the last good one), and what's kept for each pad: whether
// it's in use, whether it was connected, whether its motor is on, and when the motor was started
// and is to stop
PADStatus lbl_804AFD38[2][4];
struct Struct_804AFD98 {
    /* 0x00 */ bool unk0;
    /* 0x01 */ bool unk1;
    /* 0x02 */ bool unk2;
    /* 0x04 */ unsigned int unk4;
    /* 0x08 */ unsigned int unk8;
};
Struct_804AFD98 lbl_804AFD98[4];

// The rumble strength's limits
#pragma explicit_zero_data on
float lbl_804E5620 = 0.0f;
#pragma explicit_zero_data off
float lbl_804E5624 = 1.0f;

// 0x80070790
Struct_80070790::~Struct_80070790() {}

// 0x800707EC
void fn_800707EC() {
    unsigned int connected = PADRead(lbl_804AFD38[0]);
    for (int chan = 0; chan < 4; chan++) {
        if (connected & (PAD_CHAN0_BIT >> chan)) {
            lbl_804AFD98[chan].unk1 = true;
        } else {
            lbl_804AFD98[chan].unk1 = false;
        }
    }
    PADClampCircle(lbl_804AFD38[0]);
}

// 0x800708B0
void fn_800708B0() {
    for (int chan = 0; chan < 4; chan++) {
        if (lbl_804AFD98[chan].unk0 && lbl_804AFD98[chan].unk1 && lbl_804AFD98[chan].unk2) {
            PADControlMotor(chan, PAD_MOTOR_STOP);
        }
    }
}

// The stronger of the two motors' strengths
static inline float fn_max(const float v[2]) {
    float a = v[0];
    float b = v[1];
    return a > b ? a : b;
}

// 0x80070928
void Struct_80070790::fn_vt10(int chan, Struct_80029550* pad) {
    switch (lbl_804AFD38[0][chan].err) {
    case PAD_ERR_NO_CONTROLLER: {
        pad->fn_80029938(1, false);
        pad->fn_80029938(8, false);
        pad->fn_80029938(0x10, false);
        pad->fn_80029938(0x20, false);
        u32 mask = PAD_CHAN0_BIT;
        mask >>= chan;
        PADReset(mask);
        lbl_804AFD98[chan].unk0 = false;
        lbl_804AFD98[chan].unk2 = false;
        return;
    }
    // On an error, the last good state is used
    case PAD_ERR_NOT_READY:
    case PAD_ERR_TRANSFER:
        memcpy(&lbl_804AFD38[0][chan], &lbl_804AFD38[1][chan], sizeof(PADStatus));
        break;
    case PAD_ERR_NONE:
    default:
        memcpy(&lbl_804AFD38[1][chan], &lbl_804AFD38[0][chan], sizeof(PADStatus));
        break;
    }
    lbl_804AFD98[chan].unk0 = true;
    pad->fn_80029938(1, true);
    PADStatus* status = &lbl_804AFD38[0][chan];
    pad->fn_80029938(8, lbl_804AFD98[chan].unk1);
    pad->fn_80029938(0x10, true);
    pad->fn_80029938(0x20, true);
    int value;
    value = status->stickX * 127;
    value /= 56;
    pad->fn_8002992C(0, value);
    value = status->stickY * 127;
    value /= -56;
    pad->fn_8002992C(1, value);
    value = status->substickX * 127;
    value /= 44;
    pad->fn_8002992C(2, value);
    value = status->substickY * 127;
    value /= -44;
    pad->fn_8002992C(3, value);
    if (status->button & PAD_BUTTON_LEFT) {
        pad->fn_80029968(11, true, 0xFF);
    }
    if (status->button & PAD_BUTTON_RIGHT) {
        pad->fn_80029968(12, true, 0xFF);
    }
    if (status->button & PAD_BUTTON_DOWN) {
        pad->fn_80029968(10, true, 0xFF);
    }
    if (status->button & PAD_BUTTON_UP) {
        pad->fn_80029968(9, true, 0xFF);
    }
    if ((status->button & PAD_TRIGGER_L) || status->triggerLeft > 50) {
        pad->fn_80029968(13, true, 0xFF);
    }
    if ((status->button & PAD_TRIGGER_R) || status->triggerRight > 50) {
        pad->fn_80029968(14, true, 0xFF);
    }
    if (status->button & PAD_TRIGGER_L) {
        pad->fn_80029968(15, true, 0xFF);
    } else {
        pad->fn_80029968(15, false, status->triggerLeft);
    }
    if (status->button & PAD_TRIGGER_R) {
        pad->fn_80029968(16, true, 0xFF);
    } else {
        pad->fn_80029968(16, false, status->triggerRight);
    }
    if (status->button & PAD_TRIGGER_Z) {
        pad->fn_80029968(5, true, 0xFF);
    }
    if (status->button & PAD_BUTTON_A) {
        pad->fn_80029968(0, true, 0xFF);
    }
    if (status->button & PAD_BUTTON_B) {
        pad->fn_80029968(3, true, 0xFF);
    }
    if (status->button & PAD_BUTTON_X) {
        pad->fn_80029968(1, true, 0xFF);
    }
    if (status->button & PAD_BUTTON_Y) {
        pad->fn_80029968(4, true, 0xFF);
    }
    if (status->button & PAD_BUTTON_START) {
        pad->fn_80029968(6, true, 0xFF);
    }
    fn_80070EA8(chan, pad);
    // The rumble: the stronger motor, kept on for a while
    if ((pad->unk3C & 8) == 8 && (pad->unk3C & 4) == 4) {
        float s = fn_max(pad->unk40);
        s = fn_clamp(s, lbl_804E5620, lbl_804E5624);
        if (s >= 0.01f && lbl_804E6784 - lbl_804AFD98[chan].unk4 > 100) {
            PADControlMotor(chan, PAD_MOTOR_RUMBLE);
            unsigned int now = lbl_804E6784;
            lbl_804AFD98[chan].unk2 = true;
            lbl_804AFD98[chan].unk4 = now;
            lbl_804AFD98[chan].unk8 = now + (unsigned int)(100.0f * s);
        } else if (lbl_804AFD98[chan].unk2 && lbl_804E6784 >= lbl_804AFD98[chan].unk8) {
            PADControlMotor(chan, PAD_MOTOR_STOP_HARD);
            lbl_804AFD98[chan].unk2 = false;
        }
    }
}

// How far a stick is pushed, measured round an octagon (a cheap circle), less a dead edge
static inline void fn_octLength(float x, float y, float& len) {
    if (x > y) {
        len = 0.5f * y + x;
        len *= 0.9f;
    } else {
        len = 0.5f * x + y;
        len *= 0.9f;
    }
}

// A stick (unk33[i] and the next) scaled so it reaches its full range on the diagonals too, and
// stored as the axes from axis on
#define SCALE_STICK(axis, i)                            \
    {                                                   \
        if (pad->unk33[i] != 0 && pad->unk33[i + 1] != 0) {\
            float x = labs(pad->unk33[i]) / 127.0f;     \
            float y = labs(pad->unk33[i + 1]) / 127.0f; \
            float slope = y / x;                        \
            float len;                                  \
            fn_octLength(x, y, len);                    \
            float ex = 1.0f;                            \
            float ey = ex;                              \
            if (slope < 1.0) {                          \
                ey = slope;                             \
            }                                           \
            if (!(slope < 1.0)) {                       \
                ex = 1.0f / slope;                      \
            }                                           \
            float scale;                                \
            fn_octLength(ex, ey, scale);                \
            scale /= len;                               \
            x *= scale;                                 \
            y *= scale;                                 \
            int sx = pad->unk33[i];                     \
            sx /= labs(sx);                             \
            sx *= (int)(127.0f * x);                    \
            pad->fn_8002992C(axis, (signed char)sx);    \
            int sy = pad->unk33[i + 1];                 \
            sy /= labs(sy);                             \
            sy *= (int)(127.0f * y);                    \
            pad->fn_8002992C(axis + 1, (signed char)sy);\
        } else {                                        \
            pad->fn_8002992C(axis, pad->unk33[i]);      \
            pad->fn_8002992C(axis + 1, pad->unk33[i + 1]);\
        }                                               \
    }

// 0x80070EA8
void fn_80070EA8(int chan, Struct_80029550* pad) {
    SCALE_STICK(4, 0);
    SCALE_STICK(6, 2);
}

// 0x80071248
int Struct_80070790::fn_vt14(int) {
    return 0;
}

inline Struct_80070790::Struct_80070790() {
    unk4 = 4;
    for (int chan = 0; chan < 4; chan++) {
        lbl_804AFD98[chan].unk0 = false;
        lbl_804AFD98[chan].unk1 = false;
        lbl_804AFD98[chan].unk2 = true;
        lbl_804AFD98[chan].unk4 = 0;
        lbl_804AFD98[chan].unk8 = 0;
    }
    PADInit();
}

// 0x80071250
Struct_8006FBB8* fn_80071250() {
    return new Struct_80070790;
}

// 0x80071308
int Struct_80070790::fn_vt0C() {
    return unk4;
}
