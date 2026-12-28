// The file name is made up (the original's isn't known).
// The memory card: mounts and checks it, then formats it, or reads, writes or deletes the save
// file, a step each frame. The names are made up; the functions not named yet keep their address
// names.
#include "engine/objects/GameObject.h"
#include "engine/files/MemoryCard.h"
#include "engine/math/FrustumSetup.h"
#include "engine/physics/StaticCollisionMesh.h"
#include "engine/objects/parts/Module.h"
#include "engine/memory/EngineHeap.h"
#include "engine/files/Streams.h"
#include <stddef.h>
#include <stdio.h>
#include <string.h>

// The memory card operations going on
extern int g_memoryCardBusyCount;

// What the card is doing (m_operation), and its step (m_step)
enum MemoryCardOperation {
    OPERATION_FORMAT = 1,
    OPERATION_GET_FREE_SPACE,
    OPERATION_WRITE,
    OPERATION_READ,
    OPERATION_DELETE,
    OPERATION_FIND
};
enum MemoryCardStep {
    STEP_IDLE,
    STEP_MOUNT,
    STEP_CHECK,
    STEP_RUN,  // starts the operation
    STEP_SET_STATUS = 5,  // gives a written file its icon
    STEP_VERIFY,  // checks what was read
    STEP_DONE
};

// 0x8006FC10
MemoryCard::~MemoryCard() {
    if (m_workArea != 0) {
        MemFree(m_workArea);
    }
}

// 0x8006FCAC
int MemoryCard::CheckSlot(int a_slot) {
    return ConvertResult(ProbeSlot(a_slot));
}

// 0x8006FCE4
int MemoryCard::SetSlot(int a_slot) {
    if (m_step != STEP_IDLE) {
        return MEMCARD_BUSY;
    }
    m_slot = a_slot;
    return MEMCARD_OK;
}

// 0x8006FD04
// Starts writing the file (a_size bytes from a_buffer)
int MemoryCard::Write(const char* a_name, void* a_buffer, int a_size) {
    if (StartOperation(OPERATION_WRITE)) {
        m_fileName = a_name;
        m_buffer = a_buffer;
        m_size = a_size;
        return MEMCARD_OK;
    }
    return MEMCARD_BUSY;
}

// 0x8006FD80
// Starts reading it
int MemoryCard::Read(const char* a_name, void* a_buffer, int a_size) {
    if (StartOperation(OPERATION_READ)) {
        m_fileName = a_name;
        m_buffer = a_buffer;
        m_size = a_size;
        return MEMCARD_OK;
    }
    return MEMCARD_BUSY;
}

// 0x8006FDFC
// Starts deleting it
int MemoryCard::Delete(const char* a_name) {
    if (StartOperation(OPERATION_DELETE)) {
        m_fileName = a_name;
        return MEMCARD_OK;
    }
    return MEMCARD_BUSY;
}

// 0x8006FE58
// Starts formatting the card (only one that's broken or of another encoding is formatted)
int MemoryCard::Format() {
    bool started = StartOperation(OPERATION_FORMAT);
    int result = MEMCARD_BUSY;
    if (started) {
        result = MEMCARD_OK;
    }
    return result;
}

// 0x8006FE8C
// Starts getting the free space (the result's string: the bytes free)
int MemoryCard::GetFreeSpace() {
    bool started = StartOperation(OPERATION_GET_FREE_SPACE);
    int result = MEMCARD_BUSY;
    if (started) {
        result = MEMCARD_OK;
    }
    return result;
}

// 0x8006FEC0
// Starts looking for the file
int MemoryCard::FindFile(const char* a_name) {
    if (StartOperation(OPERATION_FIND)) {
        m_fileName = a_name;
        return MEMCARD_OK;
    }
    return MEMCARD_BUSY;
}

// The start of the save file: its checksum, the comment (the game's name and maker), then the icon
struct MemoryCardSave {
    /* 0x00 */ unsigned int m_checksum;  // of the rest
    /* 0x04 */ char m_title[0x20];
    /* 0x24 */ char m_author[0x20];
    /* 0x44 */ char m_icon[1];  // static.raw
};

