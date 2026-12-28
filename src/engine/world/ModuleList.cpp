// The file name is made up (the original's isn't known).
// The list of systems (modules) run each frame: finding one by name, adding, removing, and starting,
// updating, drawing and stopping them all. The names are made up.
#include "engine/world/ModuleList.h"
#include <string.h>

// 0x80061FC8
ModuleList::ModuleList() {}

// 0x80061FE4
ModuleList::~ModuleList() {}

// 0x8006202C
Module* ModuleList::GetModule(const char* a_name) {
    ListIterator<Module> it;
    for (it.Begin(&m_modules); it.IsValid(); ++it) {
        if (strcmp((*it)->m_name.m_chars, a_name) == 0) {
            return *it;
        }
    }
    return 0;
}

// 0x800620CC
bool ModuleList::AddModule(Module* a_module, const String& a_name) {
    a_module->m_prev = m_modules.m_prev;
    a_module->m_next = &m_modules;
    m_modules.m_prev->m_next = a_module;
    m_modules.m_prev = a_module;
    a_module->m_list = this;
    a_module->m_name = a_name;
    return true;
}

// 0x80062118
bool ModuleList::RemoveModule(Module* a_module) {
    if (a_module->m_list == this) {
        a_module->m_next->m_prev = a_module->m_prev;
        a_module->m_prev->m_next = a_module->m_next;
        a_module->m_list = 0;
        return true;
    }
    return false;
}

// 0x80062154
bool ModuleList::Start() {
    CreateModules();
    bool ok = true;
    ListIterator<Module> it;
    for (it.Begin(&m_modules); it.IsValid();) {
        if (!(*it)->Start()) {
            (*it)->Stop();
            ok = false;
            Module* module = *it;
            it++;
            Unlink(module);
        } else {
            ++it;
        }
    }
    return ok;
}

// 0x80062244
bool ModuleList::Update(float a_dt) {
    ListIterator<Module> it;
    for (it.Begin(&m_modules); it.IsValid();) {
        Module* module = *it;
        ++it;
        if (module->m_updateEnabled) {
            module->Update(a_dt);
        }
    }
    return true;
}

// 0x800622E4
bool ModuleList::Draw(float a_dt) {
    ListIterator<Module> it;
    for (it.Begin(&m_modules); it.IsValid(); ++it) {
        if ((*it)->m_drawEnabled) {
            (*it)->Draw(a_dt);
        }
    }
    return true;
}

// 0x80062388
bool ModuleList::Stop() {
    // Last started, first stopped
    bool ok = true;
    ListIterator<Module> it;
    for (it.BeginBack(&m_modules); it.IsValid(); --it) {
        if (!(*it)->Stop()) {
            ok = false;
        }
    }
    // Empty the list
    m_modules.m_next = &m_modules;
    m_modules.m_prev = &m_modules;
    return ok;
}
