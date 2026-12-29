// The file name is made up (the original's isn't known).
// IAware, an object's awareness part: it publishes the object in groups and looks for the objects
// published in others, within a range and a view cone. Then the manager and the script functions.
// The gmf functions' names are real (scripts); the other names are made up, and the functions whose
// purpose is unknown keep their address names.
#include "engine/objects/parts/IAware.h"
#include "engine/objects/parts/IAwareLib.h"
#include "engine/macros.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>
#include <new>

// 0x8002EB70
IAware::~IAware() {}

// 0x8002EBCC
void IAware::SetVisible(bool a_isShown) {
    IAwareManager* manager = m_manager;
    if (manager != 0) {
        if (a_isShown && !m_isPublished) {
            manager->Publish(this);
        } else if (m_isPublished && !a_isShown) {
            manager->Unpublish(this);
        }
        m_isPublished = a_isShown;
    }
}

// The data an awareness part is made from
struct IAwareData {
    /* 0x00 */ unsigned int m_publishGroups;
    /* 0x04 */ unsigned int m_lookGroups;
    /* 0x08 */ float m_range;
    /* 0x0C */ float m_viewAngle;
    /* 0x10 */ float m_seenAngle;
};

// 0x8002EC4C
IAware* CreateIAware(GameObject* a_object, void* a_data) {
    IAwareData* data = (IAwareData*)a_data;
    IAware* part = (IAware*)MemAlloc(sizeof(IAware), 0);
    new (part) IAware;
    part->SetOwner(a_object);
    part->m_publishGroups = data->m_publishGroups;
    part->m_lookGroups = data->m_lookGroups;
    part->m_range = data->m_range;
    part->m_viewAngle = data->m_viewAngle;
    part->m_seenAngle = data->m_seenAngle;
    return part;
}

// 0x8002ED48
void IAware::Release() {
    if (m_manager != 0) {
        m_manager->Remove(this);
    }
    this->~IAware();
    MemFree(this);
}

// 0x8002EDA4
void IAware::QueueLook(bool a_everyFrame) {
    IAwareManager* manager = m_manager;
    if (manager == 0) {
        return;
    }
    if (ListLink::m_next != 0) {
        return;
    }
    if (a_everyFrame) {
        PushBack(&manager->m_everyFrameList);
        return;
    }
    PushBack(&manager->m_lookQueue);
}

// 0x8002EE3C
void IAware::LookNow() {
    if (m_manager != 0) {
        m_manager->Look(this);
    }
}

// 0x8002EE6C
IAwareManager::IAwareManager() : m_nodePool(0x20), m_seenListPool(0x10) {
    m_freeSeenLists = 0;
    m_looksPerFrame = 2;
    unk1CC = 0;
}

// 0x8002EF20
IAwareManager::~IAwareManager() {
    // Takes every part out of every group
    for (int i = 0; i < ARRAY_SIZE(m_groups); i++) {
        AvlTreeIterator<IAware*> it;
        for (;;) {
            it.Begin(&m_groups[i]);
            if (!it.IsValid()) {
                break;
            }
            IAwareTree::Node* node = it.Get();
            Remove(node->m_value);
        }
    }
    IAwareSeenList* list;
    while ((list = m_freeSeenLists) != 0) {
        m_freeSeenLists = list->m_next;
        list->~IAwareSeenList();
    }
}

// Returns NULL if the list is empty
static inline IAware* PopFront(ListLink* a_list) {
    ListLink* link = a_list->m_next;
    if (link == a_list) {
        return 0;
    }
    link->m_next->m_prev = link->m_prev;
    link->m_prev->m_next = link->m_next;
    link->m_prev = 0;
    link->m_next = 0;
    return static_cast<IAware*>(link);
}

