#ifndef GAME_SBLEVELMODULE_H
#define GAME_SBLEVELMODULE_H

#include "engine/world/LevelModule.h"
#include "engine/util/SharedString.h"

// The file name is made up (the original's isn't known).
// The level module (SBLevelModule.cpp) and the base of the XML-driven menus (MenuFSM.cpp). The
// names are made up; unknown things keep their address names.

class gmMachine;
class World;
class XmlElement;
class SBLevel;

// The level module: its world is a SBLevel
class SBLevelModule : public LevelModule {
public:
    SBLevelModule();
    virtual ~SBLevelModule();
    virtual bool Update(float a_dt);
    virtual bool Draw(float a_dt);
    virtual void OnSetUpdateEnabled(bool a_enabled);
    virtual World* CreateWorld();
};

// The base of the menus driven by XML events, such as the memory card menu (MemCardFSM)
class MenuFSM {
public:
    MenuFSM();
    virtual ~MenuFSM();
    // 0x800C8C8C
    virtual void Release() { delete this; }
    // Reads an event's widget and command
    virtual int ReadPage(XmlElement** a_element);
    // 0x800C8CC4
    virtual int SetState(const char* a_command) { return 0; }
    // See MemCardFSM
    virtual bool IsDone() = 0;
    virtual bool IsBusy() = 0;
    virtual bool IsSaving() = 0;
    virtual bool fn_vt24();
    virtual bool fn_vt28();
    virtual bool fn_vt2C();
    // The message id table, and a message's id as text
    void SetMessageIds(const unsigned int* a_ids);
    const char* GetMessageId(int a_index);

    /* 0x04 */ String m_saveName;
    /* 0x08 */ const unsigned int* m_messageIds;
    /* 0x0C */ char m_idText[0x10];
    /* 0x1C */ XmlElement* m_page;
    /* 0x20 */ XmlElement* m_output;
    /* 0x24 */ XmlElement* m_input;
    /* 0x28 */ String m_widgetName;
    /* 0x2C */ int m_command;
};

#endif
