// The file name is made up (the original's isn't known).
// CollisionObject's constructor and destructor, placing and moving it, and the box covering where
// it is and where it's going. The names are made up.
#include "engine/physics/CollisionWorld.h"
#include "engine/memory/EngineHeap.h"

// In this file the vector's default constructor is known (and inlined)
inline Vector3::Vector3() {}

// 0x80009DAC
CollisionObject::CollisionObject() {
    m_riders.m_next = &m_riders;
    m_riders.m_prev = &m_riders;
    ListLink::m_prev = 0;
    ListLink::m_next = 0;
    m_kind = KIND_BASE;
    m_collide = 0;
    m_world = 0;
    m_group = 0;
    m_blockMask = 0;
    m_touchMask = 0;
    m_queryStamp = 0;
    m_movedStamp = 0;
    m_extent.x = m_extent.y = m_extent.z = 0.0f;
    m_indexCount = 0;
    m_triggers = 0;
    m_triggerCount = 0;
    m_triggerCapacity = 0;
    m_groundTriangle = -1;
    m_ground = 0;
    m_onTouch = 0;
    m_moveFlags = 0;
    m_contacts = 0;
    m_contactFrame = 0;
    m_ignored = 0;
    m_movement.x = m_movement.y = m_movement.z = 0.0f;
}

// 0x80009E44
CollisionObject::~CollisionObject() {
    if (m_triggers != 0) {
        MemFree(m_triggers);
        m_triggers = 0;
    }
    if (m_ignored != 0) {
        MemFree(m_ignored);
        m_ignored = 0;
    }
}

// 0x80009ECC
bool CollisionObject::SetPosition(const Vector3* a_position) {
    if (m_world == 0) {
        m_center = *a_position;
        m_target = *a_position;
        return true;
    }
    return false;
}

// 0x80009F0C
bool CollisionObject::MoveTo(const Vector3* a_position) {
    if (m_world != 0) {
        m_target = *a_position;
        m_world->MarkMoved(this);
        return true;
    }
    return false;
}

// 0x80009F64
void CollisionObject::GetSweptBounds(Vector3* a_center, Vector3* a_extent) {
    float dx = m_target.x - m_center.x;
    float dy = m_target.y - m_center.y;
    float dz = m_target.z - m_center.z;
    float distance = sqrtf(dx * dx + dy * dy + dz * dz);
    *a_center = m_center;
    a_extent->x = m_extent.x + distance;
    a_extent->y = m_extent.y + distance;
    a_extent->z = m_extent.z + distance;
}
