// Breakin' Out: the watch lights' think part. A light wanders about the area in front of the wall
// until it finds a player, then follows them while it charges up, and sends a police arm after them.
// It draws its spot on the ground and on the walls, its beam and its point light.
// The file name and the names are made up; the gmf functions are named after their script functions.

#include "game/system/SBLevel.h"
#include "game/minigames/jail/breakinout/IThink_BO_Watchlight.h"
#include "game/minigames/jail/breakinout/BO_WatchlightWall.h"
#include "game/minigames/jail/breakinout/IThink_BO_PoliceArm.h"
#include "game/effects/FxP2P.h"
#include "game/system/CallScriptFunction.h"
#include "game/util/MotionUtil.h"
#include "game/util/ObjectUtil.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/JJBot.h"
#include "game/minigames/jail/breakinout/BOPoliceArm.h"
#include "game/minigames/jail/breakinout/BOManager.h"
#include "game/minigames/jail/breakinout/BOPlayer.h"
#include "game/minigames/jail/breakinout/BOSpringpad.h"
#include "game/minigames/jail/breakinout/IThink_BO_Manager.h"
#include "game/minigames/jail/breakinout/IThink_BO_Player.h"
#include "game/minigames/jail/breakinout/IThink_BO_Springpad.h"
#include "engine/physics/CollisionObject.h"
#include "engine/objects/Light.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/objects/parts/IMovePhysics.h"
#include "engine/objects/parts/IRenderPart.h"
#include "engine/objects/parts/IFx.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/world/World.h"
#include "engine/world/Zone.h"
#include "engine/math/MatrixUtil.h"
#include "engine/memory/EngineHeap.h"
#include "engine/math/Origin.h"
#include "game/util/Geometry2D.h"
#include "game/minigames/downtown/ropeburn/RBWinch.h"
#include "game/minigames/bonus/tetheredandweathered/TWGroundPlayer.h"
#include "game/minigames/jail/breakinout/BO_WatchlightScriptCalls.h"
#include "game/minigames/jail/breakinout/BO_VectorUtil.h"
#include "game/system/GameObjectType.h"
#include "gmVector3Lib.h"
#include "gmCallScript.h"
#include "gmMachine.h"
#include "gmThread.h"
#include "engine/macros.h"
#include "engine/math/MatrixHelpers.h"

extern "C" {
RwMatrixTag* RwMatrixOptimize(RwMatrixTag* m, const void* tolerance);
}

float BO_ScoreByLight(const GameObjectHandle* a_handle, const RwMatrixTag* a_light);
bool BO_Brake(Vector3* a_velocity, float a_deceleration, float a_dt);
bool BO_CastBeamEdges(const Vector3* a_position, const Vector3* a_direction, const Plane* a_plane, Vector3* a_first,
                      Vector3* a_second, int a_isAcrossX, float a_angle);
bool BO_CanFollowPlayer(const GameObjectHandle* a_handle, IThink_BO_Watchlight* a_light);
bool BO_CanAcquirePlayer(const GameObjectHandle* a_handle, IThink_BO_Watchlight* a_light);
int gmfBOSetWanderingDirection(gmThread* a_thread);
int gmfBOLightSetScriptedState(gmThread* a_thread);
int gmfBOInitialise(gmThread* a_thread);

inline Vector3::Vector3() {}

// The limits of the Clamp, Min and Max calls below
static float s_maxSteerFactor = 1.0f;
#pragma explicit_zero_data on
static float s_minRadiusBlend = 0.0f;
static float s_maxRadiusBlend = 1.0f;
static float s_minColorCharge = 0.0f;
static float s_minColorBlend = 0.0f;
static float s_maxColorBlend = 1.0f;
static float s_minBoostBlend = 0.0f;
static float s_maxBoostBlend = 1.0f;
#pragma explicit_zero_data reset

// The largest half size of a wall spot on the floor, and the lowest a beam edge's point goes
static const float s_maxSpotHalfSize = 20.0f;
static const float s_lowestRayPoint = -10.0f;

static inline void SetFlatDifference(Vector3& a_out, const Vector3& a_from, const Vector3& a_to) {
    SetDifference(a_out, a_to, a_from);
    a_out.y = 0.0f;
}

static inline IMovePhysics* GetPhysicsMover(GameObject* a_object) {
    return static_cast<IMovePhysics*>(a_object->m_move);
}

static inline Vector3 GetPositionOf(const GameObject* a_object) {
    return Vector3(a_object->GetMatrix().pos);
}

static inline Vector3 GetScaleOf(const GameObject* a_object) {
    Vector3 scale;
    MatrixGetScale(&a_object->GetMatrix(), &scale);
    return scale;
}

static inline void PutOnPlane(Vector3& a_point, const Plane& a_plane) {
    AddScaled(a_point, a_plane.m_normal, -a_plane.DistanceTo(a_point));
}

// In front of the plane (1), behind it (2) or within a_epsilon of it (0)
static inline int GetPlaneSide(const Plane& a_plane, const Vector3& a_point,
                               float a_epsilon) {
    float distance = a_plane.DistanceTo(a_point);
    return distance > a_epsilon ? 1 : (distance < -a_epsilon ? 2 : 0);
}

// How far along the ray it meets the plane (false if they're parallel)
static inline bool GetRayTime(const Plane& a_plane, const Vector3& a_position,
                              const Vector3& a_direction, float* a_time) {
    float denominator = Dot(a_plane.m_normal, a_direction);
    if (fabsf(denominator) < 0.000001f) {
        return false;
    }
    *a_time = -((Dot(a_plane.m_normal, a_position) - a_plane.m_distance) / denominator);
    return true;
}

// The same, with the point
static inline bool HitPlane(const Plane& a_plane, const Vector3& a_position,
                            const Vector3& a_direction, float* a_time, Vector3* a_point) {
    if (GetRayTime(a_plane, a_position, a_direction, a_time)) {
        a_point->x = a_direction.x * *a_time + a_position.x;
        a_point->y = a_direction.y * *a_time + a_position.y;
        a_point->z = a_direction.z * *a_time + a_position.z;
        return true;
    }
    return false;
}

