// Tethered & Weathered: The state machine the minigames use. A think part defines its states once,
// as pointers to its own enter, leave and step members kept by name, and every machine of its kind
// shares that definition.
// The file name is made up (the original's isn't known). The names are made up.
#include "game/minigames/bonus/tetheredandweathered/FSM.h"
#include "game/minigames/bonus/tetheredandweathered/IThink_TW_Manager.h"
#include "engine/objects/parts/IRenderPart.h"
#include "engine/memory/EngineHeap.h"
#include <new>
#include <string.h>

extern "C" {
int stricmp(const char* a_first, const char* a_second);
}

FSMTable* g_fsmTable;

// 0x801257B8
FSMState::FSMState(const String& a_name, FSMBegin a_enter, FSMBegin a_leave, FSMStep a_step) {
    m_name = a_name;
    m_enter = a_enter;
    m_leave = a_leave;
    m_step = a_step;
}

// 0x8012586C
bool IsState(const FSMState* a_state, const char* a_name) {
    return stricmp(a_state->m_name.CStr(), a_name) == 0;
}

// 0x80125898
bool IsNotState(const FSMState* a_state, const char* a_name) {
    return stricmp(a_state->m_name.CStr(), a_name) != 0;
}

// 0x801258C8
void FSMDef::AddState(const String& a_name, FSMState* a_state) {
    m_states->Add(a_name, a_state);
}

// 0x801258F4
FSMState* FSMDef::FindState(const String& a_name) {
    FSMState** found = m_states->Find(a_name);
    if (found != 0) {
        return *found;
    }
    return 0;
}

// 0x8012592C
void CreateFSMTable() {
    g_fsmTable = new FSMTable;
}

// 0x80125964
void DestroyFSMTable() {
    delete g_fsmTable;
    g_fsmTable = 0;
}

// 0x801259C0
FSMTable* GetFSMTable() {
    return g_fsmTable;
}

// 0x801259C8
FSMDef* FSMTable::CreateDef(const String& a_name, FSMDef* a_from) {
    if (m_defs == 0) {
        m_defs = new StringKeyTable<FSMDef*>(0x40);
    }
    FSMDef* def;
    if (a_from != 0) {
        def = new FSMDef(*a_from);
    } else {
        def = new FSMDef;
    }
    m_defs->Add(a_name, def);
    return def;
}

// 0x80125BC0
// Also deletes the hash table once it's empty
void FSMTable::RemoveDef(const String& a_name) {
    FSMDef* def = FindDef(a_name);
    m_defs->Remove(a_name);
    delete def;
    if (m_defs->m_count == 0) {
        delete m_defs;
        m_defs = 0;
    }
}

// 0x80125CB8
FSMDef* FSMTable::FindDef(const String& a_name) {
    if (m_defs == 0) {
        return 0;
    }
    FSMDef** found = m_defs->Find(a_name);
    if (found != 0) {
        return *found;
    }
    return 0;
}

// 0x80125D00
FSM::FSM() {
    m_running = false;
    m_def = 0;
    m_previousState = 0;
    m_currentState = 0;
    m_nextState = 0;
    m_delay = 0.0f;
}

// 0x80125D30
FSM::~FSM() {
}

// 0x80125D78
void FSM::Init(FSMDef* a_def) {
    SetDef(a_def);
}

// 0x80125D98
void FSM::SetDef(FSMDef* a_def) {
    Stop();
    m_def = a_def;
}

// 0x80125DD4
void FSM::Stop() {
    m_running = false;
    if (m_currentState != 0 && m_currentState->m_leave != 0) {
        (this->*m_currentState->m_leave)();
    }
    m_previousState = 0;
    m_currentState = 0;
    m_nextState = 0;
}

