// Surf Resc-Goo: The manager's think part: the items that drift out to sea and the stretches of water
// that give their points, casting at them, the unused pull of a whirlpool, and the SR_ script
// functions. Those script function names are real (scripts); the other names and the file name are
// made up.

#include "game/minigames/goolagoon/surfrescgoo/IThink_SR_Manager.h"
#include "engine/EngineTypes.h"
#include "engine/objects/GameObject.h"
#include "game/system/SBGameGroup.h"
#include "game/ui/DisplayLayout.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/memory/EngineHeap.h"
#include "engine/world/World.h"
#include "engine/macros.h"
#include "game/minigames/goolagoon/surfrescgoo/SRManagerScriptCalls.h"
#include "game/system/GameObjectType.h"
#include "gmCallScript.h"
#include "gmVector3Lib.h"
#include "engine/math/VectorSet.h"

inline Vector3::Vector3() {}

#pragma explicit_zero_data on
// The range of an item's swirl strength
float g_srSwirlMin = 0.0f;
float g_srSwirlMax = 1.0f;
// The range of an item's distance out
float g_srDistanceMin = 0.0f;
float g_srDistanceMax = 1.0f;
#pragma explicit_zero_data reset

// a_out = a_left - a_right
static inline void Subtract(Vector3& a_out, const Vector3& a_left, const Vector3& a_right) {
    float y = a_left.y - a_right.y;
    float z = a_left.z - a_right.z;
    float x = a_left.x - a_right.x;
    a_out.x = x;
    a_out.y = y;
    a_out.z = z;
}

// Makes it unit length (zero stays zero); returns the old length
static inline float NormalizeWithLength(Vector3& a_vector) {
    float length = sqrtf(a_vector.LengthSquared());
    if (length == 0.0f) {
        a_vector.x = a_vector.y = a_vector.z = 0.0f;
        return length;
    }
    a_vector *= 1.0f / length;
    return length;
}

// 0x80218D18
IThink_SR_Manager::~IThink_SR_Manager() {
}

// Inline in the factory
inline IThink_SR_Manager::IThink_SR_Manager() : IThink(0, UPDATE_IN_SHOWN_ZONE, 0) {
    m_items.Clear();
    m_time = 0.0f;
}

// 0x80218D9C
IThink_SR_Manager* CreateIThink_SR_Manager(GameObject* a_object, IThink_SR_ManagerData* a_data) {
    IThink_SR_Manager* manager = (IThink_SR_Manager*)MemAlloc(sizeof(IThink_SR_Manager), 0);
    new (manager) IThink_SR_Manager;
    manager->SetOwner(a_object);
    manager->m_bands[0] = a_data->m_bands[0];
    manager->m_bands[1] = a_data->m_bands[1];
    manager->m_bands[2] = a_data->m_bands[2];
    manager->m_bands[3] = a_data->m_bands[3];
    manager->m_horizon = a_data->m_horizon;
    manager->m_waveAmplitude = a_data->m_waveAmplitude;
    manager->m_wavePeriod = a_data->m_wavePeriod;
    manager->m_waveScale = a_data->m_waveScale;
    BindSRManagerLib(g_scriptMachine);
    return manager;
}

// 0x80218F1C
void IThink_SR_Manager::Release() {
    DestroyAllItems(false);
    this->~IThink_SR_Manager();
    MemFree(this);
}

// 0x80218F6C
// Notes where the water starts
bool IThink_SR_Manager::Activate() {
    m_startZ = GetManagerObject()->m_frame->modelling.pos.z;
    return true;
}

// 0x80218F84
void IThink_SR_Manager::Update(float a_dt) {
    m_time += a_dt;
    UpdateItems(a_dt);
}

