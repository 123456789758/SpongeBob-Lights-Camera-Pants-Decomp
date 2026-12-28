// The file name is made up (the original's isn't known).
// The four controller pads: read each frame from a source (the hardware's), and given out only to
// a matching input mask. The names are made up; unknown things keep their address names.
#include "engine/objects/GameObject.h"
#include "engine/input/PadInput.h"
#include "engine/macros.h"

// 0x8006F8C0
PadInput::~PadInput() {
    delete m_source;
}

// 0x8006F964
Gamepad* PadInput::GetPad(int a_chan, unsigned int a_mask) {
    if ((a_mask & m_masks[m_maskCount - 1]) == 0) {
        return 0;
    }
    if (a_chan >= 0 && a_chan < ARRAY_SIZE(m_pads)) {
        unsigned int flags = m_pads[a_chan].m_flags;
        if ((flags & PAD_ENABLED) == PAD_ENABLED &&
            ((flags & PAD_CONNECTED) == PAD_CONNECTED || (flags & PAD_PLAYBACK) == PAD_PLAYBACK)) {
            return &m_pads[a_chan];
        }
    }
    return 0;
}

// 0x8006F9DC
void PadInput::SetEnabled(int a_chan, bool a_on) {
    m_pads[a_chan].SetEnabled(a_on);
}

// 0x8006FA10
int PadInput::GetPadStatus(int a_chan) {
    if ((m_pads[a_chan].m_flags & PAD_ENABLED) != PAD_ENABLED) {
        return 1;
    }
    if ((m_pads[a_chan].m_flags & PAD_CONNECTED) == PAD_CONNECTED) {
        return m_source->GetStatus(a_chan);
    }
    return 2;
}

// 0x8006FA74
bool PadInput::SetButtonMap(int a_chan, const unsigned char* a_buttonMap, int a_unk10) {
    m_pads[a_chan].m_buttonMap = a_buttonMap;
    m_pads[a_chan].unk10 = a_unk10;
    return true;
}

// 0x8006FA8C
void PadInput::Update(float a_dt) {
    ReadPads();
    for (int i = 0; i < ARRAY_SIZE(m_pads); i++) {
        if ((m_pads[i].m_flags & PAD_ENABLED) == PAD_ENABLED) {
            m_pads[i].BeginFrame(a_dt);
            m_source->ReadPad(i, &m_pads[i]);
            m_pads[i].EndFrame(a_dt);
        }
    }
}

inline PadInput::PadInput() {
    m_source = CreatePadSource();
}

// 0x8006FB30
Input* CreateInput() {
    return new PadInput;
}
