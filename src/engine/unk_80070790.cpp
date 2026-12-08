// The file name is made up (the original's isn't known).
// The pads read through the hardware: reading them, their rumble motors, and scaling their sticks
// and triggers. The names are made up.
// NON-MATCHING: fn_800708B0, fn_vt10 and fn_80070EA8 (91-95%, register choices).
#include "engine/unk_80021BB0.h"
#include "engine/unk_8006D004.h"
#include <dolphin/pad.h>
#include <string.h>

// The frame count
extern unsigned int lbl_804E6784;

// The pads' hardware state, and what's kept for each: whether it's connected, whether it was
// read this frame, whether its motor is on, and when the motor was started and is to stop
PADStatus lbl_804AFD38[8];
struct Struct_804AFD98 {
    bool unk0;
    bool unk1;
    bool unk2;
    unsigned int unk4;
    unsigned int unk8;
};
Struct_804AFD98 lbl_804AFD98[4];

// The rumble strength's limits
#pragma explicit_zero_data on
float lbl_804E5620 = 0.0f;
#pragma explicit_zero_data off
float lbl_804E5624 = 1.0f;

Struct_80070790::~Struct_80070790() {}

void fn_800707EC() {
    unsigned int connected = PADRead(lbl_804AFD38);
    for (int chan = 0; chan < 4; chan++) {
        if (connected & (PAD_CHAN0_BIT >> chan)) {
            lbl_804AFD98[chan].unk1 = true;
        } else {
            lbl_804AFD98[chan].unk1 = false;
        }
    }
    PADClampCircle(lbl_804AFD38);
}

void fn_800708B0() {
    // NON-MATCHING: register moves (1 more instruction than the original)
    Struct_804AFD98* s = lbl_804AFD98;
    for (int chan = 0; chan < 4; chan++, s++) {
        if (s->unk0 && s->unk1 && s->unk2) {
            PADControlMotor(chan, PAD_MOTOR_STOP);
        }
    }
}

void Struct_80070790::fn_vt10(int chan, Struct_80029550* pad) {
    // NON-MATCHING: integer arithmetic, branch layout; register allocation (2 more instructions than the original)
    switch (lbl_804AFD38[chan].err) {
    case PAD_ERR_NO_CONTROLLER:
        pad->fn_80029938(1, false);
        pad->fn_80029938(8, false);
        pad->fn_80029938(0x10, false);
        pad->fn_80029938(0x20, false);
        PADReset(PAD_CHAN0_BIT >> chan);
        lbl_804AFD98[chan].unk0 = false;
        lbl_804AFD98[chan].unk2 = false;
        return;
    // On an error, the last good state is used
    case PAD_ERR_NOT_READY:
    case PAD_ERR_TRANSFER:
        memcpy(&lbl_804AFD38[chan], &lbl_804AFD38[chan + 4], sizeof(PADStatus));
        break;
    default:
        memcpy(&lbl_804AFD38[chan + 4], &lbl_804AFD38[chan], sizeof(PADStatus));
        break;
    }
    PADStatus* status = &lbl_804AFD38[chan];
    lbl_804AFD98[chan].unk0 = true;
    pad->fn_80029938(1, true);
    pad->fn_80029938(8, lbl_804AFD98[chan].unk1);
    pad->fn_80029938(0x10, true);
    pad->fn_80029938(0x20, true);
    pad->fn_8002992C(0, (signed char)(status->stickX * 127 / 56));
    pad->fn_8002992C(1, (signed char)(status->stickY * 127 / -56));
    pad->fn_8002992C(2, (signed char)(status->substickX * 127 / 44));
    pad->fn_8002992C(3, (signed char)(status->substickY * 127 / -44));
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
        float s = pad->unk40[0];
        if (s < pad->unk40[1]) {
            s = pad->unk40[1];
        }
        s = fn_clamp(s, lbl_804E5620, lbl_804E5624);
        if (s >= 0.01f && lbl_804E6784 - lbl_804AFD98[chan].unk4 > 100) {
            PADControlMotor(chan, PAD_MOTOR_RUMBLE);
            unsigned int now = lbl_804E6784;
            lbl_804AFD98[chan].unk2 = true;
            lbl_804AFD98[chan].unk4 = now;
            lbl_804AFD98[chan].unk8 = now + (unsigned int)(100.0f * s);
        } else if (lbl_804AFD98[chan].unk2 && lbl_804AFD98[chan].unk8 <= lbl_804E6784) {
            PADControlMotor(chan, PAD_MOTOR_STOP_HARD);
            lbl_804AFD98[chan].unk2 = false;
        }
    }
}

// How far a stick is pushed, measured round an octagon (a cheap circle), less a dead edge
static inline float fn_octLength(float x, float y) {
    if (x > y) {
        return (0.5f * y + x) * 0.9f;
    }
    return (0.5f * x + y) * 0.9f;
}

// A stick's value (unk_80029550.h has them unsigned)
static inline signed char fn_stick(const Struct_80029550* pad, int i) {
    return pad->unk33[i];
}

// 1 or -1
static inline int fn_sign(int v) {
    return v / labs(v);
}

// A stick (unk33[i] and the next) scaled so it reaches its full range on the diagonals too
static inline void fn_scaleStick(Struct_80029550* pad, int axis, int i) {
    if (fn_stick(pad, i) != 0 && fn_stick(pad, i + 1) != 0) {
        float x = labs(fn_stick(pad, i)) / 127.0f;
        float y = labs(fn_stick(pad, i + 1)) / 127.0f;
        float slope = y / x;
        float len = fn_octLength(x, y);
        float ex = 1.0f;
        float ey = ex;
        if (slope < 1.0) {
            ey = slope;
        }
        if (!(slope < 1.0)) {
            ex = 1.0f / slope;
        }
        float scale = fn_octLength(ex, ey) / len;
        x *= scale;
        y *= scale;
        pad->fn_8002992C(axis, (signed char)(fn_sign(fn_stick(pad, i)) * (int)(127.0f * x)));
        pad->fn_8002992C(axis + 1, (signed char)(fn_sign(fn_stick(pad, i + 1)) * (int)(127.0f * y)));
    } else {
        pad->fn_8002992C(axis, fn_stick(pad, i));
        pad->fn_8002992C(axis + 1, fn_stick(pad, i + 1));
    }
}

void fn_80070EA8(int chan, Struct_80029550* pad) {
    // NON-MATCHING: register moves; register allocation (integer and float), stack layout (2 more instructions than the original)
    fn_scaleStick(pad, 4, 0);
    fn_scaleStick(pad, 6, 2);
}

int Struct_80070790::fn_vt14() {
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

Struct_8006FBB8* fn_80071250() {
    return new Struct_80070790;
}

int Struct_80070790::fn_vt0C() {
    return unk4;
}
