// The file name is made up (the original's isn't known).
// The collision world: spatial indexes kept under keys, the objects added to them, queries (points,
// boxes, segments and sweeps) against what's in them, and moving objects through the world (sliding
// along what they hit), with the contacts and triggers that come of it (CollisionWorld.h). The names
// are made up; unknown things keep their address names.
// This file also emits weak copies the original's linker dropped (the plane's destructor, and the
// growable arrays' grow and destructor for ints and object pointers).

#include <cstdlib>
#include "engine/physics/CollisionWorld.h"
#include "engine/physics/Transform.h"
#include "engine/physics/CollisionMeshData.h"
#include "engine/physics/MovingCollisionMesh.h"
#include "engine/physics/CollisionTrigger.h"
#include "engine/physics/CollisionMath.h"

// COLLISION_DEBUG_ flags (CollisionMeshData.h)
extern unsigned int g_collisionDebugFlags;
// The transform taking a_from to a_to (MatrixUtil.cpp)
void TransformInvertMultiply(Transform* a_out, const Transform* a_from, const Transform* a_to);

// In this file the vector's default constructor is known (and inlined)
inline Vector3::Vector3() {}

// The a_index'th index the object is in
static inline CollisionIndex* GetIndex(const CollisionObject* a_object, int a_index) {
    return a_object->m_indexes[a_index];
}

// The a_index'th trigger the object is in
static inline CollisionTrigger* GetTrigger(const CollisionObject* a_object,
                                           int a_index) { return a_object->m_triggers[a_index]; }

// 0x80013D40
CollisionWorld::CollisionWorld() : m_indexTable(0x20), m_contactPool(sizeof(CollisionContact), 0x20) {
    m_locked = false;
    m_queryStamp = 1;
    m_moveStamp = 1;
    m_frame = 1;
    m_movingObject = 0;
}

// 0x80013EA0
CollisionWorld::~CollisionWorld() {}

// 0x80014060
bool CollisionWorld::Unlock() {
    if (m_locked) {
        m_locked = false;
        return true;
    }
    return false;
}

// 0x80014084
bool CollisionWorld::Lock() {
    if (m_locked) {
        return false;
    }
    m_locked = true;
    return true;
}

// 0x800140A8
bool CollisionWorld::AddIndex(CollisionKey a_key, const Vector3& a_min,
                              const Vector3& a_max) {
    if (m_locked) {
        return false;
    }
    if (a_key == 0) {
        return false;
    }
    if (m_indexTable.Find(a_key) != 0) {
        return false;
    }
    CollisionIndex* index = new CollisionIndex(a_key, a_min, a_max);
    m_indexList.Append(index);
    m_indexTable.Add(a_key, index);
    return true;
}

// 0x80014184
bool CollisionWorld::RemoveIndex(CollisionKey a_key) {
    if (m_locked) {
        return false;
    }
    CollisionIndex** found = m_indexTable.Find(a_key);
    if (found != 0) {
        CollisionIndex* index = *found;
        m_indexTable.Remove(a_key);
        index->ListLink::m_next->m_prev = index->ListLink::m_prev;
        index->ListLink::m_prev->m_next = index->ListLink::m_next;
        delete index;
        return true;
    }
    return false;
}

// 0x80014234
bool CollisionWorld::AddObject(CollisionObject* a_object, CollisionKey a_key, bool a_direct) {
    if (m_locked) {
        return false;
    }
    if (a_object->m_world != 0) {
        return false;
    }
    if (a_direct) {
        ClearSearchList();
        if (SearchIndex(a_key) == 0) {
            return false;
        }
    } else {
        GatherBoxIndexes(a_key, &a_object->m_center, &a_object->m_extent);
    }
    a_object->m_indexCount = m_searchList.m_size;
    for (unsigned int i = 0; i < m_searchList.m_size; i++) {
        a_object->m_indexes[i] = m_searchList.m_data[i];
        m_searchList.m_data[i]->Add(a_object);
    }
    if (a_object->m_kind == KIND_TRIGGER) {
        FillTrigger((CollisionTrigger*)a_object);
    }
    AddToTriggers(a_object);
    a_object->m_world = this;
    a_object->OnAdded();
    if (!a_direct) {
        OnObjectPlaced(a_object, true);
    }
    return true;
}

// 0x80014390
bool CollisionWorld::AddObjectAtFreeSpot(CollisionObject* a_object, const Vector3* a_padding, CollisionKey a_key) {
    if (m_locked) {
        return false;
    }
    if (a_object->m_world != 0) {
        return false;
    }
    if (a_object->m_kind != KIND_BOX && a_object->m_kind != KIND_SPHERE) {
        return AddObject(a_object, a_key, false);
    }
    Vector3 position = a_object->m_center;
    if (!FindFreeSpot(&position, &a_object->m_extent, a_padding, a_object->m_group, a_key, a_object)) {
        return false;
    }
    a_object->SetPosition(&position);
    a_object->m_indexCount = m_searchList.m_size;
    for (unsigned int i = 0; i < m_searchList.m_size; i++) {
        a_object->m_indexes[i] = m_searchList.m_data[i];
        m_searchList.m_data[i]->Add(a_object);
    }
    AddToTriggers(a_object);
    a_object->m_world = this;
    a_object->OnAdded();
    OnObjectPlaced(a_object, false);
    return true;
}

// Forgets the ground found (inlined everywhere, so the original has no copy of its own)
void CollisionWorld::ClearGround() {
    m_ground = 0;
    m_groundTriangle = -1;
    m_groundNormal.x = 0.0f;
    m_groundNormal.y = 1.0f;
    m_groundNormal.z = 0.0f;
}

// 0x800145E8
bool CollisionWorld::RemoveObject(CollisionObject* a_object) {
    if (m_locked) {
        return false;
    }
    if (a_object->m_world != this) {
        return false;
    }
    a_object->Detach();
    for (int i = 0; i < a_object->m_indexCount; i++) {
        a_object->m_indexes[i]->Remove(a_object);
    }
    UnmarkMoved(a_object);
    a_object->m_world = 0;
    return true;
}

// 0x800146B8
void CollisionWorld::MarkMoved(CollisionObject* a_object) {
    if (a_object->m_movedStamp != m_moveStamp) {
        switch (a_object->m_kind) {
        case KIND_MOVING_MESH:
            m_movedMeshes.Add(a_object);
            break;
        case KIND_TRIGGER:
            m_movedTriggers.Add(a_object);
            break;
        default:
            m_movedObjects.Add(a_object);
            break;
        }
        a_object->m_movedStamp = m_moveStamp;
    }
}

// 0x800147D0
void CollisionWorld::UnmarkMoved(CollisionObject* a_object) {
    switch (a_object->m_kind) {
    case KIND_MOVING_MESH:
        m_movedMeshes.Remove(a_object);
        break;
    case KIND_TRIGGER:
        m_movedTriggers.Remove(a_object);
        break;
    default:
        m_movedObjects.Remove(a_object);
        break;
    }
}

// 0x80014990
void CollisionWorld::ClearSearchList() {
    m_searchList.Resize(0);
}

// 0x800149DC
CollisionIndex* CollisionWorld::SearchIndex(CollisionKey a_key) {
    CollisionIndex** found = m_indexTable.Find(a_key);
    if (found != 0) {
        m_searchList.Add(*found);
        return *found;
    }
    return 0;
}

// 0x80014A6C
bool CollisionWorld::QueryBox(const Vector3* a_center, const Vector3* a_extent,
                              Array<CollisionObject*>* a_results, int a_mask,
                              CollisionKey a_key, bool a_testGroup, bool a_testTouch) {
    if (a_key != 0) {
        GatherBoxIndexes(a_key, a_center, a_extent);
    }
    QueryFilter filter;
    filter.m_mask = a_mask;
    filter.m_stamp = ++m_queryStamp;
    filter.m_testGroup = a_testGroup;
    filter.m_testTouch = a_testTouch;
    bool found = false;
    for (unsigned int i = 0; i < m_searchList.m_size; i++) {
        CollisionIndex* index = m_searchList.m_data[i];
        if (index != 0 && index->QueryBox(a_center, a_extent, &filter, a_results)) {
            found = true;
        }
    }
    return found;
}

