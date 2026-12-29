// Flingin' & Swingin': The climbing hold manager (type 0x43): it lists the holds of one zone and
// picks one by distance from a point, by direction from it, or the ones around another hold.
// The file name is made up (the original's isn't known). The names are made up.
#include "game/minigames/downtown/flinginandswingin/FSClimbingHoldManager.h"
#include "game/minigames/downtown/flinginandswingin/IThink_FS_ClimbingHold.h"
#include "game/minigames/downtown/flinginandswingin/IThink_FS_ClimbingHoldManager.h"
#include "engine/objects/parts/IRenderPart.h"
#include <alloca.h>
#include <stdlib.h>
#include <math.h>
#include <new>

// The lowest index PickByDistance picks
#pragma explicit_zero_data on
int g_fsFirstPickIndex = 0;

#pragma explicit_zero_data off

// Inline here as in the original
inline Vector3::Vector3() {}

// A zero vector stays zero
// Its own, not Vector3Normalize.h's, which changes the code here
static inline void NormalizeInPlace(Vector3& a_vector) {
    float length = sqrtf(a_vector.LengthSquared());
    if (length == 0.0f) {
        a_vector.x = a_vector.y = a_vector.z = 0.0f;
    } else {
        a_vector = a_vector * (1.0f / length);
    }
}

static inline Vector3 NormalizedCopy(Vector3 a_vector) {
    NormalizeInPlace(a_vector);
    return a_vector;
}

static inline float DotByPointer(const Vector3* a_left, const Vector3* a_right) {
    return a_left->x * a_right->x + a_left->y * a_right->y + a_left->z * a_right->z;
}

// 0x80138D50
// For qsort: the nearest first
static int CompareHoldDistances(const void* a_left, const void* a_right) {
    const FSHoldDistance* left = static_cast<const FSHoldDistance*>(a_left);
    const FSHoldDistance* right = static_cast<const FSHoldDistance*>(a_right);
    if (left->m_distance < right->m_distance) {
        return -1;
    }
    return left->m_distance > right->m_distance;
}

// 0x80138D74
FSClimbingHoldManager::FSClimbingHoldManager(const GameObjectHandle& a_handle) : ScriptedObject(a_handle, 0) {
}

// 0x80138DD0
FSClimbingHoldManager::~FSClimbingHoldManager() {
}

// 0x80138E4C
bool FSClimbingHoldManager::Init(World* a_world, ObjectData* a_data) {
    ScriptedObject::Init(a_world, a_data);
    m_think = CreateIThink_FS_ClimbingHoldManager(this, a_data);
    return true;
}

// 0x80138E98
void FSClimbingHoldManager::OnLoaded() {
    GameObject::OnLoaded();
}

// 0x80138EB8
void FSClimbingHoldManager::AddHold(const GameObjectHandle& a_hold) {
    m_holds.Add(a_hold);
}

// 0x80138F34
GameObjectHandle FSClimbingHoldManager::PickByDistance(const GameObjectHandle& a_exclude,
                                                       const Vector3& a_position, bool a_skipTaken,
                                                       bool a_limitDistance, float a_fraction,
                                                       float a_maxDistance) {
    FSHoldDistance* entries =
        static_cast<FSHoldDistance*>(alloca(m_holds.m_size * sizeof(FSHoldDistance)));
    int count = 0;
    for (unsigned int i = 0; i < m_holds.m_size; i++) {
        if (a_exclude.m_value != m_holds.m_data[i].m_value) {
            GameObject* object = GetObject(m_holds.m_data[i]);
            IThink_FS_ClimbingHold* think = static_cast<IThink_FS_ClimbingHold*>(object->m_think);
            if (object->m_render->m_enabled && (!a_skipTaken || !think->IsTaken())) {
                float distance = sqrtf((think->GetPosition() - a_position).LengthSquared());
                if (!a_limitDistance || !(distance > a_maxDistance)) {
                    entries[count].m_index = i;
                    entries[count].m_distance = distance;
                    count++;
                }
            }
        }
    }
    if (count == 0) {
        return GameObjectHandle();
    }
    qsort(entries, count, sizeof(FSHoldDistance), CompareHoldDistances);
    int index = Clamp((int)(a_fraction * count), g_fsFirstPickIndex, count - 1);
    return m_holds.m_data[entries[index].m_index];
}

