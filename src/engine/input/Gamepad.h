#ifndef ENGINE_GAMEPAD_H
#define ENGINE_GAMEPAD_H

// The file name is made up (the original's isn't known).
// A controller pad and the curve its rumble follows. The names are made up; unknown things keep
// their address names.

#include "engine/EngineTypes.h"
#include "engine/util/Clock.h"

// A key of a curve
struct CurveKey {
    /* 0x00 */ float m_time;  // time
    /* 0x04 */ float m_value;  // value
};

// A looping curve of values over time, loaded as a resource; used for rumble, among other things
class Curve {
public:
    // The time of the i'th key
    const float& GetTime(int a_key) const { return m_keys[a_key].m_time; }
    // The key before a time, by a binary search (the last if it is before the first or after the last,
    // -1 if it isn't found)
    int FindKey(float a_time) const {
        int low = 0;
        int high = m_keys.m_size - 1;
#if AVOID_UB
        // at the time of an only key, the search below reads a second one
        if (high == 0) {
            return high;
        }
#endif
        if (a_time < GetTime(0)) {
            return high;
        }
        if (a_time > GetTime(high)) {
            return high;
        }
        while (high >= low) {
            int mid = (low + high) >> 1;
            if (GetTime(mid) <= a_time && a_time <= GetTime(mid + 1)) {
                return mid;
            }
            if (a_time < GetTime(mid)) {
                high = mid - 1;
            } else {
                low = mid + 1;
            }
        }
        return -1;
    }
    // 0x8002A578
    // The value at a time (the curve loops)
    float GetValue(float a_time) {
        a_time = fmod(a_time, m_length);
        int i = FindKey(a_time);
        int j = i + 1;
        float elapsed;
        float span;
        if (j == (int)m_keys.m_size) {
            // Between the last key and the first
            j = 0;
            //! @bug: span should end at the first key's time, not at GetTime(i) again: a curve whose
            //! last key is before its length jumps where it loops. Nothing uses this: every curve in the
            //! game has keys at 0 and at its length
            if (a_time <= GetTime(0)) {
                elapsed = a_time + (m_length - GetTime(i));
#if FIX_BUGS
                span = (m_length - GetTime(i)) + GetTime(0);
#else
                span = (m_length - GetTime(i)) + GetTime(i);
#endif
            } else {
                elapsed = a_time - GetTime(i);
#if FIX_BUGS
                span = (m_length - GetTime(i)) + GetTime(0);
#else
                span = (m_length - GetTime(i)) + GetTime(i);
#endif
            }
        } else {
            elapsed = a_time - GetTime(i);
            span = GetTime(j) - GetTime(i);
        }
        float fraction = 0.0f == span ? 1.0f : elapsed / span;
        const CurveKey* keys = m_keys.m_data;
        const CurveKey& next = keys[j];
        return Lerp(keys[i].m_value, next.m_value, fraction);
    }

    /* 0x00 */ float m_length;  // length
    /* 0x04 */ Array<CurveKey> m_keys;
};

// A recorded change of the buttons
struct GamepadRecord {
    /* 0x00 */ unsigned int m_buttons;
    /* 0x04 */ float m_time;
};

// A rumble motor playing a curve
struct GamepadMotor {
    /* 0x00 */ Curve* m_curve;  // NULL when none
    /* 0x04 */ float m_time;              // how far into it
    /* 0x08 */ int unk8;                  // never used
};

// The buttons, as the game numbers them (they're named after the GameCube's: see
// GameCubePadSource::ReadPad). m_buttons and the like hold the bit 1 << GAMEPAD_ of each one down
enum {
    GAMEPAD_A = 0,
    GAMEPAD_X = 1,
    GAMEPAD_B = 3,
    GAMEPAD_Y = 4,
    GAMEPAD_Z = 5,
    GAMEPAD_START = 6,
    GAMEPAD_UP = 9,  // the d-pad
    GAMEPAD_DOWN = 10,
    GAMEPAD_LEFT = 11,
    GAMEPAD_RIGHT = 12,
    GAMEPAD_L = 13,  // clicked, or pulled past 50
    GAMEPAD_R = 14,
    GAMEPAD_L_CLICK = 15,  // clicked; its pressure is how far the trigger is pulled
    GAMEPAD_R_CLICK = 16
};

// Gamepad::m_flags
enum {
    PAD_CONNECTED = 1,
    PAD_ENABLED = 2,
    PAD_RUMBLE_ON = 4,  // set from the options
    PAD_HAS_MOTOR = 8,
    PAD_UNK10 = 0x10,  // set with the connection, never read
    PAD_UNK20 = 0x20,  // set with the connection, never read
    PAD_PLAYBACK = 0x40
};