static inline void SetFrameMatrix(GameObject* a_object, RwMatrixTag* a_matrix) {
    RwMatrixOptimize(a_matrix, 0);
    a_matrix->flags &= ~MATRIX_IDENTITY;
    RwFrameTransform(a_object->m_frame, a_matrix, 0);
}

// Whether (a_x, a_z) is in the light's ellipse on the ground, grown by a_margin. Never emitted out of
// line; the name is made up.
static bool IsOverLight(const GameObjectHandle& a_spot, float a_x, float a_z, float a_margin) {
    const RwMatrixTag& frame = a_spot.Get()->GetMatrix();
    float spotZ, spotX;
    spotX = frame.pos.x;
    spotZ = frame.pos.z;
    Vector3 scale;
    MatrixGetScale(&frame, &scale);
    float offsetX = (a_x - spotX) / (scale.x + a_margin);
    float offsetZ = (a_z - spotZ) / (scale.z + a_margin);
    return offsetX * offsetX + offsetZ * offsetZ <= 1.0f;
}

static inline bool IsInLight(const GameObjectHandle& a_spot, const GameObject* a_object) {
    const CollisionObject* body = a_object->m_collide->m_object;
    float z, x, radius;
    x = body->m_center.x;
    z = body->m_center.z;
    radius = body->m_extent.x;
    return IsOverLight(a_spot, x, z, radius);
}

// Whether the light is on a player it can see
static inline bool IsLit(IThink_BO_Watchlight* a_light, BOPlayer* a_player) {
    bool isLit = a_player->GetThink()->CanBeLitBy(a_light);
    if (isLit) {
        isLit = IsInLight(a_light->m_groundSpot, a_player);
    }
    return isLit;
}

static inline float GetSphereRadius(const CollisionObject* a_body) {
    return a_body->m_extent.x;
}

// The same as IsInLight, but the radius comes through an inline function
static inline bool IsWithinLight(const GameObjectHandle& a_spot, const GameObject* a_object) {
    const CollisionObject* body = a_object->m_collide->m_object;
    float z, x;
    x = body->m_center.x;
    z = body->m_center.z;
    float radius = GetSphereRadius(body);
    return IsOverLight(a_spot, x, z, radius);
}

// IsLit, with IsWithinLight
static inline bool IsStillLit(IThink_BO_Watchlight* a_light, BOPlayer* a_player) {
    bool isLit = a_player->GetThink()->CanBeLitBy(a_light);
    if (isLit) {
        isLit = IsWithinLight(a_light->m_groundSpot, a_player);
    }
    return isLit;
}

// Whether the light can see the player at all
static inline bool CanBeSeen(BOPlayer* a_player, IThink_BO_Watchlight* a_light) {
    if (a_player != 0 && a_player->GetThink() != 0) {
        return a_player->GetThink()->CanBeLitBy(a_light);
    }
    return false;
}

// -1 if the player isn't in the list
static inline unsigned int FindLostPlayer(const Array<BO_LostPlayer>& a_list,
                                          const GameObjectHandle& a_player) {
    if (a_list.m_size == 0) {
        return -1;
    }
    unsigned int index = a_list.m_size - 1;
    do {
        if (a_list.m_data[index].m_player == a_player) {
            return index;
        }
    } while (index-- != 0);
    return -1;
}

static inline bool RemoveLostPlayer(Array<BO_LostPlayer>& a_list,
                                    const GameObjectHandle& a_player) {
    unsigned int index = FindLostPlayer(a_list, a_player);
    if (index != -1) {
        a_list.EraseOrdered(index);
        return true;
    }
    return false;
}

// The manager, looked up by name the first time (NULL if there's none)
static inline BOManager* FindManager(IThink_BO_Watchlight* a_light) {
    if (a_light->m_manager.m_value == 0) {
        GameObject* object = g_world->FindObject(a_light->m_params.m_managerName);
        if (object != 0) {
            a_light->m_manager = object->m_handle;
        } else {
            return 0;
        }
    }
    return Deref<BOManager>(a_light->m_manager);
}

// The think part if the script's object is a watch light (which without FIX_BUGS gives the inmates' type)
static inline IThink_BO_Watchlight* GetWatchlightThink(gmThread* a_thread) {
    GameObject* object = static_cast<GameObject*>(a_thread->ThisUser_NoChecks());
#if FIX_BUGS
    if (object != 0 && object->GetType() == GOT_BO_WATCHLIGHT)
#else
    if (object != 0 && object->GetType() == GOT_BO_JAILFISH)
#endif
    {
        return static_cast<IThink_BO_Watchlight*>(object->m_think);
    }
    return 0;
}

// The squared distance along the ground, measured in the matrix's scale
static inline float ScaledDistanceSq(const Vector3& a_position, const Vector3& a_center,
                                     const RwMatrixTag* a_matrix) {
    Vector3 scale;
    MatrixGetScale(a_matrix, &scale);
    float x = (a_position.x - a_center.x) / scale.x;
    float z = (a_position.z - a_center.z) / scale.z;
    return x * x + z * z;
}

// 0x8022FDDC
// ScaledDistanceSq of the object from the light's spot, for FindBest
float BO_ScoreByLight(const GameObjectHandle* a_handle, const RwMatrixTag* a_light) {
    GameObject* object = GetObject(*a_handle);
    if (object == 0) {
        return 3.4028235e38f;
    }
    Vector3 position = GetFramePosition(object);
    return ScaledDistanceSq(position, a_light->pos, a_light);
}

