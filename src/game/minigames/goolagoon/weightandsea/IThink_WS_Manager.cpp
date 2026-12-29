// Weight & Sea: The manager's think part: the weights registered with it, lying about, carried, on a
// bar, thrown off and returning, their scripts' events and the WS_Manager_ script functions. Those
// script function names are real (scripts); the other names and the file name are made up.

#include "game/minigames/goolagoon/weightandsea/IThink_WS_Manager.h"
#include "game/minigames/goolagoon/weightandsea/WSLifter.h"
#include "game/util/RenderMatrix.h"
#include "engine/physics/CollisionWorld.h"
#include "engine/physics/CollisionObject.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/objects/parts/Module.h"
#include "engine/memory/EngineHeap.h"
#include "engine/math/MatrixUtil.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>
#include <new>
#include <stdlib.h>
#include "game/minigames/goolagoon/weightandsea/IThink_WS_Player.h"
#include "engine/input/Input.h"
#include "engine/world/World.h"
#include "game/system/GameObjectType.h"
#include "engine/macros.h"
#include "engine/math/Vector3Normalize.h"
#include "engine/world/ObjectWorld.h"
#include "engine/math/VectorSet.h"

inline Vector3::Vector3() {}

extern gmType GM_VECTOR3;

// a_vector at unit length (zero stays zero)
static inline Vector3 NormalizedOrZero(Vector3 a_vector)
{
    float lengthSquared = a_vector.LengthSquared();
    float length = sqrtf(lengthSquared);
    if (length == 0.0f) {
        a_vector.x = a_vector.y = a_vector.z = 0.0f;
    } else {
        a_vector *= 1.0f / length;
    }
    return a_vector;
}

static inline const Vector3& UpVector(GameObject* a_object)
{
    return reinterpret_cast<const Vector3&>(a_object->GetMatrix().up);
}

// Puts the object at the position, turned as the matrix has it (without the identity flag)
static inline void PlaceObject(GameObject* a_object, RenderMatrix& a_matrix, const Vector3& a_pos)
{
    CopyToRw(a_matrix.m_matrix.pos, a_pos);
    a_matrix.m_matrix.flags &= ~MATRIX_IDENTITY;
    RwFrameTransform(a_object->m_frame, &a_matrix.m_matrix, 0);
}

// The manager a script function was called on (NULL if it wasn't one)
static inline IThink_WS_Manager* GetThisManager(gmThread* a_thread)
{
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object == 0) {
        return 0;
    }
    if (object->GetType() != GOT_WS_MANAGER) {
        return 0;
    }
    return static_cast<IThink_WS_Manager*>(object->m_think);
}

// 0x801A23D0
IThink_WS_Manager::~IThink_WS_Manager()
{
    for (unsigned int i = 0; i < m_weights.m_size; i++) {
        delete m_weights.m_data[i];
    }
}

// 0x801A2490
IThink* CreateIThink_WS_Manager(GameObject* a_object, ObjectData* a_data)
{
    IThink_WS_Manager* manager = (IThink_WS_Manager*)MemAlloc(sizeof(IThink_WS_Manager), 0);
    new (manager) IThink_WS_Manager;
    manager->SetOwner(a_object);
    BindWSManagerLib(g_scriptMachine);
    IThink_WS_ManagerData* data = static_cast<IThink_WS_ManagerData*>(a_data);
    manager->m_settings.m_bounciness = data->m_bounciness;
    manager->m_settings.m_weightThickness = data->m_weightThickness;
    manager->m_settings.m_gravity = data->m_gravity;
    manager->m_settings.m_carrySpeeds[0] = data->m_carrySpeeds[0];
    manager->m_settings.m_carrySpeeds[1] = data->m_carrySpeeds[1];
    manager->m_settings.m_carrySpeeds[2] = data->m_carrySpeeds[2];
    manager->m_settings.m_weightRadius = data->m_weightRadius;
    manager->m_settings.m_fastReturnSpeed = data->m_fastReturnSpeed;
    manager->m_settings.m_slowReturnSpeed = data->m_slowReturnSpeed;
    manager->m_settings.m_hopSpeed = data->m_hopSpeed;
    manager->m_settings.m_clearSpeed = data->m_clearSpeed;
    for (int i = 0; i < ARRAY_SIZE(manager->m_settings.m_returnSpotNames); i++) {
        manager->m_settings.m_returnSpotNames[i] = data->m_returnSpotNames[i];
        manager->m_settings.m_returnSpots[i] = 0;
    }
    manager->m_settings.m_pickUpRange = data->m_pickUpRange;
    return manager;
}