// 0x8002F1D4
void IAwareManager::Update() {
    IAware* part;
    int looks = m_looksPerFrame;
    while (looks-- != 0 && (part = PopFront(&m_lookQueue)) != 0) {
        Look(part);
    }
    while ((part = PopFront(&m_everyFrameList)) != 0) {
        Look(part);
    }
}

// 0x8002F2D4
void IAwareManager::Publish(IAware* a_part) {
    int group = 0;
    for (int mask = a_part->m_publishGroups; mask != 0; mask >>= 1, group++) {
        if (mask & 1) {
            m_groups[group].Insert(NewNode(a_part));
        }
    }
}

// 0x8002F354
void IAwareManager::Unpublish(IAware* a_part) {
    int group = 0;
    for (int mask = a_part->m_publishGroups; mask != 0; mask >>= 1, group++) {
        if (mask & 1) {
            IAwareTree::Node* node = m_groups[group].Find(a_part);
            if (node != 0) {
                m_groups[group].Remove(node);
                FreeNode(node);
            }
        }
    }
}

// The cosine of half a cone's angle in degrees
static inline float GetHalfConeCos(short a_angle) {
    return cos(0.017453292f * (0.5f * a_angle));
}

// 0x8002F3E8
void IAwareManager::Look(IAware* a_part) {
    IAwareSeenList* seen = a_part->m_seenList;
    if (seen == 0) {
        seen = NewSeenList();
    }
    seen->m_seen.Resize(0);
    a_part->m_seenList = seen;
    GameObject* object = a_part->IComponent::GetOwner();
    RwMatrixTag* matrix = RwFrameGetLTM(object->m_frame);
    float rangeSq = a_part->m_range * a_part->m_range;
    Vector3 pos(matrix->pos);
    Vector3 at(matrix->at);
    int mask = a_part->m_lookGroups;
    for (int group = 0; mask != 0; mask >>= 1, group++) {
        if (!(mask & 1)) {
            continue;
        }
        for (AvlTreeIterator<IAware*> it(&m_groups[group]); it.IsValid(); it.Next()) {
            IAwareTree::Node* node = it.Get();
            GameObject* other = node->m_value->IComponent::GetOwner();
            if (other == object || !other->m_isLoaded) {
                continue;
            }
            RwMatrixTag* otherMatrix = RwFrameGetLTM(other->m_frame);
            Vector3 otherAt(otherMatrix->at);
            Vector3 toOther(otherMatrix->pos.x - pos.x, otherMatrix->pos.y - pos.y, otherMatrix->pos.z - pos.z);
            float dist = Dot(toOther, toOther);
            if (dist < rangeSq) {
                dist = sqrtf(dist);
                if (dist == 0.0f) {
                    toOther.x = toOther.y = toOther.z = 0.0f;
                }
                //! @bug: at distance 0 toOther becomes 0 * (1 / 0) = NaN, so both cone tests pass. No effect in
                //! the game: all cones are 360 degrees
#if AVOID_UB || FIX_BUGS
                // no direction to divide out when they're in the same place (without FIX_BUGS both cone
                // tests then pass)
                if (dist != 0.0f) {
                    toOther *= 1.0f / dist;
                }
#else
                toOther *= 1.0f / dist;
#endif
                // It must be in the looker's view cone, and the looker in its cone
                float cosAt = Dot(at, toOther);
#if AVOID_UB && !FIX_BUGS
                if (dist != 0.0f && cosAt < GetHalfConeCos(a_part->m_viewAngle))
#else
                if (cosAt < GetHalfConeCos(a_part->m_viewAngle))
#endif
                {
                    continue;
                }
#if AVOID_UB && !FIX_BUGS
                if (dist != 0.0f && Dot(otherAt, -toOther) < GetHalfConeCos(node->m_value->m_seenAngle))
#else
                if (Dot(otherAt, -toOther) < GetHalfConeCos(node->m_value->m_seenAngle))
#endif
                {
                    continue;
                }
                IAwareSeen& entry = seen->m_seen.AddNew();
                entry.m_object = other;
                entry.m_group = 1 << group;
                entry.m_distance = dist;
                entry.m_cosAngle = cosAt;
            }
        }
    }
}