// 0x80014B50
bool CollisionWorld::TouchesSphere(float a_radius, const Vector3* a_point, int a_mask,
                                   CollisionKey a_key) {
    m_queryResults.Resize(0);
    Vector3 extent;
    extent.x = extent.y = extent.z = a_radius;
    if (QueryBox(a_point, &extent, &m_queryResults, a_mask, a_key, false, false)) {
        return TestSphereAgainst(a_radius, a_point, &m_queryResults);
    }
    return false;
}

// 0x80014C88
bool CollisionWorld::FindTouchingSphere(float a_radius, const Vector3* a_point, int a_mask,
                                        CollisionKey a_key, CollisionObject** a_hitObject) {
    m_queryResults.Resize(0);
    Vector3 extent;
    extent.x = extent.y = extent.z = a_radius;
    if (QueryBox(a_point, &extent, &m_queryResults, a_mask, a_key, false, false)) {
        return FindSphereAmong(a_radius, a_point, &m_queryResults, a_hitObject);
    }
    return false;
}

// 0x80014DC8
bool CollisionWorld::TouchesBox(const Vector3* a_center, const Vector3* a_extent,
                                int a_mask, CollisionKey a_key) {
    m_queryResults.Resize(0);
    if (QueryBox(a_center, a_extent, &m_queryResults, a_mask, a_key, false, false)) {
        return TestBoxAgainst(a_center, a_extent, &m_queryResults);
    }
    return false;
}

// 0x80014EEC
bool CollisionWorld::FindTouchingBox(const Vector3* a_center, const Vector3* a_extent,
                                     int a_mask, CollisionKey a_key, CollisionObject** a_hitObject) {
    m_queryResults.Resize(0);
    if (QueryBox(a_center, a_extent, &m_queryResults, a_mask, a_key, false, false)) {
        return FindBoxAmong(a_center, a_extent, &m_queryResults, a_hitObject);
    }
    return false;
}

// The center and half extents of the box from min to max
static inline void BoxFromCorners(const Vector3& a_min, const Vector3& a_max,
                                  Vector3* a_center, Vector3* a_extent) {
    a_extent->x = a_max.x - a_min.x;
    a_extent->y = a_max.y - a_min.y;
    a_extent->z = a_max.z - a_min.z;
    *a_extent *= 0.5f;
    a_center->x = a_min.x + a_extent->x;
    a_center->y = a_min.y + a_extent->y;
    a_center->z = a_min.z + a_extent->z;
}

// The objects passing a_mask touching the segment, added to a_results (like QueryBox)
inline bool CollisionWorld::QuerySegment(const Vector3* a_start, const Vector3* a_end,
                                         Array<CollisionObject*>* a_results, int a_mask,
                                         CollisionKey a_key, bool a_testGroup, bool a_testTouch) {
    if (a_key != 0) {
        GatherSegmentIndexes(a_key, a_start, a_end);
    }
    QueryFilter filter;
    filter.m_mask = a_mask;
    filter.m_stamp = ++m_queryStamp;
    filter.m_testGroup = a_testGroup;
    filter.m_testTouch = a_testTouch;
    bool found = false;
    for (unsigned int i = 0; i < m_searchList.m_size; i++) {
        CollisionIndex* index = m_searchList.m_data[i];
        if (index != 0 && index->QuerySegment(a_start, a_end, &filter, a_results)) {
            found = true;
        }
    }
    return found;
}

// 0x80015018
bool CollisionWorld::CastSegment(const Vector3* a_start, const Vector3* a_end,
                                 CollisionHit* a_hit, int a_mask, CollisionKey a_key) {
    m_queryResults.Resize(0);
    if (QuerySegment(a_start, a_end, &m_queryResults, a_mask, a_key, false, false)) {
        return CastSegmentAgainst(a_start, a_end, a_hit, &m_queryResults);
    }
    return false;
}

// 0x80015144
bool CollisionWorld::CastSphere(float a_radius, const Vector3* a_start,
                                const Vector3* a_end, CollisionHit* a_hit, int a_mask,
                                CollisionKey a_key) {
    Vector3 min;
    Vector3 max;
    Vector3 center;
    Vector3 extent;
    Vector3 radii;
    radii.x = radii.y = radii.z = a_radius;
    for (int i = 0; i < 3; i++) {
        if ((*a_start)[i] < (*a_end)[i]) {
            min[i] = (*a_start)[i] - radii[i];
            max[i] = (*a_end)[i] + radii[i];
        } else {
            min[i] = (*a_end)[i] - radii[i];
            max[i] = (*a_start)[i] + radii[i];
        }
    }
    BoxFromCorners(min, max, &center, &extent);
    m_queryResults.Resize(0);
    if (QueryBox(&center, &extent, &m_queryResults, a_mask, a_key, false, false)) {
        return CastSphereAgainst(a_radius, a_start, a_end, a_hit, &m_queryResults);
    }
    return false;
}

// 0x800153B4
bool CollisionWorld::CastBox(const Vector3* a_start, const Vector3* a_end,
                             const Vector3* a_extent, CollisionHit* a_hit, int a_mask,
                             CollisionKey a_key) {
    Vector3 min;
    Vector3 max;
    for (int i = 0; i < 3; i++) {
        if ((*a_start)[i] < (*a_end)[i]) {
            min[i] = (*a_start)[i] - (*a_extent)[i];
            max[i] = (*a_end)[i] + (*a_extent)[i];
        } else {
            min[i] = (*a_end)[i] - (*a_extent)[i];
            max[i] = (*a_start)[i] + (*a_extent)[i];
        }
    }
    Vector3 center;
    Vector3 sweptExtent;
    BoxFromCorners(min, max, &center, &sweptExtent);
    m_queryResults.Resize(0);
    if (QueryBox(&center, &sweptExtent, &m_queryResults, a_mask, a_key, false, false)) {
        return CastBoxAgainst(a_start, a_end, a_extent, a_hit, &m_queryResults);
    }
    return false;
}

// 0x80015610
bool CollisionWorld::TestSphereAgainst(float a_radius, const Vector3* a_point,
                                       Array<CollisionObject*>* a_objects) {
    for (unsigned int i = 0; i < a_objects->m_size; i++) {
        CollisionObject* object = a_objects->m_data[i];
        if (object != 0 && object->TestSphere((float*)a_point, 0, a_radius)) {
            return true;
        }
    }
    return false;
}

// 0x800156C0
bool CollisionWorld::FindSphereAmong(float a_radius, const Vector3* a_point,
                                     Array<CollisionObject*>* a_objects, CollisionObject** a_hitObject) {
    for (unsigned int i = 0; i < a_objects->m_size; i++) {
        CollisionObject* object = a_objects->m_data[i];
        if (object != 0 && object->TestSphere((float*)a_point, 0, a_radius)) {
            if (a_hitObject != 0) {
                *a_hitObject = object;
            }
            return true;
        }
    }
    return false;
}

// 0x8001576C
bool CollisionWorld::TestBoxAgainst(const Vector3* a_center, const Vector3* a_extent,
                                    Array<CollisionObject*>* a_objects) {
    for (unsigned int i = 0; i < a_objects->m_size; i++) {
        CollisionObject* object = a_objects->m_data[i];
        if (object != 0 && object->TestBox(a_center, a_extent, 0)) {
            return true;
        }
    }
    return false;
}

// 0x800157FC
bool CollisionWorld::FindBoxAmong(const Vector3* a_center, const Vector3* a_extent,
                                  Array<CollisionObject*>* a_objects, CollisionObject** a_hitObject) {
    for (unsigned int i = 0; i < a_objects->m_size; i++) {
        CollisionObject* object = a_objects->m_data[i];
        if (object != 0 && object->TestBox(a_center, a_extent, 0)) {
            if (a_hitObject != 0) {
                *a_hitObject = object;
            }
            return true;
        }
    }
    return false;
}

// 0x800158A0
bool CollisionWorld::CastSegmentAgainst(const Vector3* a_start, const Vector3* a_end,
                                        CollisionHit* a_hit, Array<CollisionObject*>* a_objects) {
    float best = 3.4028235e38f;
    for (unsigned int i = 0; i < a_objects->m_size; i++) {
        CollisionHit candidate;
        if (a_objects->m_data[i]->CastSegment(a_start, a_end, &candidate) && candidate.m_fraction < best) {
            *a_hit = candidate;
            best = candidate.m_fraction;
        }
    }
    return best != 3.4028235e38f;
}