// 0x801A261C
void IThink_WS_Manager::Release()
{
    this->~IThink_WS_Manager();
    MemFree(this);
}

// 0x801A2660
bool IThink_WS_Manager::Activate()
{
    for (int i = 0; i < ARRAY_SIZE(m_settings.m_returnSpots); i++) {
        GameObject* object = GetManagerObject()->m_world->FindObject(m_settings.m_returnSpotNames[i]);
        if (object != 0) {
            m_settings.m_returnSpots[i] = object;
        }
    }
    return true;
}

// 0x801A26D8
void IThink_WS_Manager::AddPlayer(const GameObjectHandle& a_player)
{
    if (m_playerCount < PLAYER_COUNT) {
        m_players[m_playerCount] = a_player;
        m_playerCount++;
    }
}

static inline IThink_WS_Player* GetPlayerThink(const GameObject* a_object) {
    return static_cast<IThink_WS_Player*>(a_object->m_think);
}

// 0x801A2704
GameObject* IThink_WS_Manager::FindPartner(GameObject* a_player)
{
    for (int i = 0; i < m_playerCount; i++) {
        GameObject* other = LookUpHandle(m_players[i]);
        if (other != a_player) {
            GameObject* lifter = LookUpHandle(GetPlayerThink(a_player)->m_handles.m_lifter);
            GameObject* otherLifter = LookUpHandle(GetPlayerThink(other)->m_handles.m_lifter);
            if (lifter == otherLifter) {
                return other;
            }
        }
    }
    return 0;
}

// 0x801A27C4
void IThink_WS_Manager::Update(float a_dt)
{
    UpdateWeights(a_dt);
}

// 0x801A27E4
void IThink_WS_Manager::UpdateWeights(float a_dt)
{
    for (int i = 0; i < (int)m_weights.m_size; i++) {
        WS_Weight* weight = m_weights[i];
        GameObject* object = GetObject(weight->m_object);
        if (object != 0) {
            switch (weight->m_state) {
            case WS_Weight::STATE_LYING:
            default:
                UpdateLying(a_dt, weight, object);
                break;
            case WS_Weight::STATE_CARRIED:
                UpdateCarried(a_dt, weight, object);
                break;
            case WS_Weight::STATE_ON_BAR:
                UpdateOnBar(a_dt, weight, object);
                break;
            case WS_Weight::STATE_THROWN_OFF:
                UpdateThrownOff(a_dt, weight, object);
                break;
            case WS_Weight::STATE_RETURNING:
                UpdateReturning(a_dt, weight, object);
                break;
            }
        } else {
            m_weights.RemoveAt(i);
            i--;
            delete weight;
        }
    }
}

// 0x801A2944
GameObject* IThink_WS_Manager::FindWeightNear(GameObject* a_player)
{
    GameObject* best = 0;
    Vector3 pos(a_player->GetMatrix().pos);
    Vector3 facing(a_player->GetMatrix().at);
    float bestDist = m_settings.m_pickUpRange;
    for (int i = 0; i < (int)m_weights.m_size; i++) {
        WS_Weight* weight = m_weights[i];
        if (weight->m_state == WS_Weight::STATE_LYING ||
            weight->m_state == WS_Weight::STATE_RETURNING) {
            GameObject* object = GetObject(weight->m_object);
            if (object != 0) {
                Vector3 toWeight(object->GetMatrix().pos);
                toWeight -= pos;
                toWeight.y = 0.0f;
                float dist = Length(toWeight);
                // A weight in front counts as half as far
                if (toWeight.x * facing.x + toWeight.y * facing.y + toWeight.z * facing.z > 0.0f) {
                    dist *= 0.5f;
                }
                if (dist < bestDist && dist > 1e-6f) {
                    bestDist = dist;
                    best = object;
                }
            }
        }
    }
    return best;
}