// 0x8022FECC
IThink_BO_Watchlight::IThink_BO_Watchlight() : IThink(0, UPDATE_IN_SHOWN_ZONE, 0) {
    m_isInitialised = false;
    m_armTimer = 0.0f;
    m_wanderDirection = Vector3(0.0f, 0.0f, 0.0f);
    m_velocity = Vector3(0.0f, 0.0f, 0.0f);
    m_isTurning = false;
    m_targetRadius = 1.0f;
    m_radius = 1.0f;
    m_lampRadius = 0.0f;
    m_colorCharge = -1.0f;
    m_wanderDelay = 0.0f;
    m_charge = 0.0f;
    m_boundsTimer = 0.0f;
    m_outTime = 0.0f;
    m_isScripted = false;
    m_beamDirection = Vector3(0.0f, -1.0f, 0.0f);
    m_beamAngle = 0.1f;
    m_spotScale = Vector3(1.0f, 1.0f, 1.0f);
    m_target.m_value = 0;
    m_beam.m_value = 0;
    m_beamSource.m_value = 0;
    m_lamp.m_value = 0;
}

// 0x80230000
IThink_BO_Watchlight::~IThink_BO_Watchlight() {
}

// 0x8023009C
IThink_BO_Watchlight* CreateIThink_BO_Watchlight(GameObject* a_owner, IThink_BO_WatchlightData* a_data) {
    IThink_BO_Watchlight* light = (IThink_BO_Watchlight*)MemAlloc(sizeof(IThink_BO_Watchlight), 0);
    new (light) IThink_BO_Watchlight;
    light->SetOwner(a_owner);
    light->SetParams(a_data);
    BindBOWatchlightLib(g_scriptMachine);
    return light;
}

// 0x80230120
void IThink_BO_Watchlight::SetParams(IThink_BO_WatchlightData* a_data) {
    m_params = a_data->m_params;
}

// 0x802301E4
float BO_GetExtentX(CollisionObject* a_body) {
    return a_body->m_extent.x;
}

// The distance, leaving out z. Never emitted out of line; the name is made up.
static float DistanceXY(const Vector3& a_first, const Vector3& a_second) {
    float offsetX = a_first.x - a_second.x;
    float offsetY = a_first.y - a_second.y;
    return sqrtf(Vector3(offsetX, offsetY, 0.0f).LengthSquared());
}

// IsInLight with a smaller circle: a player has to be well inside for the light to find them. Never
// emitted out of line; the name is made up.
static bool TouchesLight(const GameObjectHandle& a_spot, const GameObject* a_object) {
    const CollisionObject* body = a_object->m_collide->m_object;
    float z, x, radius;
    x = body->m_center.x;
    z = body->m_center.z;
    radius = body->m_extent.x;
    radius *= 0.3f;
    return IsOverLight(a_spot, x, z, radius);
}

// 0x802301EC
float IThink_BO_Watchlight::GetRadius() {
    GameObject* spot = GetObject(m_groundSpot);
    Vector3 scale;
    MatrixGetScale(&spot->m_frame->modelling, &scale);
    return 0.5f * (scale.x + scale.z);
}

// 0x80230260
// Speeds up towards the goal (less within a third of a unit of it) and brakes
void BO_SteerTowards(Vector3* a_velocity, const Vector3* a_position, const Vector3* a_goal,
                     float a_acceleration, float a_deceleration, float a_maxSpeed, float a_dt) {
    Vector3 way;
    SetFlatDifference(way, *a_position, *a_goal);
    if (!IsZero(way)) {
        float factor = Lesser(3.0f * Length(way), s_maxSteerFactor);
        SetUnitLength(way);
        *a_velocity += way * a_acceleration * a_dt * factor;
        if (Length(*a_velocity) > a_maxSpeed) {
            SetUnitLength(*a_velocity);
            *a_velocity *= a_maxSpeed;
        }
    }
    BO_Brake(a_velocity, a_deceleration, a_dt);
}

// 0x802307A4
// Slows down; true once it has stopped
bool BO_Brake(Vector3* a_velocity, float a_deceleration, float a_dt) {
    Vector3 change(-a_velocity->x, 0.0f, -a_velocity->z);
    if (IsZero(change)) {
        return true;
    }
    SetUnitLength(change);
    change *= a_deceleration * a_dt;
    float length = Length(change);
    if (length >= Length(*a_velocity)) {
        *a_velocity = Vector3(0.0f, 0.0f, 0.0f);
        return true;
    }
    *a_velocity += change;
    return false;
}

// 0x80230B44
// Picks up the nearest player well inside the light, forgets the lost ones after half a second and
// calls the police arm
void IThink_BO_Watchlight::UpdateTarget(float a_dt) {
    if (g_world == 0) {
        return;
    }
    const Array<GameObjectHandle>& players =
        static_cast<SBLevel*>(g_world)->m_playerObjects;
    const RwMatrixTag* spot = &m_groundSpot.Get()->GetMatrix();
    GameObjectHandle best = FindBest(players, spot, BO_ScoreByLight, IsSmaller, BO_CanAcquirePlayer, this, 0);
    GameObject* found = LookUpHandle(best);
    if (found != 0) {
        if (TouchesLight(m_groundSpot, found)) {
            if (m_target.m_value != 0) {
                m_lostPlayers.Add(BO_LostPlayer(m_target, 0.0f));
            }
            SetTarget(found);
        }
    }

    for (unsigned int i = 0; i < m_lostPlayers.m_size;) {
        BO_LostPlayer& lost = m_lostPlayers[i];
        bool isInside = false;
        BOPlayer* player = Deref<BOPlayer>(lost.m_player);
        if (player != 0) {
            if (IsStillLit(this, player)) {
                isInside = true;
            }
        }
        bool isKept = true;
        if (isInside) {
            lost.m_timeOut = 0.0f;
        } else {
            lost.m_timeOut += a_dt;
            if (lost.m_timeOut > 0.5f) {
                isKept = false;
            }
        }
        if (isKept) {
            i++;
        } else {
            m_lostPlayers.RemoveAt(i);
        }
    }

    m_armTimer += a_dt;
    if (m_target.m_value != 0 && m_armTimer > 0.2f) {
        m_armTimer = 0.0f;
        BOPlayer* player = Deref<BOPlayer>(m_target);
        if (player->GetThink()->CanBeTargeted()) {
            SendPoliceArm(player);
        }
    }
}