// 0x800159A8
bool CollisionWorld::CastSphereAgainst(float a_radius, const Vector3* a_start,
                                       const Vector3* a_end, CollisionHit* a_hit,
                                       Array<CollisionObject*>* a_objects) {
    float best = 3.4028235e38f;
    for (unsigned int i = 0; i < a_objects->m_size; i++) {
        CollisionHit candidate;
        if (a_objects->m_data[i]->CastSphere(a_start, a_end, &candidate, a_radius) && candidate.m_fraction < best &&
            AcceptHit(&candidate)) {
            *a_hit = candidate;
            best = candidate.m_fraction;
        }
    }
    return best != 3.4028235e38f;
}

// 0x80015AE0
bool CollisionWorld::CastBoxAgainst(const Vector3* a_start, const Vector3* a_end,
                                    const Vector3* a_extent, CollisionHit* a_hit,
                                    Array<CollisionObject*>* a_objects) {
    float best = 3.4028235e38f;
    for (unsigned int i = 0; i < a_objects->m_size; i++) {
        CollisionHit candidate;
        if (a_objects->m_data[i]->CastBox(a_start, a_end, a_extent, &candidate) && candidate.m_fraction < best &&
            AcceptHit(&candidate)) {
            *a_hit = candidate;
            best = candidate.m_fraction;
        }
    }
    return best != 3.4028235e38f;
}

// 0x80015C08
bool CollisionWorld::FindFreeSpot(Vector3* a_position, const Vector3* a_extent,
                                  const Vector3* a_padding, int a_mask, CollisionKey a_key,
                                  CollisionObject* a_object) {
    if (m_locked) {
        return false;
    }
    Vector3 grownExtent = *a_extent + *a_padding;
    GatherBoxIndexes(a_key, a_position, &grownExtent);
    m_nearby.Resize(0);
    if (QueryBox(a_position, &grownExtent, &m_nearby, a_mask, a_key, false, false)) {
        if (a_object != 0) {
            // Take the object and the ones it ignores out of the found ones
            for (unsigned int i = 0; i < m_nearby.m_size;) {
                if (a_object->IsSelfOrIgnored(m_nearby[i])) {
                    m_nearby.RemoveAt(i);
                } else {
                    i++;
                }
            }
        }
        if (!FindFreeSpotAmong(a_position, a_extent, a_padding, &m_nearby)) {
            return false;
        }
    }
    return true;
}

// 0x80015EA8
bool CollisionWorld::FindFreeSpotAmong(Vector3* a_position, const Vector3* a_extent,
                                       const Vector3* a_padding,
                                       Array<CollisionObject*>* a_objects) {
    // Tries random spots further and further out
    const int MAX_TRIES = 35;
    Vector3 spread;
    spread.x = spread.y = spread.z = 0.0f;
    Vector3 testExtent = *a_extent + Vector3(0.02f, 0.02f, 0.02f);
    Vector3 start = *a_position;
    Vector3 step = *a_padding * (1.0f / MAX_TRIES);
    for (int tries = 0; tries < MAX_TRIES; tries++) {
        bool blocked = false;
        for (unsigned int i = 0; i < a_objects->m_size; i++) {
            if (a_objects->m_data[i]->TestBox(a_position, &testExtent, 0)) {
                blocked = true;
                break;
            }
        }
        if (!blocked) {
            // Free: it's good if nothing solid is in the way back to where it started
            bool hidden = false;
            for (unsigned int i = 0; !hidden && i < a_objects->m_size; i++) {
                CollisionObject* object = a_objects->m_data[i];
                switch (object->m_kind) {
                case KIND_STATIC_MESH:
                case KIND_MESH:
                case KIND_MOVING_MESH:
                    hidden = object->TestSegment(&start, a_position, 0);
                    break;
                }
            }
            if (!hidden) {
                return true;
            }
        }
        Vector3 direction(RandRange(-1.0f, 1.0f), RandRange(0.0f, 1.0f),
                          RandRange(-1.0f, 1.0f));
        float length = sqrtf(direction.x * direction.x + direction.y * direction.y + direction.z * direction.z);
        if (length == 0.0f) {
            direction.x = direction.y = direction.z = 0.0f;
        } else {
            float inverse = 1.0f / length;
            direction.x *= inverse;
            direction.y *= inverse;
            direction.z *= inverse;
        }
        spread += step;
        *a_position = start + Vector3(direction.x * spread.x, direction.y * spread.y, direction.z * spread.z);
    }
    return false;
}

// 0x80016304
bool CollisionWorld::Update() {
    if (!m_locked) {
        return false;
    }
    m_frame++;
    m_contactPool.Reset();
    g_collisionDebugFlags = 0;
    unsigned int i;
    for (i = 0; i < m_movedMeshes.m_size; i++) {
        UpdateMovingMesh((MovingCollisionMesh*)m_movedMeshes.m_data[i]);
    }
    for (i = 0; i < m_movedObjects.m_size; i++) {
        UpdateObject(m_movedObjects.m_data[i]);
    }
    for (i = 0; i < m_movedTriggers.m_size; i++) {
        UpdateTrigger((CollisionTrigger*)m_movedTriggers.m_data[i]);
    }
    m_moveStamp++;
    m_movedObjects.Resize(0);
    m_movedMeshes.Resize(0);
    m_movedTriggers.Resize(0);
    return true;
}

// 0x80016474
bool CollisionWorld::MoveObject(CollisionObject* a_object, int a_mode) {
    bool hit = true;
    Vector3 target = a_object->m_target;
    m_movement.x = m_movement.y = m_movement.z = 0.0f;
    switch (a_mode) {
    case MOVE_FREE:
        a_object->SetCenter(&target);
        hit = false;
        break;
    case MOVE_STOP:
        switch (a_object->m_kind) {
        case KIND_BOX:
            hit = MoveBoxAndStop(&m_nearby, &a_object->m_center, &target, &a_object->m_extent);
            break;
        case KIND_SPHERE:
            hit = MoveSphereAndStop(&m_nearby, &a_object->m_center, &target, a_object->m_extent.x);
            break;
        }
        a_object->SetCenter(&target);
        break;
    case MOVE_BOUNCE:
        switch (a_object->m_kind) {
        case KIND_BOX:
            hit = MoveBoxAndBounce(&m_nearby, &a_object->m_center, &target, &a_object->m_extent);
            break;
        case KIND_SPHERE:
            hit = MoveSphereAndBounce(&m_nearby, &a_object->m_center, &target, a_object->m_extent.x);
            break;
        }
        a_object->SetCenter(&target);
        break;
    case MOVE_SLIDE:
        switch (a_object->m_kind) {
        case KIND_BOX:
            hit = MoveBoxAndSlide(&m_nearby, &a_object->m_center, &target, &a_object->m_extent);
            break;
        case KIND_SPHERE:
            hit = MoveSphereAndSlide(&m_nearby, &a_object->m_center, &target, a_object->m_extent.x);
            break;
        }
        a_object->SetCenter(&target);
        break;
    case MOVE_STEP:
        hit = MoveBoxAndStep(&m_nearby, &a_object->m_center, &target, &a_object->m_extent);
        a_object->SetCenter(&target);
        break;
    }
    if (hit) {
        a_object->m_moveFlags |= COLLISION_HIT;
    }
    a_object->m_movement = m_movement;
    return hit;
}

// What's left of a move to a_end, from a_position on a surface with this normal, mirrored off it
static inline Vector3 Bounce(const Vector3& a_end, const Vector3& a_normal,
                             const Vector3& a_position) {
    Plane plane(a_normal, a_position);
    float shift = -2.0f * plane.DistanceTo(a_end);
    Vector3 result;
    result.x = a_end.x + a_normal.x * shift - a_position.x;
    result.y = a_end.y + a_normal.y * shift - a_position.y;
    result.z = a_end.z + a_normal.z * shift - a_position.z;
    return result;
}

// The point a_fraction of the way from a_from to a_to
static inline void LerpInto(Vector3& a_out, const Vector3& a_from, const Vector3& a_to,
                            float a_fraction) {
    a_out.x = a_from.x + a_fraction * (a_to.x - a_from.x);
    a_out.y = a_from.y + a_fraction * (a_to.y - a_from.y);
    a_out.z = a_from.z + a_fraction * (a_to.z - a_from.z);
}

