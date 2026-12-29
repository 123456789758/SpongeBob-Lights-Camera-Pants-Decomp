// The file name is made up (the original's isn't known).
// Game objects: the groups they're put in, and GameObject: setting it up and freeing it, its parts,
// the zones it's in, and the world's lists. GameObject is a real name (a script type); the other
// names are made up, and unknown things keep their address names.
#include "engine/objects/GameObject.h"
#include "engine/macros.h"
#include "engine/objects/parts/IRenderPart.h"
#include "engine/objects/parts/Module.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/objects/parts/IMove.h"
#include "engine/physics/CollisionObject.h"
#include "engine/files/ResourceSystem.h"
#include "engine/util/SharedString.h"
#include "engine/world/World.h"
#include "engine/world/Zone.h"
#include "engine/sound/SoundManager.h"
#include "engine/objects/parts/IAware.h"
#include <string.h>

// 0x80021D14
ObjectGroup::ObjectGroup(const String& a_name) : m_name(a_name) {
    m_prev = 0;
    m_next = 0;
}

// 0x80021D68
bool ObjectGroup::Add(GameObject* a_object) {
    if (m_objects.Find(a_object) == -1) {
        m_objects.Add(a_object);
    }
    a_object->m_group = this;
    return true;
}

// 0x80021E2C
bool ObjectGroup::Remove(GameObject* a_object) {
    m_objects.RemoveAt(m_objects.Find(a_object));
    a_object->m_group = 0;
    if (m_objects.m_size == 0) {
        delete this;
    }
    return true;
}

// 0x80021F3C
GameObject::GameObject(const GameObjectHandle& a_handle, int a_typeFlags) {
    m_handle = a_handle;
    m_typeFlags = a_typeFlags | TYPE_FLAG_GAME_OBJECT;
    m_flags = 0;
    m_zoneCount = 0;
    m_world = 0;
    m_frame = 0;
    m_script = 0;
    m_move = 0;
    m_collide = 0;
    m_animate = 0;
    m_think = 0;
    m_render = 0;
    m_hierarchy = 0;
    m_aware = 0;
    m_sound = 0;
    m_group = 0;
}

// 0x80022004
GameObject::~GameObject() {}

// 0x8002207C
void GameObject::Destroy() {
    if (m_group != 0) {
        m_group->Remove(this);
    }
    SetZones(0, 0);
    RemoveFromGlobalList(true);
    ReleaseSound();
    ReleaseHierarchy();
    ReleaseScript();
    ReleaseMove();
    ReleaseCollide();
    ReleaseAnimate();
    ReleaseThink();
    ReleaseRender();
    DestroyAware();
    if (m_world != 0) {
        m_world->RemoveObject(this);
        m_world = 0;
    }
    FreeGameObjectHandle(this);
    if (m_frame != 0) {
        RwFrameDestroy(m_frame);
        m_frame = 0;
    }
    DropResources();
    delete this;
}

// 0x80022270
bool GameObject::Init(World* a_world, ObjectData* a_data) {
    m_world = a_world;
#if FIX_BUGS
    if (a_data != 0) {
        m_name = a_data->m_name;
        TakeResources(m_world->GetPackResources(a_data->m_packIndex));
    }
#else
    m_name = a_data->m_name;
    TakeResources(m_world->GetPackResources(a_data->m_packIndex));
#endif
    m_frame = RwFrameCreate();
    //! @bug: a_data is checked only here, after it's been read. Nothing uses this: every object is
    //! made from data
    if (a_data != 0) {
        RwMatrixTag matrix;
        memcpy(&matrix, &a_data->m_matrix, sizeof(matrix));
        RwFrameTransform(m_frame, &matrix, 0);
    }
    m_flags = 0;
    return true;
}

// 0x80022308
void GameObject::AddToUpdateLists() {
    // Not until all its zones have added their objects
    if (m_zoneCount > 0) {
        for (int i = 0; i < m_zoneCount; i++) {
            if ((m_zones[i]->m_flags & ZONE_UPDATING) != ZONE_UPDATING) {
                return;
            }
        }
    }
    if (m_isLoaded) {
        if (m_think != 0 && m_think->ListLink::m_next == 0) {
            AddPartToList(m_think, &m_world->m_thinkParts);
        }
        if (m_move != 0 && m_move->ListLink::m_next == 0) {
            AddPartToList(m_move, &m_world->m_moveParts);
        }
        if (m_animate != 0 && m_animate->ListLink::m_next == 0) {
            AddPartToList(m_animate, &m_world->m_animateParts);
        }
        if (m_render != 0 && m_render->ListLink::m_next == 0) {
            AddPartToList(m_render, &m_world->m_renderParts);
        }
    }
}

