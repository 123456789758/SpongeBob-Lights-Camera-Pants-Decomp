// The file name is made up (the original's isn't known).
// ICollide, an object's collision part: it makes the collision object, keeps it with the object's
// frame and in the world's collision world, and tells the script about touches (OnReact) and
// crushes (OnSquash). Then the script functions.
// The gmf functions' names are real (scripts); the other names are made up, and the functions whose
// purpose is unknown keep their address names.
#include "engine/objects/parts/ICollide.h"
#include "engine/objects/parts/IMoveJitter.h"
#include "engine/macros.h"
#include "engine/world/World.h"
#include "engine/physics/CollisionWorld.h"
#include "engine/physics/ZoneCollisionWorld.h"
#include "engine/physics/CollisionBox.h"
#include "engine/physics/CollisionMesh.h"
#include "engine/physics/MovingCollisionMesh.h"
#include "engine/physics/StaticCollisionMesh.h"
#include "engine/physics/CollisionSphere.h"
#include "engine/physics/CollisionTrigger.h"
#include "engine/objects/parts/IMoveFrame.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/memory/EngineHeap.h"
#include "game/rendering/RenderWareUtil.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "engine/math/VectorSet.h"
#include <new>
#include <stdint.h>

extern gmType GM_GAMEOBJECT;

inline Vector3::Vector3() {}

// 0x800304C4
void ICollide::Release() {
    if (m_object->m_world != 0) {
        m_object->m_world->RemoveObject(m_object);
    }
    m_object->~CollisionObject();
    this->~ICollide();
    MemFree(this);
}

static inline void* AlignUp(void* a_pointer, unsigned int a_alignment) {
    return (void*)(((uintptr_t)a_pointer + a_alignment - 1) & ~(a_alignment - 1));
}
// A new collision part, with its collision object (a T) after it in the same block
template <class T>
static inline ICollide* NewCollisionPart(GameObject* a_object, unsigned int a_alignment, bool a_tellsScript) {
    void* memory = MemAlloc(sizeof(ICollide) + sizeof(T) + a_alignment, 0);
    T* object = static_cast<T*>(AlignUp(static_cast<ICollide*>(memory) + 1, a_alignment));
    ICollide* part = (ICollide*)memory;
    new (part) ICollide;
    new (object) T;
    part->SetOwner(a_object);
    part->m_object = object;
    object->m_collide = part;
    if (a_tellsScript) {
        object->m_onTouch = ICollideTouched;
    }
    return part;
}

// 0x80030538
ICollide* CreateICollideTrigger(GameObject* a_object) {
    // The collision part, and its collision object after it, aligned to 8
    char* memory = (char*)MemAlloc(sizeof(ICollide) + sizeof(CollisionTrigger) + 8, 0);
    ICollide* part = (ICollide*)memory;
    memory += sizeof(ICollide);
    memory = (char*)AlignUp(memory, 8);
    CollisionTrigger* object = (CollisionTrigger*)memory;
    new (part) ICollide;
    new (object) CollisionTrigger;
    part->SetOwner(a_object);
    part->m_object = object;
    object->m_collide = part;
    return part;
}

// The data a collision part is made from. The group is 0-9; the shape is a box, sphere, mesh or
// moving mesh.
struct ICollideData {
    /* 0x00 */ int unk0;  // never read, 0 in all the game's data
    /* 0x04 */ int m_group;
    /* 0x08 */ int m_shape;
    /* 0x0C */ int m_response;
    /* 0x10 */ Vector3 m_size;
    /* 0x1C */ unsigned char m_isInWorld;
    /* 0x1D */ unsigned char unk1D;  // loaded from the level, never read
    /* 0x1E */ unsigned char m_isMoving;
    /* 0x20 */ int m_blocksMask;
    /* 0x24 */ int m_touchedByMask;
};