// 0x801A2B24
bool IThink_WS_Manager::GrabWeight(GameObject* a_player, const char* a_leftBone, const char* a_rightBone,
                                   const char* a_chestBone, GameObject* a_weight, int* a_size)
{
    for (int i = 0; i < (int)m_weights.m_size; i++) {
        WS_Weight* entry = m_weights[i];
        if (entry->m_state == WS_Weight::STATE_LYING ||
            entry->m_state == WS_Weight::STATE_RETURNING) {
            GameObject* object = GetObject(entry->m_object);
            if (object != 0 && object == a_weight) {
                AttachToPlayer(entry, a_player, a_leftBone, a_rightBone, a_chestBone);
                *a_size = entry->m_size;
                return true;
            }
        }
    }
    return false;
}

// 0x801A2C18
void IThink_WS_Manager::AttachToPlayer(WS_Weight* a_weight, GameObject* a_player,
                                       const char* a_leftBone, const char* a_rightBone, const char* a_chestBone)
{
    a_weight->m_holder = a_player;
    a_weight->m_state = WS_Weight::STATE_CARRIED;
    IHierarchy* shape = a_player->GetOrCreateHierarchy();
    a_weight->m_bone0 = shape->FindBoneId(a_leftBone);
    a_weight->m_bone1 = shape->FindBoneId(a_rightBone);
    a_weight->m_bone2 = shape->FindBoneId(a_chestBone);
    GameObject* object = GetObject(a_weight->m_object);
    if (object != 0) {
        IHierarchy* child = object->GetOrCreateHierarchy();
        shape->AddChild(child, "");
        UpdateCarried(0.0f, a_weight, object);
        CallScript("OnGrab", object, a_player);
    }
}

// 0x801A2D24
void IThink_WS_Manager::PutOnBar(GameObject* a_weight, GameObject* a_lifter, const char* a_endBone,
                                 const char* a_centreBone, int a_count)
{
    WS_Weight* found = 0;
    for (int i = 0; i < (int)m_weights.m_size; i++) {
        WS_Weight* entry = m_weights[i];
        if (GetObject(entry->m_object) == a_weight) {
            found = entry;
            break;
        }
    }
    if (found != 0) {
        found->m_holder = a_lifter;
        found->m_state = WS_Weight::STATE_ON_BAR;
        IHierarchy* shape = a_lifter->GetOrCreateHierarchy();
        found->m_bone0 = shape->FindBoneId(a_endBone);
        found->m_bone1 = shape->FindBoneId(a_centreBone);
        found->m_barOffset = (float)a_count * m_settings.m_weightThickness;
        if (a_weight != 0) {
            IHierarchy* child = a_weight->GetOrCreateHierarchy();
        shape->AddChild(child, "");
            UpdateOnBar(0.0f, found, a_weight);
            CallScript("OnLoad", a_weight, a_lifter);
        }
    }
}

// 0x801A2E88
GameObject* IThink_WS_Manager::DropWeight(GameObject* a_player)
{
    for (int i = 0; i < (int)m_weights.m_size; i++) {
        WS_Weight* entry = m_weights[i];
        if (entry->m_state == WS_Weight::STATE_CARRIED && GetObject(entry->m_holder) == a_player) {
            entry->m_state = WS_Weight::STATE_LYING;
            GameObject* object = GetObject(entry->m_object);
            if (object != 0) {
                object->GetOrCreateHierarchy()->RemoveChild();
                entry->m_velocity = FacingOf(a_player);
                entry->m_velocity *= 1.5f;
                entry->m_holder = 0;
                CallScript("OnDrop", object, a_player);
            }
            return object;
        }
    }
    return 0;
}

// 0x801A2FF0
void IThink_WS_Manager::ThrowOffAll(GameObject* a_lifter)
{
    for (int i = 0; i < (int)m_weights.m_size; i++) {
        WS_Weight* entry = m_weights[i];
        if (entry->m_state == WS_Weight::STATE_ON_BAR && GetObject(entry->m_holder) == a_lifter) {
            entry->m_state = WS_Weight::STATE_THROWN_OFF;
        }
    }
}

// 0x801A306C
void IThink_WS_Manager::ThrowOffOutermost(GameObject* a_lifter, const char* a_endBone)
{
    int boneId = a_lifter->GetOrCreateHierarchy()->FindBoneId(a_endBone);
    WS_Weight* outermost = 0;
    float farthest = -1.0f;
    for (int i = 0; i < (int)m_weights.m_size; i++) {
        WS_Weight* entry = m_weights[i];
        if (entry->m_state == WS_Weight::STATE_ON_BAR && GetObject(entry->m_holder) == a_lifter &&
            entry->m_bone0 == boneId && entry->m_barOffset > farthest) {
            farthest = entry->m_barOffset;
            outermost = entry;
        }
    }
    if (outermost != 0) {
        outermost->m_state = WS_Weight::STATE_THROWN_OFF;
    }
}

