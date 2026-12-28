#ifndef ENGINE_COLLISIONWORLD_H
#define ENGINE_COLLISIONWORLD_H

// The file name is made up (the original's isn't known).
// The collision world (CollisionWorld.cpp) and the hash table it keys its spatial indexes by. The
// names are made up; unknown things keep their address names.

#include "engine/physics/CollisionIndex.h"
#include "engine/memory/EngineHeap.h"
#include "engine/physics/Transform.h"
#include "engine/physics/MovingCollisionMesh.h"
#include "engine/physics/CollisionTrigger.h"

// Room for a table's node
static inline void* AllocNode(unsigned int a_size) { return MemAlloc(a_size, 0); }

// A hash table: a power-of-two number of buckets, each a chain of nodes from the engine heap kept in
// key order
template <class Key, class Value>
struct SortedHashTable {
    struct Node {
        /* 0x00 */ Key m_key;
        Value m_value;
        Node* m_next;
    };

    SortedHashTable(unsigned int a_bucketCount);
    ~SortedHashTable();
    // The value stored under a_key (NULL if none)
    Value* Find(const Key& a_key);
    // Takes out the node for a_key (false if there is none)
    bool Remove(const Key& a_key);
    // Adds a node for a_key (false if there is one already)
    bool Add(const Key& a_key, const Value& a_value);
    // Frees every node
    void Clear();

    /* 0x00 */ Node** m_buckets;
    /* 0x04 */ unsigned int m_count;
    /* 0x08 */ unsigned int m_bucketCount;
};

// 0x8001B084
template <class Key, class Value>
SortedHashTable<Key, Value>::SortedHashTable(unsigned int a_bucketCount) {
    m_bucketCount = a_bucketCount;
    m_buckets = new Node*[a_bucketCount];
    int bucket = m_bucketCount;
    while (bucket-- != 0) {
        m_buckets[bucket] = 0;
    }
    m_count = 0;
}

// 0x8001B0F4
template <class Key, class Value>
SortedHashTable<Key, Value>::~SortedHashTable() {
    Clear();
    delete[] m_buckets;
}

// 0x8001B14C
template <class Key, class Value>
Value* SortedHashTable<Key, Value>::Find(const Key& a_key) {
    Node** link = &m_buckets[(m_bucketCount - 1) & a_key];
    Node* cur;
    while ((cur = *link) != 0) {
        int difference = cur->m_key - a_key;
        if (difference == 0) {
            return &cur->m_value;
        }
        if (difference > 0) {
            return 0;
        }
        link = &cur->m_next;
    }
    return 0;
}

// 0x8001B1A8
template <class Key, class Value>
bool SortedHashTable<Key, Value>::Remove(const Key& a_key) {
    Node** link = &m_buckets[(m_bucketCount - 1) & a_key];
    Node* cur;
    while ((cur = *link) != 0) {
        int difference = cur->m_key - a_key;
        if (difference == 0) {
            m_count--;
            cur = *link;
            *link = cur->m_next;
            MemFree(cur);
            return true;
        }
        if (difference > 0) {
            return false;
        }
        link = &cur->m_next;
    }
    return false;
}

// 0x8001B238
template <class Key, class Value>
bool SortedHashTable<Key, Value>::Add(const Key& a_key, const Value& a_value) {
    Node** link = &m_buckets[(m_bucketCount - 1) & a_key];
    Node* cur;
    while ((cur = *link) != 0) {
        int difference = a_key - cur->m_key;
        if (difference == 0) {
            return false;
        }
        if (difference < 0) {
            break;
        }
        link = &cur->m_next;
    }
    Node* node = (Node*)AllocNode(sizeof(Node));
    node->m_key = a_key;
    node->m_value = a_value;
    node->m_next = *link;
    *link = node;
    m_count++;
    return true;
}

// 0x8001B308
template <class Key, class Value>
void SortedHashTable<Key, Value>::Clear() {
    int bucket = m_bucketCount;
    while (bucket-- != 0) {
        Node* node = m_buckets[bucket];
        while (node != 0) {
            Node* next = node->m_next;
            MemFree(node);
            node = next;
        }
        m_buckets[bucket] = 0;
    }
    m_count = 0;
}

// A list head (empty while it points at itself)
struct IndexList : ListLink {
    IndexList() {
        m_next = this;
        m_prev = this;
    }
    // Adds a link at the end
    void Append(ListLink* a_link) {
        a_link->m_prev = m_prev;
        a_link->m_next = this;
        m_prev->m_next = a_link;
        m_prev = a_link;
    }
};

