#ifndef ENGINE_KDTREE_H
#define ENGINE_KDTREE_H

// The file name is made up (the original's isn't known).
// The k-d tree of the spatial index, over the objects' boxes. The names are made up; unknown things
// keep their address names.

#include "engine/physics/IndexEntry.h"
#include "engine/physics/EntryIterator.h"
#include "engine/memory/EngineHeap.h"
#include "engine/util/Construct.h"
#include "engine/physics/CollisionGeometry.h"

// A node: split along m_axis (-1 for a leaf) at m_split, with the halves above and below, and the
// entries that straddle the split
struct KdNode {
    KdNode() {
        m_entries.m_next = &m_entries;
        m_entries.m_prev = &m_entries;
        m_below = 0;
        m_above = 0;
        m_split = 0.0f;
        m_axis = -1;
    }

    /* 0x00 */ int m_axis;
    /* 0x04 */ float m_split;
    /* 0x08 */ KdNode* m_above;
    /* 0x0C */ KdNode* m_below;
    /* 0x10 */ ListLink m_entries;
};

// A query: a box (its corners) or a segment (its ends), the filter, and where the results go
struct KdQuery {
    /* 0x00 */ Vector3 m_start;
    /* 0x0C */ Vector3 m_end;
    /* 0x18 */ const QueryFilter* m_filter;
    /* 0x1C */ Array<CollisionObject*>* m_results;
};

template <class T>
struct KdTree {
    KdTree(const Vector3& a_min, const Vector3& a_max, int a_maxDepth, float a_minSize);
    ~KdTree();
    bool Insert(T* a_entry);
    bool Remove(T* a_entry);
    bool Update(T* a_entry);
    bool QueryBox(const Vector3* a_center, const Vector3* a_extent, const QueryFilter* a_filter,
                  Array<CollisionObject*>* a_results);
    bool QuerySegment(const Vector3* a_start, const Vector3* a_end, const QueryFilter* a_filter,
                      Array<CollisionObject*>* a_results);
    void Split(KdNode* a_node, const Vector3& a_min, const Vector3& a_max, int a_depth, int a_maxDepth,
               float a_minSize);
    void CollectInBox(KdNode* a_node, KdQuery* a_query);
    void CollectOnSegment(KdNode* a_node, KdQuery* a_query);

    // Puts the entry in the node it belongs in: the deepest one whose split its box straddles, or a
    // leaf. Like Insert, but it links it in through the list head.
    void Reinsert(const Vector3& a_extent, const Vector3& a_center, T* a_entry) {
        KdNode* node = m_root;
        for (;;) {
            bool below = a_center[node->m_axis] - a_extent[node->m_axis] < node->m_split;
            bool above = a_center[node->m_axis] + a_extent[node->m_axis] >= node->m_split;
            if (node->m_axis == -1 || (below && above)) {
                ListLink* head = &node->m_entries;
                a_entry->ListLink::m_prev = head;
                a_entry->ListLink::m_next = head->m_next;
                head->m_next->m_prev = a_entry;
                head->m_next = a_entry;
                return;
            }
            node = above ? node->m_above : node->m_below;
        }
    }

    // Puts the entry at the front of the node's list
    static void LinkEntry(KdNode* a_node, T* a_entry) {
        a_entry->ListLink::m_prev = &a_node->m_entries;
        a_entry->ListLink::m_next = a_node->m_entries.m_next;
        a_node->m_entries.m_next->m_prev = a_entry;
        a_node->m_entries.m_next = a_entry;
    }

    static void Unlink(T* a_entry) {
        a_entry->ListLink::m_next->m_prev = a_entry->ListLink::m_prev;
        a_entry->ListLink::m_prev->m_next = a_entry->ListLink::m_next;
    }

    /* 0x00 */ KdNode* m_root;
    /* 0x04 */ BlockPool m_nodePool;
};

// 0x80008830
template <class T>
KdTree<T>::~KdTree() {}

// 0x80008888
template <class T>
bool KdTree<T>::QuerySegment(const Vector3* a_start, const Vector3* a_end, const QueryFilter* a_filter,
                             Array<CollisionObject*>* a_results) {
    KdQuery query;
    query.m_start = *a_start;
    query.m_end = *a_end;
    query.m_filter = a_filter;
    query.m_results = a_results;
    unsigned int countBefore = a_results->m_size;
    CollectOnSegment(m_root, &query);
    return a_results->m_size > countBefore;
}

// 0x80008914
template <class T>
bool KdTree<T>::QueryBox(const Vector3* a_center, const Vector3* a_extent, const QueryFilter* a_filter,
                         Array<CollisionObject*>* a_results) {
    KdQuery query;
    query.m_start = *a_center - *a_extent;
    query.m_end = *a_center + *a_extent;
    query.m_filter = a_filter;
    query.m_results = a_results;
    unsigned int countBefore = a_results->m_size;
    CollectInBox(m_root, &query);
    return a_results->m_size > countBefore;
}

// 0x800089B8
template <class T>
bool KdTree<T>::Update(T* a_entry) {
    Unlink(a_entry);
    Reinsert(*a_entry->GetExtent(), *a_entry->GetCenter(), a_entry);
    return true;
}

// 0x80008A8C
template <class T>
bool KdTree<T>::Remove(T* a_entry) {
    Unlink(a_entry);
    return true;
}