// 0x80030604
ICollide* CreateICollide(GameObject* a_object, void* a_data, const RwMatrixTag* a_matrix) {
    ICollideData* data = (ICollideData*)a_data;
    ICollide* part = 0;
    switch (data->m_shape) {
    case 0: {
        part = NewCollisionPart<CollisionBox>(a_object, 8, true);
        CollisionBox* box = static_cast<CollisionBox*>(part->m_object);
        Vector3 extent(data->m_size);
        box->SetExtent(&extent);
        // The box's center is above the object's position
        Vector3 pos(a_matrix->pos);
        part->m_offset = Vector3(0.0f, data->m_size.y, 0.0f);
        Vector3 at(pos.x + part->m_offset.x, pos.y + part->m_offset.y, pos.z + part->m_offset.z);
        box->SetPosition(&at);
        break;
    }
    case 1: {
        part = NewCollisionPart<CollisionSphere>(a_object, 8, true);
        CollisionSphere* sphere = static_cast<CollisionSphere*>(part->m_object);
        sphere->SetRadius(data->m_size.x);
        Vector3 pos(a_matrix->pos);
        part->m_offset = Vector3(0.0f, data->m_size.y, 0.0f);
        Vector3 at(pos.x + part->m_offset.x, pos.y + part->m_offset.y, pos.z + part->m_offset.z);
        sphere->SetPosition(&at);
        break;
    }
    case 2:
        part = NewCollisionPart<CollisionMesh>(a_object, 16, true);
        break;
    case 3:
        part = NewCollisionPart<MovingCollisionMesh>(a_object, 16, true);
        {
            MovingCollisionMesh* mesh = static_cast<MovingCollisionMesh*>(part->m_object);
            if (data->m_isMoving) {
                mesh->m_pushes = true;
            }
        }
        break;
    }
    if (part != 0) {
        int blocksMask = data->m_blocksMask;
        int touchedByMask = data->m_touchedByMask;
        int group = 0;
        switch (data->m_group) {
        case 0:
            group = GROUP_LEVEL;
            break;
        case 1:
            group = GROUP_OBJECT;
            break;
        case 2:
            group = GROUP_PLAYER;
            break;
        case 3:
            group = GROUP_UNK8;
            break;
        case 4:
            group = GROUP_UNK10;
            break;
        case 5:
            group = GROUP_UNK20;
            break;
        case 6:
            group = GROUP_TRIGGER;
            break;
        case 7:
            group = GROUP_UNK80;
            break;
        case 8:
            group = GROUP_LEVEL_ONLY;
            break;
        case 9:
            group = GROUP_UNK200;
            break;
        }
        part->m_object->m_group = group;
        part->m_object->m_blockMask = blocksMask;
        part->m_object->m_touchMask = touchedByMask;
        switch (data->m_response) {
        case 0:
            part->m_object->m_moveMode = MOVE_FREE;
            break;
        case 1:
            part->m_object->m_moveMode = MOVE_STOP;
            break;
        case 2:
            part->m_object->m_moveMode = MOVE_BOUNCE;
            break;
        case 3:
            part->m_object->m_moveMode = MOVE_SLIDE;
            break;
        case 4:
            part->m_object->m_moveMode = MOVE_STEP;
            break;
        default:
            part->m_object->m_moveMode = MOVE_FREE;
            break;
        }
        part->m_isInWorld = data->m_isInWorld != 0;
    }
    return part;
}

// The offset of an atomic's collision plugin data
extern int g_clumpDataOffset;

// The collision data in a clump's plugin data
struct AtomicCollisionData {
    /* 0x00 */ RwSphere* m_cullSphere;
    /* 0x04 */ CollisionMeshData* m_collisionData;
};

// The engine's transforms are laid out as RenderWare's matrices
static inline const Transform* ToTransform(const RwMatrixTag* a_matrix) {
    return reinterpret_cast<const Transform*>(a_matrix);
}

