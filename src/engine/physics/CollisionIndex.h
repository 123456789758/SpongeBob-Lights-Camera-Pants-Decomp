#ifndef ENGINE_COLLISIONINDEX_H
#define ENGINE_COLLISIONINDEX_H

// The file name is made up (the original's isn't known).
// The spatial index of collidable objects (CollisionIndex.cpp) and its free list. The names are made
// up; unknown things keep their address names.

#include "engine/physics/IndexEntry.h"
#include "engine/physics/EntryTable.h"
#include "engine/physics/KdTree.h"
#include "engine/memory/EngineHeap.h"

// What a collision world files an index under: a number, in the game a zone's address
typedef unsigned int CollisionKey;

// A free list over a pool of blocks of one size (a freed block's first word links it to the next):
// the spatial index's entries, the script parts (IScript.cpp)
struct FreeList {
    FreeList(int a_size, int a_count) : m_pool(a_size, a_count) { m_free = 0; }
    // 0x800087C8
    ~FreeList() {
        m_free = 0;
        m_pool.Clear();
    }

    void* Alloc() {
        void* block = m_free;
        if (m_free != 0) {
            m_free = *(void**)block;
        } else {
            block = m_pool.Alloc();
        }
        return block;
    }

    void Free(void* a_block) {
        if (a_block != 0) {
            *(void**)a_block = m_free;
            m_free = a_block;
        }
    }

    /* 0x00 */ void* m_free;
    /* 0x04 */ BlockPool m_pool;
};

// The spatial index (kept in the world's list through the link it starts with)
class CollisionIndex : public ListLink {
public:
    CollisionIndex(CollisionKey a_key, const Vector3& a_min, const Vector3& a_max);
    virtual ~CollisionIndex();
    virtual void Add(CollisionObject* a_object);
    virtual bool Remove(CollisionObject* a_object);
    virtual bool Update(CollisionObject* a_object);
    virtual bool QueryBox(const Vector3* a_center, const Vector3* a_extent, const QueryFilter* a_filter,
                          Array<CollisionObject*>* a_results);
    virtual bool QuerySegment(const Vector3* a_start, const Vector3* a_end, const QueryFilter* a_filter,
                              Array<CollisionObject*>* a_results);

    /* 0x0C */ EntryTable<IndexEntry> m_entries;
    /* 0x18 */ FreeList m_entryPool;
    /* 0x30 */ CollisionKey m_key;
    /* 0x34 */ KdTree<IndexEntry> m_tree;
};

#endif
