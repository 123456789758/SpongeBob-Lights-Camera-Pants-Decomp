// The file name is made up (the original's isn't known).
// A controller pad: its buttons and sticks, a cursor the d-pad moves, two rumble motors that play
// curves, and recording the buttons to pad.xml and playing them back. SetPadPlayback and
// PadPlayback are named after the script functions; all names are made up.
#include "engine/input/Gamepad.h"
#include "engine/util/SharedString.h"
#include "engine/files/Streams.h"
#include "engine/files/DiscFile.h"
#include "engine/files/XmlDocument.h"
#include "engine/macros.h"
#include <stdio.h>

// The range of motor numbers, and of the axes the cursor is added to
#pragma explicit_zero_data on
static int s_minMotor = 0;
#pragma explicit_zero_data off
static int s_maxMotor = 1;
static float s_minScaledX = -1.0f;
static float s_maxScaledX = 1.0f;
static float s_minScaledY = -1.0f;
static float s_maxScaledY = 1.0f;

// The cursor's 2D vector
struct CursorVector {
    CursorVector() { x = y = 0.0f; }
    CursorVector(float a_x, float a_y) : x(a_x), y(a_y) {}
    ~CursorVector() {}
    void Set(float a_x, float a_y) {
        x = a_x;
        y = a_y;
    }
#if AVOID_UB
    // x and y aren't an array
    const float& operator[](int a_axis) const { return a_axis == 0 ? x : y; }
#else
    const float& operator[](int a_axis) const { return (&x)[a_axis]; }
#endif
    /* 0x00 */ float x;
    /* 0x04 */ float y;
};

// 0x80029550
Gamepad::Gamepad() {
    m_flags = PAD_RUMBLE_ON | PAD_HAS_MOTOR | PAD_UNK10 | PAD_UNK20;
    m_buttons = 0;
    m_prevButtons = 0;
    memset(m_pressures, 0, sizeof(m_pressures));
    memset(m_axes, 0, sizeof(m_axes));
    m_buttonMap = 0;
    unk10 = 0;
    for (int i = 0; i < ARRAY_SIZE(m_rumble); i++) {
        m_rumble[i] = 0.0f;
        m_rumbleFade[i] = 0.0f;
    }
    m_isPlayingBack = false;
    m_isRecording = false;
    for (int i = 0; i < ARRAY_SIZE(m_motors); i++) {
        m_motors[i].m_curve = 0;
        m_motors[i].m_time = 0.0f;
    }
    m_cursor[0] = m_cursor[1] = 0.0f;
    m_cursorSpeed = 10.0f;
    m_latched = 0;
}

// 0x80029618
Gamepad::~Gamepad() {}

// 0x8002967C
void Gamepad::SetEnabled(bool a_on) {
    SetFlag(PAD_ENABLED, a_on);
    m_latched = 0;
}

// 0x800296B8
void Gamepad::BeginFrame(float a_dt) {
    m_prevButtons = m_buttons;
    UpdateCursor(a_dt);
    m_buttons = 0;
    for (int i = 0; i < ARRAY_SIZE(m_pressures); i++) {
        m_pressures[i] = 0;
    }
    for (int i = 0; i < ARRAY_SIZE(m_axes); i++) {
        m_axes[i] = 0;
    }
    for (int i = 0; i < ARRAY_SIZE(m_rumble); i++) {
        m_rumble[i] -= m_rumbleFade[i] * a_dt;
        if (m_rumble[i] < 0.0f) {
            m_rumble[i] = 0.0f;
            m_rumbleFade[i] = 0.0f;
        }
    }
}

// 0x800297E4
void Gamepad::EndFrame(float a_dt) {
    if (m_isPlayingBack) {
        PadPlayback(0);
    } else if (m_isRecording) {
        PadRecording(0);
    }
    for (unsigned int i = 0; i < ARRAY_SIZEU(m_motors); i++) {
        GamepadMotor& motor = m_motors[i];
        if (motor.m_curve != 0) {
            float strength = 0.0f;
            motor.m_time += a_dt;
            if (motor.m_time > motor.m_curve->m_length) {
                motor.m_curve = 0;
            } else {
                strength = motor.m_curve->GetValue(motor.m_time);
            }
            SetRumble(i, strength);
        }
    }
    // A latched button stays held for one frame, then is let go
    if (m_latched != 0) {
        for (int i = 0; i < ARRAY_SIZE(m_pressures); i++) {
            unsigned int bit = 1 << i;
            if (m_latched & bit) {
                if (m_buttons & bit) {
                    m_buttons ^= bit;
                    m_prevButtons &= ~bit;
                } else {
                    m_latched &= ~bit;
                }
            }
        }
    }
}