// 0x801A315C
unsigned char IThink_WS_Manager::GetLetter(GameObject* a_weight)
{
    for (int i = 0; i < (int)m_weights.m_size; i++) {
        WS_Weight* entry = m_weights[i];
        if (GetObject(entry->m_object) == a_weight) {
            return entry->m_size + 'A';
        }
    }
    return 0;
}

// 0x801A31D4
GameObject* IThink_WS_Manager::GetHeldWeight(GameObject* a_holder)
{
    for (int i = 0; i < (int)m_weights.m_size; i++) {
        WS_Weight* entry = m_weights[i];
        if (GetObject(entry->m_holder) == a_holder) {
            return GetObject(entry->m_object);
        }
    }
    return 0;
}

// 0x801A3268
GameObject* IThink_WS_Manager::FindLyingWeight(unsigned char a_letter, GameObject* a_player)
{
    GameObject* best = 0;
    float bestDist = 1000.0f;
    int size = a_letter - 'A';
    Vector3 pos(a_player->GetMatrix().pos);
    for (int i = 0; i < (int)m_weights.m_size; i++) {
        WS_Weight* entry = m_weights[i];
        if (entry->m_state == WS_Weight::STATE_LYING && entry->m_size == size) {
            GameObject* object = GetObject(entry->m_object);
            if (object != 0) {
                Vector3 toWeight(object->GetMatrix().pos);
                toWeight -= pos;
                float dist = Length(toWeight);
                if (dist < bestDist) {
                    bestDist = dist;
                    best = object;
                }
            }
        }
    }
    return best;
}

// a_left - a_right
static inline Vector3 Difference(Vector3 a_left, const Vector3& a_right)
{
    a_left.z -= a_right.z;
    a_left.y -= a_right.y;
    a_left.x -= a_right.x;
    return a_left;
}

// 0x801A3424
void IThink_WS_Manager::UpdateLying(float a_dt, WS_Weight* a_weight, GameObject* a_object)
{
    a_weight->m_velocity.y += m_settings.m_gravity * a_dt;
    RenderMatrix matrix = GetRenderMatrix(a_object);
    Vector3 pos(matrix.m_matrix.pos);
    matrix.SetIdentity();
    const Vector3& velocity = a_weight->m_velocity;
    Vector3 end = velocity;
    end *= a_dt;
    Vector3 from = pos;
    pos += end;
    CollisionWorld* world = GetCollisionWorld(a_object);
    if (world != 0) {
        end = pos;
        if (velocity.y > 0.0f) {
            end.y += m_settings.m_weightThickness;
        } else {
            end.y -= m_settings.m_weightThickness;
        }
        CollisionHit hit;
        if (world->CastSegment(&from, &end, &hit, GROUP_OBJECT, (unsigned int)a_object->m_zones[0]) &&
            fabsf(hit.m_normal.y) > 0.707f) {
            bool bounced = true;
            Vector3 old = a_weight->m_velocity;
            a_weight->m_velocity.y = old.y * -m_settings.m_bounciness;
            if (Length(a_weight->m_velocity) < 1.0f) {
                bounced = false;
                a_weight->m_velocity *= 0.0f;
            } else {
                Vector3 slow = a_weight->m_velocity;
                SetUnitLength(slow);
                a_weight->m_velocity -= slow;
            }
            pos = hit.m_point;
            Vector3 normal;
            normal.x = hit.m_normal.x;
            normal.y = hit.m_normal.y;
            normal.z = 0.0f;
            SetUnitLength(normal);
            pos += normal * m_settings.m_weightThickness;
            if (bounced) {
                CallScript("OnBounce", a_object, Length(old));
            }
            // Pushed away from the other weights lying about
            for (int i = 0; i < (int)m_weights.m_size; i++) {
                WS_Weight* other = m_weights[i];
                if (other != a_weight && other->m_state == WS_Weight::STATE_LYING) {
                    GameObject* otherObject = GetObject(other->m_object);
                    if (otherObject != 0 && otherObject != a_object) {
                        Vector3 away = Difference(pos, otherObject->GetMatrix().pos);
                        away.y = 0.0f;
                        float distance = Length(away);
                        if (distance < 2.0f * m_settings.m_weightRadius) {
                            if (distance > 1e-6f) {
                                away *= 1.0f / distance;
                            } else {
                                away.x = RandRange(0.0f, 1.0f) - RandRange(0.0f, 1.0f);
                            }
                            away *= a_dt;
                            pos += away;
                        }
                    }
                }
            }
        }
    }
    PlaceObject(a_object, matrix, pos);
}

