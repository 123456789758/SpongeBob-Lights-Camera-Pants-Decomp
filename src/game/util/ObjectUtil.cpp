// The file name is made up (the original's isn't known).
// Helpers on game objects: the floor's height, overlap and clearance tests, finding bones by frame
// names, and a sound's name. The names are made up.
#include "game/util/ObjectUtil.h"
#include "game/system/SBLevel.h"
#include "game/rendering/RenderWareUtil.h"
#include "engine/physics/CollisionObject.h"
#include "engine/physics/CollisionWorld.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/sound/SoundManager.h"
#include "engine/world/Zone.h"
#include "engine/physics/StaticCollisionMesh.h"
#include "engine/objects/parts/Module.h"

inline Vector3::Vector3() {}

extern "C" {
RwFrame* RwFrameForAllChildren(RwFrame* a_frame, RwFrame* (*a_callback)(RwFrame* a_child, void* a_data), void* a_data);
}

// 0x8019C608
// The floor's height under a point of the object's room (a_default if there's none)
float GetFloorHeight(GameObject* a_object, float a_posX, float a_posZ, float a_default)
{
    float height = a_default;
    FindFloorHeight(a_object, &height, a_posX, a_posZ);
    return height;
}

// 0x8019C634
// Puts the floor's height in a_height; false if there's no floor
bool FindFloorHeight(const GameObject* a_object, float* a_height, float a_posX, float a_posZ)
{
    Vector3 from(a_posX, 5000.0f, a_posZ);
    Vector3 to(a_posX, -5000.0f, a_posZ);
    if (a_object->m_world != 0 && a_object->m_world->m_collisionWorld != 0 && a_object->m_zones[0] != 0) {
        CollisionObject* room = a_object->m_zones[0]->m_collision;
        if (room != 0) {
            CollisionHit hit;
            Array<CollisionObject*> rooms;
            rooms.Add(room);
            if (a_object->m_world->m_collisionWorld->CastSegmentAgainst(&from, &to, &hit, &rooms)) {
                *a_height = hit.m_point.y;
                return true;
            }
        }
    }
    return false;
}

// 0x8019C75C
// A colour from a vector of 0 to 1 components, plus alpha
RwRGBA VectorToColor(const Vector3* a_color, unsigned char a_alpha)
{
    RwRGBA color = {0, 0, 0, 0};
    color.red = 255.0f * a_color->x;
    color.green = 255.0f * a_color->y;
    color.blue = 255.0f * a_color->z;
    color.alpha = a_alpha;
    return color;
}

// 0x8019C7C4
// Makes an object from the named data, in a_object's room
GameObject* CreateObjectInRoom(GameObject* a_object, const char* a_name, bool a_children)
{
    if (a_object->m_world != 0 && a_object->m_zones[0] != 0 && a_object->m_zones[0]->m_data->m_name != 0) {
        return a_object->m_world->CreateObject(a_name, 0, a_object->m_zones[0]->m_data->m_name, a_children);
    }
    return 0;
}

// 0x8019C82C
// Puts the frame's deepest child in a_data, if it's given
RwFrame* FindDeepestFrame(RwFrame* a_frame, void* a_data)
{
    if (a_data != 0) {
        *static_cast<RwFrame**>(a_data) = a_frame;
    }
    RwFrameForAllChildren(a_frame, FindDeepestFrame, a_data);
    return a_frame;
}

// 0x8019C87C
// The bone under the named frame of the object's model (-1 if none)
int FindBoneIdByFrameName(GameObject* a_object, const char* a_name)
{
    if (a_object->m_animate == 0) {
        return -1;
    }
    RpHAnimHierarchy* hierarchy = a_object->m_animate->AnimBlender::m_hierarchy;
    if (hierarchy == 0) {
        return -1;
    }
    RwFrame* frame = FindFrameByName(hierarchy->parentFrame, a_name);
    if (frame == 0) {
        return -1;
    }
    RwFrame* child = 0;
    RwFrameForAllChildren(frame, FindDeepestFrame, &child);
    if (child == 0) {
        return -1;
    }
    const char* bone = GetFrameName(child);
    if (bone == 0) {
        return -1;
    }
    IHierarchy* tree = a_object->GetOrCreateHierarchy();
    if (tree == 0) {
        return -1;
    }
    return tree->FindBoneId(bone);
}