// 0x8006FF1C
int MemoryCard::Update(float a_dt) {
    if (m_step != STEP_IDLE) {
        int result = CARDGetResultCode(m_slot);
        if (result == CARD_RESULT_BUSY) {
            return MEMCARD_BUSY;
        }
        switch (m_step) {
        case STEP_MOUNT:
            result = ProbeSlot(m_slot);
            if (result == CARD_RESULT_READY) {
                m_workArea = MemAlloc(CARD_WORKAREA_SIZE, 0);
                if (m_workArea != 0) {
                    result = CARDMountAsync(m_slot, m_workArea, 0, 0);
                    if (result != CARD_RESULT_READY) {
                        MemFree(m_workArea);
                        m_workArea = 0;
                    }
                } else {
                    result = CARD_RESULT_NOCARD;
                }
            }
            NextStep(STEP_CHECK, result, false);
            break;
        case STEP_CHECK:
            if (result == CARD_RESULT_READY || result == CARD_RESULT_BROKEN) {
                m_isMounted = true;
                result = CARDCheckAsync(m_slot, 0);
            }
            if (m_operation == OPERATION_FORMAT && (result == CARD_RESULT_ENCODING || result == CARD_RESULT_BROKEN)) {
                m_step = STEP_RUN;
            } else {
                NextStep(STEP_RUN, result, false);
            }
            break;
        case STEP_RUN:
            switch (m_operation) {
            case OPERATION_FORMAT:
                if (result == CARD_RESULT_BROKEN || result == CARD_RESULT_ENCODING) {
                    result = CARDFormatAsync(m_slot, 0);
                }
                NextStep(STEP_DONE, result, false);
                break;
            case OPERATION_GET_FREE_SPACE:
                if (result == CARD_RESULT_READY) {
                    s32 bytes;
                    s32 files;
                    result = CARDFreeBlocks(m_slot, &bytes, &files);
                    if (result != CARD_RESULT_READY || files == 0) {
                        bytes = 0;
                    }
                    m_info.m_text.Format("%d", bytes);
                }
                NextStep(STEP_IDLE, result, false);
                break;
            case OPERATION_DELETE:
                if (result == CARD_RESULT_READY) {
                    result = CARDDeleteAsync(m_slot, m_fileName.m_chars, 0);
                }
                NextStep(STEP_DONE, result, false);
                break;
            case OPERATION_FIND:
                if (result == CARD_RESULT_READY) {
                    result = CARDOpen(m_slot, m_fileName.m_chars, &m_fileInfo);
                    if (result == CARD_RESULT_READY) {
                        m_isFileOpen = true;
                    }
                }
                NextStep(STEP_IDLE, result, false);
                break;
            case OPERATION_WRITE:
                if (result == CARD_RESULT_READY) {
                    result = CARDOpen(m_slot, m_fileName.m_chars, &m_fileInfo);
                    if (result == CARD_RESULT_READY) {
                        m_isFileOpen = true;
                        MemoryCardSave* save = (MemoryCardSave*)m_buffer;
                        memcpy(save->m_title, "Lights, Camera, PANTS!          ", sizeof(save->m_title));
                        memcpy(save->m_author, "THQ Studio Australia, 2005      ", sizeof(save->m_author));
                        ArchiveFile file;
                        if (file.Open("static.raw", ARCHIVE_OPEN_READ)) {
                            file.Read(save->m_icon, file.GetSize());
                            file.Close();
                        } else {
                            break;
                        }
                        save->m_checksum = Crc32(save->m_title, m_size - sizeof(save->m_checksum));
                        result = CARDWriteAsync(&m_fileInfo, m_buffer, m_size, 0, 0);
                    } else if (result == CARD_RESULT_NOFILE) {
                        // A new file is opened and written on the next step
                        result = CARDCreateAsync(m_slot, m_fileName.m_chars, m_size, &m_fileInfo, 0);
                        if (result == CARD_RESULT_READY) {
                            m_step = STEP_RUN;
                            break;
                        }
                    }
                }
                NextStep(STEP_SET_STATUS, result, false);
                break;
            case OPERATION_READ: {
                bool final = false;
                if (result == CARD_RESULT_READY) {
                    result = CARDOpen(m_slot, m_fileName.m_chars, &m_fileInfo);
                    if (result == CARD_RESULT_READY) {
                        m_isFileOpen = true;
                        result = CARDGetStatus(m_slot, m_fileInfo.fileNo, &m_stat);
                        if (result == CARD_RESULT_READY) {
                            if (m_stat.commentAddr == offsetof(MemoryCardSave, m_title) &&
                                m_stat.iconAddr == offsetof(MemoryCardSave, m_icon)) {
                                result = CARDReadAsync(&m_fileInfo, m_buffer, m_size, 0, 0);
                            } else {
                                result = MEMCARD_CORRUPT;
                                final = true;
                            }
                        }
                    }
                }
                NextStep(STEP_VERIFY, result, final);
                break;
            }
            }
            break;
        case STEP_SET_STATUS:
            if (result == CARD_RESULT_READY) {
                CARDSetBannerFormat(&m_stat, CARD_STAT_BANNER_NONE);
                CARDSetIconAnim(&m_stat, CARD_STAT_ANIM_BOUNCE);
                m_stat.iconAddr = offsetof(MemoryCardSave, m_icon);
                CARDSetIconFormat(&m_stat, 0, CARD_STAT_ICON_RGB5A3);
                CARDSetIconSpeed(&m_stat, 0, CARD_STAT_SPEED_SLOW);
                CARDSetIconFormat(&m_stat, 1, CARD_STAT_ICON_NONE);
                CARDSetIconSpeed(&m_stat, 1, CARD_STAT_SPEED_END);
                m_stat.commentAddr = offsetof(MemoryCardSave, m_title);
                result = CARDSetStatusAsync(m_slot, m_fileInfo.fileNo, &m_stat, 0);
            }
            NextStep(STEP_DONE, result, false);
            break;
        case STEP_VERIFY: {
            bool final = false;
            if (result == CARD_RESULT_READY) {
                MemoryCardSave* save = (MemoryCardSave*)m_buffer;
                if (save->m_checksum != Crc32(save->m_title, m_size - sizeof(save->m_checksum))) {
                    result = MEMCARD_CORRUPT;
                    final = true;
                }
            }
            NextStep(STEP_IDLE, result, final);
            break;
        }
        case STEP_DONE:
            NextStep(STEP_IDLE, result, false);
            break;
        }
    }
    return 0;
}