// The collision world: spatial indexes (each under a key), the objects in them, and the queries and
// moves against them. A game class derives from it and picks which indexes a query searches.
class CollisionWorld {
public:
    CollisionWorld();

    // Runs a frame's collisions (only while locked)
    virtual bool Update();
    // Collects (in m_searchList) the indexes under a_key for a segment and for a box
    virtual bool GatherSegmentIndexes(CollisionKey a_key, const Vector3* a_start, const Vector3* a_end) = 0;
    virtual bool GatherBoxIndexes(CollisionKey a_key, const Vector3* a_center, const Vector3* a_extent) = 0;
    // Whether an object (moved from a_oldCenter) needs new indexes: if so, gives their keys and how
    // many
    virtual bool GetNewKeys(CollisionKey a_key, const Vector3* a_oldCenter, const Vector3* a_center,
                            const Vector3* a_extent, CollisionKey* a_keys, int* a_count) = 0;
    // Told that an object was added (a_added true) or placed
    virtual bool OnObjectPlaced(CollisionObject* a_object, bool a_added) = 0;
    // 0x8001B080
    virtual void fn_8001B080() {}
    // Moves the object the way a_mode (a CollisionMoveMode) says
    virtual bool MoveObject(CollisionObject* a_object, int a_mode);
    virtual ~CollisionWorld() = 0;

    // Unlocks and locks the world (indexes and objects are added only while it's unlocked, frames run
    // only while it's locked)
    bool Unlock();
    bool Lock();
    // Adds an index under a_key covering a_min to a_max, and takes it out
    bool AddIndex(CollisionKey a_key, const Vector3& a_min, const Vector3& a_max);
    bool RemoveIndex(CollisionKey a_key);
    // Adds the object to the indexes for where it is, from a_key (only that one if a_direct)
    bool AddObject(CollisionObject* a_object, CollisionKey a_key, bool a_direct);
    // Adds the object, moved to a free spot first if it's a sphere or a box (a_padding is how far to
    // look)
    bool AddObjectAtFreeSpot(CollisionObject* a_object, const Vector3* a_padding, CollisionKey a_key);
    // Forgets the ground found
    void ClearGround();
    // Takes the object out
    bool RemoveObject(CollisionObject* a_object);
    // Tells the world that the object moved (it's added to the moved list for its kind, once a frame)
    void MarkMoved(CollisionObject* a_object);
    // Takes it out of the moved lists
    void UnmarkMoved(CollisionObject* a_object);
    // Clears the indexes to search
    void ClearSearchList();
    // Adds the index under a_key to those to search
    CollisionIndex* SearchIndex(CollisionKey a_key);