// 0x80218FB0
// Drifts the items out, sinking the ones past the last stretch of water. A whirlpool set by
// SR_ActivateWhirlPool would swirl the ones near it and swallow those that reach its middle
void IThink_SR_Manager::UpdateItems(float a_dt) {
    GameObject* whirlpool = GetObject(m_whirlpool.m_object);
    Vector3 whirlpoolPos;
    Vector3 whirlpoolMove;
    if (whirlpool != 0) {
        whirlpoolPos = Vector3(whirlpool->m_frame->modelling.pos);
        whirlpoolMove = whirlpoolPos - m_whirlpool.m_lastPos;
    }
    for (unsigned int i = 0; i < m_items.m_size; i++) {
        SR_Item* item = m_items.m_data[i];
        GameObject* object = GetObject(item->m_object);
        if (object != 0) {
            Matrix matrix = object->m_frame->modelling;
            Vector3 pos(matrix.pos);
            //! @bug: an item past the last stretch of water has m_band 4, so every frame until it has
            //! sunk this reads m_bands[4].m_end, just past the think part, and counts m_band further
            //! up while that's smaller. It happens to every item that drifts all the way out; nothing
            //! else reads the band of a sinking item
#if AVOID_UB || FIX_BUGS
            if (item->m_band < ARRAY_SIZE(m_bands) && pos.z - m_startZ > m_bands[item->m_band].m_end)
#else
            if (pos.z - m_startZ > m_bands[item->m_band].m_end)
#endif
            {
                item->m_band++;
            }
            if (item->m_isInWhirlpool) {
                if (whirlpool != 0) {
                    Vector3 inward;
                    Subtract(inward, m_whirlpool.m_lastPos, pos);
                    float dist = NormalizeWithLength(inward);
                    if (dist < m_whirlpool.m_innerRadius) {
                        SR_CallScript(GetManagerObject(), "OnWhirlPoolSwallowItem", &pos.x);
                        m_items.RemoveAt(i);
                        DestroyItem(item);
                        i--;
                    } else {
                        float strength = Clamp((m_whirlpool.m_outerRadius - dist) /
                                               m_whirlpool.m_outerRadius,
                                               g_srSwirlMin, g_srSwirlMax);
                        Vector3 pull(inward.x * m_whirlpool.m_pullSpeed,
                                     inward.y * m_whirlpool.m_pullSpeed,
                                     inward.z * m_whirlpool.m_pullSpeed);
                        Vector3 side = CrossProduct(inward, Vector3(0.0f, 1.0f, 0.0f));
                        Vector3 around(side.x, 0.0f, side.z);
                        NormalizeWithLength(around);
                        around *= Lerp(1.0f, m_whirlpool.m_swirlSpeed, strength);
                        item->m_velocity = around + pull;
                        pos += item->m_velocity * a_dt;
                        pos += whirlpoolMove;
                        matrix.pos.x = pos.x;
                        matrix.pos.y = pos.y;
                        matrix.pos.z = pos.z;
                        matrix.flags &= ~MATRIX_IDENTITY;
                        RwFrameTransform(object->m_frame, &matrix, 0);
                    }
                } else {
                    SR_CallScript(GetManagerObject(), "OnWhirlPoolSwallowItem", &pos.x);
                    m_items.RemoveAt(i);
                    DestroyItem(item);
                    i--;
                }
            } else if (item->m_isSinking) {
                pos.z += item->m_velocity.x * a_dt;
                pos.y -= item->m_velocity.x * a_dt;
                matrix.pos.x = pos.x;
                matrix.pos.y = pos.y;
                matrix.pos.z = pos.z;
                matrix.flags &= ~MATRIX_IDENTITY;
                RwFrameTransform(object->m_frame, &matrix, 0);
                if (pos.y < -2.0f) {
                    m_items.RemoveAt(i);
                    DestroyItem(item);
                    i--;
                }
            } else {
                pos.z += item->m_velocity.x * a_dt;
                pos.y = GetWaterHeight(pos.z);
                matrix.pos.x = pos.x;
                matrix.pos.y = pos.y;
                matrix.pos.z = pos.z;
                matrix.flags &= ~MATRIX_IDENTITY;
                RwFrameTransform(object->m_frame, &matrix, 0);
                if (item->m_band >= 4) {
                    SR_CallScript(GetManagerObject(), "OnItemReachedHorizon", &pos.x);
                    item->m_isSinking = true;
                } else if (whirlpool != 0) {
                    Vector3 toCentre(whirlpoolPos.x - pos.x, whirlpoolPos.y - pos.y,
                                     whirlpoolPos.z - pos.z);
                    if (NormalizeWithLength(toCentre) < m_whirlpool.m_outerRadius) {
                        item->m_isInWhirlpool = true;
                    }
                }
            }
        }
    }
    if (whirlpool != 0) {
        m_whirlpool.m_lastPos = whirlpoolPos;
    }
}

// 0x80219850
void IThink_SR_Manager::DestroyItem(SR_Item* a_item) {
    if (a_item != 0) {
        GameObject* object = GetObject(a_item->m_object);
        if (object != 0) {
            object->Destroy();
        }
        delete a_item;
    }
}