static inline void CopyVector(Vector3& a_out, const Vector3& a_vector)
{
    a_out.y = a_vector.y;
    a_out.z = a_vector.z;
    a_out.x = a_vector.x;
}

// 0x801A3DB0
void IThink_WS_Manager::UpdateCarried(float a_dt, WS_Weight* a_weight, GameObject* a_object)
{
    GameObject* holder = 0;
    RenderMatrix matrix;
    // the matrix isn't set yet: start from where the weight is
#if AVOID_UB
    Vector3 pos(a_object->m_frame->modelling.pos);
#else
    Vector3 pos(matrix.m_matrix.pos);
#endif
    matrix.SetIdentity();
    if (a_weight->m_bone0 > -1 && a_weight->m_bone1 > -1) {
        holder = GetObject(a_weight->m_holder);
        if (holder != 0 && holder->m_animate != 0) {
            IAnimate* anim = holder->m_animate;
            Vector3 left = anim->GetBonePosition(a_weight->m_bone0, true);
            Vector3 right;
            CopyVector(right, anim->GetBonePosition(a_weight->m_bone1, true));
            Vector3 side = NormalizedOrZero(right - left);
            Vector3 middle = left;
            middle += right;
            middle *= 0.5f;
            pos = middle;
            Vector3 up(0.0f, 1.0f, 0.0f);
            if (a_weight->m_bone2 > -1) {
                up = anim->GetBonePosition(a_weight->m_bone2, true);
                up -= pos;
                SetUnitLength(up);
            }
            IThink_WS_Player* player = static_cast<IThink_WS_Player*>(holder->m_think);
            if (player->m_state == 4 && player->m_loadStep == 3) {
                up.y = 0.0f;
                SetUnitLength(up);
            }
            CopyToRw(matrix.m_matrix.right, side);
            CopyToRw(matrix.m_matrix.up, up);
            CopyToRw(matrix.m_matrix.at, Cross(side, up));
        }
    }
    PlaceObject(a_object, matrix, pos);
}

// 0x801A4370
void IThink_WS_Manager::UpdateOnBar(float a_dt, WS_Weight* a_weight, GameObject* a_object)
{
    GameObject* holder = 0;
    RenderMatrix matrix;
    // the matrix isn't set yet: start from where the weight is
#if AVOID_UB
    Vector3 pos(a_object->m_frame->modelling.pos);
#else
    Vector3 pos(matrix.m_matrix.pos);
#endif
    matrix.SetIdentity();
    if (a_weight->m_bone0 > -1) {
        holder = GetObject(a_weight->m_holder);
        if (holder != 0 && holder->m_animate != 0) {
            IAnimate* anim = holder->m_animate;
            pos = anim->GetBonePosition(a_weight->m_bone0, true);
            Vector3 along(0.0f, 1.0f, 0.0f);
            if (a_weight->m_bone1 > -1) {
                along = anim->GetBonePosition(a_weight->m_bone1, true);
                along -= pos;
                SetUnitLength(along);
            }
            Vector3 right(0.0f, 0.0f, 1.0f);
            CopyToRw(matrix.m_matrix.right, right);
            CopyToRw(matrix.m_matrix.up, along);
            CopyToRw(matrix.m_matrix.at, Cross(right, along));
            pos -= along * a_weight->m_barOffset;
        }
    }
    PlaceObject(a_object, matrix, pos);
}