// 0x800704B4
// Gives the result's address, unless busy (returns 1 if it has)
int MemoryCard::GetResult(MemoryCardResultInfo** a_result) {
    if (m_step != STEP_IDLE) {
        return MEMCARD_BUSY;
    }
    if (a_result != 0) {
        *a_result = &m_info;
    }
    return 1;
}

// 0x800704E0
// Starts an operation (false if one is going on)
bool MemoryCard::StartOperation(int a_operation) {
    if (m_step != STEP_IDLE) {
        return false;
    }
    m_operation = a_operation;
    m_step = STEP_MOUNT;
    m_isMounted = false;
    m_isFileOpen = false;
    g_memoryCardBusyCount++;
    return true;
}

// 0x80070520
// The CARD result of looking for a card in the slot
int MemoryCard::ProbeSlot(int a_slot) {
    s32 memSize;
    s32 sectorSize;
    int result = CARDProbeEx(a_slot, &memSize, &sectorSize);
    if (result == CARD_RESULT_READY && sectorSize != 0x2000) {
        result = CARD_RESULT_WRONGDEVICE;
    }
    return result;
}

// 0x80070564
// Goes on to the next step, or stops and cleans up. a_final: a_result is already one of ours.
void MemoryCard::NextStep(int a_next, int a_result, bool a_final) {
    if (a_final) {
        m_info.m_result = a_result;
        m_step = STEP_IDLE;
    } else {
        if (a_result == CARD_RESULT_BUSY) {
            return;
        }
        if (a_result == CARD_RESULT_READY) {
            m_step = a_next;
        } else {
            m_step = STEP_IDLE;
        }
        m_info.m_result = ConvertResult(a_result);
    }
    if (m_step == STEP_IDLE) {
        if (m_isFileOpen) {
            CARDClose(&m_fileInfo);
        }
        if (m_isMounted) {
            CARDUnmount(m_slot);
        }
        if (m_workArea != 0) {
            MemFree(m_workArea);
            m_workArea = 0;
        }
        g_memoryCardBusyCount--;
    }
}

// 0x8007062C
// Our result for a CARD result
int MemoryCard::ConvertResult(int a_result) {
    switch (a_result) {
    case CARD_RESULT_READY:
        return MEMCARD_OK;
    case CARD_RESULT_BUSY:
        return MEMCARD_BUSY;
    case CARD_RESULT_ENCODING:
    case CARD_RESULT_BROKEN:
        return MEMCARD_BROKEN;
    case CARD_RESULT_INSSPACE:
    case CARD_RESULT_NOENT:
        return MEMCARD_NO_SPACE;
    case CARD_RESULT_NOFILE:
        return MEMCARD_NO_FILE;
    case CARD_RESULT_EXIST:
        return MEMCARD_EXISTS;
    case CARD_RESULT_IOERROR:
        return MEMCARD_IO_ERROR;
    case CARD_RESULT_WRONGDEVICE:
        return MEMCARD_WRONG_DEVICE;
    default:
        return MEMCARD_FAILED;
    }
}

// 0x80070698
int MemoryCard::fn_vt34() {
    return -1;
}

// 0x800706A0
int MemoryCard::fn_vt1C() {
    return -1;
}

// 0x800706A8
int MemoryCard::fn_vt24() {
    return -1;
}

// 0x800706B0
int MemoryCard::fn_vt20() {
    return -1;
}

// 0x800706B8
int MemoryCard::fn_vt38() {
    return -1;
}

// 0x800706C0
int MemoryCard::fn_vt3C() {
    return -1;
}

// 0x800706C8
int MemoryCard::fn_vt40() {
    return -1;
}

// 0x800706D0
unsigned int MemoryCard::fn_vt44() {
    return -1;
}

// 0x800706D8
int MemoryCard::fn_vt48() {
    return -1;
}

inline MemoryCard::MemoryCard() {
    m_operation = 0;
    m_step = 0;
    m_slot = 0;
    m_workArea = 0;
    m_buffer = 0;
    m_size = 0;
#if AVOID_UB
    // saving changes some bits of the record and keeps the rest, though it may never have been read
    memset(&m_stat, 0, sizeof(m_stat));
#endif
    CARDInit();
}

// 0x800706E0
IMemoryCard* CreateMemoryCard() {
    return new MemoryCard;
}

// 0x80070784
void MemoryCard::fn_vt0C() {}

// 0x80070788
int MemoryCard::fn_vt28() {
    return -1;
}