// 0x80022410
void GameObject::RemoveFromUpdateLists() {
    if (m_think != 0 && m_think->ListLink::m_next != 0) {
        RemovePartFromList(m_think);
    }
    if (m_move != 0 && m_move->ListLink::m_next != 0) {
        RemovePartFromList(m_move);
    }
    if (m_animate != 0 && m_animate->ListLink::m_next != 0) {
        RemovePartFromList(m_animate);
    }
    if (m_render != 0 && m_render->ListLink::m_next != 0) {
        RemovePartFromList(m_render);
    }
}

// 0x800224B4
bool GameObject::Load() {
    if ((m_flags & OBJECT_LOADED) != OBJECT_LOADED) {
        m_flags |= OBJECT_LOADED;
        return LoadResources();
    }
    return true;
}

// 0x80022500
bool GameObject::Unload() {
    if ((m_flags & OBJECT_LOADED) == OBJECT_LOADED) {
        if (m_aware != 0) {
            m_aware->Deactivate();
        }
        ReleaseAnimate();
        if (m_collide != 0) {
            m_collide->Deactivate();
        }
        if (m_hierarchy != 0) {
            m_hierarchy->Deactivate();
        }
        if (m_render != 0) {
            m_render->Deactivate();
        }
        if (m_move != 0) {
            m_move->Deactivate();
        }
        if (m_think != 0) {
            m_think->Deactivate();
        }
        if (m_script != 0) {
            m_script->Deactivate();
        }
        if (m_sound != 0) {
            m_sound->Deactivate();
        }
        m_flags &= ~OBJECT_LOADED;
        RemoveFromUpdateLists();
        return UnloadResources();
    }
    return true;
}

// 0x80022650
void GameObject::OnLoaded() {
    if (m_aware != 0) {
        m_aware->Activate();
    }
    if (m_move != 0) {
        m_move->Activate();
    }
    if (m_render != 0) {
        m_render->Activate();
    }
    if (m_collide != 0) {
        m_collide->Activate();
    }
    if (m_animate != 0) {
        m_animate->Activate();
    }
    if (m_think != 0) {
        m_think->Activate();
    }
    if (m_sound != 0) {
        m_sound->Activate();
    }
}

// 0x8002273C
void GameObject::OnPostLoaded() {
    if (m_hierarchy != 0) {
        m_hierarchy->Activate();
    }
    if (m_script != 0) {
        m_script->Activate();
    }
    AddToUpdateLists();
}

// 0x800227B0
void GameObject::SetVisible(bool a_show) {
    bool shown = (m_flags & OBJECT_SHOWN) != 0;
    if (a_show && !shown) {
        m_flags |= OBJECT_SHOWN;
        AddToUpdateLists();
    } else if (!a_show && shown) {
        m_flags &= ~OBJECT_SHOWN;
        RemoveFromUpdateLists();
    } else {
        return;
    }
    if (m_aware != 0) {
        m_aware->SetVisible(a_show);
    }
    if (m_script != 0) {
        m_script->SetVisible(a_show);
    }
    if (m_sound != 0) {
        m_sound->SetVisible(a_show);
    }
}

// 0x800228B4
void GameObject::ReleaseScript() {
    if (m_script != 0) {
        m_script->Release();
        m_script = 0;
    }
}

// 0x80022900
void GameObject::ReleaseMove() {
    if (m_move != 0) {
        m_move->Release();
        m_move = 0;
    }
}

// 0x8002294C
void GameObject::ReleaseCollide() {
    if (m_collide != 0) {
        m_collide->Release();
        m_collide = 0;
    }
}

// 0x80022998
void GameObject::ReleaseAnimate() {
    if (m_animate != 0) {
        m_animate->Release();
        m_animate = 0;
    }
}

// 0x800229E4
void GameObject::ReleaseThink() {
    if (m_think != 0) {
        m_think->Release();
        m_think = 0;
    }
}

// 0x80022A30
void GameObject::ReleaseRender() {
    if (m_render != 0) {
        m_render->Release();
        m_render = 0;
    }
}

// 0x80022A7C
void GameObject::ReleaseHierarchy() {
    if (m_hierarchy != 0) {
        m_hierarchy->Release();
        m_hierarchy = 0;
    }
}

// 0x80022AC8
void GameObject::DestroyAware() {
    if (m_aware != 0) {
        m_aware->Release();
        m_aware = 0;
    }
}

// 0x80022B14
void GameObject::ReleaseSound() {
    if (m_sound != 0) {
        m_sound->Release();
        m_sound = 0;
    }
}

// 0x80022B60
void GameObject::SetMove(IMove* a_move) {
    ReleaseMove();
    m_move = a_move;
    if (m_move != 0) {
        if (m_isLoaded) {
            m_move->Activate();
        }
        if ((m_flags & OBJECT_SHOWN) == OBJECT_SHOWN) {
            m_move->SetVisible(true);
        }
    }
}

