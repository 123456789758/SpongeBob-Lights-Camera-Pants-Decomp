// The file name is made up (the original's isn't known).
// The memory card menu (new game, save, load and the boot scan): reads and writes the save file and
// makes the pages of messages and choices. The names are made up, and unknown things keep their
// address names.

#include "game/menus/MemCardFSM.h"
#include "game/system/SaveStreams.h"
#include "engine/files/MemoryCard.h"
#include "engine/util/Clock.h"
#include "engine/files/XmlDocument.h"
#include "engine/memory/EngineHeap.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static inline int GetResultCode(const MemoryCardResultInfo* a_info) {
    return a_info->m_result;
}

extern IMemoryCard* g_memoryCard;

// Message numbers (indices into s_messageIds); A and B are the card slots
enum MemCardMessage {
    MSG_YES, MSG_NO, MSG_SELECT_SAVE_SLOT, MSG_CARD_IN_SLOT_A, MSG_NO_CARD_IN_SLOT_A,
    MSG_CARD_IN_SLOT_B, MSG_NO_CARD_IN_SLOT_B, MSG_CONTINUE_WITHOUT_SAVING, MSG_CONFIRM_NO_SAVING,
    MSG_CHECKING_SLOT_A, MSG_CHECKING_SLOT_B, MSG_READY_TO_SAVE_A, MSG_READY_TO_SAVE_B,
    MSG_SAVING_A, MSG_SAVING_B, MSG_SELECT_SAVE_GAME, MSG_SAVE_SUCCESSFUL, MSG_SELECT_LOAD_SLOT,
    MSG_SELECT_LOAD_GAME, MSG_LOADING_A, MSG_LOADING_B, MSG_LOAD_COMPLETE, MSG_OVERWRITE,
    MSG_DEBUG_NOT_FORMATTED, MSG_NO_DATA_A, MSG_NO_DATA_B, MSG_DAMAGED_A, MSG_DAMAGED_B,
    MSG_WRONG_DEVICE_A, MSG_WRONG_DEVICE_B, MSG_NEEDS_FORMAT_A, MSG_NEEDS_FORMAT_B,
    MSG_FORMATTING_A, MSG_FORMATTING_B, MSG_CONFIRM_FORMAT_A, MSG_CONFIRM_FORMAT_B, MSG_HAS_DATA_A,
    MSG_HAS_DATA_B, MSG_CORRUPTED_A, MSG_CORRUPTED_B, MSG_NO_SPACE_A, MSG_NO_SPACE_B, MSG_EMPTY,
    MSG_CHECKING_BOTH_SLOTS, MSG_NO_SPACE_BOTH, MSG_NO_CARD_BOTH, MSG_RETRY, MSG_CONTINUE,
    MSG_FORMAT_CARD, MSG_DELETE_FILE, MSG_DELETING_FILE_A, MSG_DELETING_FILE_B,
};

// The error states' messages (-1 to -7), for each card slot
static const int s_errorMessages[7 * 2] = {
    MSG_NO_CARD_IN_SLOT_A, MSG_NO_CARD_IN_SLOT_B,
    MSG_NO_DATA_A, MSG_NO_DATA_B,
    MSG_DAMAGED_A, MSG_DAMAGED_B,
    MSG_NO_SPACE_A, MSG_NO_SPACE_B,
    MSG_HAS_DATA_A, MSG_HAS_DATA_B,
    MSG_WRONG_DEVICE_A, MSG_WRONG_DEVICE_B,
    MSG_NO_CARD_BOTH, MSG_NO_CARD_BOTH,
};