// 0x801A4688
void IThink_WS_Manager::UpdateThrownOff(float a_dt, WS_Weight* a_weight, GameObject* a_object)
{
    bool off = true;
    float end = 4.0f * m_settings.m_weightThickness;
    if (a_weight->m_barOffset < end) {
        a_weight->m_barOffset += m_settings.m_clearSpeed * a_dt;
        if (a_weight->m_barOffset >= end) {
            IHierarchy* shape = a_object->GetOrCreateHierarchy();
            GameObject* holder = GetObject(a_weight->m_holder);
            CallScript("OnClearBar", a_object, holder);
            shape->RemoveChild();
            a_weight->m_holder = 0;
            a_weight->m_velocity = UpVector(a_object);
            a_weight->m_velocity *= -m_settings.m_clearSpeed;
        } else {
            off = false;
            if (a_weight->m_bone0 > -1) {
                GameObject* holder = GetObject(a_weight->m_holder);
                if (holder != 0 && holder->m_animate != 0) {
                    IAnimate* anim = holder->m_animate;
                    Vector3 anchor = anim->GetBonePosition(a_weight->m_bone0, true);
                    Vector3 along(0.0f, 1.0f, 0.0f);
                    if (a_weight->m_bone1 > -1) {
                        along = anim->GetBonePosition(a_weight->m_bone1, true);
                        along -= anchor;
                        SetUnitLength(along);
                    }
                    RenderMatrix matrix;
                    Vector3 right(0.0f, 0.0f, 1.0f);
                    CopyToRw(matrix.m_matrix.right, right);
                    CopyToRw(matrix.m_matrix.up, along);
                    CopyToRw(matrix.m_matrix.at, Cross(right, along));
                    anchor -= along * a_weight->m_barOffset;
                    PlaceObject(a_object, matrix, anchor);
                }
            }
        }
    }
    if (off) {
        RenderMatrix matrix = GetRenderMatrix(a_object);
        Vector3 pos(matrix.m_matrix.pos);
        a_weight->m_velocity.y += m_settings.m_gravity * a_dt;
        pos += a_weight->m_velocity * a_dt;
        if (pos.y < -1.0f) {
            a_weight->m_state = WS_Weight::STATE_RETURNING;
            a_weight->m_returnSpeed = RandRange(m_settings.m_fastReturnSpeed, m_settings.m_slowReturnSpeed);
            CallScript("OnReturnStart", a_object);
            GameObject* spot = GetObject(m_settings.m_returnSpots[rand() % 4]);
            if (spot != 0) {
                pos = PositionOf(spot);
            } else {
                pos.y += 1.5f;
            }
        }
        PlaceObject(a_object, matrix, pos);
    }
}

// 0x801A4C2C
void IThink_WS_Manager::UpdateReturning(float a_dt, WS_Weight* a_weight, GameObject* a_object)
{
    RenderMatrix matrix = GetRenderMatrix(a_object);
    Vector3 pos(matrix.m_matrix.pos);
    Vector3 toHome = a_weight->m_home;
    toHome -= pos;
    toHome.y = 0.0f;
    float dist = Length(toHome);
    if (dist < 1e-6f + a_weight->m_returnSpeed * a_dt) {
        pos = a_weight->m_home;
        a_weight->m_state = WS_Weight::STATE_LYING;
        a_weight->m_velocity = Vector3(0.0f, m_settings.m_hopSpeed, 0.0f);
        CallScript("OnReturnEnd", a_object);
    } else {
        float step = a_weight->m_returnSpeed * a_dt;
        toHome *= 1.0f / dist;
        pos += toHome * step;
        Vector3 right(0.0f, 1.0f, 0.0f);
        CopyToRw(matrix.m_matrix.right, right);
        CopyToRw(matrix.m_matrix.at, toHome);
        CopyToRw(matrix.m_matrix.up, Cross(toHome, right));
        //! @bug: a rolling weight's turn should be the distance it moves over its radius
        //! (speed * a_dt / radius); this adds radius / speed every frame, so faster weights roll
        //! more slowly, and how fast they roll depends on the frame rate
#if FIX_BUGS
        a_weight->m_rollAngle += a_weight->m_returnSpeed * a_dt / m_settings.m_weightRadius;
#else
        a_weight->m_rollAngle += m_settings.m_weightRadius / a_weight->m_returnSpeed;
#endif
        if (a_weight->m_rollAngle > 6.29f) {
            a_weight->m_rollAngle -= 6.29f;
        }
        RenderMatrix turn;
        float angle = -1.0f * a_weight->m_rollAngle;
        turn.SetIdentity();
        float sine = sin(angle);
        float cosine = cos(angle);
        turn.m_matrix.right.x = cosine;
        turn.m_matrix.at.x = sine;
        turn.m_matrix.at.z = cosine;
        turn.m_matrix.right.z = -sine;
        MatrixPrepend(&matrix.m_matrix, &turn.m_matrix);
    }
    CollisionWorld* world = GetCollisionWorld(a_object);
    if (world != 0) {
        Vector3 top = pos;
        Vector3 bottom = pos;
        bottom.y -= 1.0f;
        top.y += 1.0f;
        CollisionHit hit;
        if (world->CastSegment(&top, &bottom, &hit, GROUP_OBJECT, (unsigned int)a_object->m_zones[0]) &&
            fabsf(hit.m_normal.y) > 0.707f) {
            pos.y = hit.m_point.y + m_settings.m_weightRadius;
        }
    }
    PlaceObject(a_object, matrix, pos);
}