// 0x80230FDC
// Follows the target and charges; switches to a lost player, or gives up after half a second
void IThink_BO_Watchlight::UpdateFollow(float a_dt) {
    if (m_target.m_value == 0) {
        return;
    }
    BOPlayer* player = Deref<BOPlayer>(m_target);
    if (!IsLit(this, player)) {
        if (m_lostPlayers.m_size != 0) {
            GameObject* spot = m_groundSpot.Get();
            GameObjectHandle found = FindBest(m_lostPlayers, &spot->GetMatrix(), BO_ScoreByLight,
                                              IsSmaller, BO_CanFollowPlayer, this, 0);
            GameObjectHandle next = found;
            if (found.m_value != 0) {
                if (RemoveLostPlayer(m_lostPlayers, next)) {
                    SetTarget(next.Get());
                    return;
                }
            }
        }
        m_outTime += a_dt;
        if (m_outTime > 0.5f) {
            SetTarget(0);
        }
    } else {
        m_outTime = 0.0f;
        m_charge += a_dt * Lerp(0.8f, 1.2f, player->GetThink()->GetSkill());
        float acceleration = m_params.m_acceleration;
        float steering = acceleration + GetFollowBoost();
        Vector3 goal = player->m_frame->modelling.pos;
        Vector3 position = GetPosition();
        BO_SteerTowards(&m_velocity, &position, &goal, steering, acceleration, m_params.m_followSpeed, a_dt);
    }

    BOPoliceArm* arm = Deref<BOPoliceArm>(m_policeArm);
    if (arm != 0) {
        bool isLost = m_target.m_value == 0 || m_outTime > 0.0f;
        arm->GetThink()->m_dontCatch = isLost;
    }
}

// 0x80231424
// With no target: brakes if it's turning, waits, then speeds up its wandering way
void IThink_BO_Watchlight::UpdateWander(float a_dt) {
    if (m_target.m_value != 0) {
        return;
    }
    if (m_isTurning) {
        if (Brake(m_params.m_acceleration, a_dt)) {
            m_wanderDelay = 0.3f;
            m_isTurning = false;
        }
    } else if (m_wanderDelay <= 0.0f) {
        m_velocity += m_wanderDirection * m_params.m_acceleration * a_dt;
        if (Length(m_velocity) > m_params.m_wanderSpeed) {
            SetUnitLength(m_velocity);
            m_velocity *= m_params.m_wanderSpeed;
        }
    }
}

// At most 40. Never emitted out of line; the name is made up.
static float LimitWidth(float a_width) {
    float maxWidth = 40.0f;
    if (a_width < maxWidth) {
        maxWidth = a_width;
    }
    return maxWidth;
}

// 0x80231760
// The beam's end is as wide as the spot
void IThink_BO_Watchlight::UpdateBeamWidth(float a_dt) {
    GameObject* beam = Deref<GameObject>(m_beam);
    float diameter = 2.0f * m_radius;
    IFx* effect = static_cast<IFx*>(beam->m_render);
    Vector3 source = GetPositionOf(beam);
    Vector3 position = GetPosition();
    float length = DistanceXY(source, position);
    effect->P2PSetWidthEnd(LimitWidth(1.1f * (diameter * length / source.y)), 0.001f);
}

// 0x80231958
// Moves by its velocity, not through the walls
void IThink_BO_Watchlight::Move(float a_dt) {
    IMovePhysics* mover = GetPhysicsMover(GetGameObject());
    if (!IsZero(m_velocity)) {
        Vector3 position = GetPosition();
        Vector3 scale = GetScaleOf(m_groundSpot.Get());
        float margin = 0.2f * (scale.x + scale.z);
        for (unsigned int i = 0; i < m_walls.m_size; i++) {
            const BO_WatchlightWall& wall = m_walls.m_data[i];
            if (GetPlaneSide(wall.m_plane, position, margin) != 1) {
                float approach = Dot(wall.m_plane.m_normal, m_velocity);
                if (approach < 0.0f) {
                    m_velocity -= wall.m_plane.m_normal * (approach - 0.000001f);
                    if (m_target.m_value == 0) {
                        TurnToMiddle();
                    }
                }
            }
        }
        mover->SetVelocity(0.0f, &m_velocity);
        mover->SetFlags(MOVE_STATE_TO_TARGET);  // a physics mover doesn't read it
    } else {
        mover->SetVelocity(0.0f, &g_origin);
    }
}

static inline void ShowColor(IThink_BO_Watchlight* a_light, const Vector3& a_color) {
    RwRGBA color = VectorToColor(&a_color, 0xff);
    a_light->SetColor(true, &color);
}

// Between two colours (held as vectors)
static inline Vector3 Blend(Vector3 a_from, Vector3 a_to, float a_amount) {
    return a_from + (a_to - a_from) * a_amount;
}

// 0x80231BD8
// Fades from the idle to the charged colour while it has charge; the caught colour once a player has
// been in it too long
void IThink_BO_Watchlight::UpdateColor(float a_dt) {
    float charge;
    if (m_charge > 0.0f) {
        charge = Lesser(m_params.m_catchTime, m_colorCharge + a_dt);
    } else {
        charge = Greater(s_minColorCharge, m_colorCharge - a_dt);
    }
    if (m_target.m_value != 0) {
        BOPlayer* player = Deref<BOPlayer>(m_target);
        if (player->GetThink()->GetTimeInLight() > m_params.m_catchTime) {
            charge = 0.01f + m_params.m_catchTime;
        }
    }
    if (charge == m_colorCharge) {
        return;
    }
    m_colorCharge = charge;
    if (m_colorCharge > m_params.m_catchTime) {
        ShowColor(this, m_params.m_caughtColor);
    } else {
        float amount = Clamp(m_colorCharge / m_params.m_catchTime, s_minColorBlend, s_maxColorBlend);
        Vector3 color = Blend(m_params.m_idleColor, m_params.m_chargedColor, amount);
        ShowColor(this, color);
    }
}