// ICollide.h's inline GetCollisionObject changes the code here
static inline CollisionObject* GetCollisionObject(GameObject* a_object) {
    return a_object->m_collide->m_object;
}

// 0x8019C94C
// Adds the collision objects of every player object but a_skip that has collision on
void GetOtherPlayersCollisions(Array<CollisionObject*>* a_out, GameObjectHandle a_skip)
{
    SBLevel* world = static_cast<SBLevel*>(g_world);
    if (world != 0) {
        for (int i = 0; i < world->m_playerObjects.m_size; i++) {
            if (!(world->GetPlayerObjects()[i] == a_skip) && world->GetPlayerObjects()[i].m_value != 0) {
                GameObject* object = GetObjectCopy(world->GetPlayerObjects()[i]);
                if (object != 0 && object->m_collide != 0 && object->m_collide->m_isInWorld) {
                    if (GetCollisionObject(object) != 0) {
                        a_out->Add(GetCollisionObject(object));
                    }
                }
            }
        }
    }
}

// 0x8019CA58
// Whether the object's box overlaps another object's, giving the way to it and its handle
bool FindOverlappingObject(GameObjectHandle a_handle, Vector3* a_direction, unsigned int* a_other)
{
    GameObject* object = GetObject(a_handle);
    if (object == 0 || object->m_collide == 0) {
        return false;
    }
    CollisionObject* collision = GetCollisionObject(object);
    if (collision == 0) {
        return false;
    }
    Array<CollisionObject*> list;
    GetOtherPlayersCollisions(&list, a_handle);
    const Vector3* centre = collision->GetCenter();
    const Vector3* extent = collision->GetExtent();
    if (collision->m_kind != 1) {
        return false;
    }
    for (unsigned int i = 0; i < list.m_size; i++) {
        CollisionObject* otherCollision = list.m_data[i];
        if (otherCollision->m_group == GROUP_PLAYER && otherCollision != 0 &&
            otherCollision->TestBox(centre, extent, 0)) {
            if (list.m_data[i]->m_collide != 0 && list.m_data[i]->m_collide->IComponent::m_owner != 0) {
                *a_other = list.m_data[i]->m_collide->IComponent::m_owner->m_handle.m_value;
            }
            *a_direction = list.m_data[i]->m_center - collision->m_center;
            return true;
        }
    }
    return false;
}

static inline GameObjectHandle GetHandle(const GameObject* a_object) {
    return a_object->m_handle;
}

// 0x8019CCF4
// The handle of the object in the contact that isn't a_handle
GameObjectHandle GetOtherContactObject(const CollisionContact* a_contact, const GameObjectHandle* a_handle)
{
    GameObject* object = a_contact->m_hit.m_object->m_collide->IComponent::m_owner;
    if (object->m_handle.m_value != a_handle->m_value) {
        return GetHandle(object);
    }
    return GetHandle(a_contact->m_mover->m_collide->IComponent::m_owner);
}

// 0x8019CD34
// Whether the object's box is clear, else puts what it hits in a_hit (true if collision is off)
bool IsBoxClear(GameObject* a_object, Vector3* a_hit)
{
    ICollide* part = a_object->m_collide;
    if (part->m_isInWorld) {
        return true;
    }
    part->Place(RwFrameGetLTM(a_object->m_frame));
    CollisionWorld* world = a_object->m_world->m_collisionWorld;
    CollisionObject* collision = a_object->m_collide->m_object;
    CollisionObject* found = 0;
    if (!world->FindTouchingBox(&collision->m_center, &collision->m_extent, collision->m_group, 0, &found)) {
        a_object->m_collide->Enable(true);
        return true;
    }
    if (a_hit != 0) {
        *a_hit = found->m_center;
    }
    return false;
}