// 0x802198D0
// Whether the object's item is still floating short of the horizon
bool IThink_SR_Manager::IsItemAfloat(GameObjectHandle a_object) {
    for (unsigned int i = 0; i < m_items.m_size; i++) {
        SR_Item* item = m_items.m_data[i];
        if (item->m_object == a_object && !item->m_isSinking) {
            GameObject* object = GetObject(a_object);
            if (object != 0 && object->m_frame->modelling.pos.z - m_startZ < m_horizon) {
                return true;
            }
        }
    }
    return false;
}

// 0x80219974
void IThink_SR_Manager::DestroyAllItems(bool a_sink) {
    for (unsigned int i = 0; i < m_items.m_size; i++) {
        if (a_sink) {
            m_items.m_data[i]->m_isSinking = true;
        } else {
            DestroyItem(m_items.m_data[i]);
        }
    }
    if (!a_sink) {
        m_items.Clear();
    }
}

// 0x80219A70
// Aims a cast of the power (all the way to the horizon at 1) from a_start
GameObjectHandle IThink_SR_Manager::AimCast(float a_power, float a_range, Vector3& a_start,
                                            Vector3& a_target) {
    float z = Lerp(0.0f, m_horizon, a_power);
    a_target = a_start;
    a_target.y = 0.0f;
    a_target.z = z + m_startZ;
    return FindItemNear(a_range, a_target, a_start);
}

// 0x80219AE4
// An item in the whirlpool only counts if the target's in range of where the cast starts
GameObjectHandle IThink_SR_Manager::FindItemNear(float a_range, Vector3& a_target,
                                                 const Vector3& a_from) {
    for (unsigned int i = 0; i < m_items.m_size; i++) {
        SR_Item* item = m_items.m_data[i];
        if (!item->m_isSinking) {
            float reach = sqrtf((a_from - a_target).LengthSquared());
            bool near = reach < a_range;
            if (!item->m_isInWhirlpool || near) {
                GameObject* object = GetObject(item->m_object);
                if (object != 0) {
                    Vector3 pos(object->m_frame->modelling.pos);
                    if (sqrtf((pos - a_target).LengthSquared()) < a_range) {
                        a_target = pos;
                        return item->m_object;
                    }
                }
            }
        }
    }
    return GameObjectHandle();
}

// 0x80219DE4
// Takes out the nearest item in range, giving it the points of its stretch of water
SR_Item* IThink_SR_Manager::CatchItem(float a_range, const Vector3& a_pos) {
    int best = -1;
    float bestDist = 1.0f + a_range;
    for (unsigned int i = 0; i < m_items.m_size; i++) {
        SR_Item* item = m_items.m_data[i];
        if (!item->m_isSinking) {
            GameObject* object = GetObject(item->m_object);
            if (object != 0) {
                Vector3 pos(object->m_frame->modelling.pos);
                float dist = sqrtf((pos - a_pos).LengthSquared());
                if (dist < a_range && dist < bestDist) {
                    bestDist = dist;
                    best = i;
                }
            }
        }
    }
    if (best > -1) {
        SR_Item* item = m_items.m_data[best];
        m_items.RemoveAt(best);
        if (item->m_isBeachBall) {
            item->m_points = m_bands[item->m_band].m_beachBallPoints;
        } else {
            item->m_points = m_bands[item->m_band].m_points;
        }
        return item;
    }
    return 0;
}

// 0x8021A028
// A random item of the furthest stretch of water that has one, other than a_exclude
GameObjectHandle IThink_SR_Manager::PickItem(GameObjectHandle a_exclude) {
    if (m_items.m_size == 0) {
        return GameObjectHandle();
    }
    int next;
    unsigned int count;
    unsigned int i;
    int bestBand = -1;
    unsigned int best = -1;
    next = (int)RandRange(0.0f, (float)m_items.m_size);
    count = m_items.m_size;
    for (unsigned int k = 0; k < count; k++) {
        i = next % count;
        SR_Item* item = m_items.m_data[i];
        if (!item->m_isSinking && !(a_exclude == item->m_object) && item->m_band > bestBand) {
            bestBand = item->m_band;
            best = i;
        }
        next++;
    }
    if (best == -1) {
        return GameObjectHandle();
    }
    return m_items.m_data[best]->m_object;
}