// 0x80030B20
bool ICollide::Place(const RwMatrixTag* a_matrix) {
    CollisionObject* object = m_object;
    if (object->m_world == 0) {
        switch (object->m_kind) {
        case 3:
        case 5:
            static_cast<CollisionMesh*>(object)->SetTransform(ToTransform(a_matrix));
            break;
        default:
            Vector3 position(a_matrix->pos.x + m_offset.x, a_matrix->pos.y + m_offset.y, a_matrix->pos.z + m_offset.z);
            m_object->SetPosition(&position);
            break;
        }
        return true;
    }
    return false;
}

// 0x80030BD8
bool ICollide::Move(const RwMatrixTag* a_matrix, bool a_useAxes, bool a_dontMove) {
    if (m_object->m_world == 0) {
        const_cast<RwMatrixTag*>(a_matrix)->flags &= ~MATRIX_IDENTITY;
        RwFrameTransform(m_owner->m_frame, a_matrix, 0);
        return true;
    }
    if (a_useAxes) {
        // The new axes, at the frame's position
        RwMatrixTag axesMatrix __attribute__((aligned(16)));
        axesMatrix = *a_matrix;
        CopyToRw(axesMatrix.pos, RwPositionOf(m_owner));
        axesMatrix.flags &= ~MATRIX_IDENTITY;
        RwFrameTransform(m_owner->m_frame, &axesMatrix, 0);
    }
    CollisionObject* object = m_object;
    switch (object->m_kind) {
    case 5:
        return static_cast<MovingCollisionMesh*>(object)->MoveTransform(ToTransform(a_matrix));
    }
    if (a_dontMove) {
        return true;
    }
    Vector3 position(a_matrix->pos.x + m_offset.x, a_matrix->pos.y + m_offset.y, a_matrix->pos.z + m_offset.z);
    return object->MoveTo(&position);
}

// 0x80030D80
void ICollide::UpdateFrame() {
    CollisionObject* object = m_object;
    GameObject* owner = m_owner;
    switch (object->m_kind) {
    case 5:
        TransformFrame(
            owner->m_frame,
            reinterpret_cast<const RwMatrixTag*>(&static_cast<MovingCollisionMesh*>(object)->m_transform), 0);
        break;
    default:
        RwV3d position;
        position.x = object->m_center.x - m_offset.x;
        position.y = object->m_center.y - m_offset.y;
        position.z = object->m_center.z - m_offset.z;
        SetFramePosition(owner->m_frame, &position);
        break;
    }
    owner->RefreshLights();
}

// 0x80030E20
bool ICollide::Activate() {
    
// The collision data of the object's model
    CollisionMeshData* data = 0;
    IRender* model = m_owner->m_render;
    if (model != 0) {
        void* atomic = model->GetClump();
        if (atomic != 0) {
            data = ((AtomicCollisionData*)((char*)atomic + g_clumpDataOffset))->m_collisionData;
        }
    }
    switch (m_object->m_kind) {
    case 3:
    case 5: {
        CollisionMesh* mesh = static_cast<CollisionMesh*>(m_object);
        if (data != 0) {
            mesh->SetData(data);
            mesh->SetTransform(ToTransform(RwFrameGetLTM(m_owner->m_frame)));
            m_offset = mesh->m_centerOffset;
        } else {
            m_owner->ReleaseCollide();
            return false;
        }
        break;
    }
    }
    if (m_isInWorld && m_owner->m_zoneCount != 0) {
        // The object's room is the key
        m_owner->m_world->m_collisionWorld->AddObject(m_object, (unsigned int)m_owner->m_zones[0], false);
    }
    return true;
}

// 0x80030F48
void ICollide::Deactivate() {
    if (m_object->m_world != 0) {
        m_object->m_world->RemoveObject(m_object);
    }
    CollisionObject* object = m_object;
    switch (object->m_kind) {
    case 2:
        static_cast<StaticCollisionMesh*>(object)->SetData(0);
        break;
    case 3:
    case 5:
        static_cast<CollisionMesh*>(object)->SetData(0);
        break;
    }
}