// 0x8019CE1C
// As above, testing a sphere at the bottom of the object's box
bool IsSphereClear(GameObject* a_object, Vector3* a_hit)
{
    ICollide* part = a_object->m_collide;
    if (part->m_isInWorld) {
        return true;
    }
    part->Place(RwFrameGetLTM(a_object->m_frame));
    CollisionWorld* world = a_object->m_world->m_collisionWorld;
    CollisionObject* collision = a_object->m_collide->m_object;
    Vector3 bottom = collision->m_center;
    CollisionObject* found = 0;
    bottom.y -= collision->m_extent.y;
    if (!world->FindTouchingSphere(collision->m_extent.x, &bottom, collision->m_group, 0, &found)) {
        a_object->m_collide->Enable(true);
        return true;
    }
    if (a_hit != 0) {
        *a_hit = found->m_center;
    }
    return false;
}

// 0x8019CF28
// Whether the box is clear of everything with the given masks, else puts what it hits in a_hit
bool IsBoxClearOfMasks(GameObject* a_object, unsigned int a_groupMask, unsigned int a_mask5C, Vector3* a_hit)
{
    CollisionWorld* world = a_object->m_world->m_collisionWorld;
    CollisionObject* collision = a_object->m_collide->m_object;
    CollisionObject* found = 0;
    unsigned int oldUnk5C;
    unsigned int oldGroup;
    oldGroup = collision->m_group;
    oldUnk5C = collision->m_blockMask;
    collision->m_group = 0;
    collision->m_blockMask = 0;
    if (!world->FindTouchingBox(&collision->m_center, &collision->m_extent, a_groupMask | a_mask5C, 0, &found)) {
        collision->m_group = a_groupMask;
        collision->m_blockMask = a_mask5C;
        return true;
    }
    collision->m_group = oldGroup;
    collision->m_blockMask = oldUnk5C;
    if (a_hit != 0) {
        *a_hit = found->m_center;
    }
    return false;
}

// Restarts the part's clock; returns the seconds since the last update (a third at most)
static inline float RestartClock(IThink* a_part, unsigned int a_now)
{
    float dt = 0.001f * (a_now - a_part->IThinkBase::m_lastUpdateTime);
    a_part->IThinkBase::m_lastUpdateTime = a_now;
    dt = dt > 0.33333f ? 0.33333f : dt;
    return dt;
}

// 0x8019CFE0
// Starts and stops updating a part
void SetThinkUpdating(IThink* a_part, bool a_on)
{
    if (a_on) {
        a_part->m_skipSteps = 0;
        // (how long it had been isn't used)
        RestartClock(a_part, g_world->m_timeMs);
    } else {
        a_part->m_skipSteps = -1;
        unsigned int interval = a_part->m_skipSteps;
        if (a_part->IThinkBase::m_waitSteps == 0) {
            a_part->IThinkBase::m_waitSteps = interval;
        } else {
            a_part->IThinkBase::m_waitSteps--;
        }
    }
    a_part->m_updateFlags &= ~UPDATE_BY_OWNER;
}

// 0x8019D054
// Puts the time of the first event whose name starts with a_name in a_out
bool AnimEventLookup::FindEventTime(const String& a_name, float* a_out) const
{
    AnimDataView* data = m_data;
    if (data == 0) {
        return false;
    }
    for (unsigned int i = 0; i < data->m_events.m_size; i++) {
        AnimEventView& entry = data->m_events[i];
        if (entry.m_name.FindFirst(a_name.m_chars) == 0) {
            *a_out = entry.m_time;
            return true;
        }
    }
    return false;
}

// 0x8019D0E4
String GetSoundName(const SoundInstance* a_sound)
{
    return a_sound->m_name;
}