// 0x80125E44
void FSM::SetState(const String& a_name, bool a_keepIfCurrent, float a_delay) {
    FSMState* state = m_def->FindState(a_name);
    if (a_keepIfCurrent && state == m_currentState) {
        if (m_nextState != 0) {
            m_nextState = 0;
        }
    } else {
        m_nextState = state;
        m_delay = a_delay;
        m_running = true;
    }
}

// 0x80125EE0
// A pending switch leaves the current state at once, and enters the new one after the delay
void FSM::StepState(float a_dt) {
    if (m_delay > 0.0f) {
        m_delay -= a_dt;
    }
    if (m_running) {
        if (m_currentState != 0 && m_nextState != 0) {
            if (m_currentState->m_leave != 0) {
                (this->*m_currentState->m_leave)();
            }
            m_previousState = m_currentState;
            m_currentState = 0;
        }
        if (m_currentState == 0 && m_nextState != 0 && m_delay <= 0.0f) {
            m_currentState = m_nextState;
            m_nextState = 0;
            if (m_currentState->m_enter != 0) {
                (this->*m_currentState->m_enter)();
            }
        }
        if (m_currentState != 0 && m_currentState->m_step != 0) {
            (this->*m_currentState->m_step)(a_dt);
        }
    }
}

// StringKeyTable's code, last so the calls above aren't inlined

// 0x80126020, 0x801261A0
template <class Value>
StringKeyTable<Value>::StringKeyTable(unsigned int a_buckets) {
    m_bucketCount = a_buckets;
    m_buckets = new Node*[a_buckets];
    for (int i = m_bucketCount; i-- != 0;) {
        m_buckets[i] = 0;
    }
    m_count = 0;
}

// 0x80126090, 0x80126210
template <class Value>
StringKeyTable<Value>::~StringKeyTable() {
    Clear();
    delete[] m_buckets;
}

// 0x801260E8, 0x80126268
template <class Value>
Value* StringKeyTable<Value>::Find(const String& a_key) {
    Node** link = &m_buckets[(m_bucketCount - 1) & Hash(a_key.m_chars)];
    while (*link != 0) {
        int order = strcmp((*link)->m_key.m_chars, a_key.m_chars);
        if (order == 0) {
            return &(*link)->m_value;
        }
        if (order > 0) {
            return 0;
        }
        link = &(*link)->m_next;
    }
    return 0;
}

// 0x801266A0, 0x80126414
template <class Value>
bool StringKeyTable<Value>::Add(const String& a_key, const Value& a_value) {
    Node** link = &m_buckets[(m_bucketCount - 1) & Hash(a_key.m_chars)];
    while (*link != 0) {
        int order = strcmp(a_key.m_chars, (*link)->m_key.m_chars);
        if (order == 0) {
            return false;
        }
        if (order < 0) {
            break;
        }
        link = &(*link)->m_next;
    }
    Node* node = new (MemAlloc(sizeof(Node), 0)) Node;
    node->m_key = a_key;
    node->m_value = a_value;
    node->m_next = *link;
    *link = node;
    m_count++;
    return true;
}

// 0x801265AC, 0x80126320
template <class Value>
bool StringKeyTable<Value>::Remove(const String& a_key) {
    Node** link = &m_buckets[(m_bucketCount - 1) & Hash(a_key.m_chars)];
    while (*link != 0) {
        int order = strcmp((*link)->m_key.m_chars, a_key.m_chars);
        if (order == 0) {
            m_count--;
            Node* node = *link;
            *link = node->m_next;
            node->~Node();
            MemFree(node);
            return true;
        }
        if (order > 0) {
            return false;
        }
        link = &(*link)->m_next;
    }
    return false;
}

// 0x801267A4, 0x80126518
template <class Value>
void StringKeyTable<Value>::Clear() {
    for (int i = m_bucketCount; i-- != 0;) {
        Node* node = m_buckets[i];
        while (node != 0) {
            Node* next = node->m_next;
            node->~Node();
            MemFree(node);
            node = next;
        }
        m_buckets[i] = 0;
    }
    m_count = 0;
}