// 0x8002FAB0
void SetIAwareManager(void* a_manager, IComponent* a_part) {
    IAware* part = static_cast<IAware*>(a_part);
    if (part->m_manager != 0) {
        return;
    }
    part->m_manager = (IAwareManager*)a_manager;
}

// 0x8002FAC4
void IAwareManager::Remove(IAware* a_part) {
    if (a_part->m_manager != this) {
        return;
    }
    if (a_part->ListLink::m_next != 0) {
        a_part->ListLink::m_next->m_prev = a_part->ListLink::m_prev;
        a_part->ListLink::m_prev->m_next = a_part->ListLink::m_next;
        a_part->ListLink::m_prev = 0;
        a_part->ListLink::m_next = 0;
    }
    if (a_part->m_seenList != 0) {
        FreeSeenList(a_part->m_seenList);
        a_part->m_seenList = 0;
    }
    if (a_part->m_isPublished) {
        Unpublish(a_part);
        a_part->m_isPublished = false;
    }
    a_part->m_manager = 0;
}

// 0x8002FBB4
IAwareSeenList* IAwareManager::NewSeenList() {
    IAwareSeenList* list = m_freeSeenLists;
    if (list != 0) {
        m_freeSeenLists = list->m_next;
        list->m_seen.Resize(0);
        return list;
    }
    IAwareSeenList* created = (IAwareSeenList*)m_seenListPool.Alloc();
    new (created) IAwareSeenList;
    return created;
}

// 0x8002FC60
void IAwareManager::FreeSeenList(IAwareSeenList* a_list) {
    a_list->m_next = m_freeSeenLists;
    m_freeSeenLists = a_list;
}

// 0x8002FC70
IAwareTree::Node* IAwareManager::NewNode(IAware* a_part) {
    IAwareTree::Node* node = (IAwareTree::Node*)m_nodePool.Alloc();
    new (node) IAwareTree::Node;
    node->m_value = a_part;
    return node;
}

// 0x8002FCE0
void IAwareManager::FreeNode(IAwareTree::Node* a_node) {
    m_nodePool.Free(a_node);
}

// Named after their script functions (real); the gmf prefix is made up

// 0x8002FCF8
// IAwareDestroy(): releases the object's awareness part
int gmfIAwareDestroy(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0) {
        object->DestroyAware();
    }
    return GM_OK;
}

// 0x8002FD40
// IAwareSetPublish(groups): sets the groups the object's awareness part is published in
int gmfIAwareSetPublish(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    int groups = a_thread->ParamInt(0);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0) {
        IAware* part = object->m_aware;
        if (part != 0) {
            if (part->m_manager != 0 && part->m_isPublished) {
                // Publishes it again in the new groups
                part->m_manager->Unpublish(part);
                part->m_publishGroups = groups;
                part->m_manager->Publish(part);
            } else {
                part->m_publishGroups = groups;
            }
        }
    }
    return GM_OK;
}

// 0x8002FEDC
// IAwareGetPublish(): the groups the object's awareness part is published in
int gmfIAwareGetPublish(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0) {
        if (object->m_aware != 0) {
            a_thread->PushInt(object->m_aware->m_publishGroups);
        }
    }
    return GM_OK;
}

gmFunctionEntry s_IAwareLib[] = {
    {"IAwareDestroy", gmfIAwareDestroy},
    {"IAwareSetPublish", gmfIAwareSetPublish},
    {"IAwareGetPublish", gmfIAwareGetPublish},
};

// 0x8002FF44
void BindIAwareLib(gmMachine* a_machine, int a_type) {
    a_machine->RegisterTypeLibrary(a_type, s_IAwareLib, ARRAY_SIZE(s_IAwareLib));
}