// Makes the vector a direction (zero if it has none); returns the length it had
static inline float NormalizeAndGetLength(Vector3& a_vector) {
    float length = sqrtf(a_vector.x * a_vector.x + a_vector.y * a_vector.y + a_vector.z * a_vector.z);
    if (length == 0.0f) {
        a_vector.x = a_vector.y = a_vector.z = 0.0f;
        return length;
    }
    a_vector *= 1.0f / length;
    return length;
}

// The same for a sphere's slide
static inline float NormalizeSphereSlide(Vector3& a_vector) {
    float length = sqrtf(a_vector.x * a_vector.x + a_vector.y * a_vector.y + a_vector.z * a_vector.z);
    if (length == 0.0f) {
        a_vector.x = a_vector.y = a_vector.z = 0.0f;
        return length;
    }
    float inverse = 1.0f / length;
    float newX = a_vector.x * inverse;
    a_vector.x = newX;
    a_vector.y *= inverse;
    a_vector.z *= inverse;
    return length;
}

// The vector scaled by a_scale
static inline Vector3 Scaled(Vector3 a_vector, float a_scale) {
    a_vector *= a_scale;
    return a_vector;
}

// Gives the vector's direction (zero if it has none), for a sphere's move; returns its length
static inline float GetSphereDirection(const Vector3& a_vector, Vector3& a_direction) {
    float length = sqrtf(Dot(a_vector, a_vector));
    if (length == 0.0f) {
        a_direction.x = a_direction.y = a_direction.z = 0.0f;
        return length;
    }
    a_direction = Scaled(a_vector, 1.0f / length);
    return length;
}

// The same for a box's move
static inline float GetBoxDirection(Vector3 a_vector, Vector3& a_direction) {
    a_direction = a_vector;
    float length = sqrtf(Dot(a_vector, a_vector));
    if (length == 0.0f) {
        a_direction.x = a_direction.y = a_direction.z = 0.0f;
        return length;
    }
    a_vector *= 1.0f / length;
    a_direction = a_vector;
    return length;
}

// The vector's direction (zero if it has none); returns its length
static inline float GetDirection(const Vector3& a_vector, Vector3& a_direction) {
    float newX = a_vector.x;
    float newY = a_vector.y;
    float newZ = a_vector.z;
    float length = sqrtf(newX * newX + newY * newY + newZ * newZ);
    if (length == 0.0f) {
        newX = newY = newZ = 0.0f;
    } else {
        float inverse = 1.0f / length;
        newX *= inverse;
        newY *= inverse;
        newZ *= inverse;
    }
    a_direction.x = newX;
    a_direction.y = newY;
    a_direction.z = newZ;
    return length;
}

inline bool CollisionWorld::FindBoxHitTime(Array<CollisionObject*>* a_objects,
                                           const Vector3* a_from, Vector3* a_to,
                                           const Vector3* a_extent, float* a_time) {
    float best = 3.4028235e38f;
    for (unsigned int i = 0; i < a_objects->m_size; i++) {
        CollisionHit candidate;
        if (a_objects->m_data[i]->CastBox(a_from, a_to, a_extent, &candidate) && candidate.m_fraction < best &&
            AcceptHit(&candidate)) {
            *a_time = candidate.m_fraction;
            best = *a_time;
        }
    }
    return best != 3.4028235e38f;
}

// 0x800166D0
bool CollisionWorld::MoveBoxAndStop(Array<CollisionObject*>* a_objects,
                                    const Vector3* a_from, Vector3* a_to,
                                    const Vector3* a_extent) {
    Vector3 move(a_to->x - a_from->x, a_to->y - a_from->y, a_to->z - a_from->z);
    m_movement = move;
    float length = sqrtf(move.x * move.x + move.y * move.y + move.z * move.z);
    Vector3 direction = move;
    if (length == 0.0f) {
        direction.x = direction.y = direction.z = 0.0f;
    } else {
        direction *= 1.0f / length;
    }
    float time;
    float reach = length + 0.01f;
    Vector3 end;
    end.x = a_from->x + direction.x * reach;
    end.y = a_from->y + direction.y * reach;
    end.z = a_from->z + direction.z * reach;
    if (FindBoxHitTime(a_objects, a_from, &end, a_extent, &time)) {
        if (m_movingObject != 0 && time == 0.0f) {
            m_movingObject->m_moveFlags |= COLLISION_STARTED_INSIDE;
        }
        m_movement.x = m_movement.y = m_movement.z = 0.0f;
        // Stop just short of what was hit
        float fraction = time - 0.01f / reach;
        if (fraction > 0.0f) {
            a_to->x = a_from->x + fraction * (end.x - a_from->x);
            a_to->y = a_from->y + fraction * (end.y - a_from->y);
            a_to->z = a_from->z + fraction * (end.z - a_from->z);
        } else {
            *a_to = *a_from;
        }
        return true;
    }
    return false;
}

inline bool CollisionWorld::FindBoxHitNormal(Array<CollisionObject*>* a_objects,
                                             const Vector3* a_from, Vector3* a_to,
                                             const Vector3* a_extent, float* a_time,
                                             Vector3* a_normal) {
    float best = 3.4028235e38f;
    for (unsigned int i = 0; i < a_objects->m_size; i++) {
        CollisionHit candidate;
        if (a_objects->m_data[i]->CastBox(a_from, a_to, a_extent, &candidate) && candidate.m_fraction < best &&
            AcceptHit(&candidate)) {
            *a_time = candidate.m_fraction;
            *a_normal = candidate.m_normal;
            best = *a_time;
        }
    }
    return best != 3.4028235e38f;
}

inline bool CollisionWorld::FindSphereHitNormal(Array<CollisionObject*>* a_objects,
                                                const Vector3* a_from, Vector3* a_to,
                                                float a_radius, float* a_time, Vector3* a_normal) {
    float best = 3.4028235e38f;
    for (unsigned int i = 0; i < a_objects->m_size; i++) {
        CollisionHit candidate;
        if (a_objects->m_data[i]->CastSphere(a_from, a_to, &candidate, a_radius) && candidate.m_fraction < best &&
            AcceptHit(&candidate)) {
            *a_time = candidate.m_fraction;
            *a_normal = candidate.m_normal;
            best = *a_time;
        }
    }
    return best != 3.4028235e38f;
}

// 0x800169D8
bool CollisionWorld::MoveBoxAndBounce(Array<CollisionObject*>* a_objects,
                                      const Vector3* a_from, Vector3* a_to,
                                      const Vector3* a_extent) {
    Vector3 move(a_to->x - a_from->x, a_to->y - a_from->y, a_to->z - a_from->z);
    m_movement = move;
    float length = NormalizeAndGetLength(move);
    Vector3 direction = move;
    int bounces;
    Vector3 end;
    Vector3 position = *a_from;
    for (bounces = 0; bounces < 4; bounces++) {
        if (length < 0.0002f) {
            break;
        }
        float reach = length + 0.01f;
        end.x = position.x + direction.x * reach;
        end.y = position.y + direction.y * reach;
        end.z = position.z + direction.z * reach;
        float time;
        Vector3 normal;
        if (FindBoxHitNormal(a_objects, &position, &end, a_extent, &time, &normal)) {
            if (m_movingObject != 0 && time == 0.0f) {
                m_movingObject->m_moveFlags |= COLLISION_STARTED_INSIDE;
            }
            float fraction = time - 0.01f / reach;
            if (fraction > 0.0f) {
                LerpInto(position, position, end, fraction);
            }
        } else {
            position.x += direction.x * length;
            position.y += direction.y * length;
            position.z += direction.z * length;
            *a_to = position;
            return bounces != 0;
        }
        // Bounce what's left off the surface hit
        Vector3 bounced = Bounce(end, normal, position);
        m_movement = bounced;
        length = GetDirection(bounced, direction);
    }
    *a_to = position;
    return bounces != 0;
}

