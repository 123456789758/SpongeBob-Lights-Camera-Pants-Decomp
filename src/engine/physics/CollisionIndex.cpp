// The file name is made up (the original's isn't known).
// A spatial index of collidable objects: a hash table from object to entry, and a k-d tree whose
// nodes list the entries straddling their split (or lying in a leaf). Objects are added, removed and
// re-sorted after moving; queries collect the objects (passing a filter) touching a box or a
// segment. The names are made up.
// This file also emits a weak copy of the vector's default constructor, which the original calls in
// OrientedBoxTests.cpp (see below).

#include <cstring>
#include "engine/physics/CollisionIndex.h"

// In this file the vector's default constructor is known (and inlined); OrientedBoxTests.cpp has the
// copy that's linked.
inline Vector3::Vector3() {}

// 0x80008514
CollisionIndex::CollisionIndex(CollisionKey a_key, const Vector3& a_min, const Vector3& a_max)
    : m_entries(0x40), m_entryPool(sizeof(IndexEntry), 0x18), m_tree(a_min, a_max, 7, 2.5f) {
    this->m_key = a_key;
}

// 0x800085B0
CollisionIndex::~CollisionIndex() {}

// 0x80008644
void CollisionIndex::Add(CollisionObject* a_object) {
    IndexEntry* entry = static_cast<IndexEntry*>(m_entryPool.Alloc());
    entry->m_object = a_object;
    m_entries.Add(entry);
    m_tree.Insert(entry);
}

// 0x800086C0
bool CollisionIndex::Remove(CollisionObject* a_object) {
    IndexEntry* entry = m_entries.Find(a_object);
    m_entries.Remove(entry);
    m_tree.Remove(entry);
    m_entryPool.Free(entry);
    return true;
}

// 0x80008738
// Re-sorts the object after it's moved
bool CollisionIndex::Update(CollisionObject* a_object) {
    IndexEntry* entry = m_entries.Find(a_object);
    return m_tree.Update(entry);
}

// 0x80008780
// The objects passing a_filter in the box (center, half extents), added to a_results; true if there
// were any
bool CollisionIndex::QueryBox(const Vector3* a_center, const Vector3* a_extent, const QueryFilter* a_filter,
                              Array<CollisionObject*>* a_results) {
    return m_tree.QueryBox(a_center, a_extent, a_filter, a_results);
}

// 0x800087A4
// The same for the objects touching the segment from a_start to a_end
bool CollisionIndex::QuerySegment(const Vector3* a_start, const Vector3* a_end, const QueryFilter* a_filter,
                                  Array<CollisionObject*>* a_results) {
    return m_tree.QuerySegment(a_start, a_end, a_filter, a_results);
}