// 0x8002992C
void Gamepad::SetAxis(int a_axis, signed char a_value) {
    m_axes[a_axis] = a_value;
}

// 0x80029938
void Gamepad::SetFlag(unsigned int a_flag, bool a_on) {
    if (a_on) {
        m_flags |= a_flag;
        return;
    }
    unsigned int mask = 0xFFFFFFFF;
    mask ^= a_flag;
    m_flags &= mask;
}

// 0x80029968
void Gamepad::SetButton(int a_button, bool a_down, unsigned char a_pressure) {
    unsigned int bit = 1 << a_button;
    if (!a_down) {
        m_buttons &= ~bit;
    } else {
        m_buttons |= bit;
    }
    m_pressures[a_button] = a_pressure;
}

static inline XmlElement* DocumentRoot(const XmlDocument& a_doc) {
    return a_doc.m_root;
}

// 0x800299A0
bool Gamepad::PadRecording(int a_cmd) {
    if (a_cmd == 0) {
        // Only changes are recorded
        if (m_buttons ^ m_prevButtons) {
            GamepadRecord& record = m_records.AddNew();
            record.m_time = m_recordTimer.Elapsed();
            record.m_buttons = m_buttons;
        }
        return true;
    } else if (a_cmd == 1) {
        m_isRecording = true;
        m_records.Clear();
        m_recordTimer.Restart();
        return true;
    } else if (a_cmd == 2) {
        if (m_isRecording) {
            XmlDocument doc;
            XmlElement* root = DocumentRoot(doc);
            root->SetName("Pad");
            for (unsigned int i = 0; i < m_records.m_size; i++) {
                XmlElement* element = root->AddChild();
                element->SetName("Buttons");
                char buf[128];
                sprintf(buf, "%f", m_records.m_data[i].m_time);
                element->m_attributes.Set("Time", buf);
                sprintf(buf, "%08x", m_records.m_data[i].m_buttons);
                element->m_attributes.Set("Flags", buf);
            }
            FileStream file;
            if (file.Open("pad.xml", FILE_OPEN_WRITE | FILE_OPEN_UNK4 | FILE_OPEN_UNK8)) {
                doc.Save(&file);
            }
            m_records.Clear();
            m_isRecording = false;
            return true;
        }
    } else if (a_cmd == 3) {
        return m_isRecording;
    }
    return false;
}

// 0x80029BEC
bool Gamepad::SetPadPlayback(const char* a_name) {
    if (m_isPlayingBack) {
        return false;
    }
    ArchiveFile file;
    if (file.Open(a_name, ARCHIVE_OPEN_READ)) {
        XmlDocument doc;
        if (doc.Load(&file)) {
            m_records.Resize(0);
            XmlElement* root = doc.m_root;
            if (strcmp(root->m_name.m_chars, "Pad") == 0) {
                for (XmlElement* element = root->FirstChild(); element != 0; element = element->NextSibling()) {
                    if (strcmp(element->m_name.m_chars, "Buttons") == 0) {
                        String time(element->m_attributes.Get("Time"));
                        String flags(element->m_attributes.Get("Flags"));
                        GamepadRecord& record = m_records.AddNew();
                        sscanf(time.m_chars, "%f", &record.m_time);
                        sscanf(flags.m_chars, "%x", &record.m_buttons);
                    }
                }
                return true;
            }
        }
    }
    return false;
}