// 0x8021A158
float IThink_SR_Manager::GetItemDistance(GameObjectHandle a_object) {
    if (!IsItemAfloat(a_object)) {
        return 0.0f;
    }
    GameObject* object = GetObject(a_object);
    if (object != 0) {
        return Clamp((object->m_frame->modelling.pos.z - m_startZ) / m_horizon, g_srDistanceMin,
                     g_srDistanceMax);
    }
    return 0.0f;
}

// 0x8021A28C
float IThink_SR_Manager::GetWaterHeight(float a_z) {
    float along = (a_z - m_startZ) / m_waveScale;
    along *= m_wavePeriod;
    float phase = 6.2831855f * m_time / m_wavePeriod;
    return 0.25f + (m_waveAmplitude * sinf(phase + along) + m_waveAmplitude);
}

// 0x8021A2F8
// SR_RegisterItem(name, speed, isBeachBall = 0): starts the object drifting out to sea
int gmfSR_RegisterItem(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    IThink_SR_Manager* manager = GetSRManager(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_STRING_PARAM(name, 0);
    GM_CHECK_FLOAT_PARAM(speed, 1);
    GM_INT_PARAM(isBeachBall, 2, 0);
    GameObject* object = manager->GetManagerObject()->m_world->FindObject(name);
    if (object != 0) {
        SR_Item* item = new SR_Item(speed);
        item->m_object = object->m_handle;
        item->m_isBeachBall = isBeachBall == 1;
        item->m_band = 0;
        float distance = object->m_frame->modelling.pos.z - manager->m_startZ;
        for (int i = 0; i < ARRAY_SIZE(manager->m_bands); i++) {
            if (distance > manager->m_bands[i].m_end) {
                item->m_band++;
            }
        }
        manager->m_items.Add(item);
    }
    return GM_OK;
}

// 0x8021A538
// SR_ActivateWhirlPool(name, innerRadius, outerRadius, swirlSpeed, pullSpeed); no script calls it
int gmfSR_ActivateWhirlPool(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(5);
    IThink_SR_Manager* manager = GetSRManager(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_STRING_PARAM(name, 0);
    GM_CHECK_FLOAT_PARAM(innerRadius, 1);
    GM_CHECK_FLOAT_PARAM(outerRadius, 2);
    GM_CHECK_FLOAT_PARAM(swirlSpeed, 3);
    GM_CHECK_FLOAT_PARAM(pullSpeed, 4);
    if (manager->m_whirlpool.m_object.m_value == 0) {
        GameObject* object = manager->GetManagerObject()->m_world->FindObject(name);
        if (object != 0) {
            manager->m_whirlpool.m_object = object->m_handle;
            manager->m_whirlpool.m_innerRadius = innerRadius;
            manager->m_whirlpool.m_outerRadius = outerRadius;
            manager->m_whirlpool.m_swirlSpeed = swirlSpeed;
            manager->m_whirlpool.m_pullSpeed = pullSpeed;
            const RwV3d& at = object->m_frame->modelling.pos;
            manager->m_whirlpool.m_lastPos.x = at.x;
            manager->m_whirlpool.m_lastPos.y = at.y;
            manager->m_whirlpool.m_lastPos.z = at.z;
        }
    }
    return GM_OK;
}

// 0x8021A7A0
// SR_DeactivateWhirlPool(); no script calls it
int gmfSR_DeactivateWhirlPool(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    IThink_SR_Manager* manager = GetSRManager(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    manager->m_whirlpool.m_object.m_value = 0;
    return GM_OK;
}

// 0x8021A7F0
// SR_DestroyAllItems(): sinks them all
int gmfSR_DestroyAllItems(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    IThink_SR_Manager* manager = GetSRManager(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    manager->DestroyAllItems(true);
    return GM_OK;
}

gmFunctionEntry s_SR_ManagerLib[] = {
    {"SR_RegisterItem", gmfSR_RegisterItem},
    {"SR_ActivateWhirlPool", gmfSR_ActivateWhirlPool},
    {"SR_DeactivateWhirlPool", gmfSR_DeactivateWhirlPool},
    {"SR_DestroyAllItems", gmfSR_DestroyAllItems},
};

// 0x8021A868
void BindSRManagerLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_SR_ManagerLib, ARRAY_SIZE(s_SR_ManagerLib));
}

// 0x8021A898
IThink_SR_Manager* GetSRManager(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return 0;
    }
    if (object->GetType() != GOT_SR_MANAGER) {
        return 0;
    }
    return static_cast<IThink_SR_Manager*>(object->m_think);
}