// 0x80016F9C
bool CollisionWorld::MoveBoxAndSlide(Array<CollisionObject*>* a_objects,
                                     const Vector3* a_from, Vector3* a_to,
                                     const Vector3* a_extent) {
    // The surfaces hit so far (four slides fill four; there's room for a fifth)
    Vector3 normals[5];
    int slides;
    int count = 0;
    float moveY = a_to->y - a_from->y;
    Vector3 move(a_to->x - a_from->x, moveY, a_to->z - a_from->z);
    m_movement = move;
    Vector3 direction;
    float length = GetBoxDirection(move, direction);
    Vector3 velocity;
    Vector3 end;
    Vector3 position = *a_from;
    for (slides = 0; slides < 4; slides++) {
        if (length < 0.0002f) {
            break;
        }
        float reach = length + 0.01f;
        end.x = position.x + direction.x * reach;
        end.y = position.y + direction.y * reach;
        end.z = position.z + direction.z * reach;
        float time;
        Vector3 normal;
        if (FindBoxHitNormal(a_objects, &position, &end, a_extent, &time, &normal)) {
            if (m_movingObject != 0 && time == 0.0f) {
                m_movingObject->m_moveFlags |= COLLISION_STARTED_INSIDE;
            }
            float fraction = time - 0.01f / reach;
            if (fraction > 0.0f) {
                LerpInto(position, position, end, fraction);
            }
            length -= length * time;
        } else {
            position.x += direction.x * length;
            position.y += direction.y * length;
            position.z += direction.z * length;
            *a_to = position;
            return slides != 0;
        }
        // Slide what's left along every surface hit so far
        velocity = direction * length;
        int i;
        for (i = 0; i < count; i++) {
            if (Dot(normal, normals[i]) > 0.99f) {
                // The same surface again: push off it a little
                velocity += normal * 0.1f;
                break;
            }
        }
        if (i < count) {
            direction.x = velocity.x;
            direction.y = velocity.y;
            direction.z = velocity.z;
            NormalizeAndGetLength(direction);
        } else {
            normals[count++] = normal;
            if (!SlideVelocity(normals, count, &velocity)) {
                *a_to = *a_from;
                return true;
            }
            direction.x = velocity.x;
            direction.y = velocity.y;
            direction.z = velocity.z;
            m_movement = direction;
            length = NormalizeAndGetLength(direction);
        }
    }
    *a_to = position;
    return slides != 0;
}

// Whether the box touches any of the objects
static inline bool TouchesAny(Array<CollisionObject*>* a_objects, const Vector3* a_center,
                              const Vector3* a_extent) {
    for (unsigned int i = 0; i < a_objects->m_size; i++) {
        CollisionObject* object = a_objects->m_data[i];
        if (object != 0 && object->TestBox(a_center, a_extent, 0)) {
            return true;
        }
    }
    return false;
}

inline bool CollisionWorld::FindGroundBelow(Array<CollisionObject*>* a_objects,
                                            Vector3* a_top, Vector3* a_bottom,
                                            const Vector3* a_extent, float* a_time, Vector3* a_normal,
                                            int* a_triangle, CollisionObject** a_ground) {
    float best = 3.4028235e38f;
    for (unsigned int i = 0; i < a_objects->m_size; i++) {
        CollisionHit candidate;
        if (a_objects->m_data[i]->CastBox(a_top, a_bottom, a_extent, &candidate) && candidate.m_fraction < best &&
            AcceptHit(&candidate)) {
            *a_time = candidate.m_fraction;
            *a_normal = candidate.m_normal;
            best = *a_time;
            *a_triangle = candidate.m_triangle;
            *a_ground = candidate.m_object;
        }
    }
    return best != 3.4028235e38f;
}

// 0x8001772C
bool CollisionWorld::MoveBoxAndStep(Array<CollisionObject*>* a_objects,
                                    const Vector3* a_from, Vector3* a_to,
                                    const Vector3* a_extent) {
    Vector3 start = *a_from;
    Vector3 wanted = *a_to;
    if (m_movingObject != 0) {
        m_movingObject->m_moveFlags &= ~COLLISION_STEPPED;
    }
    if (!MoveBoxAndSlide(a_objects, a_from, a_to, a_extent)) {
        return false;
    }
    // Blocked: if it was going sideways, try again with the box's bottom raised a step
    Vector3 move = wanted - start;
    float sidewaysSq = 0.0f;
    for (int i = 0; i < 3; i++) {
        if (i != 1) {
            sidewaysSq += move[i] * move[i];
        }
    }
    if (sidewaysSq < 0.0001f) {
        return true;
    }
    Vector3 min = *a_from - *a_extent;
    min.y += 0.32f;
    Vector3 max = *a_from + *a_extent;
    Vector3 raisedCenter;
    Vector3 raisedExtent;
    BoxFromCorners(min, max, &raisedCenter, &raisedExtent);
    Vector3 up = raisedCenter - *a_from;
    Vector3 raisedTarget = wanted + up;
    if (MoveBoxAndSlide(a_objects, &raisedCenter, &raisedTarget, &raisedExtent)) {
        return true;
    }
    // Got past: drop back down onto what's there
    Vector3 top = raisedTarget;
    Vector3 landing = raisedTarget;
    landing.y -= 0.32f + 0.01f;
    float time;
    Vector3 normal;
    int triangle;
    CollisionObject* ground;
    if (FindGroundBelow(a_objects, &top, &landing, &raisedExtent, &time, &normal, &triangle, &ground)) {
        // Stop 0.01 short of the floor (of the 0.33 dropped)
        float fraction = time - 0.030303031f;
        if (fraction > 0.0f) {
            landing.x = top.x + fraction * (landing.x - top.x);
            landing.y = top.y + fraction * (landing.y - top.y);
            landing.z = top.z + fraction * (landing.z - top.z);
        } else {
            landing = top;
        }
        if (normal.y < 0.5f) {
            // A steep surface: only a step if it's low and the way is mostly up
            Vector3 toLanding = (landing + up) - *a_to;
            float length = sqrtf(toLanding.x * toLanding.x + toLanding.y * toLanding.y + toLanding.z * toLanding.z);
            Vector3 direction;
            if (length == 0.0f) {
                direction.x = direction.y = direction.z = 0.0f;
            } else {
                float inverse = 1.0f / length;
                direction.x = toLanding.x * inverse;
                direction.y = toLanding.y * inverse;
                direction.z = toLanding.z * inverse;
            }
            if (direction.y > 0.865f) {
                CollisionPolygon polygon;
                if (triangle != -1 && ground->GetPolygon(triangle, &polygon)) {
                    float high = -3.4028235e38f;
                    float low = 3.4028235e38f;
                    for (int i = 0; i < polygon.m_vertexCount; i++) {
                        float y = polygon.m_vertices[i].y;
                        if (y > high) {
                            high = y;
                        }
                        if (y < low) {
                            low = y;
                        }
                    }
                    if (high - low > 0.32f) {
                        return true;
                    }
                }
                if (m_movingObject != 0) {
                    m_movingObject->m_moveFlags |= COLLISION_STEPPED;
                }
            }
        }
        m_ground = ground;
        m_groundTriangle = triangle;
        m_groundNormal = normal;
    } else {
        landing = raisedTarget;
        landing.y -= 0.32f;
    }
    landing += up;
    if (TouchesAny(a_objects, &landing, a_extent)) {
        return true;
    }
    *a_to = landing;
    return true;
}

