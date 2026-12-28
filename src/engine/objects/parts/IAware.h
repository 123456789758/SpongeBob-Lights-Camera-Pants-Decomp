#ifndef ENGINE_IAWARE_H
#define ENGINE_IAWARE_H

#include "engine/util/AvlTree.h"
#include "engine/objects/GameObject.h"
#include "engine/memory/EngineHeap.h"

// The file name is made up (the original's isn't known).
// Awareness (IAware.cpp): IAware, an object's part that publishes it in some of 32 groups and
// looks for the objects published in others, and the manager of the groups. The names are made up;
// unknown things keep their address names.

class IAware;

// An object seen
struct IAwareSeen {
    /* 0x00 */ GameObjectHandle m_object;  // the object
    /* 0x04 */ unsigned int m_group;      // the group it was seen in: an AWARE_ flag
    /* 0x08 */ float m_distance;             // its distance
    /* 0x0C */ float m_cosAngle;       // the cosine of its angle from the way the looker faces
};

// What a part saw last. Unused ones are kept on the manager's free list.
struct IAwareSeenList {
    IAwareSeenList() { m_next = 0; }
    ~IAwareSeenList() {}

    /* 0x00 */ Array<IAwareSeen> m_seen;
    /* 0x10 */ IAwareSeenList* m_next;
};

// A free list over a pool of blocks of T
template <class T>
struct FreePool {
    FreePool(int a_count) : m_blocks(sizeof(T), a_count) { m_free = 0; }
    ~FreePool() {
        m_free = 0;
        m_blocks.Clear();
    }
    T* Alloc() {
        T* block = m_free;
        if (block != 0) {
            m_free = *(T**)block;
        } else {
            block = (T*)m_blocks.Alloc();
        }
        return block;
    }
    void Free(T* a_block) {
        if (a_block == 0) {
            return;
        }
        *(T**)a_block = m_free;
        m_free = a_block;
    }

    /* 0x00 */ T* m_free;
    /* 0x04 */ BlockPool m_blocks;
};

typedef AvlTree<IAware*> IAwareTree;

// A list's head: empty, it points at itself
struct IAwareList : public ListLink {
    IAwareList() {
        m_next = this;
        m_prev = this;
    }
};

// The awareness manager: a tree of the parts published in each group, and the parts waiting to look
class IAwareManager {
public:
    IAwareManager();
    virtual ~IAwareManager();

    // Lets the waiting parts look
    void Update();
    void Publish(IAware* a_part);
    void Unpublish(IAware* a_part);
    void Look(IAware* a_part);
    // Takes a part out of everything
    void Remove(IAware* a_part);
    IAwareSeenList* NewSeenList();
    void FreeSeenList(IAwareSeenList* a_list);
    IAwareTree::Node* NewNode(IAware* a_part);
    void FreeNode(IAwareTree::Node* a_node);

    /* 0x04 */ FreePool<IAwareTree::Node> m_nodePool;
    /* 0x1C */ FreePool<IAwareSeenList> m_seenListPool;
    /* 0x34 */ IAwareSeenList* m_freeSeenLists;
    /* 0x38 */ IAwareList m_lookQueue;       // m_looksPerFrame of these look each frame
    /* 0x40 */ IAwareList m_everyFrameList;  // all of these look each frame
    /* 0x48 */ IAwareTree m_groups[32];
    /* 0x1C8 */ int m_looksPerFrame;
    /* 0x1CC */ int unk1CC;                  // set to 0, never read
};

// The groups of IAware::m_publishGroups and m_lookGroups: AWARE_ flags. The other 29 are never used.
enum {
    AWARE_PLAYER = 1,        // the players (and a few other characters) are in it; nothing looks for it
    AWARE_INTERACTABLE = 2,  // players look for it, to highlight and use things; nothing is published in it
    AWARE_JELLYFISH = 4      // the Tide Piper's netters look for it (a few jail objects are in it too)
};

// An object's awareness part
class IAware : public IComponent, public ListLink {
public:
    IAware() {
        ListLink::m_prev = 0;
        ListLink::m_next = 0;
        m_manager = 0;
        m_seenList = 0;
        m_publishGroups = 0;
        m_lookGroups = 0;
        m_viewAngle = 360;
        m_seenAngle = 360;
        m_range = 1.0f;
        m_isPublished = false;
    }
    virtual ~IAware();
    virtual void Release();
    // Publishes the part when shown, unpublishes it when hidden
    virtual void SetVisible(bool a_isShown);

    // Queues a look, every frame or when its turn comes
    void QueueLook(bool a_everyFrame);
    // Looks now
    void LookNow();
    void PushBack(ListLink* a_list) {
        ListLink::m_prev = a_list->m_prev;
        ListLink::m_next = a_list;
        a_list->m_prev->m_next = this;
        a_list->m_prev = this;
    }

    /* 0x10 */ float m_range;                 // how far it sees
    /* 0x14 */ short m_viewAngle;             // its view cone, in degrees
    /* 0x16 */ short m_seenAngle;             // the cone it can be seen from, in degrees
    /* 0x18 */ unsigned int m_publishGroups;  // AWARE_ flags
    /* 0x1C */ unsigned int m_lookGroups;     // AWARE_ flags
    /* 0x20 */ IAwareManager* m_manager;
    /* 0x24 */ IAwareSeenList* m_seenList;        // what it saw last
    /* 0x28 */ bool m_isPublished;
};

#endif
