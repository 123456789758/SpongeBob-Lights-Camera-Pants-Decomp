#ifndef ENGINE_INDEXENTRY_H
#define ENGINE_INDEXENTRY_H

// The file name is made up (the original's isn't known).
// An object's entry in a spatial index, and the filter of a query. The names are made up; unknown
// things keep their address names.

#include "engine/physics/CollisionObject.h"

// Which objects a query wants: m_stamp marks the objects seen (so each is reported once), m_mask is
// tested against one of an object's masks, picked by m_testTouch and m_testGroup
struct QueryFilter {
    /* 0x00 */ unsigned int m_stamp;
    /* 0x04 */ int m_mask;
    /* 0x08 */ bool m_testTouch;
    /* 0x09 */ bool m_testGroup;
};

struct IndexEntry;

// A link in a hash chain
struct HashLink {
    /* 0x00 */ IndexEntry* m_nextInChain;
};

// An object's entry: in a hash chain and in a tree node's list
struct IndexEntry : HashLink, ListLink {
    // 0x80009BD8
    CollisionObject* GetObject() { return m_object; }
    // 0x80009BE0
    Vector3* GetExtent() {
        CollisionObject* object = m_object;
        return &object->m_extent;
    }
    // 0x80009BEC
    Vector3* GetCenter() {
        CollisionObject* object = m_object;
        return &object->m_center;
    }

    // 0x80009BF8
    // Whether the object passes the filter (false if the query has already seen it)
    bool Passes(const QueryFilter* a_filter) {
        if (m_object->m_queryStamp == a_filter->m_stamp) {
            return false;
        }
        m_object->m_queryStamp = a_filter->m_stamp;
        if (a_filter->m_testGroup) {
            return (a_filter->m_mask & m_object->m_group) > 0;
        }
        if (a_filter->m_testTouch) {
            return (a_filter->m_mask & (m_object->m_blockMask | m_object->m_touchMask)) > 0;
        }
        return m_object->Blocks((CollisionObjectGroup)a_filter->m_mask);
    }

    /* 0x0C */ CollisionObject* m_object;
};

#endif
