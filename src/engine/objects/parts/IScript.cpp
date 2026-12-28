// The file name is made up (the original's isn't known).
// IScript, an object's script part: it runs the script functions when switched on, kills the
// object's threads when switched off, and keeps a table of values for the script. The parts come
// from a pool.
// The names are made up; unknown things keep their address names.
#include "engine/objects/parts/IScript.h"
#include "engine/objects/GameObject.h"
#include "engine/physics/CollisionIndex.h"
#include "engine/memory/EngineHeap.h"
#include "gmThread.h"
#include "gmMachine.h"

void CallOnLoaded(GameObject* a_object);
void CallOnUnloaded(GameObject* a_object);

extern gmMachine* g_scriptMachine;
extern gmType GM_GAMEOBJECT;

// The script parts' pool
FreeList g_iscriptPool(sizeof(IScript), 0x40);

// 0x80046E6C
bool KillObjectThread(gmThread* a_thread, void* a_object) {
    if (a_thread->m_user == (int)a_object) {
        a_thread->GetMachine()->KillThread(a_thread->GetId());
    }
    return true;
}

// 0x80046EA8
// The data is the names of two functions to run, and whether the threads run while hidden
IScript* CreateIScript(GameObject* a_object, PartData* a_data, ObjectDataChunk* a_chunk) {
    IScript* part = (IScript*)g_iscriptPool.Alloc();
    new (part) IScript;
    part->SetOwner(a_object);
    part->m_valuesChunk = a_chunk;
    if (a_data != 0) {
        const char** names = (const char**)a_data;
        part->m_function = a_object->FindResourceIndex(names[0]);
        part->m_function2 = a_object->FindResourceIndex(names[1]);
        part->m_runsOnlyWhileShown = names[2] == 0;
    }
    return part;
}

// 0x80046F94
bool IScript::Activate() {
    if (m_isActive) {
        return true;
    }
    m_isActive = true;
    if (m_valuesChunk != 0) {
        SetValues(m_valuesChunk);
    }
    if (m_function != -1) {
        gmFunctionObject* function = static_cast<gmFunctionObject*>(m_owner->GetResourceData(m_function));
        if (function != 0) {
            RunFunction(function, true);
        }
    }
    if (m_function2 != -1) {
        gmFunctionObject* function = static_cast<gmFunctionObject*>(m_owner->GetResourceData(m_function2));
        if (function != 0) {
            RunFunction(function, true);
        }
    }
    if (!m_runsOnlyWhileShown || m_isShown) {
        StartThreads();
    }
    return true;
}

// 0x80047084
void IScript::Deactivate() {
    if (m_function2 != -1 || m_function != -1) {
        CallOnUnloaded(m_owner);
    }
    m_isActive = false;
    g_scriptMachine->ForEachThread(KillObjectThread, m_owner);
    m_table.Destruct(g_scriptMachine);
    if (m_userObject != 0) {
        m_userObject->m_user = 0;
        m_userObject = 0;
    }
}

// 0x80047128
void IScript::SetVisible(bool a_isShown) {
    m_isShown = a_isShown;
    if (a_isShown) {
        if (m_runsOnlyWhileShown && m_isActive) {
            StartThreads();
        }
    } else if (m_runsOnlyWhileShown) {
        g_scriptMachine->ForEachThread(KillObjectThread, m_owner);
    }
}

// 0x800471B4
void IScript::StartThreads() {
    if (m_function2 != -1 || m_function != -1) {
        CallOnLoaded(m_owner);
    }
}

// 0x800471F8
void IScript::Release() {
    this->~IScript();
    g_iscriptPool.Free(this);
}

// 0x8004724C
gmUserObject* IScript::GetUserObject() {
    if (m_userObject != 0) {
        return m_userObject;
    }
    m_userObject = g_scriptMachine->AllocUserObject(m_owner, GM_GAMEOBJECT);
    return m_userObject;
}

// 0x8004729C
IScript::IScript() {
    m_userObject = 0;
    m_function = -1;
    m_function2 = -1;
    m_runsOnlyWhileShown = true;
    m_isActive = false;
    m_isShown = false;
    m_valuesChunk = 0;
}

// 0x80047330
IScript::~IScript() {
    Deactivate();
}

// 0x800473AC
void IScript::RunFunction(gmFunctionObject* a_function, bool a_now) {
    gmVariable self;
    self.SetUser(GetUserObject());
    int id = 0;
    if (g_scriptMachine->ExecuteFunction(a_function, &id, a_now, 0, &self)) {
        gmThread* thread = g_scriptMachine->GetThread(id);
        if (thread != 0) {
            thread->m_user = (int)m_owner;
        }
    }
}

// A value for the table, as the data gives it
struct IScriptValue {
    /* 0x00 */ int m_type;  // 0 an int, 1 a float, 2 or 3 a string
    /* 0x04 */ const char* m_name;
    /* 0x08 */ union {
        /* 0x00 */ int m_int;
        /* 0x00 */ float m_float;
        /* 0x00 */ const char* m_string;
    } m_value;
};

struct IScriptValuesChunk : public ObjectDataChunk {
    /* 0x08 */ unsigned int m_count;
    /* 0x0C */ IScriptValue* m_values;
};

// 0x80047464
void IScript::SetValues(ObjectDataChunk* a_chunk) {
    IScriptValuesChunk* values = (IScriptValuesChunk*)a_chunk;
    for (unsigned int i = 0; i < values->m_count; i++) {
        IScriptValue* value = &values->m_values[i];
        switch (value->m_type) {
        case 0:
            SetInt(value->m_name, value->m_value.m_int);
            break;
        case 1:
            SetFloat(value->m_name, value->m_value.m_float);
            break;
        case 2:
        case 3:
            SetString(value->m_name, value->m_value.m_string);
            break;
        }
    }
}

// 0x80047530
void IScript::SetInt(const char* a_key, int a_value) {
    m_table.Set(g_scriptMachine, a_key, gmVariable(a_value));
}

// 0x80047570
void IScript::SetFloat(const char* a_key, float a_value) {
    m_table.Set(g_scriptMachine, a_key, gmVariable(a_value));
}

// 0x800475AC
void IScript::SetString(const char* a_key, const char* a_value) {
    m_table.Set(g_scriptMachine, a_key, gmVariable(g_scriptMachine->AllocStringObject(a_value)));
}

// 0x80047610
int IScript::GetInt(const char* a_key, int a_default) {
    gmVariable variable = m_table.Get(g_scriptMachine, a_key);
    if (variable.m_type == GM_INT) {
        return variable.m_value.m_int;
    }
    return a_default;
}

// 0x8004766C
float IScript::GetFloat(const char* a_key, float a_default) {
    gmVariable variable = m_table.Get(g_scriptMachine, a_key);
    if (variable.m_type == GM_FLOAT) {
        return variable.m_value.m_float;
    }
    return a_default;
}

// 0x800476D4
const char* IScript::GetString(const char* a_key, const char* a_default) {
    gmVariable variable = m_table.Get(g_scriptMachine, a_key);
    if (variable.m_type == GM_STRING) {
        return ((gmStringObject*)variable.m_value.m_ref)->GetString();
    }
    return a_default;
}