// 0x80022C0C
void GameObject::SetAnimate(IAnimate* a_animate) {
    ReleaseAnimate();
    m_animate = a_animate;
    if (m_animate != 0) {
        if (m_isLoaded) {
            m_animate->Activate();
        }
        if ((m_flags & OBJECT_SHOWN) == OBJECT_SHOWN) {
            m_animate->SetVisible(true);
        }
    }
}

// 0x80022CB8
void GameObject::SetThink(IThink* a_think) {
    ReleaseThink();
    m_think = a_think;
    if (m_think != 0) {
        if (m_isLoaded) {
            m_think->Activate();
        }
        if ((m_flags & OBJECT_SHOWN) == OBJECT_SHOWN) {
            m_think->SetVisible(true);
        }
    }
}

// 0x80022D64
IScript* GameObject::GetOrCreateScript() {
    if (m_script == 0) {
        SetScript(CreateIScript(this, 0, 0));
    }
    return m_script;
}

// 0x80022E30
IHierarchy* GameObject::GetOrCreateHierarchy() {
    if (m_hierarchy == 0) {
        SetHierarchy(CreateHierarchy(this));
    }
    return m_hierarchy;
}

// 0x80022EF4
ISound* GameObject::GetOrCreateSound() {
    if (m_sound == 0) {
        SetSound(CreateISound(m_world->m_sounds, this, 0));
    }
    return static_cast<ISound*>(m_sound);
}

// 0x80022FC8
bool GameObject::RemoveFromGlobalList(bool a_update) {
    if ((m_flags & OBJECT_GLOBAL) == OBJECT_GLOBAL && m_world != 0) {
        unsigned int index = m_world->m_globalObjects.Find(this);
        if (index != -1) {
            m_world->m_globalObjects.RemoveAt(index);
        }
        m_flags &= ~OBJECT_GLOBAL;
        if (a_update) {
            if (!IsInLoadedZone(false) && (m_flags & OBJECT_LOADED) == OBJECT_LOADED) {
                Unload();
            }
            if (!IsInShownZone(false) && (m_flags & OBJECT_SHOWN) == OBJECT_SHOWN) {
                SetVisible(false);
            }
        }
        return true;
    }
    return false;
}

// 0x80023128
bool GameObject::AddToGlobalList(bool a_update) {
    if ((m_flags & OBJECT_GLOBAL) != OBJECT_GLOBAL && m_world != 0) {
        m_world->m_globalObjects.Add(this);
        m_flags |= OBJECT_GLOBAL;
        SetZones(0, 0);
        if (a_update && (m_flags & OBJECT_LOADED) != OBJECT_LOADED) {
            SetPriorityLoading(true);
            Load();
            SetPriorityLoading(false);
        }
        if (a_update && (m_flags & OBJECT_SHOWN) != OBJECT_SHOWN) {
            SetVisible(true);
        }
        return true;
    }
    return true;
}

// 0x80023250
bool GameObject::SetZones(Zone* const* a_zones, int a_count) {
    int leftCount = 0;
    int enteredCount = 0;
    int left[2];
    int entered[2];
    int i;
    int j;

#if AVOID_UB
    // there's only room for two zones
    if (a_count > ARRAY_SIZE(m_zones)) {
        a_count = ARRAY_SIZE(m_zones);
    }
#endif
    if (m_hierarchy != 0) {
        IHierarchy* child = m_hierarchy->GetFirstChild();
        while (child != 0) {
            IHierarchy* next = child->GetNextSibling();
            child->GetOwner()->SetZones(a_zones, a_count);
            child = next;
        }
    }
    for (i = 0; i < m_zoneCount; i++) {
        for (j = 0; j < a_count; j++) {
            if (m_zones[i] == a_zones[j]) {
                break;
            }
        }
        if (j == a_count) {
            left[leftCount++] = i;
        }
    }
    for (i = 0; i < a_count; i++) {
        for (j = 0; j < m_zoneCount; j++) {
            if (m_zones[j] == a_zones[i]) {
                break;
            }
        }
        if (j == m_zoneCount) {
            entered[enteredCount++] = i;
        }
    }
    for (i = 0; i < leftCount; i++) {
        m_zones[left[i]]->RemoveObject(this);
    }
    for (i = 0; i < enteredCount; i++) {
        a_zones[entered[i]]->AddObject(this);
    }
    m_zoneCount = a_count;
    memcpy(m_zones, a_zones, a_count * sizeof(Zone*));
    bool wanted = IsInLoadedZone(false);
    if (wanted && (m_flags & OBJECT_LOADED) != OBJECT_LOADED) {
        SetPriorityLoading(true);
        Load();
        SetPriorityLoading(false);
    } else if (!wanted && (m_flags & OBJECT_LOADED) == OBJECT_LOADED) {
        Unload();
    }
    wanted = IsInShownZone(false);
    if (wanted && (m_flags & OBJECT_SHOWN) != OBJECT_SHOWN) {
        SetVisible(true);
    } else if (!wanted && (m_flags & OBJECT_SHOWN) == OBJECT_SHOWN) {
        SetVisible(false);
    }
    return true;
}

