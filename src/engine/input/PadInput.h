#ifndef ENGINE_PADINPUT_H
#define ENGINE_PADINPUT_H

// The file name is made up (the original's isn't known).
// The pads there are (PadInput.cpp) and the hardware they're read from (GameCubePadSource.cpp).
// The names are made up; unknown things keep their address names.

#include "engine/input/Gamepad.h"
#include "engine/input/Input.h"

// Where a pad's input comes from
class PadSource {
public:
    // 0x8006FBB8
    virtual ~PadSource() {}
    virtual int GetPadCount() = 0;
    virtual void ReadPad(int a_chan, Gamepad* a_pad) = 0;
    virtual int GetStatus(int a_chan) = 0;
};

// The four pads, read from a source
class PadInput : public Input {
public:
    PadInput();
    virtual ~PadInput();
    virtual Gamepad* GetPad(int a_chan, unsigned int a_mask);
    virtual void SetEnabled(int a_chan, bool a_on);
    virtual int GetPadStatus(int a_chan);
    virtual bool SetButtonMap(int a_chan, const unsigned char* a_buttonMap, int a_unk10);
    // 0x8006FC00
    virtual int fn_vt1C() {
        return 0;
    }
    // 0x8006FC08
    virtual int fn_vt20() {
        return 0;
    }
    virtual void Update(float a_dt);

    /* 0x48 */ Gamepad m_pads[4];
    /* 0x2E8 */ PadSource* m_source;
};

// The pads read through the hardware
class GameCubePadSource : public PadSource {
public:
    GameCubePadSource();
    virtual ~GameCubePadSource();
    virtual int GetPadCount();
    virtual void ReadPad(int a_chan, Gamepad* a_pad);
    virtual int GetStatus(int a_chan);

    /* 0x04 */ int m_padCount;  // number of pads
};

// Makes the pads' source (the hardware's)
PadSource* CreatePadSource();

// Reads the pads, and stops their motors
void ReadPads();
void StopPadMotors();
// Sets a pad's sticks from the hardware's
void ScaleSticks(int a_chan, Gamepad* a_pad);

#endif