// Puts the spot on the ground under the beam, and sizes the lamp and the wall spots to it. Never
// emitted out of line; the name is made up.
static void CastBeam(IThink_BO_Watchlight* a_light) {
    Vector3 source = *a_light->GetBeamSource();
    Vector3 scale;
    GameObject* spot = LookUpHandle(a_light->m_groundSpot);
    Plane floor;
    floor.m_normal = Vector3(0.0f, 1.0f, 0.0f);
    floor.m_distance = 0.05f;
    a_light->FitSpotToPlane(spot, &floor, &source);
    MatrixGetScale(&spot->m_frame->modelling, &scale);
    Light* lamp = Deref<Light>(a_light->m_lamp);
    if (lamp != 0) {
        float x = scale.x / a_light->m_spotScale.x;
        float z = scale.z / a_light->m_spotScale.z;
        float size = Lesser(x, z);
        lamp->SetRadius(size * (a_light->m_lampRadius * a_light->m_radius));
    }
    a_light->PlaceWallSpots(&source, &scale);
}

// 0x80231DB0
void IThink_BO_Watchlight::SetColor(bool a_isTinted, const RwRGBA* a_color) {
    GameObject* beamObject = Deref<GameObject>(m_beam);
    FxP2P* beam =
        static_cast<FxP2P*>(static_cast<IFx*>(beamObject->m_render)->m_effect);
    beam->SetColors(a_color, a_color, &beam->m_colorJitter);
    GameObject* spot = GetObject(m_groundSpot);
    RwRGBA tint = *a_color;
    spot->m_render->SetTint(a_isTinted, reinterpret_cast<unsigned char*>(&tint));
    for (unsigned int i = 0; i < ARRAY_SIZE(m_wallSpots); i++) {
        GetObject(m_wallSpots[i])->m_render->SetTint(a_isTinted, reinterpret_cast<unsigned char*>(&tint));
    }
}

// 0x80231F18
// Draws the light on the two nearest walls its spot reaches
void IThink_BO_Watchlight::PlaceWallSpots(const Vector3* a_source, const Vector3* a_spotScale) {
    BO_WatchlightWall* wall;
    float reach = 0.1f + Greater(a_spotScale->x, a_spotScale->z);
    BO_WatchlightWall* nearest[2] = {0, 0};
    GameObject* spot = GetObject(m_groundSpot);
    Vector3 spotPosition = spot->m_frame->modelling.pos;
    Vector3 way = spotPosition - *a_source;
    float reachSq = reach * reach;
    for (unsigned int i = 0; i < m_walls.m_size; i++) {
        wall = &m_walls[i];
        wall->m_lightDistanceSq = GetWallDistanceSq(wall, &spotPosition);
        if (wall->m_lightDistanceSq > reachSq || Dot(wall->m_plane.m_normal, way) > 0.0f) {
            continue;
        }
        BO_WatchlightWall* candidate = wall;
        for (int j = 0; j < 2; j++) {
            if (nearest[j] == 0 || candidate->m_lightDistanceSq < nearest[j]->m_lightDistanceSq) {
                BO_WatchlightWall* previous = nearest[j];
                nearest[j] = candidate;
                candidate = previous;
                if (candidate == 0) {
                    break;
                }
            }
        }
    }

    for (unsigned int i = 0; i < ARRAY_SIZE(m_wallSpots); i++) {
        GameObject* wallSpot = GetObject(m_wallSpots[i]);
        wall = nearest[i];
        if (wall == 0) {
            wallSpot->m_render->Enable(false);
        } else {
            Matrix frame = wallSpot->m_frame->modelling;
            const Vector3& down = g_origin + Vector3(0.0f, -1.0f, 0.0f);
            TransformLookAt(reinterpret_cast<Transform*>(&frame), &g_origin, &down,
                            &wall->m_plane.m_normal);
            SetFrameMatrix(wallSpot, &frame);
            if (!FitSpotToPlane(wallSpot, &wall->m_plane, a_source)) {
                wallSpot->m_render->Enable(false);
            } else {
                wallSpot->m_render->Enable(true);
            }
        }
    }
}