// Puts a part at the end of a list, noting the time
inline void GameObject::PushPart(IThink* a_part, ListLink* a_list) {
    a_part->IThinkBase::m_lastUpdateTime = m_world->m_timeMs;
    a_part->ListLink::m_prev = a_list->m_prev;
    a_part->ListLink::m_next = a_list;
    a_list->m_prev->m_next = a_part;
    a_list->m_prev = a_part;
}

// 0x80023528
bool GameObject::AddPartToList(IThink* a_part, ListLink* a_list) {
    if ((a_part->m_updateFlags & UPDATE_IN_SHOWN_ZONE) != 0 && IsInShownZone(true)) {
        PushPart(a_part, a_list);
        return true;
    }
    if ((a_part->m_updateFlags & UPDATE_IN_LOADED_ZONE) != 0 && IsInLoadedZone(true)) {
        PushPart(a_part, a_list);
        return true;
    }
    if ((a_part->m_updateFlags & UPDATE_ALWAYS) != 0) {
        PushPart(a_part, a_list);
        return true;
    }
    return false;
}

// 0x80023698
bool GameObject::RemovePartFromList(IThink* a_part) {
    if (m_isLoaded) {
        if ((a_part->m_updateFlags & UPDATE_IN_SHOWN_ZONE) != 0 && IsInShownZone(true)) {
            return false;
        }
        if ((a_part->m_updateFlags & UPDATE_IN_LOADED_ZONE) != 0 && IsInLoadedZone(true)) {
            return false;
        }
        if ((a_part->m_updateFlags & UPDATE_ALWAYS) != 0) {
            return false;
        }
    }
    a_part->ListLink::m_next->m_prev = a_part->ListLink::m_prev;
    a_part->ListLink::m_prev->m_next = a_part->ListLink::m_next;
    a_part->ListLink::m_prev = 0;
    a_part->ListLink::m_next = 0;
    return true;
}

// 0x80023760
bool GameObject::IsInLoadedZone(bool a_ready) {
    if ((m_flags & OBJECT_GLOBAL) == OBJECT_GLOBAL) {
        return true;
    }
    if (a_ready) {
        for (int i = 0; i < m_zoneCount; i++) {
            if ((m_zones[i]->m_flags & ZONE_LOADED) == ZONE_LOADED && m_zones[i]->m_isLoaded) {
                return true;
            }
        }
    } else {
        for (int i = 0; i < m_zoneCount; i++) {
            if ((m_zones[i]->m_flags & ZONE_LOADED) == ZONE_LOADED) {
                return true;
            }
        }
    }
    return false;
}

// 0x80023800
bool GameObject::IsInShownZone(bool a_ready) {
    if ((m_flags & OBJECT_GLOBAL) == OBJECT_GLOBAL) {
        return true;
    }
    if (a_ready) {
        for (int i = 0; i < m_zoneCount; i++) {
            if ((m_zones[i]->m_flags & ZONE_SHOWN) == ZONE_SHOWN && m_zones[i]->m_isLoaded) {
                return true;
            }
        }
    } else {
        for (int i = 0; i < m_zoneCount; i++) {
            if ((m_zones[i]->m_flags & ZONE_SHOWN) == ZONE_SHOWN) {
                return true;
            }
        }
    }
    return false;
}

// 0x800238A0
void GameObject::RefreshLights() {
    if (m_render != 0) {
        m_render->m_findLights = true;
    }
    if (m_hierarchy != 0) {
        for (IHierarchy* child = m_hierarchy->GetFirstChild(); child != 0;
             child = child->GetNextSibling()) {
            child->GetOwner()->RefreshLights();
        }
    }
}

// 0x80023934
void GameObject::SetRenderEnabled(bool a_enabled) {
    if (m_render != 0) {
        m_render->Enable(a_enabled);
    }
    if (m_hierarchy != 0) {
        for (IHierarchy* child = m_hierarchy->GetFirstChild(); child != 0;
             child = child->GetNextSibling()) {
            child->GetOwner()->SetRenderEnabled(a_enabled);
        }
    }
}

// 0x80023B6C
void GameObject::SetTint(bool a_on, unsigned char* a_rgba) {
    if (m_render != 0 && m_render->GetType() <= 2) {
        m_render->SetTint(a_on, a_rgba);
    }
    if (m_hierarchy != 0) {
        for (IHierarchy* child = m_hierarchy->GetFirstChild(); child != 0;
             child = child->GetNextSibling()) {
            child->GetOwner()->SetTint(a_on, a_rgba);
        }
    }
}
