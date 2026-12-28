#ifndef ENGINE_MEMORYCARD_H
#define ENGINE_MEMORYCARD_H

// The file name is made up (the original's isn't known).
// The memory card: its interface, and the GameCube's (MemoryCard.cpp). The names are made up; the
// functions not named yet keep their address names.

#include "engine/util/SharedString.h"
#include <dolphin/card.h>

// What the card's methods and operations give
enum MemoryCardResult {
    MEMCARD_OK = 0,
    MEMCARD_BUSY = 2,
    MEMCARD_FAILED = 4,
    MEMCARD_BROKEN = 5,
    MEMCARD_NO_SPACE = 6,  // no room or no free file
    MEMCARD_EXISTS = 7,
    MEMCARD_NO_FILE = 8,
    MEMCARD_CORRUPT = 9,
    MEMCARD_IO_ERROR = 10,
    MEMCARD_WRONG_DEVICE = 11
};

// What the memory card last did: our result for the card's, and the free space as text
struct MemoryCardResultInfo {
    MemoryCardResultInfo() : unk0(0) {}
    /* 0x00 */ int unk0;  // set to 0, never read
    /* 0x04 */ int m_result;
    /* 0x08 */ String m_text;
};

class IMemoryCard {
public:
    // 0x80021418
    virtual void Release() { delete this; }
    virtual void fn_vt0C() = 0;
    // Looks for a card in the slot, and picks the slot to use
    virtual int CheckSlot(int a_slot) = 0;
    virtual int SetSlot(int a_slot) = 0;
    // Starts formatting the card
    virtual int Format() = 0;
    virtual int fn_vt1C() = 0;
    virtual int fn_vt20() = 0;
    virtual int fn_vt24() = 0;
    virtual int fn_vt28() = 0;
    // Moves what it's doing on a step
    virtual int Update(float a_dt) = 0;
    // Gives the address of the last operation's result
    virtual int GetResult(MemoryCardResultInfo** a_result) = 0;
    virtual int fn_vt34() = 0;
    virtual int fn_vt38() = 0;
    virtual int fn_vt3C() = 0;
    virtual int fn_vt40() = 0;
    virtual unsigned int fn_vt44() = 0;
    virtual int fn_vt48() = 0;
    // 0x80021450
    virtual ~IMemoryCard() {}
};

// The memory card: what it's doing, its step, the slot, and the save file
class MemoryCard : public IMemoryCard {
public:
    MemoryCard();
    virtual ~MemoryCard();
    virtual void fn_vt0C();
    // Checks the card in a slot (straight away)
    virtual int CheckSlot(int a_slot);
    // Picks the slot
    virtual int SetSlot(int a_slot);
    // Starts formatting the card
    virtual int Format();
    virtual int fn_vt1C();
    virtual int fn_vt20();
    virtual int fn_vt24();
    virtual int fn_vt28();
    // Moves what it's doing on a step
    virtual int Update(float a_dt);
    // Gets the result (returns 2 while busy)
    virtual int GetResult(MemoryCardResultInfo** a_result);
    virtual int fn_vt34();
    virtual int fn_vt38();
    virtual int fn_vt3C();
    virtual int fn_vt40();
    virtual unsigned int fn_vt44();
    virtual int fn_vt48();

    // Start writing a file, reading it, deleting it, getting the free space, and looking for it
    int Write(const char* a_name, void* a_buffer, int a_size);
    int Read(const char* a_name, void* a_buffer, int a_size);
    int Delete(const char* a_name);
    int GetFreeSpace();
    int FindFile(const char* a_name);
    // Starts an operation (false if busy)
    bool StartOperation(int a_operation);
    // Whether there's a memory card in a slot
    int ProbeSlot(int a_slot);
    // Goes on to the next step (or stops) after a result
    void NextStep(int a_next, int a_result, bool a_final);
    // Our result for the card library's
    int ConvertResult(int a_result);

    /* 0x04 */ int m_operation;
    /* 0x08 */ int m_step;
    /* 0x0C */ int m_slot;
    /* 0x10 */ bool m_isMounted;
    /* 0x11 */ bool m_isFileOpen;
    /* 0x14 */ MemoryCardResultInfo m_info;
    /* 0x20 */ void* m_workArea;
    /* 0x24 */ CARDFileInfo m_fileInfo;
    /* 0x38 */ CARDStat m_stat;
    /* 0xA4 */ String m_fileName;
    /* 0xA8 */ void* m_buffer;
    /* 0xAC */ int m_size;
};

// Makes the memory card
IMemoryCard* CreateMemoryCard();

#endif
