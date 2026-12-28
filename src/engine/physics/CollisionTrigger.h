#ifndef ENGINE_COLLISIONTRIGGER_H
#define ENGINE_COLLISIONTRIGGER_H

// The file name is made up (the original's isn't known).
// The collidable trigger (CollisionTrigger.cpp). The names are made up; unknown things keep their
// address names.

#include "engine/physics/CollisionObject.h"

// A trigger's shape (m_shape)
enum TriggerShape {
    TRIGGER_SPHERE,
    TRIGGER_BOX,
    TRIGGER_ORIENTED_BOX
};

// KIND_TRIGGER: keeps a list of the objects touching it and calls m_callback (if set) as they come and go
class CollisionTrigger : public CollisionObject {
public:
    CollisionTrigger();
    virtual ~CollisionTrigger();
    virtual void DebugDraw(void* a_color);
    virtual void Detach();

    // Makes the trigger a sphere, a box of the half extents, or an oriented box with the given axes
    // and half extents
    bool SetSphere(float a_radius);
    bool SetBox(const Vector3* a_extent);
    bool SetOrientedBox(const Vector3* a_axes, const Vector3Inline* a_extent);
    // Whether a_object touches the trigger
    bool Touches(CollisionObject* a_object);
    // Adds a_object to the list and takes it out
    bool AddObject(CollisionObject* a_object);
    bool RemoveObject(CollisionObject* a_object);

    /* 0xA0 */ void (*m_callback)(CollisionTrigger* a_trigger, CollisionObject* a_object, int a_left);
    /* 0xA4 */ Array<struct CollisionObject*> m_objects;  // the objects inside
    /* 0xB4 */ int m_shape;                           // a TriggerShape
    /* 0xB8 */ OrientedBox m_orientedBox;         // keeps the center it had when it was set
    /* 0xF4 */ float m_radius;
};

#endif
