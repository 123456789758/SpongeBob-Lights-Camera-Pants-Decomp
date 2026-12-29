// The file name is made up (the original's isn't known).
// Trigger, an object of type 4: a collision trigger (a box or a sphere, from the object's frame)
// that calls the object's script functions OnTriggerEnter and OnTriggerLeave with the objects that
// come into it and leave it. Those two names are real (script functions); the others are made up,
// and unknown things keep their address names.
// This file also emits an unused weak copy of gmUserObject::GetType, which the original's linker
// would have stripped.
#include "engine/objects/GameObject.h"
#include "engine/math/MatrixUtil.h"
#include "engine/physics/CollisionObject.h"
#include "engine/world/World.h"
#include "engine/objects/Trigger.h"
#include "engine/physics/CollisionTrigger.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/objects/parts/IPfx.h"
#include "gmCallScript.h"

inline Vector3::Vector3() {}

// Takes a scale out of an axis
static inline void Unscale(Vector3& a_axis, float a_scale) {
    if (a_scale == 0.0f) {
        a_axis.x = a_axis.y = a_axis.z = 0.0f;
#if AVOID_UB || FIX_BUGS
        return;
#endif
    }
    //! @bug: with a scale of 0 this still divides by it, so the zeroed axis becomes NaN. Nothing uses
    //! this: no trigger in the game has a scale of 0
    float inv = 1.0f / a_scale;
    a_axis.x *= inv;
    a_axis.y *= inv;
    a_axis.z *= inv;
}

static void CallOnTriggerEnter(GameObject* a_object, GameObject* a_other);
static void CallOnTriggerLeave(GameObject* a_object, GameObject* a_other);

// 0x80028C00
// Called by the collision trigger as objects come and go
static void OnTriggerCollision(CollisionTrigger* a_trigger, CollisionObject* a_other, int a_left) {
    ICollide* otherPart = a_other->m_collide;
    ICollide* part = a_trigger->m_collide;
    GameObject* self = part->m_owner;
    GameObject* other = otherPart->m_owner;
    if (otherPart->m_isGMEnabled && part->m_isGMEnabled) {
        if (!a_left) {
            CallOnTriggerEnter(self, other);
        } else {
            CallOnTriggerLeave(self, other);
        }
    }
}

// 0x80028C58
Trigger::Trigger(const GameObjectHandle& a_handle, int a_typeFlags)
    : GameObject(a_handle, a_typeFlags | TYPE_FLAG_TRIGGER) {}

// 0x80028CA0
Trigger::~Trigger() {}

// 0x80028D08
bool Trigger::Init(World* a_world, ObjectData* a_data) {
    RwMatrixTag* matrix;
    CollisionTrigger* trigger;
    TriggerData* data = static_cast<TriggerData*>(a_data);
    GameObject::Init(a_world, a_data);
    m_collide = CreateICollideTrigger(this);
    int mask = data->m_collisionMask;
    trigger = static_cast<CollisionTrigger*>(m_collide->m_object);
    trigger->m_group = GROUP_TRIGGER;
    trigger->m_blockMask = mask;
    trigger->m_callback = OnTriggerCollision;
    // The trigger is where the frame is, as big as its scale
    matrix = &m_frame->modelling;
    Vector3 pos(matrix->pos);
    Vector3 scale;
    MatrixGetScale(matrix, &scale);
    if (data->m_shape == 0) {
        // A box: the frame's axes without the scale
        Vector3 axes[3] = {matrix->right, matrix->up, matrix->at};
        Unscale(axes[0], scale.x);
        Unscale(axes[1], scale.y);
        Unscale(axes[2], scale.z);
        scale *= 0.5f;
        // Sitting on the frame's position
        pos.y += scale.y;
        trigger->SetPosition(&pos);
        m_collide->m_offset = Vector3(0.0f, scale.y, 0.0f);
        // Lined up with the world's axes, it's a plain box
        if (axes[0].x > 0.99f && axes[1].y > 0.99f && axes[2].z > 0.99f) {
            trigger->SetBox(&scale);
        } else {
            trigger->SetOrientedBox(axes, (const Vector3Inline*)&scale);
        }
    } else if (data->m_shape == 1) {
        // A sphere
        scale *= 0.5f;
        trigger->SetSphere(scale.x);
        trigger->SetPosition(&pos);
        m_collide->m_offset = Vector3(0.0f, 0.0f, 0.0f);
    }
    ReleaseMove();
    if (data->m_moveData != 0 && data->m_moveData->m_kind == 1) {
        m_move = CreateIMoveFrame(this, data->m_moveData, data);
    }
    if (data->m_scriptData != 0) {
        m_script = CreateIScript(this, data->m_scriptData, data->FindChunk(0xA0006));
    }
    return true;
}

// 0x80029064
static void CallOnTriggerEnter(GameObject* a_object, GameObject* a_other) {
    IScript* script = a_object->m_script;
    if (script == 0) {
        return;
    }
    if (gmCallScript::BeginObject("OnTriggerEnter", &script->m_table, script->GetUserObject(), true)) {
        gmCallScript::Thread()->m_user = (int)a_object;
        gmCallScript::AddParamUser(a_other->GetOrCreateScript()->GetUserObject());
        gmCallScript::End();
    }
}

// 0x800292D0
static void CallOnTriggerLeave(GameObject* a_object, GameObject* a_other) {
    IScript* script = a_object->m_script;
    if (script == 0) {
        return;
    }
    if (gmCallScript::BeginObject("OnTriggerLeave", &script->m_table, script->GetUserObject(), true)) {
        gmCallScript::Thread()->m_user = (int)a_object;
        gmCallScript::AddParamUser(a_other->GetOrCreateScript()->GetUserObject());
        gmCallScript::End();
    }
}
