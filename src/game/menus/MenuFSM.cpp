// The file name is made up (the original's isn't known).
// The base of the menus driven by XML events (such as the memory card's): reads an event's input and
// turns message numbers into string ids. The names are made up, and unknown things keep their
// address names.

#include "game/system/SBLevelModule.h"
#include "game/system/Inventory.h"
#include "engine/input/Input.h"
#include "engine/sound/SoundManager.h"
#include "engine/world/World.h"
#include "engine/input/Gamepad.h"
#include "engine/util/Clock.h"
#include "engine/files/XmlDocument.h"
#include "engine/memory/EngineHeap.h"
#include "gmMachine.h"
#include "gmThread.h"
#include "gmUserObject.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game/system/SBScriptLib.h"

// 0x800D1BE8
MenuFSM::MenuFSM() {
    m_messageIds = 0;
    m_idText[0] = '\0';
    m_page = 0;
    m_output = 0;
    m_input = 0;
    m_command = 0;
}

// 0x800D1C44
MenuFSM::~MenuFSM() {
}

// 0x800D1CB4
int MenuFSM::ReadPage(XmlElement** a_event) {
    m_page = *a_event;
    m_output = m_page->FindChild("Output");
    if (m_output == 0) {
        m_output = m_page->AddChild();
        m_output->SetName("Output");
    }
    m_input = m_page->FindChild("Input");
    if (m_input == 0) {
        m_input = m_page->AddChild();
        m_input->SetName("Input");
    }
    XmlElement* widget = m_input->FindChild("Widget");
    if (widget != 0) {
        m_widgetName = widget->m_attributes.Get("Name");
    } else {
        m_widgetName.Empty();
    }
    XmlElement* command = m_input->FindChild("Command");
    m_command = 0;
    if (command != 0) {
        const char* type = command->m_attributes.Get("Type");
        if (stricmp(type, "Activate") == 0) {
            m_command = 1;
        } else if (stricmp(type, "Cancel") == 0) {
            m_command = 2;
        }
    }
    m_output->Destroy();
    m_output = m_page->AddChild();
    m_output->SetName("Output");
    return 2;
}

// 0x800D1E60
void MenuFSM::SetMessageIds(const unsigned int* a_ids) {
    m_messageIds = a_ids;
}

// Stand-in for stripped code: its strings come before "%d-%d" in the pool. What it did is a guess.
void WriteTextPage(XmlElement* a_output, int a_page, int a_id, const char* a_widget) {
    char number[16];
    sprintf(number, "%d", a_page);
    a_output->m_attributes.Set("Page", number);
    a_output->m_attributes.Set("InteractType", "Text");
    XmlElement* string = a_output->AddChild();
    string->SetName("String");
    if (a_id >= 0) {
        string->m_attributes.Set("StringType", "id");
        string->m_attributes.Set("IsInteractable", number);
    } else {
        string->m_attributes.Set("StringType", "raw");
    }
    a_output->m_attributes.Set("ActiveWidget", a_widget);
}

// 0x800D1E68
const char* MenuFSM::GetMessageId(int a_index) {
    unsigned int id = m_messageIds[a_index];
    sprintf(m_idText, "%d-%d", id >> 16, id & 0xFFFF);
    return m_idText;
}

// 0x800D1EC0
bool MenuFSM::fn_vt24() {
    return true;
}

// 0x800D1EC8
bool MenuFSM::fn_vt28() {
    return false;
}

// 0x800D1ED0
bool MenuFSM::fn_vt2C() {
    return true;
}