// 0x80017DA0
bool CollisionWorld::MoveSphereAndSlide(Array<CollisionObject*>* a_objects,
                                        const Vector3* a_from, Vector3* a_to,
                                        float a_radius) {
    // The surfaces hit so far (four slides fill four; there's room for a fifth)
    Vector3 normals[5];
    int slides;
    int count = 0;
    Vector3 move(a_to->x - a_from->x, a_to->y - a_from->y, a_to->z - a_from->z);
    m_movement = move;
    Vector3 direction;
    float length = GetSphereDirection(move, direction);
    Vector3 velocity;
    Vector3 end;
    Vector3 position = *a_from;
    for (slides = 0; slides < 4; slides++) {
        if (length < 0.0002f) {
            break;
        }
        float reach = length + 0.01f;
        end.x = position.x + direction.x * reach;
        end.y = position.y + direction.y * reach;
        end.z = position.z + direction.z * reach;
        float time;
        Vector3 normal;
        if (FindSphereHitNormal(a_objects, &position, &end, a_radius, &time, &normal)) {
            if (m_movingObject != 0 && time == 0.0f) {
                m_movingObject->m_moveFlags |= COLLISION_STARTED_INSIDE;
            }
            float fraction = time - 0.01f / reach;
            if (fraction > 0.0f) {
                LerpInto(position, position, end, fraction);
            }
            length -= length * time;
        } else {
            position.x += direction.x * length;
            position.y += direction.y * length;
            position.z += direction.z * length;
            *a_to = position;
            return slides != 0;
        }
        // Slide what's left along every surface hit so far
        velocity = direction * length;
        int i;
        for (i = 0; i < count; i++) {
            if (Dot(normal, normals[i]) > 0.99f) {
                // The same surface again: push off it a little
                velocity += normal * 0.1f;
                break;
            }
        }
        if (i < count) {
            direction = velocity;
            NormalizeSphereSlide(direction);
        } else {
            normals[count++] = normal;
            if (!SlideVelocity(normals, count, &velocity)) {
                *a_to = *a_from;
                return true;
            }
            direction = velocity;
            m_movement = direction;
            length = NormalizeSphereSlide(direction);
        }
    }
    *a_to = position;
    return slides != 0;
}

inline bool CollisionWorld::FindSphereHitTime(Array<CollisionObject*>* a_objects,
                                              const Vector3* a_from, Vector3* a_to,
                                              float a_radius, float* a_time) {
    float best = 3.4028235e38f;
    for (unsigned int i = 0; i < a_objects->m_size; i++) {
        CollisionHit candidate;
        if (a_objects->m_data[i]->CastSphere(a_from, a_to, &candidate, a_radius) && candidate.m_fraction < best &&
            AcceptHit(&candidate)) {
            *a_time = candidate.m_fraction;
            best = *a_time;
        }
    }
    return best != 3.4028235e38f;
}

// 0x80018540
bool CollisionWorld::MoveSphereAndStop(Array<CollisionObject*>* a_objects,
                                       const Vector3* a_from, Vector3* a_to,
                                       float a_radius) {
    Vector3 move(a_to->x - a_from->x, a_to->y - a_from->y, a_to->z - a_from->z);
    m_movement = move;
    Vector3 direction;
    float length = GetSphereDirection(move, direction);
    float time;
    float reach = length + 0.01f;
    Vector3 end;
    end.x = a_from->x + direction.x * reach;
    end.y = a_from->y + direction.y * reach;
    end.z = a_from->z + direction.z * reach;
    if (FindSphereHitTime(a_objects, a_from, &end, a_radius, &time)) {
        if (m_movingObject != 0 && time == 0.0f) {
            m_movingObject->m_moveFlags |= COLLISION_STARTED_INSIDE;
        }
        m_movement.x = m_movement.y = m_movement.z = 0.0f;
        // Stop just short of what was hit
        float fraction = time - 0.01f / reach;
        if (fraction > 0.0f) {
            a_to->x = a_from->x + fraction * (end.x - a_from->x);
            a_to->y = a_from->y + fraction * (end.y - a_from->y);
            a_to->z = a_from->z + fraction * (end.z - a_from->z);
        } else {
            *a_to = *a_from;
        }
        return true;
    }
    return false;
}

// 0x80018858
bool CollisionWorld::MoveSphereAndBounce(Array<CollisionObject*>* a_objects,
                                         const Vector3* a_from, Vector3* a_to,
                                         float a_radius) {
    float moveY = a_to->y - a_from->y;
    Vector3 move(a_to->x - a_from->x, moveY, a_to->z - a_from->z);
    m_movement = move;
    Vector3 direction = move;
    float length = NormalizeAndGetLength(direction);
    int bounces;
    Vector3 end;
    Vector3 position = *a_from;
    for (bounces = 0; bounces < 4; bounces++) {
        if (length < 0.0002f) {
            break;
        }
        float reach = length + 0.01f;
        end.x = position.x + direction.x * reach;
        end.y = position.y + direction.y * reach;
        end.z = position.z + direction.z * reach;
        float time;
        Vector3 normal;
        if (FindSphereHitNormal(a_objects, &position, &end, a_radius, &time, &normal)) {
            if (m_movingObject != 0 && time == 0.0f) {
                m_movingObject->m_moveFlags |= COLLISION_STARTED_INSIDE;
            }
            float fraction = time - 0.01f / reach;
            if (fraction > 0.0f) {
                LerpInto(position, position, end, fraction);
            }
        } else {
            position.x += direction.x * length;
            position.y += direction.y * length;
            position.z += direction.z * length;
            *a_to = position;
            return bounces != 0;
        }
        // Bounce what's left off the surface hit
        Vector3 bounced = Bounce(end, normal, position);
        m_movement = bounced;
        length = GetDirection(bounced, direction);
    }
    *a_to = position;
    return bounces != 0;
}

inline bool CollisionWorld::FindBoxHit(Array<CollisionObject*>* a_objects,
                                       const Vector3* a_from, const Vector3* a_to,
                                       const Vector3* a_extent, CollisionHit* a_hit) {
    float best = 3.4028235e38f;
    for (unsigned int i = 0; i < a_objects->m_size; i++) {
        CollisionHit candidate;
        if (a_objects->m_data[i]->CastBox(a_from, a_to, a_extent, &candidate) && candidate.m_fraction < best &&
            AcceptHit(&candidate)) {
            *a_hit = candidate;
            best = candidate.m_fraction;
        }
    }
    return best != 3.4028235e38f;
}

inline bool CollisionWorld::FindSphereHit(Array<CollisionObject*>* a_objects,
                                          Vector3* a_from, Vector3* a_to, float a_radius,
                                          CollisionHit* a_hit) {
    float best = 3.4028235e38f;
    for (unsigned int i = 0; i < a_objects->m_size; i++) {
        CollisionHit candidate;
        if (a_objects->m_data[i]->CastSphere(a_from, a_to, &candidate, a_radius) && candidate.m_fraction < best &&
            AcceptHit(&candidate)) {
            *a_hit = candidate;
            best = candidate.m_fraction;
        }
    }
    return best != 3.4028235e38f;
}

// 0x80018E2C
void CollisionWorld::AttachToGround(Array<CollisionObject*>* a_objects, CollisionObject* a_object) {
    a_object->SetGround(0, -1, 0);
    if (m_ground != 0) {
        a_object->SetGround(m_ground, m_groundTriangle, &m_groundNormal);
        return;
    }
    // Nothing found on the way: look just below
    switch (a_object->m_kind) {
    case KIND_BOX: {
        Vector3 from = a_object->m_center;
        Vector3 to = from;
        to.y -= 0.05f;
        CollisionHit hit;
        if (FindBoxHit(a_objects, &from, &to, a_object->GetExtent(), &hit)) {
            a_object->SetGround(hit.m_object, hit.m_triangle, &hit.m_normal);
        }
        break;
    }
    case KIND_SPHERE: {
        Vector3 from = a_object->m_center;
        Vector3 to = from;
        to.y -= 0.05f;
        CollisionHit hit;
        if (FindSphereHit(a_objects, &from, &to, a_object->m_extent.x, &hit)) {
            a_object->SetGround(hit.m_object, hit.m_triangle, &hit.m_normal);
        }
        break;
    }
    }
}

// 0x80019118
bool CollisionWorld::UpdateObject(CollisionObject* a_object) {
    ClearGround();
    Vector3 center;
    Vector3 extent;
    a_object->GetSweptBounds(&center, &extent);
    Vector3 oldCenter = a_object->m_center;
    extent.x += 0.01f;
    extent.y += 0.01f;
    extent.z += 0.01f;
    if (a_object->m_moveMode == MOVE_STEP) {
        center.y += 0.16f;
        extent.y += 0.16f;
    }
    GatherBoxIndexes(a_object->m_indexes[0]->m_key, &center, &extent);
    m_nearby.Resize(0);
    if (QueryBox(&center, &extent, &m_nearby, a_object->m_group, 0, false, true)) {
        m_movingObject = a_object;
        m_contacts.Resize(0);
        // Take the object and the ones it ignores out of the found ones
        for (unsigned int i = 0; i < m_nearby.m_size;) {
            if (a_object->IsSelfOrIgnored(m_nearby[i])) {
                m_nearby.RemoveAt(i);
            } else {
                i++;
            }
        }
        MoveObject(a_object, a_object->m_moveMode);
        AttachToGround(&m_nearby, a_object);
        ReportContacts();
        m_movingObject = 0;
        m_contacts.Resize(0);
        EnterTriggers(&m_nearby, a_object);
    } else {
        // Nothing near: it goes straight there
        a_object->SetGround(0, -1, 0);
        Vector3* target = &a_object->m_target;
        a_object->m_movement = *target - a_object->m_center;
        a_object->SetCenter(target);
    }
    LeaveTriggers(a_object);
    UpdateIndexes(&oldCenter, a_object);
    OnObjectPlaced(a_object, false);
    return true;
}