// 0x80008AAC
// Puts the entry in the node it belongs in
template <class T>
bool KdTree<T>::Insert(T* a_entry) {
    const Vector3* center = a_entry->GetCenter();
    const Vector3* extent = a_entry->GetExtent();
    KdNode* node = m_root;
    for (;;) {
        float middle = (*center)[node->m_axis];
        float half = (*extent)[node->m_axis];
        bool below = middle - half < node->m_split;
        bool above = middle + half >= node->m_split;
        if (node->m_axis == -1 || (below && above)) {
            LinkEntry(node, a_entry);
            return true;
        }
        node = above ? node->m_above : node->m_below;
    }
}

// 0x80008B68
template <class T>
KdTree<T>::KdTree(const Vector3& a_min, const Vector3& a_max, int a_maxDepth, float a_minSize)
    : m_nodePool(sizeof(KdNode), 0x40) {
    m_root = (KdNode*)m_nodePool.Alloc();
    ConstructAt(m_root);
    Split(m_root, a_min, a_max, 1, a_maxDepth, a_minSize);
}

// 0x80008C3C
// Splits the node (covering a_min to a_max) across its longest axis, down to a_maxDepth levels or
// cells a_minSize across
template <class T>
void KdTree<T>::Split(KdNode* a_node, const Vector3& a_min, const Vector3& a_max, int a_depth, int a_maxDepth,
                      float a_minSize) {
    Vector3 size = a_max - a_min;
    Vector3 low;
    Vector3 high;
    int axis = size.DominantAxis();
    float length = size[axis];
    if (length < a_minSize || a_depth >= a_maxDepth) {
        return;
    }
    a_node->m_axis = axis;
    a_node->m_split = 0.5f * length + a_min[axis];
    low = a_min;
    high = a_max;
    high[axis] = a_node->m_split;
    a_node->m_below = (KdNode*)m_nodePool.Alloc();
    ConstructAt(a_node->m_below);
    Split(a_node->m_below, low, high, a_depth + 1, a_maxDepth, a_minSize);
    low = a_min;
    high = a_max;
    low[axis] = a_node->m_split;
    a_node->m_above = (KdNode*)m_nodePool.Alloc();
    ConstructAt(a_node->m_above);
    Split(a_node->m_above, low, high, a_depth + 1, a_maxDepth, a_minSize);
}

// 0x800090C4
// Collects the objects passing the filter touching the segment, from node down
template <class T>
void KdTree<T>::CollectOnSegment(KdNode* a_node, KdQuery* a_query) {
    while (a_node != 0) {
        EntryIterator<T> it;
        EntryIterator<T> first(&a_node->m_entries);
        for (it = first; it.IsValid(); ++it) {
            T* entry = *it;
            if (entry->Passes(a_query->m_filter) &&
                SegmentTouchesBox(entry->GetCenter(), entry->GetExtent(), &a_query->m_start, &a_query->m_end)) {
                a_query->m_results->Add(entry->GetObject());
            }
        }
        if (a_node->m_axis == -1) {
            return;
        }
        float startSide = a_query->m_start[a_node->m_axis] - a_node->m_split;
        float endSide = a_query->m_end[a_node->m_axis] - a_node->m_split;
        if (startSide > 1e-6f && endSide > 1e-6f) {
            a_node = a_node->m_above;
        } else if (startSide < -1e-6f && endSide < -1e-6f) {
            a_node = a_node->m_below;
        } else {
            CollectOnSegment(a_node->m_above, a_query);
            CollectOnSegment(a_node->m_below, a_query);
            return;
        }
    }
}

// Whether the object's box overlaps the query box
inline bool OverlapsQuery(CollisionObject* a_object, KdQuery* a_query) {
    if (a_object->m_center.x - a_object->m_extent.x > a_query->m_end.x ||
        a_object->m_center.x + a_object->m_extent.x < a_query->m_start.x) {
        return false;
    }
    if (a_object->m_center.y - a_object->m_extent.y > a_query->m_end.y ||
        a_object->m_center.y + a_object->m_extent.y < a_query->m_start.y) {
        return false;
    }
    if (a_object->m_center.z - a_object->m_extent.z > a_query->m_end.z ||
        a_object->m_center.z + a_object->m_extent.z < a_query->m_start.z) {
        return false;
    }
    return true;
}

// 0x80009588
// Collects the objects passing the filter in the box, from node down
template <class T>
void KdTree<T>::CollectInBox(KdNode* a_node, KdQuery* a_query) {
    EntryIterator<T> it;
    for (it = EntryIterator<T>(&a_node->m_entries); it.IsValid(); ++it) {
        T* entry = *it;
        if (entry->Passes(a_query->m_filter) && OverlapsQuery(entry->GetObject(), a_query)) {
            a_query->m_results->Add(entry->GetObject());
        }
    }
    if (a_node->m_axis != -1) {
        bool below = a_query->m_start[a_node->m_axis] < a_node->m_split;
        bool above = a_query->m_end[a_node->m_axis] >= a_node->m_split;
        if (below) {
            CollectInBox(a_node->m_below, a_query);
        }
        if (above) {
            CollectInBox(a_node->m_above, a_query);
        }
    }
}

#endif