// String ids (group 0x3E6)
static const unsigned int s_messageIds[0x34] = {
    0x03E60000, 0x03E60001, 0x03E60002, 0x03E60003, 0x03E60004, 0x03E60005, 0x03E60006, 0x03E60007,
    0x03E60008, 0x03E60009, 0x03E6000A, 0x03E6000B, 0x03E6000C, 0x03E6000D, 0x03E6000E, 0x03E6000F,
    0x03E60010, 0x03E60011, 0x03E60012, 0x03E60013, 0x03E60014, 0x03E60015, 0x03E60016, 0x03E60017,
    0x03E60018, 0x03E60019, 0x03E6001A, 0x03E6001B, 0x03E6001C, 0x03E6001D, 0x03E6001E, 0x03E6001F,
    0x03E60020, 0x03E60021, 0x03E60022, 0x03E60023, 0x03E60024, 0x03E60025, 0x03E60026, 0x03E60027,
    0x03E60028, 0x03E60029, 0x03E6002A, 0x03E6002B, 0x03E6002C, 0x03E6002D, 0x03E6002E, 0x03E6002F,
    0x03E60030, 0x03E60031, 0x03E60032, 0x03E60033,
};

// Strings of the menus' XML
const char* g_saveFileName = "SPONGE_BOB_2005.DAT";
const char* g_xmlPage = "Page";
const char* g_xmlWidget = "Widget";
const char* g_xmlCommand = "Command";
const char* g_xmlInput = "Input";
const char* g_xmlOutput = "Output";
const char* g_xmlActivate = "Activate";
const char* g_xmlCancel = "Cancel";
const char* g_xmlActiveWidget = "ActiveWidget";
const char* g_xmlInteractType = "InteractType";
const char* g_interactNone = "0";
const char* g_interactContinue = "1";

// Stand-in for stripped code that used this string
static const char* dummy() {
    return "3";
}

const char* g_interactBackContinue = "5";