// 0x801A5070
void IThink_WS_Manager::CallScript(const char* a_event, GameObject* a_object)
{
    IScript* script = a_object->m_script;
    if (script != 0) {
        if (gmCallScript::BeginObject(a_event, &script->m_table, script->GetUserObject(), true)) {
            gmCallScript::Thread()->m_user = (int)a_object;
            gmCallScript::End();
        }
    }
}

// 0x801A5298
void IThink_WS_Manager::CallScript(const char* a_event, GameObject* a_object, float a_value)
{
    IScript* script = a_object->m_script;
    if (script != 0) {
        if (gmCallScript::BeginObject(a_event, &script->m_table, script->GetUserObject(), true)) {
            gmCallScript::Thread()->m_user = (int)a_object;
            gmCallScript::AddParamFloat(a_value);
            gmCallScript::End();
        }
    }
}

// 0x801A5508
void IThink_WS_Manager::CallScript(const char* a_event, GameObject* a_object, GameObject* a_other)
{
    IScript* script = a_object->m_script;
    if (script != 0) {
        if (gmCallScript::BeginObject(a_event, &script->m_table, script->GetUserObject(), true)) {
            gmCallScript::Thread()->m_user = (int)a_object;
            if (a_other != 0) {
                if (a_other->m_script != 0) {
                    gmCallScript::AddParamUser(a_other->m_script->GetUserObject());
                } else {
                    gmCallScript::AddParamNull();
                }
            } else {
                gmCallScript::AddParamNull();
            }
            gmCallScript::End();
        }
    }
}

// 0x801A580C
// WS_Manager_RegisterWeight(weight, velocity, size), with size 1 to 3
int gmfWS_Manager_RegisterWeight(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(3);
    IThink_WS_Manager* manager = GetThisManager(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_USER_PARAM(GameObject*, GM_GAMEOBJECT, weight, 0);
    GM_CHECK_USER_PARAM(Vector3*, GM_VECTOR3, velocity, 1);
    GM_CHECK_INT_PARAM(size, 2);
    if (weight != 0) {
        WS_Weight* entry = new WS_Weight;
        entry->m_object = weight;
        entry->m_velocity = *velocity;
        entry->m_size = size - 1;
        if (entry->m_size < 0) {
            entry->m_size = 0;
        } else if (entry->m_size > 2) {
            entry->m_size = 2;
        }
        entry->m_home = PositionOf(weight);
        Vector3 jitter(RandRange(-1.0f, 1.0f), 0.0f, RandRange(-1.0f, 1.0f));
        entry->m_home += jitter;
        manager->m_weights.Add(entry);
    }
    return GM_OK;
}

// 0x801A5AD4
// WS_Manager_UnregisterWeight(weight); no script calls it
int gmfWS_Manager_UnregisterWeight(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    IThink_WS_Manager* manager = GetThisManager(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_USER_PARAM(GameObject*, GM_GAMEOBJECT, weight, 0);
    for (unsigned int i = 0; i < manager->m_weights.m_size; i++) {
        WS_Weight* entry = manager->m_weights.m_data[i];
        if (GetObject(entry->m_object) == weight) {
            manager->m_weights.RemoveAt(i);
            delete entry;
        }
    }
    return GM_OK;
}

gmFunctionEntry s_WS_ManagerLib[] = {
    {"WS_Manager_RegisterWeight", gmfWS_Manager_RegisterWeight},
    {"WS_Manager_UnregisterWeight", gmfWS_Manager_UnregisterWeight},
};

// 0x801A5C40
void BindWSManagerLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_WS_ManagerLib, ARRAY_SIZE(s_WS_ManagerLib));
}