// 0x80030FC8
bool ICollide::Enable(bool a_isIn) {
    if (a_isIn == m_isInWorld) {
        return true;
    }
    GameObject* owner = m_owner;
    if (owner == 0 || owner->m_zoneCount == 0) {
        return false;
    }
    unsigned int key = (unsigned int)owner->m_zones[0];
    CollisionObject* object = m_object;
    ZoneCollisionWorld* world = owner->m_world->m_collisionWorld;
    if (a_isIn) {
        m_isInWorld = true;
        if (object->m_world == 0) {
            Place(RwFrameGetLTM(owner->m_frame));
            // Put somewhere free near it (if it's a sphere or a box), else where it is
            Vector3 pad(1.0f, 2.0f, 1.0f);
            if (!world->AddObjectAtFreeSpot(object, &pad, key)) {
                world->AddObject(object, key, false);
            }
        }
    } else {
        m_isInWorld = false;
        if (object->m_world != 0) {
            world->RemoveObject(object);
        }
    }
    return true;
}

// 0x80031170
bool IsTouching(ICollide* a_first, ICollide* a_second) {
    if (a_first->m_object != 0 && a_second != 0 && a_second->m_object != 0) {
        for (CollisionContact* contact = a_first->m_object->GetContacts(); contact != 0; contact = contact->m_next) {
            if (contact->m_hit.m_object == a_second->m_object || contact->m_mover == a_second->m_object) {
                return true;
            }
        }
    }
    return false;
}

static inline ICollide* GetCollisionPart(GameObject* a_object) {
    return a_object->m_collide;
}

// Named after their script functions (real); the gmf prefix is made up