// 0x802322A4
// Stretches the object over where the beam meets the plane (false if it doesn't)
bool IThink_BO_Watchlight::FitSpotToPlane(GameObject* a_spot, const Plane* a_plane,
                                          const Vector3* a_source) {
    GameObject* groundSpot = m_groundSpot.Get();
    Vector3 groundPosition = groundSpot->m_frame->modelling.pos;
    Vector3 scale;
    MatrixGetScale(&groundSpot->m_frame->modelling, &scale);
    // The plane is read as non-const in the tests of its normal
    Plane& wall = const_cast<Plane&>(*a_plane);
    bool isFloor = false;
    float angle = m_radius * m_beamAngle;
    Vector3 source = *a_source;
    Vector3 direction = m_beamDirection;
    Vector3 size(1.0f, 1.0f, 1.0f);
    Matrix frame = a_spot->m_frame->modelling;
    Vector3 center(frame.pos);
    if (fabsf(wall.m_normal.x) > 0.5f) {
        PutOnPlane(center, *a_plane);
        size.x = scale.z;
        direction.z = 0.0f;
        source.z = groundPosition.z;
        center.z = groundPosition.z;
    } else if (fabsf(wall.m_normal.z) > 0.5f) {
        PutOnPlane(center, *a_plane);
        size.x = scale.x;
        direction.x = 0.0f;
        source.x = groundPosition.x;
        center.x = groundPosition.x;
    } else {
        isFloor = true;
        PutOnPlane(center, *a_plane);
    }

    Vector3 firstEdge;
    Vector3 secondEdge;
    if (!BO_CastBeamEdges(&source, &direction, a_plane, &firstEdge, &secondEdge, 1, angle)) {
        return false;
    }
    if (isFloor) {
        size.x = Lesser(s_maxSpotHalfSize, 0.5f * fabsf(firstEdge.x - secondEdge.x));
        center.x = 0.5f * (firstEdge.x + secondEdge.x);
    } else if (fabsf(a_plane->m_normal.x) > 0.5f) {
        float height = Greater(firstEdge.y, secondEdge.y);
        float depth = 0.5f * (2.0f * scale.x) - Dot(a_plane->m_normal, groundPosition - center);
        if (depth < 0.0f || height < 0.0f) {
            return false;
        }
        size.z = scale.x * height / depth;
        center.y = height - size.z;
    }

    if (!BO_CastBeamEdges(&source, &direction, a_plane, &firstEdge, &secondEdge, 0, angle)) {
        return false;
    }
    if (isFloor) {
        size.z = Lesser(s_maxSpotHalfSize, 0.5f * fabsf(firstEdge.z - secondEdge.z));
        center.z = 0.5f * (firstEdge.z + secondEdge.z);
    } else if (fabsf(a_plane->m_normal.x) < 0.5f) {
        float height = Greater(firstEdge.y, secondEdge.y);
        float depth = 0.5f * (2.0f * scale.z) - Dot(a_plane->m_normal, groundPosition - center);
        if (depth < 0.0f || height < 0.0f) {
            return false;
        }
        size.z = scale.z * height / depth;
        center.y = height - size.z;
    }

    frame.pos.x = center.x;
    frame.pos.y = center.y;
    frame.pos.z = center.z;
    TransformRemoveScale(reinterpret_cast<Transform*>(&frame), 0);
    ScaleAxes(frame, size.x, size.y, size.z);
    SetFrameMatrix(a_spot, &frame);
    return true;
}

// 0x80232858
// Where the two edges of the beam, a_angle either side of its direction (in x or in z), meet the
// plane. An edge that misses is put below the other one; false if both miss.
bool BO_CastBeamEdges(const Vector3* a_position, const Vector3* a_direction, const Plane* a_plane, Vector3* a_first,
                      Vector3* a_second, int a_isAcrossX, float a_angle) {
    Vector3 firstRay;
    Vector3 secondRay;
    switch (a_isAcrossX) {
    case 1: {
        Vector3 first;
        RotateVectorAboutZ(&first, a_direction, a_angle);
        firstRay = first;
        Vector3 second;
        RotateVectorAboutZ(&second, a_direction, -a_angle);
        secondRay = second;
        break;
    }
    case 0: {
        Vector3 first;
        RotateVectorAboutX(&first, a_direction, a_angle);
        firstRay = first;
        Vector3 second;
        RotateVectorAboutX(&second, a_direction, -a_angle);
        secondRay = second;
        break;
    }
    }

    float time;
    if (!HitPlane(*a_plane, *a_position, firstRay, &time, a_first) || time < 0.0f) {
        *a_first = Vector3(0.0f, -3.4028235e38f, 0.0f);
    }
    if (!HitPlane(*a_plane, *a_position, secondRay, &time, a_second) || time < 0.0f) {
        *a_second = Vector3(0.0f, -3.4028235e38f, 0.0f);
    }

    if (a_first->y == -3.4028235e38f && a_second->y == -3.4028235e38f) {
        return false;
    }
    if (a_first->y == -3.4028235e38f) {
        *a_first = *a_second;
        a_first->y = -10.0f;
    } else if (a_second->y == -3.4028235e38f) {
        *a_second = *a_first;
        a_second->y = -10.0f;
    }
    a_first->y = Greater(s_lowestRayPoint, a_first->y);
    a_second->y = Greater(s_lowestRayPoint, a_second->y);
    return true;
}

// 0x80232B9C
// 0 behind the wall
float IThink_BO_Watchlight::GetWallDistanceSq(const BO_WatchlightWall* a_wall, const Vector3* a_point) {
    if (GetPlaneSide(a_wall->m_plane, *a_point, 0.000001f) == 2) {
        return 0.0f;
    }
    return PointSegmentDistanceSq2D(a_wall->m_start.x, a_wall->m_start.z, a_wall->m_end.x, a_wall->m_end.z,
                                    a_point->x, a_point->z);
}

// 0x80232C34
bool IThink_BO_Watchlight::Brake(float a_deceleration, float a_dt) {
    return BO_Brake(&m_velocity, a_deceleration, a_dt);
}

// 0x80232C58
// The extra acceleration, growing with the charge
float IThink_BO_Watchlight::GetFollowBoost() {
    float amount = Clamp(m_charge / m_params.m_followBoostTime, s_minBoostBlend, s_maxBoostBlend);
    return amount * (m_params.m_followBoostMax - m_params.m_followBoostMin) + m_params.m_followBoostMin;
}

// 0x80232C9C
// NULL to lose the target
void IThink_BO_Watchlight::SetTarget(GameObject* a_player) {
    if (a_player != 0 && m_target == a_player) {
        return;
    }
    if (m_target.m_value != 0) {
        Deref<BOPlayer>(m_target)->GetThink()->SetInLight(this, false);
    }
    if (a_player != 0) {
        m_outTime = 0.0f;
        m_target = a_player->m_handle;
        static_cast<BOPlayer*>(a_player)->GetThink()->SetInLight(this, true);
        SendPoliceArm(a_player);
        BO_CallScriptWithPlayer(GetGameObject(), "OnTargetAcquired", a_player);
    } else {
        m_charge = 0.0f;
        BOPoliceArm* arm = Deref<BOPoliceArm>(m_policeArm);
        if (arm != 0) {
            arm->GetThink()->LoseTarget();
        }
        m_target.m_value = 0;
        CallScriptFunction(GetGameObject(), "OnTargetLost");
    }
}