// 0x80029E10
bool Gamepad::PadPlayback(int a_cmd) {
    if (a_cmd == 0) {
        m_prevButtons = 0;
        m_buttons = 0;
        memset(m_axes, 0, sizeof(m_axes));
        if (m_playbackIndex < (int)m_records.m_size) {
            m_prevButtons = m_buttons = m_playbackButtons;
            long long now = GetTicks();
            GamepadRecord& record = m_records.m_data[m_playbackIndex];
            if (record.m_time < m_recordTimer.m_secondsPerTick * (now - m_recordTimer.m_startTime)) {
                m_playbackButtons = m_buttons = record.m_buttons;
                m_playbackIndex++;
            }
        } else {
            m_records.Clear();
            m_isPlayingBack = false;
            m_flags &= ~PAD_PLAYBACK;
        }
    } else if (a_cmd == 1) {
        m_isPlayingBack = true;
        m_playbackIndex = 0;
        m_playbackButtons = 0;
        m_recordTimer.Restart();
        m_prevButtons = m_buttons = 0;
        m_flags |= PAD_PLAYBACK;
        return true;
    } else if (a_cmd == 2) {
        return m_isPlayingBack;
    }
    return false;
}

// 0x80029F74
bool Gamepad::PlayRumble(Curve* a_curve, int a_motor) {
    a_motor = Clamp(a_motor, s_minMotor, s_maxMotor);
    m_motors[a_motor].m_curve = a_curve;
    m_motors[a_motor].m_time = 0.0f;
    return true;
}

// 0x80029FB4
void Gamepad::LatchButton(unsigned char a_button, bool a_on) {
    int index;
    if (m_buttonMap != 0) {
        index = m_buttonMap[a_button];
    } else {
        index = a_button;
    }
    unsigned int bit = 1 << index;
    m_latched &= ~bit;
    if (a_on) {
        m_latched |= bit;
    }
}

// 0x80029FFC
signed char Gamepad::GetAxis(int a_axis) {
    switch (a_axis) {
    case 0:
    case 1: {
        // The main stick (with the cursor added), no longer than 1
        float stickX = m_axes[0] / 127.0f;
        float stickY = m_axes[1] / 127.0f;
        stickX += m_cursor[0];
        stickY += m_cursor[1];
        float len = sqrtf(stickX * stickX + stickY * stickY);
        if (len > 1.0f) {
            float inv = 1.0f / len;
            stickX *= inv;
            stickY *= inv;
        }
        if (a_axis == 0) {
            return 127.0f * stickX;
        }
        return 127.0f * stickY;
    }
    case 4: {
        float value = m_axes[a_axis] / 127.0f;
        value += m_cursor[0];
        value = Clamp(value, s_minScaledX, s_maxScaledX);
        return 127.0f * value;
    }
    case 5: {
        float value = m_axes[a_axis] / 127.0f;
        value += m_cursor[1];
        value = Clamp(value, s_minScaledY, s_maxScaledY);
        return 127.0f * value;
    }
    default:
        return m_axes[a_axis];
    }
}

// 0x8002A2B0
void Gamepad::ResetCursorSpeed() {
    m_cursorSpeed = 10.0f;
}

// 0x8002A2BC
void Gamepad::UpdateCursor(float a_dt) {
    // Where the d-pad points
    CursorVector target;
    if (m_buttons & (1 << GAMEPAD_LEFT)) {
        target.x -= 1.0f;
    }
    if (m_buttons & (1 << GAMEPAD_RIGHT)) {
        target.x += 1.0f;
    }
    if (m_buttons & (1 << GAMEPAD_DOWN)) {
        target.y += 1.0f;
    }
    if (m_buttons & (1 << GAMEPAD_UP)) {
        target.y -= 1.0f;
    }
    if (m_cursorSpeed < 0.000001f) {
        m_cursor[0] = target.x;
        m_cursor[1] = target.y;
        return;
    }
    // Moves towards it on each axis, without passing it
    CursorVector direction;
    direction.Set(target.x - m_cursor[0], target.y - m_cursor[1]);
    if (fabsf(direction.x) > 0.000001f) {
        direction.x /= fabsf(direction.x);
    }
    if (fabsf(direction.y) > 0.000001f) {
        direction.y /= fabsf(direction.y);
    }
    float speed = m_cursorSpeed;
    CursorVector velocity(direction.x * speed, direction.y * speed);
    float moveX = velocity.x * a_dt;
    float moveY = velocity.y * a_dt;
    m_cursor[0] += moveX;
    m_cursor[1] += moveY;
    for (int i = 0; i < ARRAY_SIZE(m_cursor); i++) {
        float& value = m_cursor[i];
        float way = direction[i];
        if (way < 0.0f) {
            value = target[i] > value ? target[i] : value;
        } else if (way > 0.0f) {
            value = target[i] < value ? target[i] : value;
        }
    }
}
