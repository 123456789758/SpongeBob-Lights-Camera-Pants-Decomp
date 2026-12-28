#ifndef ENGINE_INPUT_H
#define ENGINE_INPUT_H

// The file name is made up (the original's isn't known).
// The controller pads' interface. The names are made up; unknown things keep their address names.

class Gamepad;

// Input lock masks: GetPad hands a pad out only to a mask with a bit of the one on top of the stack
enum {
    INPUT_GAME = 4,  // the players, the cameras and the scripts
    INPUT_CUTSCENE = 8,  // pushed for a cut scene; nothing asks with it
    INPUT_MEMCARD = 0x20000,  // the memory card menus
    INPUT_UNK1000000 = 0x1000000,  // set as the lock while g_menuNav is read, which doesn't look at it
    INPUT_LOADING = 0x2000000,  // pushed while loading; nothing asks with it
    INPUT_ALL = -1  // gets the pad whatever is on top
};

// The controller pads (PadInput.cpp has the one there is). A stack of masks (INPUT_) says who may
// read them.
class Input {
public:
    Input() {
        m_maskCount = 0;
        PushMask(INPUT_ALL);
    }
    // 0x80021518
    virtual void Release() { delete this; }
    // The pad on chan, or NULL if it's not there or mask doesn't match the mask on top
    virtual Gamepad* GetPad(int a_chan, unsigned int a_mask) = 0;
    // Enables a pad
    virtual void SetEnabled(int a_chan, bool a_on) = 0;
    // 0 connected, 1 disabled, 2 not connected
    virtual int GetPadStatus(int a_chan) = 0;
    // Sets a pad's button map
    virtual bool SetButtonMap(int a_chan, const unsigned char* a_buttonMap, int a_unk10) = 0;
    virtual int fn_vt1C() = 0;
    virtual int fn_vt20() = 0;
    // Updates the pads
    virtual void Update(float a_dt) = 0;
    // 0x80021598
    virtual int fn_vt28() { return 0; }
    // 0x800215A0
    virtual int fn_vt2C() { return 0; }
    // 0x80021550
    virtual ~Input() {}

    // Pushes a mask, and pops the top one (the mask given isn't looked at)
    void PushMask(unsigned int a_mask);
    void PopMask(unsigned int a_mask);

    /* 0x04 */ int m_maskCount;               // masks on the stack
    /* 0x08 */ unsigned int m_masks[16];  // the stack
};

// Makes the pads
Input* CreateInput();

#endif