// 0x800194E4
bool CollisionWorld::UpdateMovingMesh(MovingCollisionMesh* a_mesh) {
    Vector3 center;
    Vector3 extent;
    a_mesh->GetSweptBounds(&center, &extent);
    Vector3 oldCenter = a_mesh->m_center;
    GatherBoxIndexes(a_mesh->m_indexes[0]->m_key, &center, &extent);
    // How it moved
    Transform before;
    before.m_flags = 0;
    Transform movement;
    movement.m_flags = 0;
    for (int i = 0; i < 3; i++) {
        before.m_right[i] = a_mesh->m_transform.m_right[i];
        before.m_up[i] = a_mesh->m_transform.m_up[i];
        before.m_at[i] = a_mesh->m_transform.m_at[i];
        before.m_pos[i] = a_mesh->m_transform.m_pos[i];
    }
    TransformInvertMultiply(&movement, &before, &a_mesh->m_targetTransform);
    a_mesh->Place(&a_mesh->m_targetTransform);
    UpdateIndexes(&oldCenter, a_mesh);
    OnObjectPlaced(a_mesh, false);
    m_pushCandidates.Resize(0);
    m_crushed.Resize(0);
    if (a_mesh->m_pushes) {
        // Push what's in the way, crushing what can't get out
        if (QueryBox(&center, &extent, &m_pushCandidates, a_mesh->m_blockMask, 0, true, false)) {
            for (unsigned int i = 0; i < m_pushCandidates.m_size; i++) {
                CollisionObject* object = m_pushCandidates.m_data[i];
                if (object != a_mesh && !a_mesh->IsGroundOf(object) && !CarryObject(object, &movement, false)) {
                    m_crushed.Add(object);
                }
            }
        }
    }
    // Carry what rides on it
    ListLink* link = a_mesh->m_riders.m_next;
    while (link != &a_mesh->m_riders) {
        ListLink* next = link->m_next;
        if (!CarryObject((CollisionObject*)link, &movement, true)) {
            m_crushed.Add((CollisionObject*)link);
        }
        link = next;
    }
    for (unsigned int i = 0; i < m_crushed.m_size; i++) {
        CollisionObject* object = m_crushed.m_data[i];
        if (object->m_onTouch != 0) {
            object->m_onTouch(object, a_mesh, 0, 0);
        }
    }
    return false;
}

// 0x80019868
bool CollisionWorld::UpdateTrigger(CollisionTrigger* a_trigger) {
    Vector3 oldCenter = a_trigger->m_center;
    a_trigger->SetCenter(&a_trigger->m_target);
    UpdateIndexes(&oldCenter, a_trigger);
    OnObjectPlaced(a_trigger, false);
    m_searchList.Resize(0);
    for (int i = 0; i < a_trigger->m_indexCount; i++) {
        m_searchList.Add(GetIndex(a_trigger, i));
    }
    m_nearby.Resize(0);
    QueryBox(a_trigger->GetCenter(), a_trigger->GetExtent(), &m_nearby, a_trigger->m_blockMask, 0, true, false);
    AddObjectsToTrigger(&m_nearby, a_trigger);
    RemoveObjectsFromTrigger(a_trigger);
    return true;
}

// Casts the box from a_start to a_end against the world's nearby objects: whether it hits one, and
// when (*a_time, 0-1)
static inline bool FindFirstHit(CollisionWorld* a_world, const Vector3* a_start,
                                const Vector3* a_end, const Vector3* a_extent, float* a_time) {
    float best = 3.4028235e38f;
    for (unsigned int i = 0; i < a_world->m_nearby.m_size; i++) {
        CollisionHit candidate;
        if (a_world->m_nearby.m_data[i]->CastBox(a_start, a_end, a_extent, &candidate) && candidate.m_fraction < best &&
            a_world->AcceptHit(&candidate)) {
            *a_time = candidate.m_fraction;
            best = *a_time;
        }
    }
    return best != 3.4028235e38f;
}

// 0x80019A2C
bool CollisionWorld::CarryObject(CollisionObject* a_object, const Transform* a_movement, bool a_riding) {
    if (a_object->m_kind != KIND_BOX) {
        return false;
    }
    Vector3 center = a_object->m_center;
    Vector3 doubledExtent = a_object->m_extent;
    doubledExtent *= 2.0f;
    GatherBoxIndexes(a_object->m_indexes[0]->m_key, &center, &doubledExtent);
    m_nearby.Resize(0);
    QueryBox(&center, &doubledExtent, &m_nearby, a_object->m_group, 0, false, false);
    float time;
    bool moved = false;
    bool inside = false;
    Vector3 position = a_object->m_center;
    Vector3 extent = a_object->m_extent;
    if (a_movement != 0) {
        if (!a_riding) {
            for (unsigned int i = 0; i < m_nearby.m_size; i++) {
                if (m_nearby.m_data[i]->TestBox(&position, &extent, 0)) {
                    inside = true;
                    break;
                }
            }
        }
        if (inside || a_riding) {
            moved = true;
            TransformInPlace(&position, a_movement);
        }
    }
    for (int tries = 0; tries < 4; tries++) {
        // Find the way out of what it's in (the sum of the faces' normals) and how deep it is
        float depth = 0.0f;
        bool first = true;
        bool clear = true;
        //! @bug: not set if no face found counts towards it, but still used to back out. Nothing uses
        //! this: no moving mesh in the game pushes or carries anything
        Vector3 wayOut;
#if AVOID_UB || FIX_BUGS
        wayOut.x = wayOut.y = wayOut.z = 0.0f;
#endif
        for (unsigned int i = 0; i < m_nearby.m_size; i++) {
            m_triangles.Resize(0);
            CollisionObject* other = m_nearby.m_data[i];
            if (!a_object->IsSelfOrIgnored(other) && other->TestBox(&position, &extent, &m_triangles)) {
                if (m_triangles.m_size == 0) {
                    return false;
                }
                clear = false;
                for (unsigned int j = 0; j < m_triangles.m_size; j++) {
                    CollisionPolygon polygon;
                    if (other->GetPolygon(m_triangles.m_data[j], &polygon)) {
                        Plane plane;
                        SetPlaneThrough(&plane, &polygon.m_normal, polygon.m_vertices[0]);
                        const Vector3& normal = polygon.m_normal;
                        float distance = plane.DistanceTo(position);
                        float reach =
                            extent.x * fabsf(normal.x) + extent.y * fabsf(normal.y) + extent.z * fabsf(normal.z);
                        int side;
                        if (distance - reach > 0.0f) {
                            side = 1;
                        } else if (distance + reach < 0.0f) {
                            side = -1;
                        } else {
                            side = 0;
                        }
                        if (side == 0 && distance > 0.0f) {
                            float penetration = reach - distance;
                            if (first) {
                                wayOut = normal;
                                first = false;
                            } else {
                                wayOut += normal;
                                float length = sqrtf(wayOut.x * wayOut.x + wayOut.y * wayOut.y + wayOut.z * wayOut.z);
                                if (length == 0.0f) {
                                    wayOut.x = wayOut.y = wayOut.z = 0.0f;
                                } else {
                                    float inverse = 1.0f / length;
                                    wayOut.x *= inverse;
                                    wayOut.y *= inverse;
                                    wayOut.z *= inverse;
                                }
                            }
                            if (penetration > depth) {
                                depth = penetration;
                            }
                        }
                    }
                }
            }
        }
        if (clear) {
            if (moved) {
                PushObject(&m_nearby, a_object, position - a_object->m_center);
                if (!a_riding) {
                    a_object->m_moveFlags |= COLLISION_PUSHED;
                }
            }
            return true;
        }
        // Back out along that way
        depth *= 2.0f;
        if (depth < 0.01f) {
            depth = 0.01f;
        }
        Vector3 start = position + wayOut * depth;
        if (FindFirstHit(this, &start, &position, &extent, &time)) {
            float fraction = time - 0.01f;
            if (fraction <= 0.0f) {
                position = start;
            } else {
                position.x = start.x + fraction * (position.x - start.x);
                position.y = start.y + fraction * (position.y - start.y);
                position.z = start.z + fraction * (position.z - start.z);
            }
            moved = true;
        }
    }
    return false;
}