// 0x80139244
GameObjectHandle FSClimbingHoldManager::PickByDirection(const GameObjectHandle& a_exclude,
                                                        const Vector3& a_position,
                                                        const Vector3& a_direction, bool a_preferSide,
                                                        bool a_skipTaken, float a_maxDistance) {
    GameObjectHandle best;
    best.m_value = 0;  // cleared twice, as in the original
    float bestAngle = 6.2831855f;
    bool foundSide = false;
    bool leansRight;
    if (Dot(a_direction, Vector3(1.0f, 0.0f, 0.0f)) >= 0.0f) {
        leansRight = true;
    } else {
        leansRight = false;
    }
    for (unsigned int i = 0; i < m_holds.m_size; i++) {
        if (a_exclude.m_value != m_holds.m_data[i].m_value) {
            GameObject* const object = GetObject(m_holds.m_data[i]);
            IThink_FS_ClimbingHold* think = static_cast<IThink_FS_ClimbingHold*>(object->m_think);
            if (object->m_render->m_enabled && (!a_skipTaken || !think->IsTaken())) {
                float distance = sqrtf((think->GetPosition() - a_position).LengthSquared());
                if (!(distance > 0.25f + a_maxDistance)) {
                    Vector3 toHold = NormalizedCopy(think->GetPosition() - a_position);
#if AVOID_UB
                    float angle = acosf(Clamp(Dot(a_direction, toHold), -1.0f, 1.0f));
#else
                    float angle = acosf(Dot(a_direction, toHold));
#endif
                    if (a_preferSide) {
                        float side = Dot(toHold, Vector3(1.0f, 0.0f, 0.0f));
                        bool sameSide;
                        if ((leansRight && side >= 0.0f) || (!leansRight && side < 0.0f)) {
                            sameSide = true;
                        } else {
                            sameSide = false;
                        }
                        if (!foundSide && sameSide) {
                            bestAngle = angle;
                            foundSide = true;
                            best = object;
                        } else if ((!foundSide || sameSide) && angle < bestAngle) {
                            bestAngle = angle;
                            best = object;
                        }
                    } else if (angle < bestAngle) {
                        bestAngle = angle;
                        best = object;
                    }
                }
            }
        }
    }
    return best;
}

// 0x80139718
// Where several holds lie in one direction, the last in the list wins
void FSClimbingHoldManager::FindHoldsAround(const GameObjectHandle& a_hold, GameObjectHandle* a_around,
                                            float a_distance) {
    GameObject* const center = GetObject(a_hold);
    Vector3 centerPosition = static_cast<IThink_FS_ClimbingHold*>(center->m_think)->GetPosition();
    for (unsigned int i = 0; i < m_holds.m_size; i++) {
        if (a_hold.m_value != m_holds.m_data[i].m_value) {
            GameObject* const object = GetObject(m_holds.m_data[i]);
            IThink_FS_ClimbingHold* think = static_cast<IThink_FS_ClimbingHold*>(object->m_think);
            //! @bug: tests the middle hold's model, not this one's, so a hidden hold next to a
            //! visible one would be found. Nothing uses this: the scripts only hide a whole zone's
            //! holds at once
#if FIX_BUGS
            if (object->m_render->m_enabled && !think->IsTaken())
#else
            if (center->m_render->m_enabled && !think->IsTaken())
#endif
            {
                Vector3 offset = think->GetPosition();
                offset -= centerPosition;
                float length = sqrtf(offset.LengthSquared());
                if (length > a_distance - 0.2f && length < a_distance + 0.2f) {
                    NormalizeInPlace(offset);
                    if (DotByPointer(&Vector3(0.5f, 0.8625f, 0.0f), &offset) > 0.9f) {
                        a_around[AROUND_UP_RIGHT] = object;
                    } else if (DotByPointer(&Vector3(0.0f, 1.0f, 0.0f), &offset) > 0.9f) {
                        a_around[AROUND_UP] = object;
                    } else if (DotByPointer(&Vector3(-0.5f, 0.8625f, 0.0f), &offset) > 0.9f) {
                        a_around[AROUND_UP_LEFT] = object;
                    } else if (DotByPointer(&Vector3(-1.0f, 0.0f, 0.0f), &offset) > 0.9f) {
                        a_around[AROUND_LEFT] = object;
                    } else if (DotByPointer(&Vector3(-0.5f, -0.8625f, 0.0f), &offset) > 0.9f) {
                        a_around[AROUND_DOWN_LEFT] = object;
                    } else if (DotByPointer(&Vector3(0.0f, -1.0f, 0.0f), &offset) > 0.9f) {
                        a_around[AROUND_DOWN] = object;
                    } else if (DotByPointer(&Vector3(0.5f, -0.8625f, 0.0f), &offset) > 0.9f) {
                        a_around[AROUND_DOWN_RIGHT] = object;
                    } else if (DotByPointer(&Vector3(1.0f, 0.0f, 0.0f), &offset) > 0.9f) {
                        a_around[AROUND_RIGHT] = object;
                    }
                }
            }
        }
    }
}

// 0x80139C40
bool FSClimbingHoldManager::IsWithinReach(const GameObjectHandle& a_hold, const Vector3& a_position,
                                          float a_maxDistance) {
    if (a_hold.m_value == 0) {
        return false;
    }
    IThink_FS_ClimbingHold* think = static_cast<IThink_FS_ClimbingHold*>(GetObject(a_hold)->m_think);
    float distance = sqrtf((think->GetPosition() - a_position).LengthSquared());
    return distance <= a_maxDistance;
}

// 0x80139DFC
GameObjectHandle FSClimbingHoldManager::FindByWaypoint(unsigned int a_waypoint) {
    for (unsigned int i = 0; i < m_holds.m_size; i++) {
        GameObject* const object = GetObject(m_holds.m_data[i]);
        if (a_waypoint == static_cast<IThink_FS_ClimbingHold*>(object->m_think)->GetWaypoint()) {
            return GameObjectHandle(object);
        }
    }
    return GameObjectHandle();
}
