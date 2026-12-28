#ifndef GAME_SBBOOTMODULE_H
#define GAME_SBBOOTMODULE_H

// The file name is made up (the original's isn't known).
// The boot module. SBBootModule is a real name (the module's name); the other names are made up.
// Unknown things keep their address names.

#include "engine/objects/parts/Module.h"
#include "engine/files/XmlDocument.h"

class SBHUDisplayModule;
class SBFSMDisplayModule;

// Shows the boot layout, then waits for the memory card menu
class SBBootModule : public Module {  // real (string)
public:
    enum { STATE_BOOT_LAYOUT, STATE_MEM_CARD, STATE_DONE };

    SBBootModule();
    virtual ~SBBootModule();
    virtual bool Start();
    virtual bool Update(float a_dt);
    virtual bool Draw(float a_dt);
    virtual bool Stop();
    virtual bool LoadLayouts();
    virtual bool IsDone();

    SBHUDisplayModule* GetHUD() const;
    SBFSMDisplayModule* GetFSMDisplay() const;  // the memory card menu
    bool HasVisibleWidgets();
    void SetState(int a_state, bool a_force);
    // These return whether to go to the next state
    bool UpdateBootLayout(float a_dt);
    bool UpdateMemCard(float a_dt);

    /* 0x18 */ int m_state;
    /* 0x1C */ float m_idleTime;  // since the stick or button was last used
    /* 0x20 */ bool m_isFontLoaded;
    /* 0x21 */ bool unk21;  // set, never read
    /* 0x24 */ class Widget* m_bootWidget;  // never set
    /* 0x28 */ XmlDocument m_memCardDocument;
    /* 0xA0 */ unsigned char m_memCardState;  // the memory card menu's state
};

#endif