// 0x8001A288
bool CollisionWorld::PushObject(Array<CollisionObject*>* a_objects, CollisionObject* a_object,
                                const Vector3& a_offset) {
    if (a_object->m_movedStamp != m_moveStamp) {
        Vector3 oldCenter;
        oldCenter.x = a_object->m_center.x;
        oldCenter.y = a_object->m_center.y;
        oldCenter.z = a_object->m_center.z;
        a_object->SetCenter(&(a_object->m_center + a_offset));
        UpdateIndexes(&oldCenter, a_object);
        EnterTriggers(a_objects, a_object);
        LeaveTriggers(a_object);
        ClearGround();
        AttachToGround(a_objects, a_object);
        OnObjectPlaced(a_object, false);
    } else {
        // It moves this frame too: keep where it's going the same way off
        Vector3 remaining = a_object->m_target - *a_object->GetCenter();
        Vector3 oldCenter;
        oldCenter.x = a_object->m_center.x;
        oldCenter.y = a_object->m_center.y;
        oldCenter.z = a_object->m_center.z;
        a_object->SetCenter(&(a_object->m_center + a_offset));
        UpdateIndexes(&oldCenter, a_object);
        a_object->MoveTo(&(a_object->m_center + remaining));
    }
    return true;
}

// 0x8001A4B0
bool CollisionWorld::UpdateIndexes(const Vector3* a_oldCenter, CollisionObject* a_object) {
    CollisionKey keys[2];
    int count;
    if (GetNewKeys(a_object->m_indexes[0]->m_key, a_oldCenter, &a_object->m_center, &a_object->m_extent, keys,
                   &count)) {
        int i;
        for (i = 0; i < a_object->m_indexCount; i++) {
            a_object->m_indexes[i]->Remove(a_object);
        }
        a_object->m_indexCount = 0;
        for (i = 0; i < count; i++) {
            CollisionIndex** found = m_indexTable.Find(keys[i]);
            if (found != 0) {
                (*found)->Add(a_object);
                a_object->m_indexes[a_object->m_indexCount++] = *found;
            } else {
                return false;
            }
        }
        return true;
    }
    return false;
}

// 0x8001A5CC
void CollisionWorld::EnterTriggers(Array<CollisionObject*>* a_objects, CollisionObject* a_object) {
    for (unsigned int i = 0; i < a_objects->m_size; i++) {
        CollisionObject* other = a_objects->m_data[i];
        if (other->m_kind == KIND_TRIGGER) {
            CollisionTrigger* trigger = (CollisionTrigger*)other;
            if (trigger->m_objects.Find(a_object) == -1 && trigger->Touches(a_object)) {
                trigger->AddObject(a_object);
                a_object->AddTrigger(trigger);
            }
        }
    }
}

// 0x8001A6B0
void CollisionWorld::LeaveTriggers(CollisionObject* a_object) {
    //! @bug: removing a trigger moves the last one into its place, which the loop then skips
    //! until the object moves again: OnTriggerLeave comes a frame late. Too short to notice
    for (int i = 0; i < a_object->m_triggerCount; i++) {
        CollisionTrigger* trigger = GetTrigger(a_object, i);
        if (!trigger->Touches(a_object)) {
            trigger->RemoveObject(a_object);
            a_object->RemoveTrigger(trigger);
#if FIX_BUGS
            i--;  // the last one has moved into this place
#endif
        }
    }
}

// 0x8001A744
void CollisionWorld::AddObjectsToTrigger(Array<CollisionObject*>* a_objects, CollisionTrigger* a_trigger) {
    for (unsigned int i = 0; i < a_objects->m_size; i++) {
        CollisionObject* object = a_objects->m_data[i];
        if (object != a_trigger && a_trigger->m_objects.Find(object) == -1 && a_trigger->Touches(object)) {
            a_trigger->AddObject(object);
            object->AddTrigger(a_trigger);
        }
    }
}

// 0x8001A820
void CollisionWorld::RemoveObjectsFromTrigger(CollisionTrigger* a_trigger) {
    CollisionObject* object;
    int i;
    //! @bug: removing an object moves the last one into its place, which the loop then skips. Nothing
    //! uses this: no trigger in the game moves by itself
    for (i = 0; i < (int)a_trigger->m_objects.m_size; i++) {
        object = a_trigger->m_objects[i];
        // Gone if the last query didn't find it, or it no longer touches
        if (object->m_queryStamp != m_queryStamp || !a_trigger->Touches(object)) {
            a_trigger->RemoveObject(object);
            object->RemoveTrigger(a_trigger);
#if FIX_BUGS
            i--;  // the last one has moved into this place
#endif
        }
    }
}

// 0x8001A8B0
void CollisionWorld::FillTrigger(CollisionTrigger* a_trigger) {
    m_nearby.Resize(0);
    if (QueryBox(a_trigger->GetCenter(), a_trigger->GetExtent(), &m_nearby, a_trigger->m_blockMask, 0, true, false)) {
        for (unsigned int i = 0; i < m_nearby.m_size; i++) {
            CollisionObject* object = m_nearby.m_data[i];
            if (object != a_trigger && a_trigger->Touches(object)) {
                a_trigger->AddObject(object);
                object->AddTrigger(a_trigger);
            }
        }
    }
}

// 0x8001A9EC
void CollisionWorld::AddToTriggers(CollisionObject* a_object) {
    m_nearby.Resize(0);
    if (QueryBox(a_object->GetCenter(), a_object->GetExtent(), &m_nearby, a_object->m_group, 0, false, false)) {
        for (unsigned int i = 0; i < m_nearby.m_size; i++) {
            CollisionObject* other = m_nearby.m_data[i];
            if (other != a_object && other->m_kind == KIND_TRIGGER) {
                CollisionTrigger* trigger = (CollisionTrigger*)other;
                if (!a_object->IsInTrigger(trigger) && trigger->Touches(a_object)) {
                    trigger->AddObject(a_object);
                    a_object->AddTrigger(trigger);
                }
            }
        }
    }
}

// 0x8001AB74
bool CollisionWorld::AcceptHit(CollisionHit* a_hit) {
    if (m_movingObject != 0) {
        bool touches = a_hit->m_object->IsTouchedBy(m_movingObject->GetGroup());
        bool touched = m_movingObject->IsTouchedBy(a_hit->m_object->GetGroup());
        if (touches || touched) {
            unsigned int i;
            for (i = 0; i < m_contacts.m_size; i++) {
                if (m_contacts.m_data[i].m_object == a_hit->m_object) {
                    break;
                }
            }
            if (i == m_contacts.m_size) {
                m_contacts.Add(*a_hit);
            }
        }
        return a_hit->m_object->Blocks(m_movingObject->GetGroup());
    }
    return true;
}

// 0x8001ACE0
bool CollisionWorld::ReportContacts() {
    for (unsigned int i = 0; i < m_contacts.m_size; i++) {
        CollisionContact* contact = (CollisionContact*)m_contactPool.Alloc();
        contact->m_hit = m_contacts.m_data[i];
        contact->m_mover = m_movingObject;
        m_movingObject->AddContact(contact);
        contact = (CollisionContact*)m_contactPool.Alloc();
        contact->m_hit = m_contacts.m_data[i];
        contact->m_mover = m_movingObject;
        contact->m_hit.m_object->AddContact(contact);
        CollisionObject* other = m_contacts.m_data[i].m_object;
        if (other->m_onTouch != 0) {
            other->m_onTouch(other, m_movingObject, 1, &m_contacts.m_data[i]);
        }
        if (m_movingObject->m_onTouch != 0) {
            m_movingObject->m_onTouch(m_movingObject, m_contacts.m_data[i].m_object, 1, &m_contacts.m_data[i]);
        }
    }
    return true;
}