static const char* s_widgetNames[] = {"0", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10"};
const char* g_xmlName = "Name";
const char* g_xmlType = "Type";
const char* g_xmlIsInteractable = "IsInteractable";
const char* g_xmlIsPseudoActive = "IsPseudoActive";
const char* g_xmlString = "String";
const char* g_xmlDialogue = "Dialogue";
const char* g_xmlText = "Text";
const char* g_xmlFalse = "0";
const char* g_xmlTrue = "1";

MemCardFSM::MemCardFSM() {
    m_mode = MODE_NONE;
    m_state = STATE_NONE;
    m_pageState = STATE_NONE;
    m_prevState = STATE_NONE;
    m_step = 0;
    m_choice = 0;
    m_cardSlot = 0;
    m_saveSlot = 0;
    m_saveFile = 0;
    m_slots = 0;
    m_pageOutput = 0;
    SetMessageIds(s_messageIds);
}

// 0x800D1ED8
MemCardFSM::~MemCardFSM() {
    if (m_saveFile != 0) {
        MemFree(m_saveFile);
    }
}

// 0x800D1F4C
void MemCardFSM::Release() {
    delete this;
}

// 0x800D1F84
// Starts a mode, or closes the menu, by command name
int MemCardFSM::SetState(const char* a_command) {
    if (a_command == 0 || (m_mode != MODE_NONE && stricmp(a_command, "S_CLOSE") != 0)) {
        return 0;
    }
    m_state = STATE_NONE;
    m_step = 0;
    m_pageState = STATE_NONE;
    m_prevState = STATE_NONE;
    if (stricmp(a_command, "S_NEWGAME") == 0) {
        m_mode = MODE_NEW_GAME;
        m_state = STATE_PICK_CARD;
        GetSaveStreams()->CopyStreams(true);
        return 1;
    }
    if (stricmp(a_command, "S_SAVEGAME") == 0) {
        m_mode = MODE_SAVE_GAME;
        m_state = STATE_PICK_CARD;
        return 1;
    }
    if (stricmp(a_command, "S_LOADGAME") == 0) {
        m_mode = MODE_LOAD_GAME;
        m_state = STATE_PICK_CARD;
        GetSaveStreams()->CopyStreams(true);
        return 1;
    }
    if (stricmp(a_command, "S_BOOTSCAN") == 0) {
        m_mode = MODE_BOOT_SCAN;
        m_state = STATE_BOOT_SCAN;
        return 1;
    }
    if (stricmp(a_command, "S_CLOSE") == 0) {
        Close();
        return 1;
    }
    return 0;
}

// 0x800D2110
// Handles the page's input (chosen widget and command) and makes the next page, per state. Returns 1
// for a new page, 2 if out of memory, 3 if left.
int MemCardFSM::ReadPage(XmlElement** a_event) {
    if (m_mode == MODE_NONE) {
        return 0;
    }
    XmlElement* root = *a_event;
    int result = 0;
    m_pageOutput = root->FindChild(g_xmlOutput);
    const char* data;
    int size;
    XmlElement* input = root->FindChild(g_xmlInput);
    MemoryCard* card = static_cast<MemoryCard*>(g_memoryCard);
    MemoryCardResultInfo* info = 0;
    bool activate = false;
    MemoryStream* stream;
    bool back = false;
    if (m_saveFile == 0) {
        m_saveFile = static_cast<char*>(MemAlloc(0x28000, 0));
        if (m_saveFile == 0) {
            m_mode = MODE_NONE;
            return 2;
        }
        m_slots = reinterpret_cast<MemCardSlot*>(m_saveFile + 0x844);
    }

    // A new state makes a new page; else read what was chosen on this one
    if (m_state != m_pageState) {
        m_prevState = m_pageState;
        result = 1;
        m_pageState = m_state;
        m_step = 1;
        m_choice = 0;
    } else if (input != 0) {
        XmlElement* command = input->FindChild(g_xmlCommand);
        if (command != 0) {
            String type(command->m_attributes.Get(g_xmlType));
            if (strcmp(type.m_chars, g_xmlActivate) == 0) {
                activate = true;
            } else if (strcmp(type.m_chars, g_xmlCancel) == 0) {
                back = true;
            }
        }
        XmlElement* widget = input->FindChild(g_xmlWidget);
        if (widget != 0) {
            String name(widget->m_attributes.Get(g_xmlName));
            m_choice = atoi(name.m_chars);
        }
        input->Destroy();
    }
    root->AddChild()->SetName(g_xmlInput);
    if (m_pageOutput != 0) {
        m_pageOutput->Destroy();
    }
    m_pageOutput = root->AddChild();
    m_pageOutput->SetName(g_xmlOutput);

    // Start over if the card in use was removed or inserted
    if (m_mode != MODE_BOOT_SCAN && m_state != STATE_DONE) {
        m_hadCard[0] = m_hasCard[0];
        m_hadCard[1] = m_hasCard[1];
        int status = card->CheckSlot(0);
        m_hasCard[0] = status == 0 || status == 2;
        status = card->CheckSlot(1);
        m_hasCard[1] = status == 0 || status == 2;
        if (m_cardSlot < 2 && m_hadCard[m_cardSlot] != m_hasCard[m_cardSlot]) {
            GoToStartState();
        }
    }

    switch (m_state) {
    case STATE_BOOT_SCAN:
        // Looks for the file on each card (steps: 1 start, 2 wait, 3 wait for free space, 4 next card)
        if (result == 1) {
            AddPage(g_interactNone, -1);
            AddMessage(MSG_CHECKING_BOTH_SLOTS);
            m_cardSlot = 0;
        }
        switch (m_step) {
        case 1:
            if (card->SetSlot(m_cardSlot) == 0 && card->FindFile(g_saveFileName) == 0) {
                m_hasCard[m_cardSlot] = false;
                m_step = 2;
            }
            break;
        case 2:
            if (card->GetResult(&info) == 1) {
                if (info->m_result == 0) {
                    m_hasCard[m_cardSlot] = true;
                } else if (info->m_result == 8) {
                    if (card->GetFreeSpace() == 0) {
                        m_step = 3;
                    }
                    break;
                } else if (info->m_result != 4) {
                    HandleCardResult(GetResultCode(info));
                }
                m_step = 4;
            }
            break;
        case 3:
            if (card->GetResult(&info) == 1) {
                if (info->m_result == 0) {
                    if (atoi(info->m_text.m_chars) >= 0x28000) {
                        m_hasCard[m_cardSlot] = true;
                    } else {
                        m_state = STATE_NO_SPACE;
                    }
                } else {
                    HandleCardResult(GetResultCode(info));
                }
                m_step = 4;
            }
            break;
        case 4:
            if (m_cardSlot + 1 < 2) {
                m_cardSlot++;
                m_step = 1;
            } else if (m_hasCard[0] || m_hasCard[1]) {
                result = Close();
            } else {
                m_state = STATE_NO_CARDS;
            }
            break;
        }
        break;
    case STATE_PICK_CARD:
        // Which card to use, or none
        if (result == 1) {
            m_choice = m_cardSlot;
        } else if (m_hadCard[0] != m_hasCard[0] || m_hadCard[1] != m_hasCard[1]) {
            result = 1;
        }
        if (result == 1) {
            AddPage(m_mode == MODE_SAVE_GAME ? g_interactContinue : g_interactBackContinue, m_choice);
            AddMessage(m_mode == 3 ? MSG_SELECT_LOAD_SLOT : MSG_SELECT_SAVE_SLOT);
            AddWidgetMessage(0, m_hasCard[0] ? MSG_CARD_IN_SLOT_A : MSG_NO_CARD_IN_SLOT_A);
            AddWidgetMessage(1, m_hasCard[1] ? MSG_CARD_IN_SLOT_B : MSG_NO_CARD_IN_SLOT_B);
            if (m_mode != MODE_LOAD_GAME) {
                AddWidgetMessage(2, MSG_CONTINUE_WITHOUT_SAVING);
            }
        }
        if (back && m_mode != MODE_SAVE_GAME) {
            GetSaveStreams()->CopyStreams(false);
            result = 2;
            m_mode = MODE_NONE;
        } else if (activate) {
            m_cardSlot = m_choice;
            if (m_choice > 1) {
                m_state = STATE_CONFIRM_NO_SAVE;
            } else {
                int status = card->CheckSlot(m_choice);
                if (status == 0) {
                    if (card->SetSlot(m_choice) == 0) {
                        m_state = STATE_READ_FILE;
                    }
                } else {
                    HandleCardResult(status);
                }
            }
        }
        break;
    case STATE_CONFIRM_NO_SAVE:
        if (result == 1) {
            m_choice = 1;
            AddPage(g_interactBackContinue, m_choice);
            AddMessage(MSG_CONFIRM_NO_SAVING);
            AddWidgetMessage(0, MSG_YES);
            AddWidgetMessage(1, MSG_NO);
        }
        if (back) {
            m_state = m_prevState;
        } else if (activate) {
            if (m_choice == 1) {
                m_state = m_prevState;
            } else {
                result = Close();
            }
        }
        break;
    case STATE_READ_FILE:
        // With no file, starts an empty one (unless loading)
        if (result == 1) {
            AddPage(g_interactNone, -1);
        }
        switch (m_step) {
        case 1:
            if (card->Read(g_saveFileName, m_saveFile, 0x28000) == 0) {
                m_step = 2;
            }
            break;
        case 2:
            if (card->GetResult(&info) == 1) {
                if (info->m_result == 0) {
                    if (m_slots[0].m_prevSize == 1) {
                        m_state = STATE_PICK_SLOT;
                    } else {
                        m_state = STATE_CORRUPTED;
                    }
                } else if (info->m_result == 8) {
                    if (m_mode == MODE_LOAD_GAME) {
                        m_state = STATE_NO_DATA;
                    } else {
                        m_slots[0].m_prevSize = 1;
                        m_slots[1].m_prevSize = 0;
                        m_slots[0].m_name[0] = '\0';
                        m_slots[2].m_prevSize = 0;
                        m_slots[1].m_name[0] = '\0';
                        m_slots[3].m_prevSize = 0;
                        m_slots[2].m_name[0] = '\0';
                        m_state = STATE_PICK_SLOT;
                    }
                } else {
                    HandleCardResult(GetResultCode(info));
                }
            }
            break;
        }
        break;
    case STATE_PICK_SLOT:
        if (result == 1) {
            AddPage(g_interactBackContinue, m_saveSlot);
            AddMessage(m_mode == MODE_LOAD_GAME ? MSG_SELECT_LOAD_GAME : MSG_SELECT_SAVE_GAME);
            for (int i = 0; i < 3; i++) {
                if (m_slots[i + 1].m_prevSize > 0) {
                    AddWidgetText(i, m_slots[i].m_name);
                } else {
                    AddWidgetMessage(i, MSG_EMPTY);
                }
            }
        }
        if (back) {
            GoToStartState();
        } else if (activate) {
            if (m_mode == MODE_LOAD_GAME) {
                if (m_slots[m_choice + 1].m_prevSize > 0) {
                    m_saveSlot = m_choice;
                    m_state = STATE_LOAD;
                }
            } else {
                m_saveSlot = m_choice;
                if (m_slots[m_choice + 1].m_prevSize > 0) {
                    m_state = STATE_CONFIRM_OVERWRITE;
                } else {
                    m_state = STATE_ABOUT_TO_SAVE;
                }
            }
        }
        break;
    case STATE_CONFIRM_OVERWRITE:
        if (result == 1) {
            m_choice = 1;
            AddPage(g_interactBackContinue, m_choice);
            String text;
            text.Format("\"%s\"?", m_slots[m_saveSlot].m_name);
            AddMessage(MSG_OVERWRITE);
            AddDialogue(text.m_chars);
            AddWidgetMessage(0, MSG_YES);
            AddWidgetMessage(1, MSG_NO);
        }
        if (back) {
            m_state = STATE_READ_FILE;
        } else if (activate) {
            if (m_choice == 1) {
                m_state = STATE_READ_FILE;
            } else {
                m_state = STATE_ABOUT_TO_SAVE;
            }
        }
        break;
    case STATE_ABOUT_TO_SAVE:
        if (result == 1) {
            AddPage(g_interactBackContinue, -1);
            AddMessage(m_cardSlot == 0 ? MSG_READY_TO_SAVE_A : MSG_READY_TO_SAVE_B);
        }
        if (back) {
            m_state = STATE_READ_FILE;
        } else if (activate) {
            m_state = STATE_SAVE;
        }
        break;
    case STATE_SAVE:
        // Steps: 1 puts the save in the file and starts the write, 5 waits for it
        if (result == 1) {
            AddPage(g_interactNone, -1);
            AddMessage(m_cardSlot == 0 ? MSG_SAVING_A : MSG_SAVING_B);
        }
        switch (m_step) {
        case 1: {
            stream = &GetSaveStreams()->m_current;
            GetSaveStreams();
            // Name the slot: the given name and the date
            m_slots[m_saveSlot].m_name[0] = '\0';
            if (m_saveName.Length() > 0) {
                strncpy(m_slots[m_saveSlot].m_name, m_saveName.m_chars, 0x7E);
                strcat(m_slots[m_saveSlot].m_name, "\n");
            }
            DateTime date;
            char text[0x80];
            GetDateTime(&date);
            FormatDateTime(&date, g_saveDateFormat, text);
            strncat(m_slots[m_saveSlot].m_name, text, 0x7F - strlen(m_slots[m_saveSlot].m_name));
            m_slots[m_saveSlot + 1].m_prevSize = stream->GetSize();
            data = stream->m_data;
            size = GetSaveStreams()->m_size;
            memcpy(m_saveFile + m_saveSlot * size + 0x2000, data, stream->GetSize());
            if (card->Write(g_saveFileName, m_saveFile, 0x28000) == 0) {
                m_step = 5;
            }
            break;
        }
        case 5:
            if (card->GetResult(&info) == 1) {
                if (info->m_result == 0) {
                    m_state = STATE_DONE;
                } else {
                    HandleCardResult(GetResultCode(info));
                }
            }
            break;
        }
        break;
    case STATE_LOAD: {
        stream = &GetSaveStreams()->m_current;
        stream->m_pos = 0;
        stream->m_size = 0;
        SaveStreams* save = GetSaveStreams();
        stream->Write(m_saveFile + m_saveSlot * save->m_size + 0x2000, m_slots[m_saveSlot + 1].m_prevSize);
        m_state = STATE_DONE;
        break;
    }
    case STATE_DONE:
        if (result == 1) {
            AddPage(g_interactContinue, -1);
            AddMessage(m_mode == MODE_LOAD_GAME ? MSG_LOAD_COMPLETE : MSG_SAVE_SUCCESSFUL);
        }
        if (activate) {
            GetSaveStreams()->CopyStreams(true);
            result = Close();
        }
        break;
    case STATE_NEEDS_FORMAT:
        // Try again, format it, or go on without it
        if (result == 1) {
            AddPage(g_interactContinue, m_choice);
            AddMessage(m_cardSlot == 0 ? MSG_NEEDS_FORMAT_A : MSG_NEEDS_FORMAT_B);
            AddWidgetMessage(0, MSG_RETRY);
            AddWidgetMessage(1, MSG_FORMAT_CARD);
            if (m_mode != MODE_LOAD_GAME) {
                AddWidgetMessage(2, MSG_CONTINUE_WITHOUT_SAVING);
            }
        }
        if (activate) {
            if (m_choice == 0) {
                GoToStartState();
            } else if (m_choice == 1) {
                m_state = STATE_CONFIRM_FORMAT;
            } else {
                m_state = STATE_CONFIRM_NO_SAVE;
            }
        }
        break;
    case STATE_CONFIRM_FORMAT:
        if (result == 1) {
            m_choice = 1;
            AddPage(g_interactContinue, m_choice);
            AddMessage(m_cardSlot == 0 ? MSG_CONFIRM_FORMAT_A : MSG_CONFIRM_FORMAT_B);
            AddWidgetMessage(0, MSG_YES);
            AddWidgetMessage(1, MSG_NO);
        }
        if (activate) {
            if (m_choice == 1) {
                m_state = STATE_NEEDS_FORMAT;
            } else {
                m_state = STATE_FORMAT;
            }
        }
        break;
    case STATE_FORMAT:
        if (result == 1) {
            AddPage(g_interactNone, -1);
            AddMessage(m_cardSlot == 0 ? MSG_FORMATTING_A : MSG_FORMATTING_B);
        }
        switch (m_step) {
        case 1:
            if (card->Format() == 0) {
                m_step = 5;
            }
            break;
        case 5:
            if (card->GetResult(&info) == 1) {
                if (info->m_result == 0) {
                    GoToStartState();
                } else {
                    HandleCardResult(GetResultCode(info));
                }
            }
            break;
        }
        break;
    case STATE_CORRUPTED:
        // Try again, delete the file, or go on without it
        if (result == 1) {
            AddPage(g_interactContinue, m_choice);
            AddMessage(m_cardSlot == 0 ? MSG_CORRUPTED_A : MSG_CORRUPTED_B);
            AddWidgetMessage(0, MSG_RETRY);
            AddWidgetMessage(1, MSG_DELETE_FILE);
            if (m_mode != MODE_LOAD_GAME) {
                AddWidgetMessage(2, MSG_CONTINUE_WITHOUT_SAVING);
            }
        }
        switch (m_step) {
        case 1:
            if (activate) {
                if (m_choice == 0) {
                    GoToStartState();
                } else if (m_choice == 1) {
                    result = 1;
                    AddPage(g_interactNone, -1);
                    AddMessage(m_cardSlot == 0 ? MSG_DELETING_FILE_A : MSG_DELETING_FILE_B);
                    card->Delete(g_saveFileName);
                    m_step = 5;
                } else {
                    m_state = STATE_CONFIRM_NO_SAVE;
                }
            }
            break;
        case 5:
            if (card->GetResult(&info) == 1) {
                if (info->m_result == 0 || info->m_result == 8) {
                    GoToStartState();
                } else {
                    HandleCardResult(GetResultCode(info));
                }
            }
            break;
        }
        break;
    case STATE_NO_CARDS:
    case STATE_WRONG_DEVICE:
    case STATE_HAS_DATA:
    case STATE_NO_SPACE:
    case STATE_DAMAGED:
    case STATE_NO_DATA:
    case STATE_NO_CARD:
        // Try again, or go on without the card
        if (result == 1) {
            AddPage(g_interactContinue, m_choice);
            AddMessage(s_errorMessages[(-1 - m_state) * 2 + m_cardSlot]);
            AddWidgetMessage(0, MSG_RETRY);
            if (m_mode != MODE_LOAD_GAME) {
                AddWidgetMessage(1, MSG_CONTINUE_WITHOUT_SAVING);
            }
        }
        if (activate) {
            if (m_choice == 0) {
                GoToStartState();
            } else {
                m_state = STATE_CONFIRM_NO_SAVE;
            }
        }
        break;
    }

    if (m_mode == MODE_NONE && m_saveFile != 0) {
        MemFree(m_saveFile);
        m_saveFile = 0;
    }
    return result;
}

// 0x800D3240
int MemCardFSM::Close() {
    if (m_mode == MODE_BOOT_SCAN) {
        m_cardSlot = 0;
    }
    m_mode = MODE_NONE;
    return 3;
}

// 0x800D3264
// The mode's first state
void MemCardFSM::GoToStartState() {
    if (m_mode == MODE_BOOT_SCAN) {
        m_state = STATE_BOOT_SCAN;
        return;
    }
    m_state = STATE_PICK_CARD;
}

// 0x800D3288
void MemCardFSM::AddPage(const char* a_interactType, int a_active) {
    XmlElement* page = m_pageOutput->AddChild();
    if (page != 0) {
        page->SetName(g_xmlPage);
        page->m_attributes.Set(g_xmlInteractType, a_interactType);
        if (a_active >= 0) {
            page->m_attributes.Set(g_xmlActiveWidget, s_widgetNames[a_active]);
        }
    }
}

// 0x800D3310
void MemCardFSM::AddMessage(int a_message) {
    AddDialogue(GetMessageId(a_message));
}

// 0x800D3348
void MemCardFSM::AddDialogue(const char* a_id) {
    XmlElement* widget = m_pageOutput->AddChild();
    if (widget != 0) {
        widget->SetName(g_xmlWidget);
        widget->m_attributes.Set(g_xmlName, g_xmlDialogue);
        widget->m_attributes.Set(g_xmlType, g_xmlText);
        widget->m_attributes.Set(g_xmlString, a_id);
        widget->m_attributes.Set(g_xmlIsInteractable, g_xmlFalse);
        widget->m_attributes.Set(g_xmlIsPseudoActive, g_xmlTrue);
    }
}

// 0x800D33E0
void MemCardFSM::AddWidgetMessage(int a_widget, int a_message) {
    AddWidgetText(a_widget, GetMessageId(a_message));
}

// 0x800D342C
void MemCardFSM::AddWidgetText(int a_widget, const char* a_text) {
    XmlElement* widget = m_pageOutput->AddChild();
    if (widget != 0) {
        widget->SetName(g_xmlWidget);
        widget->m_attributes.Set(g_xmlName, s_widgetNames[a_widget]);
        widget->m_attributes.Set(g_xmlType, g_xmlText);
        widget->m_attributes.Set(g_xmlString, a_text);
    }
}

// 0x800D34BC
// Goes to the state for a card error code
void MemCardFSM::HandleCardResult(int a_code) {
    switch (a_code) {
    case 4:
        m_state = STATE_NO_CARD;
        break;
    case 5:
        m_state = STATE_NEEDS_FORMAT;
        break;
    case 6:
        m_state = STATE_NO_SPACE;
        break;
    case 7:
        m_state = STATE_HAS_DATA;
        break;
    case 9:
        m_state = STATE_CORRUPTED;
        break;
    case 10:
        m_state = STATE_DAMAGED;
        break;
    case 0xB:
        m_state = STATE_WRONG_DEVICE;
        break;
    }
}

// 0x800D3534
bool MemCardFSM::IsDone() {
    return m_state == STATE_DONE;
}

// 0x800D3548
bool MemCardFSM::IsBusy() {
    switch (m_state) {
    case STATE_BOOT_SCAN:
    case STATE_READ_FILE:
    case STATE_FORMAT:
        return true;
    default:
        return false;
    }
}

// 0x800D3580
bool MemCardFSM::IsSaving() {
    switch (m_state) {
    case STATE_SAVE:
        return true;
    default:
        return false;
    }
}

// 0x800D35A0
MemCardFSM* CreateMemCardFSM() {
    return new MemCardFSM;
}

// 0x800D3628
bool MemCardFSM::fn_vt24() {
    return true;
}