static inline void CreatePoliceArmFor(IThink_BO_Watchlight* a_light, const GameObjectHandle& a_player) {
    GameObjectHandle player = a_player;
    a_light->CreatePoliceArm(player);
}

// 0x80232E10
void IThink_BO_Watchlight::SendPoliceArm(GameObject* a_player) {
    BOPoliceArm* arm = Deref<BOPoliceArm>(m_policeArm);
    if (arm != 0) {
        arm->GetThink()->SetTarget(m_target);
    } else if (static_cast<BOPlayer*>(a_player)->GetThink()->CanBeTargeted()) {
        CreatePoliceArmFor(this, m_target);
    }
}

// 0x80232EC0
// Makes this light's police arm and sends it after the player
bool IThink_BO_Watchlight::CreatePoliceArm(const GameObjectHandle& a_player) {
    if (m_params.m_armName == 0) {
        return false;
    }
    GameObject* arm = GetGameObject()->m_world->CreateObject(m_params.m_armName, 0,
                                                             GetGameObject()->m_zones[0]->m_data->m_name, true);
    if (arm == 0) {
        return false;
    }
    IThink_BO_PoliceArm* think = static_cast<IThink_BO_PoliceArm*>(arm->m_think);
    for (unsigned int i = 0; i < m_walls.m_size; i++) {
        think->m_walls.Add(m_walls.m_data[i].m_plane);
    }
    think->SetTarget(a_player);
    m_policeArm = arm->m_handle;
    return true;
}

// 0x80232FDC
BOManager* IThink_BO_Watchlight::GetManager() {
    return FindManager(this);
}

// 0x80233080
void IThink_BO_Watchlight::Release() {
    BOManager* manager = FindManager(this);
    if (manager != 0) {
        manager->RegisterWatchlight(GameObjectHandle(GetGameObject()), false);
    }
    this->~IThink_BO_Watchlight();
    MemFree(this);
}

// Each springpad is told about the light every frame (they ignore it)
static inline void TellSpringpads(IThink_BO_Watchlight* a_light) {
    BOManager* manager = FindManager(a_light);
    if (manager != 0) {
        for (unsigned int i = 0; i < manager->m_springpads.m_size; i++) {
            BOSpringpad* springpad = Deref<BOSpringpad>(manager->m_springpads.m_data[i]);
            if (springpad != 0) {
                springpad->GetThink()->OnLit(a_light);
            }
        }
    }
}

// 0x80233170
void IThink_BO_Watchlight::Update(float a_dt) {
    if (!m_isInitialised) {
        return;
    }
    if (m_isScripted) {
        static_cast<IMovePhysics*>(GetGameObject()->m_move)->SetVelocity(0.0f, &g_origin);
        return;
    }
    if (m_wanderDelay > 0.0f) {
        m_wanderDelay -= a_dt;
    }
    const Vector3* source = GetBeamSource();
    m_beamDirection = GetPosition() - *source;
    CheckBounds(a_dt);
    UpdateTarget(a_dt);

    TellSpringpads(this);

    UpdateFollow(a_dt);
    UpdateWander(a_dt);
    float amount = Clamp(m_charge / m_params.m_followBoostTime, s_minRadiusBlend, s_maxRadiusBlend);
    m_targetRadius = amount * (m_params.m_chargedRadius - m_params.m_radius) + m_params.m_radius;
    MoveTowards(&m_radius, m_targetRadius, m_params.m_radiusSpeed * a_dt);
    UpdateColor(a_dt);

    CastBeam(this);
    UpdateBeamWidth(a_dt);
    Move(a_dt);
}

// 0x80233530
bool IThink_BO_Watchlight::Activate() {
    return true;
}

// 0x80233538
// Finds its beam, source and lamp and makes its three spots (BOInitialise)
void IThink_BO_Watchlight::Initialise(const String& a_beamName) {
    m_isInitialised = true;
    World* const world = g_world;
    GameObject* object = world->FindObject(a_beamName.CStr());
    if (object != 0) {
        m_beam = object->m_handle;
        static_cast<IFx*>(object->m_render)->P2PSetParams(
            m_params.m_beamSourceName, GetGameObject()->m_name.CStr(),
            reinterpret_cast<const RwV3d*>(&g_origin),
            reinterpret_cast<const RwV3d*>(&g_origin));
    }
    object = world->FindObject(m_params.m_beamSourceName);
    if (object != 0) {
        m_beamSource = object->m_handle;
    }
    IHierarchy* child = GetGameObject()->GetOrCreateHierarchy()->GetFirstChild();
    for (; child != 0; child = child->GetNextSibling()) {
        if (child->GetOwner() != 0 && child->GetOwner()->GetType() == GOT_LIGHT) {
            Light* lamp = static_cast<Light*>(child->GetOwner());
            m_lampRadius = lamp->m_radius;
            m_lamp = lamp->m_handle;
            break;
        }
    }
    for (unsigned int i = 0; i < ARRAY_SIZE(m_wallSpots); i++) {
        GameObject* wallSpot = CreateObjectInRoom(GetGameObject(), m_params.m_spotName, false);
        m_wallSpots[i] = wallSpot->m_handle;
        wallSpot->m_render->Enable(false);
    }
    GameObject* groundSpot = CreateObjectInRoom(GetGameObject(), m_params.m_spotName, false);
    m_groundSpot = groundSpot->m_handle;
    const Vector3* source = GetBeamSource();
    m_beamAngle = atan(m_radius / source->y);
    m_spotScale = Vector3(1.0f, 1.0f, 1.0f);
    m_radius = m_params.m_radius;
    Matrix frame = GetGameObject()->GetMatrix();
    Vector3 position = frame.pos;
    position.y = 0.05f;
    frame.pos.x = position.x;
    frame.pos.y = position.y;
    frame.pos.z = position.z;
    frame.flags &= ~MATRIX_IDENTITY;
    RwFrameTransform(GetGameObject()->m_frame, &frame, 0);
    BOManager* manager = FindManager(this);
    if (manager != 0) {
        manager->RegisterWatchlight(GameObjectHandle(GetGameObject()), true);
    }
}