    // The objects passing a_mask in the box, or touching the segment, added to a_results. a_testGroup
    // and a_testTouch pick the object's mask that a_mask is tested against (QueryFilter)
    bool QueryBox(const Vector3* a_center, const Vector3* a_extent, Array<CollisionObject*>* a_results,
                  int a_mask, CollisionKey a_key, bool a_testGroup, bool a_testTouch);
    bool QuerySegment(const Vector3* a_start, const Vector3* a_end, Array<CollisionObject*>* a_results,
                      int a_mask, CollisionKey a_key, bool a_testGroup, bool a_testTouch);
    // Whether anything passing a_mask touches the sphere or the box; the second forms also give what
    // it was
    bool TouchesSphere(float a_radius, const Vector3* a_point, int a_mask, CollisionKey a_key);
    bool FindTouchingSphere(float a_radius, const Vector3* a_point, int a_mask, CollisionKey a_key,
                            CollisionObject** a_hitObject);
    bool TouchesBox(const Vector3* a_center, const Vector3* a_extent, int a_mask, CollisionKey a_key);
    bool FindTouchingBox(const Vector3* a_center, const Vector3* a_extent, int a_mask, CollisionKey a_key,
                         CollisionObject** a_hitObject);
    // The first hit along a segment, a swept sphere and a swept box
    bool CastSegment(const Vector3* a_start, const Vector3* a_end, CollisionHit* a_hit, int a_mask,
                     CollisionKey a_key);
    bool CastSphere(float a_radius, const Vector3* a_start, const Vector3* a_end, CollisionHit* a_hit,
                    int a_mask, CollisionKey a_key);
    bool CastBox(const Vector3* a_start, const Vector3* a_end, const Vector3* a_extent,
                 CollisionHit* a_hit, int a_mask, CollisionKey a_key);
    // The tests behind those, over the objects found
    bool TestSphereAgainst(float a_radius, const Vector3* a_point, Array<CollisionObject*>* a_objects);
    bool FindSphereAmong(float a_radius, const Vector3* a_point, Array<CollisionObject*>* a_objects,
                         CollisionObject** a_hitObject);
    bool TestBoxAgainst(const Vector3* a_center, const Vector3* a_extent, Array<CollisionObject*>* a_objects);
    bool FindBoxAmong(const Vector3* a_center, const Vector3* a_extent, Array<CollisionObject*>* a_objects,
                      CollisionObject** a_hitObject);
    bool CastSegmentAgainst(const Vector3* a_start, const Vector3* a_end, CollisionHit* a_hit,
                            Array<CollisionObject*>* a_objects);
    bool CastSphereAgainst(float a_radius, const Vector3* a_start, const Vector3* a_end, CollisionHit* a_hit,
                           Array<CollisionObject*>* a_objects);
    bool CastBoxAgainst(const Vector3* a_start, const Vector3* a_end, const Vector3* a_extent,
                        CollisionHit* a_hit, Array<CollisionObject*>* a_objects);
    // Finds a free spot near a_position for a box, ignoring a_object
    bool FindFreeSpot(Vector3* a_position, const Vector3* a_extent, const Vector3* a_padding, int a_mask,
                      CollisionKey a_key, CollisionObject* a_object);
    bool FindFreeSpotAmong(Vector3* a_position, const Vector3* a_extent, const Vector3* a_padding,
                           Array<CollisionObject*>* a_objects);
    // The moves: from a box's or a sphere's center toward a_to, which is set to where it ends up.
    // Stop at the first hit, bounce off what's hit, slide along it, and slide stepping up onto low
    // ledges. True if anything was hit.
    bool MoveBoxAndStop(Array<CollisionObject*>* a_objects, const Vector3* a_from, Vector3* a_to,
                        const Vector3* a_extent);
    bool MoveBoxAndBounce(Array<CollisionObject*>* a_objects, const Vector3* a_from, Vector3* a_to,
                          const Vector3* a_extent);
    bool MoveBoxAndSlide(Array<CollisionObject*>* a_objects, const Vector3* a_from, Vector3* a_to,
                         const Vector3* a_extent);
    // The nearest hit a box or a sphere makes on the way (false if there is none)
    bool FindBoxHit(Array<CollisionObject*>* a_objects, const Vector3* a_from, const Vector3* a_to,
                    const Vector3* a_extent, CollisionHit* a_hit);
    bool FindSphereHit(Array<CollisionObject*>* a_objects, Vector3* a_from, Vector3* a_to, float a_radius,
                       CollisionHit* a_hit);
    // The same, giving only how far along the way it is (0-1)
    bool FindBoxHitTime(Array<CollisionObject*>* a_objects, const Vector3* a_from, Vector3* a_to,
                        const Vector3* a_extent, float* a_time);
    bool FindSphereHitTime(Array<CollisionObject*>* a_objects, const Vector3* a_from, Vector3* a_to,
                           float a_radius, float* a_time);
    // The same, with the surface normal there
    bool FindBoxHitNormal(Array<CollisionObject*>* a_objects, const Vector3* a_from, Vector3* a_to,
                          const Vector3* a_extent, float* a_time, Vector3* a_normal);
    bool FindSphereHitNormal(Array<CollisionObject*>* a_objects, const Vector3* a_from, Vector3* a_to,
                             float a_radius, float* a_time, Vector3* a_normal);
    bool MoveBoxAndStep(Array<CollisionObject*>* a_objects, const Vector3* a_from, Vector3* a_to,
                        const Vector3* a_extent);
    // What the box lands on, going from a_top down to a_bottom: how far down, the normal, the
    // triangle and the object (false if there is nothing)
    bool FindGroundBelow(Array<CollisionObject*>* a_objects, Vector3* a_top, Vector3* a_bottom,
                         const Vector3* a_extent, float* a_time, Vector3* a_normal, int* a_triangle,
                         CollisionObject** a_ground);
    bool MoveSphereAndSlide(Array<CollisionObject*>* a_objects, const Vector3* a_from, Vector3* a_to,
                            float a_radius);
    bool MoveSphereAndStop(Array<CollisionObject*>* a_objects, const Vector3* a_from, Vector3* a_to,
                           float a_radius);
    bool MoveSphereAndBounce(Array<CollisionObject*>* a_objects, const Vector3* a_from, Vector3* a_to,
                             float a_radius);
    // Attaches the object to what it stands on (the ground found while moving, else what's just below)
    void AttachToGround(Array<CollisionObject*>* a_objects, CollisionObject* a_object);
    // A frame's move of an object, a moving mesh (carrying what rides on it and pushing what's in its
    // way) and a trigger
    bool UpdateObject(CollisionObject* a_object);
    bool UpdateMovingMesh(MovingCollisionMesh* a_mesh);
    bool UpdateTrigger(CollisionTrigger* a_trigger);
    // Moves a box along with a moving mesh that moved by a_movement (riding if it stands on it), then
    // out of anything it ends up inside. False if it can't get out (it's crushed).
    bool CarryObject(CollisionObject* a_object, const Transform* a_movement, bool a_riding);
    // Pushes the object by a_offset (always true)
    bool PushObject(Array<CollisionObject*>* a_objects, CollisionObject* a_object, const Vector3& a_offset);
    // Moves the object to the indexes for where it is now
    bool UpdateIndexes(const Vector3* a_oldCenter, CollisionObject* a_object);
    // Adds the object to the triggers among a_objects it's now inside, and takes it out of those it
    // left
    void EnterTriggers(Array<CollisionObject*>* a_objects, CollisionObject* a_object);
    void LeaveTriggers(CollisionObject* a_object);
    // Adds the objects among a_objects inside the trigger to it, and takes out those that left
    void AddObjectsToTrigger(Array<CollisionObject*>* a_objects, CollisionTrigger* a_trigger);
    void RemoveObjectsFromTrigger(CollisionTrigger* a_trigger);
    // Adds the objects inside the trigger to it, and an object to the triggers it's in
    void FillTrigger(CollisionTrigger* a_trigger);
    void AddToTriggers(CollisionObject* a_object);
    // Whether a hit counts for the object being moved (m_movingObject); a hit on something it
    // collides with is kept as a contact
    bool AcceptHit(CollisionHit* a_hit);
    // Hands out the contacts the moved object made, and calls both sides' callbacks
    bool ReportContacts();

