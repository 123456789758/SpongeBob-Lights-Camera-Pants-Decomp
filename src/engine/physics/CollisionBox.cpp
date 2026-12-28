// The file name is made up (the original's isn't known).
// The rest of the collidable object's base class (parenting, the lists it keeps, its do-nothing
// tests), and the box: a collidable tested as its own box (CollisionObject.h). The names are made up;
// unknown things keep their address names.
// .sdata2 also gets <math.h>'s unused weak sqrtf constants.

#include <cstring>
#include "engine/physics/CollisionWorld.h"
#include "engine/memory/EngineHeap.h"
#include "engine/physics/CollisionBox.h"
#include "engine/physics/CollisionTrigger.h"
#include "engine/physics/CollisionGeometry.h"
#include "engine/util/LinkList.h"

// 0x8000A0B4
CollisionContact* CollisionObject::GetContacts() {
    if (m_world != 0 && m_contactFrame == m_world->m_frame) {
        return m_contacts;
    }
    return 0;
}

// 0x8000A0E0
void CollisionObject::SetGround(CollisionObject* a_ground, short a_triangle, const Vector3* a_normal) {
    LinkToGround(a_ground);
    m_groundTriangle = a_triangle;
    if (a_normal != 0) {
        m_groundNormal = *a_normal;
    }
}

// 0x8000A16C
bool CollisionObject::IsGroundOf(CollisionObject* a_object) {
    return a_object->m_ground == this;
}

// 0x8000A180
bool CollisionObject::Ignore(CollisionObject* a_object, bool a_ignore) {
    int i;
    if (a_ignore == true) {
        if (m_ignored == 0) {
            m_ignored = (CollisionObject**)MemAlloc(MAX_IGNORED * sizeof(CollisionObject*), 0);
            memset(m_ignored, 0, MAX_IGNORED * sizeof(CollisionObject*));
        }
        for (i = 0; i < MAX_IGNORED; i++) {
            if (m_ignored[i] == 0) {
                m_ignored[i] = a_object;
                return true;
            }
        }
    } else if (m_ignored != 0) {
        for (i = 0; i < MAX_IGNORED; i++) {
            if (m_ignored[i] == a_object) {
                m_ignored[i] = 0;
                return true;
            }
        }
    }
    return false;
}

// 0x8000A278
void CollisionObject::ClearIgnored() {
    if (m_ignored != 0) {
        MemFree(m_ignored);
        m_ignored = 0;
    }
}

// 0x8000A2B8
void CollisionObject::OnAdded() {}

// 0x8000A2BC
void CollisionObject::SetCenter(const Vector3* a_center) {
    m_center = *a_center;
}

// 0x8000A2D8
void CollisionObject::Detach() {
    int i;
    for (i = 0; i < m_triggerCount; i++) {
        m_triggers[i]->RemoveObject(this);
    }
    m_triggerCount = 0;
    while (CountLinks(&m_riders) != 0) {
        CollisionObject* rider = static_cast<CollisionObject*>(m_riders.m_next);
        rider->LinkToGround(0);
        rider->m_groundTriangle = -1;
    }
    LinkToGround(0);
    m_groundTriangle = -1;
}

// 0x8000A458
void CollisionObject::AddTrigger(CollisionTrigger* a_trigger) {
    if (m_triggerCount + 1 > m_triggerCapacity) {
        m_triggerCapacity += 3;
        CollisionTrigger** triggers =
            (CollisionTrigger**)MemAlloc(m_triggerCapacity * sizeof(CollisionTrigger*), 0);
        if (m_triggers != 0) {
            memcpy(triggers, m_triggers, m_triggerCount * sizeof(CollisionTrigger*));
            MemFree(m_triggers);
        }
        m_triggers = triggers;
    }
    m_triggers[m_triggerCount++] = a_trigger;
}

