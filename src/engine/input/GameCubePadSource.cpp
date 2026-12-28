// The file name is made up (the original's isn't known).
// The GameCube's pads: reading them, running their rumble motors, and scaling their sticks and
// triggers. The names are made up; unknown things keep their address names.
#include "engine/objects/GameObject.h"
#include "engine/input/PadInput.h"
#include "engine/macros.h"
#include <dolphin/pad.h>
#include <string.h>

// The time in ms
extern unsigned int g_timeMs;

// The pads as read, and each one's last good read
PADStatus g_padStatus[2][4];
struct PadState {
    /* 0x00 */ bool m_isConnected;
    /* 0x01 */ bool m_hasMotor;
    /* 0x02 */ bool m_isRumbling;
    /* 0x04 */ unsigned int m_rumbleStart;  // in ms
    /* 0x08 */ unsigned int m_rumbleEnd;
};
PadState g_padStates[4];

#pragma explicit_zero_data on
float g_minRumble = 0.0f;
#pragma explicit_zero_data off
float g_maxRumble = 1.0f;

// 0x80070790
GameCubePadSource::~GameCubePadSource() {}

// 0x800707EC
void ReadPads() {
    unsigned int motors = PADRead(g_padStatus[0]);  // the pads with a rumble motor
    for (int chan = 0; chan < ARRAY_SIZE(g_padStates); chan++) {
        if (motors & (PAD_CHAN0_BIT >> chan)) {
            g_padStates[chan].m_hasMotor = true;
        } else {
            g_padStates[chan].m_hasMotor = false;
        }
    }
    PADClampCircle(g_padStatus[0]);
}

// 0x800708B0
void StopPadMotors() {
    for (int chan = 0; chan < ARRAY_SIZE(g_padStates); chan++) {
        if (g_padStates[chan].m_isConnected && g_padStates[chan].m_hasMotor && g_padStates[chan].m_isRumbling) {
            PADControlMotor(chan, PAD_MOTOR_STOP);
        }
    }
}

static inline float StrongerRumble(const float a_strengths[2]) {
    float first = a_strengths[0];
    float second = a_strengths[1];
    return first > second ? first : second;
}

// 0x80070928
void GameCubePadSource::ReadPad(int a_chan, Gamepad* a_pad) {
    switch (g_padStatus[0][a_chan].err) {
    case PAD_ERR_NO_CONTROLLER: {
        a_pad->SetFlag(PAD_CONNECTED, false);
        a_pad->SetFlag(PAD_HAS_MOTOR, false);
        a_pad->SetFlag(PAD_UNK10, false);
        a_pad->SetFlag(PAD_UNK20, false);
        u32 mask = PAD_CHAN0_BIT;
        mask >>= a_chan;
        PADReset(mask);
        g_padStates[a_chan].m_isConnected = false;
        g_padStates[a_chan].m_isRumbling = false;
        return;
    }
    // On an error, the last good read is used
    case PAD_ERR_NOT_READY:
    case PAD_ERR_TRANSFER:
        memcpy(&g_padStatus[0][a_chan], &g_padStatus[1][a_chan], sizeof(PADStatus));
        break;
    case PAD_ERR_NONE:
    default:
        memcpy(&g_padStatus[1][a_chan], &g_padStatus[0][a_chan], sizeof(PADStatus));
        break;
    }
    g_padStates[a_chan].m_isConnected = true;
    a_pad->SetFlag(PAD_CONNECTED, true);
    PADStatus* status = &g_padStatus[0][a_chan];
    a_pad->SetFlag(PAD_HAS_MOTOR, g_padStates[a_chan].m_hasMotor);
    a_pad->SetFlag(PAD_UNK10, true);
    a_pad->SetFlag(PAD_UNK20, true);
    int value;
    value = status->stickX * 127;
    value /= 56;
    a_pad->SetAxis(0, value);
    value = status->stickY * 127;
    value /= -56;
    a_pad->SetAxis(1, value);
    value = status->substickX * 127;
    value /= 44;
    a_pad->SetAxis(2, value);
    value = status->substickY * 127;
    value /= -44;
    a_pad->SetAxis(3, value);
    if (status->button & PAD_BUTTON_LEFT) {
        a_pad->SetButton(GAMEPAD_LEFT, true, 0xFF);
    }
    if (status->button & PAD_BUTTON_RIGHT) {
        a_pad->SetButton(GAMEPAD_RIGHT, true, 0xFF);
    }
    if (status->button & PAD_BUTTON_DOWN) {
        a_pad->SetButton(GAMEPAD_DOWN, true, 0xFF);
    }
    if (status->button & PAD_BUTTON_UP) {
        a_pad->SetButton(GAMEPAD_UP, true, 0xFF);
    }
    if ((status->button & PAD_TRIGGER_L) || status->triggerLeft > 50) {
        a_pad->SetButton(GAMEPAD_L, true, 0xFF);
    }
    if ((status->button & PAD_TRIGGER_R) || status->triggerRight > 50) {
        a_pad->SetButton(GAMEPAD_R, true, 0xFF);
    }
    if (status->button & PAD_TRIGGER_L) {
        a_pad->SetButton(GAMEPAD_L_CLICK, true, 0xFF);
    } else {
        a_pad->SetButton(GAMEPAD_L_CLICK, false, status->triggerLeft);
    }
    if (status->button & PAD_TRIGGER_R) {
        a_pad->SetButton(GAMEPAD_R_CLICK, true, 0xFF);
    } else {
        a_pad->SetButton(GAMEPAD_R_CLICK, false, status->triggerRight);
    }
    if (status->button & PAD_TRIGGER_Z) {
        a_pad->SetButton(GAMEPAD_Z, true, 0xFF);
    }
    if (status->button & PAD_BUTTON_A) {
        a_pad->SetButton(GAMEPAD_A, true, 0xFF);
    }
    if (status->button & PAD_BUTTON_B) {
        a_pad->SetButton(GAMEPAD_B, true, 0xFF);
    }
    if (status->button & PAD_BUTTON_X) {
        a_pad->SetButton(GAMEPAD_X, true, 0xFF);
    }
    if (status->button & PAD_BUTTON_Y) {
        a_pad->SetButton(GAMEPAD_Y, true, 0xFF);
    }
    if (status->button & PAD_BUTTON_START) {
        a_pad->SetButton(GAMEPAD_START, true, 0xFF);
    }
    ScaleSticks(a_chan, a_pad);
    // The motor runs in pulses of the stronger strength: every 100 ms it's on for strength * 100 ms
    if ((a_pad->m_flags & PAD_HAS_MOTOR) == PAD_HAS_MOTOR && (a_pad->m_flags & PAD_RUMBLE_ON) == PAD_RUMBLE_ON) {
        float strength = StrongerRumble(a_pad->m_rumble);
        strength = Clamp(strength, g_minRumble, g_maxRumble);
        if (strength >= 0.01f && g_timeMs - g_padStates[a_chan].m_rumbleStart > 100) {
            PADControlMotor(a_chan, PAD_MOTOR_RUMBLE);
            unsigned int now = g_timeMs;
            g_padStates[a_chan].m_isRumbling = true;
            g_padStates[a_chan].m_rumbleStart = now;
            g_padStates[a_chan].m_rumbleEnd = now + (unsigned int)(100.0f * strength);
        } else if (g_padStates[a_chan].m_isRumbling && g_timeMs >= g_padStates[a_chan].m_rumbleEnd) {
            PADControlMotor(a_chan, PAD_MOTOR_STOP_HARD);
            g_padStates[a_chan].m_isRumbling = false;
        }
    }
}