// 0x800311F4
// ICollideType(): whether the object has a collision part
int gmfICollideType(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0) {
        if (object->m_collide != 0) {
            a_thread->PushInt(1);
        } else {
            a_thread->PushInt(0);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80031294
// ICollideEnable(on = 1): puts the object's collision object in the collision world, or takes it
// out
int gmfICollideEnable(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0) {
        int on = a_thread->ParamInt(0, 1);
        ICollide* part = GetCollisionPart(object);
        if (part != 0 && part->Enable(on != 0)) {
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// 0x80031344
// ICollideGetFloorName(): the name of the object the object stands on ("zpw" if that isn't an
// object)
int gmfICollideGetFloorName(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0) {
        ICollide* part = GetCollisionPart(object);
        if (part != 0) {
            CollisionObject* floor = part->m_object->m_ground;
            if (floor != 0) {
                ICollide* floorPart = floor->m_collide;
                if (floorPart != 0) {
                    a_thread->PushNewString(floorPart->m_owner->m_name.m_chars);
                } else {
                    a_thread->PushNewString("zpw");
                }
            }
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80031448
// ICollideIsInTrigger(trigger): whether the object is in the trigger object's trigger
int gmfICollideIsInTrigger(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_USER_PARAM(GameObject*, GM_GAMEOBJECT, triggerObject, 0);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && triggerObject != 0) {
        ICollide* part = GetCollisionPart(object);
        ICollide* triggerPart = GetCollisionPart(triggerObject);
        if (part != 0 && triggerPart != 0) {
            CollisionTrigger* trigger = static_cast<CollisionTrigger*>(triggerPart->m_object);
            CollisionObject* collisionObject = part->m_object;
            if (trigger->m_kind == 4) {
                if (trigger->m_objects.Find(collisionObject) != -1) {
                    a_thread->PushInt(1);
                } else {
                    a_thread->PushInt(0);
                }
                return GM_OK;
            }
        }
    }
    return GM_EXCEPTION;
}

// 0x800315A0
// ICollideIgnore(other, ignore = 1): makes the object's collision object ignore the other's (or
// stop ignoring it); with no arguments, it stops ignoring every one
int gmfICollideIgnore(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    //! @bug: reads object->m_collide before checking the object for NULL. Nothing uses this: only
    //! players that exist call it
#if FIX_BUGS
    ICollide* part = object != 0 ? GetCollisionPart(object) : 0;
#else
    ICollide* part = GetCollisionPart(object);
#endif
    if (object != 0 && part != 0) {
        if (GM_NUM_PARAMS == 0) {
            part->m_object->ClearIgnored();
        } else {
            GM_CHECK_USER_PARAM(GameObject*, GM_GAMEOBJECT, other, 0);
            int ignore = a_thread->ParamInt(1, 1);
            if (other != 0) {
                ICollide* otherPart = GetCollisionPart(other);
                if (otherPart != 0) {
                    part->m_object->Ignore(otherPart->m_object, ignore != 0);
                }
            }
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8003168C
// ICollideEnableGM(on = 1): whether the object's script hears of its collisions
int gmfICollideEnableGM(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    int on = a_thread->ParamInt(0, 1);
    if (object != 0) {
        ICollide* part = GetCollisionPart(object);
        if (part != 0) {
            part->m_isGMEnabled = on != 0;
        }
    }
    return GM_OK;
}

gmFunctionEntry s_ICollideLib[] = {
    {"ICollideType", gmfICollideType},
    {"ICollideEnable", gmfICollideEnable},
    {"ICollideGetFloorName", gmfICollideGetFloorName},
    {"ICollideIsInTrigger", gmfICollideIsInTrigger},
    {"ICollideIgnore", gmfICollideIgnore},
    {"ICollideEnableGM", gmfICollideEnableGM},
};

// 0x80031708
void BindICollideLib(gmMachine* a_machine, int a_type) {
    a_machine->RegisterTypeLibrary(a_type, s_ICollideLib, ARRAY_SIZE(s_ICollideLib));
}

static inline ICollide* GetPartOf(CollisionObject* a_object) {
    return a_object->m_collide;
}

// 0x80031734
void ICollideTouched(CollisionObject* a_self, CollisionObject* a_other, int a_touch, CollisionHit* a_hit) {
    switch (a_touch) {
    case 0: {
        // OnSquash()
        ICollide* part = a_self->m_collide;
        if (part != 0 && part->m_isGMEnabled) {
            GameObject* object = part->m_owner;
            IScript* script = object->m_script;
            if (script != 0) {
                if (gmCallScript::BeginObject("OnSquash", &script->m_table, script->GetUserObject(), true)) {
                    gmCallScript::Thread()->m_user = (int)object;
                    gmCallScript::End();
                }
            }
        }
        break;
    }
    case 1: {
        // OnReact(other, normalX, normalY, normalZ, t)
        ICollide* part = GetPartOf(a_self);
        if (part != 0 && part->m_isGMEnabled && (a_other->m_collide == 0 || a_other->m_collide->m_isGMEnabled)) {
            GameObject* object = part->m_owner;
            if (object != 0) {
                IScript* script = object->m_script;
                if (script != 0) {
                    if (gmCallScript::BeginObject("OnReact", &script->m_table, script->GetUserObject(),
                                                  true)) {
                        gmCallScript::Thread()->m_user = (int)object;
                        if (a_other->m_collide != 0 && a_other->m_collide->m_owner != 0) {
                            IScript* otherScript = a_other->m_collide->m_owner->GetOrCreateScript();
                            gmCallScript::AddParamUser(otherScript->GetUserObject());
                        } else {
                            gmCallScript::AddParamNull();
                        }
                        if (a_hit != 0) {
                            gmCallScript::AddParamFloat(a_hit->m_normal.x);
                            gmCallScript::AddParamFloat(a_hit->m_normal.y);
                            gmCallScript::AddParamFloat(a_hit->m_normal.z);
                            gmCallScript::AddParamFloat(a_hit->m_fraction);
                        }
                        gmCallScript::End();
                    }
                }
            }
        }
        break;
    }
    }
}

// 0x80031D6C
ICollide::~ICollide() {}