// 0x8000A500
void CollisionObject::RemoveTrigger(CollisionTrigger* a_trigger) {
    for (int i = 0; i < m_triggerCount; i++) {
        if (m_triggers[i] == a_trigger) {
            m_triggerCount--;
            if (i < m_triggerCount) {
                m_triggers[i] = m_triggers[m_triggerCount];
            }
        }
    }
}

// 0x8000A55C
void CollisionObject::AddContact(CollisionContact* a_contact) {
    if (m_world != 0) {
        if (m_contactFrame != m_world->m_frame) {
            m_contacts = 0;
            m_contactFrame = m_world->m_frame;
        }
        a_contact->m_next = m_contacts;
        m_contacts = a_contact;
    }
}

// 0x8000A59C
bool CollisionObject::TestSegment(const Vector3*, const Vector3*, void*) {
    return false;
}

// 0x8000A5A4
bool CollisionObject::TestSphere(float*, void*, float) {
    return false;
}

// 0x8000A5AC
bool CollisionObject::TestBox(const Vector3*, const Vector3*, void*) {
    return false;
}

// 0x8000A5B4
bool CollisionObject::TestOrientedBox(const OrientedBox*, void*) {
    return false;
}

// 0x8000A5BC
bool CollisionObject::CastSegment(const Vector3*, const Vector3*, CollisionHit*) {
    return false;
}

// 0x8000A5C4
bool CollisionObject::CastSphere(const Vector3*, const Vector3*, CollisionHit*, float) {
    return false;
}

// 0x8000A5CC
bool CollisionObject::CastBox(const Vector3*, const Vector3*, const Vector3*, CollisionHit*) {
    return false;
}

// 0x8000A5D4
bool CollisionObject::GetPolygon(int, CollisionPolygon*) const {
    return false;
}

// 0x8000A5DC
void CollisionObject::DebugDraw(void*) {}

// 0x8000A5E0
CollisionBox::CollisionBox() {
    m_kind = KIND_BOX;
}

// 0x8000A624
CollisionBox::~CollisionBox() {}

// 0x8000A684
bool CollisionBox::SetExtent(const Vector3* a_extent) {
    if (m_world == 0) {
        m_extent = *a_extent;
        return true;
    }
    return false;
}

// 0x8000A6B8
bool CollisionBox::TestSegment(const Vector3* a_start, const Vector3* a_end, void*) {
    return SegmentTouchesBox(&m_center, &m_extent, a_start, a_end);
}

// 0x8000A6EC
bool CollisionBox::TestSphere(float* a_point, void*, float a_radius) {
    return SphereTouchesBox(a_point, &m_center.x, &m_extent.x, a_radius);
}

// 0x8000A71C
bool CollisionBox::TestBox(const Vector3* a_center, const Vector3* a_extent, void*) {
    if (fabsf(m_center.x - a_center->x) > a_extent->x + m_extent.x) {
        return false;
    }
    if (fabsf(m_center.y - a_center->y) > a_extent->y + m_extent.y) {
        return false;
    }
    return fabsf(m_center.z - a_center->z) > a_extent->z + m_extent.z ? false : true;
}

// 0x8000A7B4
bool CollisionBox::TestOrientedBox(const OrientedBox* a_box, void*) {
    OrientedBox box;
    box.m_center.x = m_center.x;
    box.m_center.y = m_center.y;
    box.m_center.z = m_center.z;
    box.m_axes[0].x = 1.0f;
    box.m_axes[0].y = 0.0f;
    box.m_axes[0].z = 0.0f;
    box.m_axes[1].x = 0.0f;
    box.m_axes[1].y = 1.0f;
    box.m_axes[1].z = 0.0f;
    box.m_axes[2].x = 0.0f;
    box.m_axes[2].y = 0.0f;
    box.m_axes[2].z = 1.0f;
    box.m_halfExtents.x = m_extent.x;
    box.m_halfExtents.y = m_extent.y;
    box.m_halfExtents.z = m_extent.z;
    return OrientedBoxesOverlap(&box, a_box);
}