// A controller pad. Its buttons are numbered GAMEPAD_.
// Its axes: 0 and 1 the main stick, 2 and 3 the C stick, 4-7 the same scaled to full range on the
// diagonals.
class Gamepad {
public:
    // Whether a button (by the game's number for it) has just been pressed
    bool JustPressed(int a_button) const;
    // Whether a button (by the game's number) is down, or has just been let go
    bool IsHeld(int a_button) const;
    bool JustReleased(int a_button) const;
    Gamepad();
    ~Gamepad();
    // Also lets go of the latched buttons
    void SetEnabled(bool a_on);
    // Before and after the hardware is read each frame
    void BeginFrame(float a_dt);
    void EndFrame(float a_dt);
    void SetAxis(int a_axis, signed char a_value);
    void SetFlag(unsigned int a_flag, bool a_on);
    void SetButton(int a_button, bool a_down, unsigned char a_pressure);
    // cmd: 0 record a frame, 1 start, 2 stop and save to pad.xml, 3 whether it's recording
    bool PadRecording(int a_cmd);
    bool SetPadPlayback(const char* a_name);  // loads a recording
    // cmd: 0 play a frame, 1 start, 2 whether it's playing
    bool PadPlayback(int a_cmd);
    // A motor's strength, without fading
    void SetRumble(unsigned char a_motor, float a_strength) {
        m_rumble[a_motor] = a_strength;
        m_rumbleFade[a_motor] = 0.0f;
    }
    // Plays a curve on a motor
    bool PlayRumble(Curve* a_curve, int a_motor);
    // Holds a button for one frame (mapped like the others)
    void LatchButton(unsigned char a_button, bool a_on);
    // An axis' value, -127 to 127 (the main stick with the cursor added)
    signed char GetAxis(int a_axis);
    // Sets the cursor's speed back to 10
    void ResetCursorSpeed();
    void UpdateCursor(float a_dt);

    // A cursor the d-pad moves, -1 to 1
    /* 0x00 */ float m_cursor[2];
    /* 0x08 */ float m_cursorSpeed;  // the cursor's speed; 0 to jump
    // Maps the game's actions to button bits (NULL for no map)
    /* 0x0C */ const unsigned char* m_buttonMap;
    /* 0x10 */ int unk10;                       // set by SetButtonMap (always 0), never read
    /* 0x14 */ unsigned int m_prevButtons;      // last frame's buttons (bits 1 << GAMEPAD_)
    /* 0x18 */ unsigned int m_buttons;      // this frame's buttons (bits 1 << GAMEPAD_)
    /* 0x1C */ unsigned int m_latched;  // held for one frame, then let go
    /* 0x20 */ unsigned char m_pressures[19];
    /* 0x33 */ signed char m_axes[8];  // the axes
    /* 0x3C */ unsigned int m_flags;  // PAD_ flags
    /* 0x40 */ float m_rumble[2];  // the motors' strengths
    /* 0x48 */ float m_rumbleFade[2];  // how fast they fade
    /* 0x50 */ bool m_isPlayingBack;
    /* 0x51 */ bool m_isRecording;
    /* 0x54 */ int m_playbackIndex;  // the next record
    /* 0x58 */ unsigned int m_playbackButtons;
    /* 0x5C */ Array<GamepadRecord> m_records;
    /* 0x70 */ Stopwatch m_recordTimer;
    /* 0x90 */ GamepadMotor m_motors[2];
};

// The button bit an action is on
inline unsigned char MapButton(const Gamepad* a_pad, unsigned char a_button) {
    return a_pad->m_buttonMap != 0 ? a_pad->m_buttonMap[a_button] : a_button;
}

inline bool Gamepad::IsHeld(int a_button) const {
    int bit = m_buttonMap != 0 ? m_buttonMap[a_button] : a_button;
    return (m_buttons & (1 << bit)) != 0;
}

inline bool Gamepad::JustReleased(int a_button) const {
    unsigned char bit = m_buttonMap != 0 ? m_buttonMap[a_button] : a_button;
    return (m_buttons & (1 << bit)) == 0 && (m_prevButtons & (1 << bit)) != 0;
}

// The same test as Gamepad::JustPressed, for button bits already mapped
inline bool IsNewlyPressed(const Gamepad* a_pad, unsigned int a_mask) {
    return (a_pad->m_buttons & a_mask) != 0 && (a_pad->m_prevButtons & a_mask) == 0;
}

inline bool Gamepad::JustPressed(int a_button) const {
    unsigned char bit = m_buttonMap != 0 ? m_buttonMap[a_button] : a_button;
    return (m_buttons & (1 << bit)) != 0 && (m_prevButtons & (1 << bit)) == 0;
}

#endif
