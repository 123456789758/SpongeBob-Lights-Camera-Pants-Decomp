// The file name is made up (the original's isn't known).
// The trigger: a sphere, box or oriented box that keeps a list of the objects touching it
// (CollisionObject.h). The names are made up; unknown things keep their address names.

#include "engine/physics/CollisionObject.h"
#include "engine/physics/Transform.h"
#include "engine/physics/CollisionTrigger.h"
#include "engine/physics/CollisionGeometry.h"

// The draw hooks (CollisionGeometry.cpp). The trigger calls them without the object the other
// collidables pass last, so they're declared here without it.
extern void (*g_drawBox)(const Vector3* center, const Vector3* extent, void* arg);
extern void (*g_drawOrientedBox)(const Vector3* center, const Vector3* axes, const Vector3Inline* extent,
                                 void* arg);
extern void (*g_drawSphere)(const Vector3* center, void* arg, float radius);

// 0x8000BE94
CollisionTrigger::CollisionTrigger() {
    m_kind = KIND_TRIGGER;
    m_shape = TRIGGER_SPHERE;
    m_radius = 1.0f;
    m_callback = 0;
}

// 0x8000BF1C
CollisionTrigger::~CollisionTrigger() {}

// 0x8000BF98
bool CollisionTrigger::SetSphere(float a_radius) {
    m_shape = TRIGGER_SPHERE;
    m_radius = a_radius;
    m_extent.x = m_extent.y = m_extent.z = a_radius;
    return true;
}

// 0x8000BFB8
bool CollisionTrigger::SetBox(const Vector3* a_extent) {
    m_shape = TRIGGER_BOX;
    m_extent = *a_extent;
    return true;
}

// 0x8000BFE0
bool CollisionTrigger::SetOrientedBox(const Vector3* a_axes, const Vector3Inline* a_extent) {
    m_shape = TRIGGER_ORIENTED_BOX;
    Transform transform;
    transform.SetIdentity();
    transform.m_right.x = a_axes[0].x;
    transform.m_right.y = a_axes[0].y;
    transform.m_right.z = a_axes[0].z;
    transform.m_up.x = a_axes[1].x;
    transform.m_up.y = a_axes[1].y;
    transform.m_up.z = a_axes[1].z;
    transform.m_at.x = a_axes[2].x;
    transform.m_at.y = a_axes[2].y;
    transform.m_at.z = a_axes[2].z;
    GetRotatedExtent(a_extent, (const float(*)[4])&transform, (Vector3Inline*)&m_extent);
    m_orientedBox.m_halfExtents = *a_extent;
    m_orientedBox.m_axes[0] = a_axes[0];
    m_orientedBox.m_axes[1] = a_axes[1];
    m_orientedBox.m_axes[2] = a_axes[2];
    m_orientedBox.m_center.x = m_center.x;
    m_orientedBox.m_center.y = m_center.y;
    m_orientedBox.m_center.z = m_center.z;
    return true;
}

// 0x8000C158
bool CollisionTrigger::Touches(CollisionObject* a_object) {
    switch (m_shape) {
    case TRIGGER_SPHERE:
        return a_object->TestSphere(&m_center.x, 0, m_radius);
    case TRIGGER_BOX:
        return a_object->TestBox(&m_center, &m_extent, 0);
    case TRIGGER_ORIENTED_BOX:
        return a_object->TestOrientedBox(&m_orientedBox, 0);
    }
    return false;
}

// 0x8000C20C
bool CollisionTrigger::AddObject(CollisionObject* a_object) {
    m_objects.Add(a_object);
    if (m_callback != 0) {
        m_callback(this, a_object, false);
    }
    return true;
}

// 0x8000C29C
bool CollisionTrigger::RemoveObject(CollisionObject* a_object) {
    unsigned int i = m_objects.Find(a_object);
    if (i < m_objects.m_size) {
        m_objects.Erase(i);
    }
    if (m_callback != 0) {
        m_callback(this, a_object, true);
    }
    return true;
}

// 0x8000C350
void CollisionTrigger::Detach() {
    CollisionObject::Detach();
    for (unsigned int i = 0; i < m_objects.m_size; i++) {
        m_objects.m_data[i]->RemoveTrigger(this);
    }
    m_objects.Resize(0);
}

// 0x8000C3E0
void CollisionTrigger::DebugDraw(void* a_color) {
    switch (m_shape) {
    case TRIGGER_SPHERE:
        g_drawSphere(&m_center, a_color, m_radius);
        break;
    case TRIGGER_BOX:
        g_drawBox(&m_center, &m_extent, a_color);
        break;
    case TRIGGER_ORIENTED_BOX:
        g_drawOrientedBox(&m_center, m_orientedBox.m_axes, &m_orientedBox.m_halfExtents, a_color);
        break;
    }
}
