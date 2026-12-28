// The file name is made up (the original's isn't known).
// Follows the object in a place: when it came, how long it stays and when it leaves. The names are
// made up.
#include "game/util/ObjectUtil.h"
#include "game/system/SBLevel.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/world/Zone.h"
#include "engine/physics/StaticCollisionMesh.h"
#include "engine/objects/parts/Module.h"

inline Vector3::Vector3() {}

// 0x8019D108
OccupantTracker::OccupantTracker()
{
    Reset();
}

// 0x8019D14C
OccupantTracker::~OccupantTracker()
{
}

// 0x8019D194
GameObject* OccupantTracker::GetOccupant() const
{
    GameObject* object = GetObjectCopy(m_handle);
    return object != 0 ? object : 0;
}

// 0x8019D1E8
bool OccupantTracker::HasOccupant()
{
    return GetObject(m_handle) != 0;
}

// 0x8019D22C
bool OccupantTracker::HasArrived()
{
    bool result = GetObject(m_handle) != 0;
    if (result) {
        result = m_hasArrived;
    }
    return result;
}

// 0x8019D27C
bool OccupantTracker::HasLeft()
{
    bool result = GetObject(m_handle) == 0;
    if (result) {
        result = m_hasLeft;
    }
    return result;
}

// 0x8019D2CC
void OccupantTracker::Reset()
{
    m_hasArrived = false;
    m_hasLeft = false;
    m_isFlung = false;
    m_isNearCentre = false;
    m_isExitClear = false;
    m_handle.m_value = 0;
    m_time = 0.0f;
    m_wayOutX = 0.0f;
    m_wayOutY = 0.0f;
    m_wayOutZ = 1.0f;
}

// 0x8019D304
void OccupantTracker::ResetTime()
{
    m_time = 0.0f;
}

// 0x8019D310
// Call with an object that's there (a_on) or has left; false if it has another one
bool OccupantTracker::Track(GameObject* a_object, float a_dt, bool a_on)
{
    if (a_on) {
        if (GetObject(m_handle) != 0 && m_handle.m_value != a_object->m_handle.m_value) {
            return false;
        }
        if (m_handle.m_value != a_object->m_handle.m_value) {
            Reset();
            m_handle = a_object->m_handle;
            m_hasArrived = true;
        } else {
            m_hasArrived = false;
            if (m_isNearCentre) {
                m_time += a_dt;
            } else if (m_time > 0.0f && m_time < 0.3f) {
                m_time -= a_dt;
            }
        }
        return true;
    }
    if (m_handle.m_value == a_object->m_handle.m_value) {
        m_hasLeft = true;
        m_handle.m_value = 0;
    } else {
        m_hasLeft = false;
    }
    return true;
}

// 0x8019D448
bool OccupantTracker::HasBeenInLongerThan(float a_time)
{
    bool result = GetObject(m_handle) != 0;
    if (result) {
        result = m_time > a_time;
    }
    return result;
}
