#ifndef GAME_MEMCARDFSM_H
#define GAME_MEMCARDFSM_H

// The file name is made up (the original's isn't known).
// The memory card menu: new game, save, load and the boot scan. The names are made up, and unknown
// things keep their address names.

#include "game/system/SBLevelModule.h"

class XmlElement;

// A save slot's entry in the save file
struct MemCardSlot {
    // The size of the save before this one (slot 0 holds the file's version, 1, instead)
    /* 0x00 */ int m_prevSize;
    /* 0x04 */ char m_name[0x80];
};

class MemCardFSM : public MenuFSM {
public:
    enum { MODE_NONE, MODE_BOOT_SCAN, MODE_NEW_GAME, MODE_LOAD_GAME, MODE_SAVE_GAME };
    enum {
        STATE_NO_CARDS = -7,
        STATE_WRONG_DEVICE,
        STATE_HAS_DATA,
        STATE_NO_SPACE,
        STATE_DAMAGED,
        STATE_NO_DATA,
        STATE_NO_CARD,
        STATE_NONE,
        STATE_BOOT_SCAN,
        STATE_PICK_CARD,
        STATE_CONFIRM_NO_SAVE,
        STATE_READ_FILE,
        STATE_PICK_SLOT,
        STATE_DONE,
        STATE_CONFIRM_OVERWRITE,
        STATE_ABOUT_TO_SAVE,
        STATE_SAVE,
        STATE_LOAD,
        STATE_NEEDS_FORMAT,
        STATE_CONFIRM_FORMAT,
        STATE_FORMAT,
        STATE_CORRUPTED
    };

    MemCardFSM();
    virtual ~MemCardFSM();
    virtual void Release();
    virtual int ReadPage(XmlElement** a_event);
    virtual int SetState(const char* a_command);
    virtual bool IsDone();
    virtual bool IsBusy();
    virtual bool IsSaving();
    virtual bool fn_vt24();

    int Close();  // returns 3, ReadPage's "left the menu"
    void GoToStartState();
    void HandleCardResult(int a_code);
    // These add to the output page. a_active < 0: no active widget.
    void AddPage(const char* a_interactType, int a_active);
    void AddMessage(int a_message);
    void AddDialogue(const char* a_id);
    void AddWidgetMessage(int a_widget, int a_message);
    void AddWidgetText(int a_widget, const char* a_text);

    /* 0x30 */ char* m_saveFile;  // the whole file
    /* 0x34 */ MemCardSlot* m_slots;
    /* 0x38 */ XmlElement* m_pageOutput;
    /* 0x3C */ int m_mode;
    /* 0x40 */ int m_state;
    /* 0x44 */ int m_pageState;  // the state the page was made for
    /* 0x48 */ int m_prevState;
    /* 0x4C */ int m_step;  // progress of the card operation
    /* 0x50 */ int m_choice;
    /* 0x54 */ int m_cardSlot;  // 2 or more: no card
    /* 0x58 */ int m_saveSlot;
    /* 0x5C */ bool m_hasCard[2];
    /* 0x5E */ bool m_hadCard[2];
};

// Makes the memory card menu
MemCardFSM* CreateMemCardFSM();

#endif