// 0x80233850
// Walls on the left, back and right of the manager's area
void IThink_BO_Watchlight::CreateWalls() {
    if (m_walls.m_size != 0) {
        return;
    }
    BOManager* manager = FindManager(this);
    m_walls.Add(BO_WatchlightWall(
        Vector3(manager->GetThink()->m_minX, 0.0f, manager->GetThink()->m_maxZ),
        Vector3(manager->GetThink()->m_minX, 0.0f, manager->GetThink()->m_minZ)));
    m_walls.Add(BO_WatchlightWall(
        Vector3(manager->GetThink()->m_minX, 0.0f, manager->GetThink()->m_minZ),
        Vector3(manager->GetThink()->m_maxX, 0.0f, manager->GetThink()->m_minZ)));
    m_walls.Add(BO_WatchlightWall(
        Vector3(manager->GetThink()->m_maxX, 0.0f, manager->GetThink()->m_minZ),
        Vector3(manager->GetThink()->m_maxX, 0.0f, manager->GetThink()->m_maxZ)));
}

// 0x80233BE8
// Every 0.3 s: turns back if it has left the light bounds object's box
void IThink_BO_Watchlight::CheckBounds(float a_dt) {
    m_boundsTimer += a_dt;
    if (m_boundsTimer < 0.3f) {
        return;
    }
    m_boundsTimer = 0.0f;
    GameObject* bounds = GetObject(FindManager(this)->GetThink()->GetLightBounds());
    CollisionObject* body = bounds->m_collide->m_object;
    Vector3 position;
    SetVector(position, GetPosition());
    if (position.x > body->m_center.x + body->m_extent.x || position.x < body->m_center.x - body->m_extent.x ||
        position.z > body->m_center.z + body->m_extent.z || position.z < body->m_center.z - body->m_extent.z) {
        TurnToMiddle();
    }
}

// 0x80233D60
// If it isn't already heading within about 33 degrees of the middle, turns towards it, give or take
// 30 degrees
void IThink_BO_Watchlight::TurnToMiddle() {
    GameObject* bounds = GetObject(FindManager(this)->GetThink()->GetLightBounds());
    CollisionObject* body = bounds->m_collide->m_object;
    Vector3 position = GetPosition();
    Vector3 toMiddle = body->m_center - position;
    toMiddle.y = 0.0f;
    float angle = RandRange(-0.5235988f, 0.5235988f);
    if (fabsf(GetTurnAngle2D(m_wanderDirection.x, m_wanderDirection.z, toMiddle.x, toMiddle.z)) > 0.5735988f) {
        Vector3 direction;
        RotateY(&direction, toMiddle, angle);
        SetUnitLength(direction);
        m_wanderDirection = direction;
        SetUnitLength(m_wanderDirection);
        m_isTurning = true;
    }
}

// 0x80234188
const Vector3* IThink_BO_Watchlight::GetBeamSource() {
    return reinterpret_cast<const Vector3*>(
        &GetObject(m_beamSource)->m_frame->modelling.pos);
}

// 0x802341C8
Vector3 IThink_BO_Watchlight::GetPosition() {
    return GetGameObject()->m_frame->modelling.pos;
}

// 0x802341EC
// A FindBest filter: any lost player it can still see
bool BO_CanFollowPlayer(const GameObjectHandle* a_handle, IThink_BO_Watchlight* a_light) {
    BOPlayer* player = Deref<BOPlayer>(*a_handle);
    return CanBeSeen(player, a_light);
}

// 0x80234294
// The same, but not the target or a lost one
bool BO_CanAcquirePlayer(const GameObjectHandle* a_handle, IThink_BO_Watchlight* a_light) {
    bool isKnown;
    if (FindLostPlayer(a_light->m_lostPlayers, *a_handle) != -1) {
        isKnown = true;
    } else {
        isKnown = a_light->m_target == *a_handle;
    }
    if (isKnown) {
        return false;
    }
    BOPlayer* player = Deref<BOPlayer>(*a_handle);
    return CanBeSeen(player, a_light);
}

// 0x802343C0
// Named after their script functions (real); the gmf prefix is made up
int gmfBOSetWanderingDirection(gmThread* a_thread) {
    IThink_BO_Watchlight* light = GetWatchlightThink(a_thread);
    if (light == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_USER_PARAM(Vector3*, GM_VECTOR3, direction, 0);
    light->m_wanderDirection = *direction;
    SetUnitLength(light->m_wanderDirection);
    light->m_isTurning = true;
    return GM_OK;
}

// 0x802345F4
int gmfBOLightSetScriptedState(gmThread* a_thread) {
    IThink_BO_Watchlight* light = GetWatchlightThink(a_thread);
    if (light == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(isScripted, 0);
    light->m_isScripted = isScripted != 0;
    BOPoliceArm* arm = Deref<BOPoliceArm>(light->m_policeArm);
    if (arm != 0) {
        arm->GetThink()->SetPaused(isScripted != 0);
    }
    return GM_OK;
}

// 0x80234734
int gmfBOInitialise(gmThread* a_thread) {
    IThink_BO_Watchlight* light = GetWatchlightThink(a_thread);
    if (light == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(beamName, 0);
    String name(beamName);
    light->Initialise(name);
    return GM_OK;
}

gmFunctionEntry s_BO_WatchlightLib[] = {
    {"BOSetWanderingDirection", gmfBOSetWanderingDirection},
    {"BOLightSetScriptedState", gmfBOLightSetScriptedState},
    {"BOInitialise", gmfBOInitialise},
};

// 0x80234824
void BindBOWatchlightLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_BO_WatchlightLib, ARRAY_SIZE(s_BO_WatchlightLib));
}
