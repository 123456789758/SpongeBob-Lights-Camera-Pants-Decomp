// The file name is made up (the original's isn't known).
// The sets of resources objects take: a set knows its resources by name, loads them while a user
// wants it, and tells the users once they've all loaded. The names are made up; the functions not
// named yet keep their address names.
#include "engine/files/ResourceSystem.h"
#include "engine/files/Streams.h"
#include "engine/objects/parts/Module.h"
#include "engine/util/Clock.h"
#include "gmThread.h"
#include "dolphin/os.h"

extern "C" {
int stricmp(const char* a, const char* b);
}

// 0x8006440C
ResourceUser::ResourceUser() {
    m_isLoaded = false;
    m_deferOnLoaded = false;
    m_resourceSet = 0;
    m_prev = 0;
    m_next = 0;
}

// 0x80064434
ResourceUser::~ResourceUser() {
    DropResources();
}

// 0x80064490
// Takes a set, dropping the one it had
void ResourceUser::TakeResources(ResourceSet* a_set) {
    DropResources();
    a_set->AddUser(this);
}

// 0x800644D4
void ResourceUser::DropResources() {
    if (m_resourceSet != 0) {
        m_resourceSet->RemoveUser(this);
    }
}

// 0x80064504
bool ResourceUser::LoadResources() {
    if (m_resourceSet != 0 && !m_isLoaded) {
        m_resourceSet->StartUser(this);
        return true;
    }
    return false;
}

// 0x8006454C
bool ResourceUser::UnloadResources() {
    if (m_resourceSet != 0 && m_isLoaded) {
        m_resourceSet->StopUser(this);
        return true;
    }
    return false;
}

// 0x80064594
// Makes the calls that were held back (m_deferOnLoaded)
void ResourceUser::RunDeferredOnLoaded() {
    if (m_isLoaded && m_deferOnLoaded) {
        OnLoaded();
        OnPostLoaded();
    }
    m_deferOnLoaded = false;
}

// 0x80064600
int ResourceUser::FindResourceIndex(const char* a_name) {
    if (a_name != 0) {
        for (unsigned int i = 0; i < m_resourceSet->m_desc->m_count; i++) {
            if (stricmp(m_resourceSet->m_desc->m_items[i].m_name, a_name) == 0) {
                return i;
            }
        }
    }
    return -1;
}

// 0x80064694
const char* ResourceUser::GetResourceName(int a_index) {
    return m_resourceSet->m_desc->m_items[a_index].m_name;
}

// 0x800646AC
void* ResourceUser::GetResourceData(int a_index) {
    return m_resourceSet->GetData(a_index);
}

// 0x800646D0
void* ResourceUser::FindResourceData(const char* a_name) {
    int index = FindResourceIndex(a_name);
    if (index != -1) {
        return m_resourceSet->GetData(index);
    }
    return 0;
}

// 0x8006477C
ResourceSet::ResourceSet() {
    m_desc = 0;
    m_isStarted = false;
    m_isLoaded = false;
    m_prev = 0;
    m_next = 0;
    m_loadingList = 0;
}

// 0x800647D0
ResourceSet::ResourceSet(ResourceSetDesc* a_desc) {
    m_desc = a_desc;
    m_entries.Resize(a_desc->m_count);
    for (unsigned int i = 0; i < a_desc->m_count; i++) {
        m_entries.m_data[i].m_resource = 0;
        m_entries.m_data[i].m_isDone = false;
    }
    m_isStarted = false;
    m_isLoaded = false;
    m_prev = 0;
    m_next = 0;
    m_loadingList = 0;
}

// 0x800648C4
ResourceSet::~ResourceSet() {
    if (m_isStarted) {
        Unload();
    }
    if (m_next != 0) {
        m_next->m_prev = m_prev;
        m_prev->m_next = m_next;
        m_prev = 0;
        m_next = 0;
    }
}

// 0x80064964
// Changes what the set is made of
bool ResourceSet::SetDesc(void* a_desc) {
    if (m_idleUsers.Count() == 0 && m_waitingUsers.Count() == 0 && m_loadedUsers.Count() == 0) {
        if (m_isStarted) {
            Unload();
        }
        ResourceSetDesc* desc = (ResourceSetDesc*)a_desc;
        m_desc = desc;
        m_entries.Resize(desc->m_count);
        for (unsigned int i = 0; i < desc->m_count; i++) {
            m_entries.m_data[i].m_resource = 0;
            m_entries.m_data[i].m_isDone = false;
        }
        m_isStarted = false;
        m_isLoaded = false;
        return true;
    }
    return false;
}

