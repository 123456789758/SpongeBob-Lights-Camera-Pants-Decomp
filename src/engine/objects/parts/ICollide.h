#ifndef ENGINE_ICOLLIDE_H
#define ENGINE_ICOLLIDE_H

// The file name is made up (the original's isn't known).
// ICollide, an object's collision part (ICollide.cpp). The names are made up; unknown things
// keep their address names.

#include "engine/objects/GameObject.h"

class CollisionObject;

// A collision object kept at the object, and put in the world's collision world while it's in
class ICollide : public IComponent {
public:
    ICollide() {
        m_object = 0;
        m_offset.x = m_offset.y = m_offset.z = 0.0f;
        m_isInWorld = true;
        m_isGMEnabled = true;
    }
    virtual ~ICollide();
    virtual void Release();
    // Activate gives a mesh the collision data of the object's model
    virtual bool Activate();
    virtual void Deactivate();
    // Puts the collision object in the collision world, or takes it out
    virtual bool Enable(bool a_isIn);

    // Places the collision object (only while it isn't in the collision world)
    bool Place(const RwMatrixTag* a_matrix);
    // Moves the object. Out of the collision world this sets its frame; in it, it moves the
    // collision object (unless a_dontMove) and a_useAxes turns the frame but leaves its position
    bool Move(const RwMatrixTag* a_matrix, bool a_useAxes, bool a_dontMove);
    // Moves the object's frame to the collision object
    void UpdateFrame();

    /* 0x08 */ Vector3 m_offset;            // from the object to the collision object
    /* 0x14 */ CollisionObject* m_object;  // the collision object
    /* 0x18 */ bool m_isInWorld;              // in the collision world
    /* 0x19 */ bool m_isGMEnabled;              // the script hears of its collisions
};

// A collision part with a trigger
ICollide* CreateICollideTrigger(GameObject* a_object);

// The object's collision object (it must have a collision part)
static inline CollisionObject* GetCollisionObject(const GameObject* a_object) {
    return a_object->m_collide->m_object;
}

#endif