    // What's near the follow camera, and those of them it has to stay clear of (FollowCameraMode)
    /* 0x04 */ Array<CollisionObject*> m_cameraObjects;
    /* 0x14 */ Array<CollisionObject*> m_cameraBlockers;
    /* 0x24 */ Array<CollisionObject*> unk24;  // never used
    // What the object being moved (m_movingObject) touched on its way
    /* 0x34 */ Array<CollisionHit> m_contacts;
    /* 0x44 */ CollisionObject* m_movingObject;
    /* 0x48 */ Array<CollisionIndex*> m_searchList;
    /* 0x58 */ Array<CollisionObject*> m_movedMeshes;
    /* 0x68 */ Array<CollisionObject*> m_movedObjects;
    /* 0x78 */ Array<CollisionObject*> m_movedTriggers;
    /* 0x88 */ Array<CollisionObject*> m_queryResults;
    /* 0x98 */ Array<CollisionObject*> unk98;  // never used
    /* 0xA8 */ Array<CollisionObject*> m_nearby;
    /* 0xB8 */ Array<CollisionObject*> m_pushCandidates;
    /* 0xC8 */ Array<CollisionObject*> m_crushed;
    /* 0xD8 */ Array<int> m_triangles;
    /* 0xE8 */ SortedHashTable<CollisionKey, CollisionIndex*> m_indexTable;
    // The indexes
    /* 0xF4 */ IndexList m_indexList;
    /* 0xFC */ BlockPool m_contactPool;
    /* 0x110 */ bool m_locked;
    /* 0x114 */ unsigned int m_queryStamp;
    /* 0x118 */ unsigned int m_moveStamp;
    /* 0x11C */ unsigned int m_frame;
    /* 0x120 */ CollisionObject* m_ground;
    /* 0x124 */ short m_groundTriangle;
    /* 0x128 */ Vector3 m_groundNormal;
    /* 0x134 */ Vector3 m_movement;
};

#endif