// 0x80064AA8
// Once everything has loaded, tells the waiting users (returns 1 until then)
int ResourceSet::Update() {
    if (m_isStarted == true && !m_isLoaded) {
        bool loaded = true;
        if (m_entries.m_size != 0) {
            for (int i = m_entries.m_size - 1; i >= 0; i--) {
                if (!m_entries[i].m_isDone) {
                    if (m_entries[i].m_resource->GetState() == RESOURCE_LOADING) {
                        loaded = false;
                        break;
                    }
                    m_entries[i].m_isDone = true;
                }
            }
        }
        if (loaded) {
            m_isLoaded = true;
            if (m_next != 0) {
                m_next->m_prev = m_prev;
                m_prev->m_next = m_next;
                m_prev = 0;
                m_next = 0;
            }
            while (m_waitingUsers.m_next != &m_waitingUsers) {
                ResourceUser* user = static_cast<ResourceUser*>(m_waitingUsers.PopFront());
                m_loadedUsers.PushFront(user);
                user->m_isLoaded = true;
                if (!user->m_deferOnLoaded) {
                    user->OnLoaded();
                    user->OnPostLoaded();
                }
            }
            return 0;
        }
        return 1;
    }
    return 0;
}

// 0x80064C40
bool ResourceSet::Unload() {
    if (m_entries.m_size != 0) {
        for (int i = m_entries.m_size - 1; i >= 0; i--) {
            if (m_entries[i].m_resource != 0) {
                m_entries[i].m_resource->Release();
            }
            m_entries[i].m_resource = 0;
        }
    }
    m_isStarted = false;
    m_isLoaded = false;
    if (m_next != 0) {
        m_next->m_prev = m_prev;
        m_prev->m_next = m_next;
        m_prev = 0;
        m_next = 0;
    }
    return true;
}

// 0x80064D00
bool ResourceSet::AddUser(ResourceUser* a_user) {
    m_idleUsers.PushBack(a_user);
    a_user->m_resourceSet = this;
    a_user->m_isLoaded = false;
    return true;
}

// 0x80064D30
void ResourceSet::RemoveUser(ResourceUser* a_user) {
    Unlink(a_user);
    a_user->m_prev = 0;
    a_user->m_next = 0;
    a_user->m_resourceSet = 0;
    a_user->m_isLoaded = false;
    if (m_loadedUsers.IsEmpty() && m_waitingUsers.IsEmpty() && m_isStarted) {
        Unload();
    }
}

inline void ResourceSet::Load() {
    for (unsigned int i = 0; i < m_entries.m_size; i++) {
        ResourceSetItem* item = &m_desc->m_items[i];
        ResourceType* type = GetResourceType(item->m_typeId);
        m_entries[i].m_isDone = false;
        // The name is passed again as the loader's argument, for files not read in pieces
        if (type != 0) {
            m_entries[i].m_resource = LoadResourceOfType(item->m_name, type, item->m_name);
        } else {
            m_entries[i].m_resource = LoadResource(item->m_name, item->m_name);
        }
        if (m_entries[i].m_resource == 0) {
            m_entries[i].m_isDone = true;
        }
    }
    m_isStarted = true;
    m_isLoaded = false;
    if (m_loadingList != 0 && m_next == 0) {
        m_loadingList->PushBack(this);
    }
}

// 0x80064E40
void ResourceSet::StartUser(ResourceUser* a_user) {
    Unlink(a_user);
    a_user->m_prev = 0;
    a_user->m_next = 0;
    if (m_isLoaded) {
        m_loadedUsers.PushFront(a_user);
        a_user->m_isLoaded = true;
        if (!a_user->m_deferOnLoaded) {
            a_user->OnLoaded();
            a_user->OnPostLoaded();
        }
    } else {
        m_waitingUsers.PushFront(a_user);
        if (!m_isStarted) {
            Load();
        }
    }
}

// 0x8006500C
void ResourceSet::StopUser(ResourceUser* a_user) {
    Unlink(a_user);
    a_user->m_prev = 0;
    a_user->m_next = 0;
    m_idleUsers.PushFront(a_user);
    a_user->m_isLoaded = false;
    if (m_loadedUsers.IsEmpty() && m_waitingUsers.IsEmpty()) {
        Unload();
    }
}

// 0x80065128
void* ResourceSet::GetData(int a_index) {
    if (a_index >= 0 && a_index < (int)m_entries.m_size && m_entries.m_data[a_index].m_resource != 0) {
        return m_entries.m_data[a_index].m_resource->GetData();
    }
    return 0;
}

// 0x80065178
void ResourceUser::OnLoaded() {}