// How far a stick is pushed, measured round an octagon (a cheap circle), times 0.9
static inline void OctagonalLength(float a_x, float a_y, float& a_length) {
    if (a_x > a_y) {
        a_length = 0.5f * a_y + a_x;
        a_length *= 0.9f;
    } else {
        a_length = 0.5f * a_x + a_y;
        a_length *= 0.9f;
    }
}

// Scales the stick on the axes from raw on so it reaches full range on the diagonals too, and
// stores it on the axes from out on
#define SCALE_STICK(out, raw)                                         \
    {                                                                 \
        if (a_pad->m_axes[raw] != 0 && a_pad->m_axes[raw + 1] != 0) { \
            float stickX = labs(a_pad->m_axes[raw]) / 127.0f;         \
            float stickY = labs(a_pad->m_axes[raw + 1]) / 127.0f;     \
            float slope = stickY / stickX;                            \
            float length;                                             \
            OctagonalLength(stickX, stickY, length);                  \
            float edgeX = 1.0f;                                       \
            float edgeY = edgeX;                                      \
            if (slope < 1.0) {                                        \
                edgeY = slope;                                        \
            }                                                         \
            if (!(slope < 1.0)) {                                     \
                edgeX = 1.0f / slope;                                 \
            }                                                         \
            float scale;                                              \
            OctagonalLength(edgeX, edgeY, scale);                     \
            scale /= length;                                          \
            stickX *= scale;                                          \
            stickY *= scale;                                          \
            int signX = a_pad->m_axes[raw];                           \
            signX /= labs(signX);                                     \
            signX *= (int)(127.0f * stickX);                          \
            a_pad->SetAxis(out, (signed char)signX);                  \
            int signY = a_pad->m_axes[raw + 1];                       \
            signY /= labs(signY);                                     \
            signY *= (int)(127.0f * stickY);                          \
            a_pad->SetAxis(out + 1, (signed char)signY);              \
        } else {                                                      \
            a_pad->SetAxis(out, a_pad->m_axes[raw]);                  \
            a_pad->SetAxis(out + 1, a_pad->m_axes[raw + 1]);          \
        }                                                             \
    }

// 0x80070EA8
void ScaleSticks(int a_chan, Gamepad* a_pad) {
    SCALE_STICK(4, 0);
    SCALE_STICK(6, 2);
}

// 0x80071248
int GameCubePadSource::GetStatus(int) {
    return 0;
}

inline GameCubePadSource::GameCubePadSource() {
    m_padCount = 4;
    for (int chan = 0; chan < ARRAY_SIZE(g_padStates); chan++) {
        g_padStates[chan].m_isConnected = false;
        g_padStates[chan].m_hasMotor = false;
        g_padStates[chan].m_isRumbling = true;
        g_padStates[chan].m_rumbleStart = 0;
        g_padStates[chan].m_rumbleEnd = 0;
    }
    PADInit();
}

// 0x80071250
PadSource* CreatePadSource() {
    return new GameCubePadSource;
}

// 0x80071308
int GameCubePadSource::GetPadCount() {
    return m_padCount;
}
