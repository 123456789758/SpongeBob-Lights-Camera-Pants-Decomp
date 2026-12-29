// Surface Tension: The bubble manager: spawns and moves the point bubbles, the bad bubbles and the
// Dirty Bubble, lets the players pop them and tells the scripts. Its tornado and mines are leftovers.
// The file name is made up (the original's isn't known). The script parts of the gmf names are
// real; the other names are made up.
#include "game/minigames/chumbucket/surfacetension/IThink_ST_BubbleManager.h"
#include "game/minigames/chumbucket/surfacetension/ST_Rotation.h"
#include "game/minigames/chumbucket/surfacetension/IThink_ST_Player.h"
#include "engine/objects/parts/IMoveSpline.h"
#include "engine/objects/parts/IMovePhysics.h"
#include "engine/objects/Spline.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/world/Zone.h"
#include "engine/math/MatrixUtil.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/memory/EngineHeap.h"
#include "engine/camera/FollowCameraMode.h"
#include "engine/physics/CollisionObject.h"
#include "engine/physics/ZoneCollisionWorld.h"
#include "engine/physics/CollisionGeometry.h"
#include "game/system/GameObjectType.h"
#include "engine/macros.h"
#include "gmCallScript.h"
#include "gmVector3Lib.h"
#include "gmMachine.h"
#include "gmThread.h"
#include "engine/math/MatrixHelpers.h"
#include <new>
#include <math.h>

extern "C" {
RwMatrixTag* RwFrameGetLTM(RwFrame* frame);
RwFrame* RwFrameTransform(RwFrame* frame, const RwMatrixTag* matrix, int combine);
RwMatrixTag* RwMatrixOptimize(RwMatrixTag* matrix, const void* tolerance);
}

inline Vector3::Vector3() {}

static inline IThink_ST_BubbleManager* GetBubbleManager(GameObject* a_object) {
    if (a_object == 0) {
        return 0;
    }
    if (a_object->GetType() != GOT_ST_BUBBLE_MANAGER) {
        return 0;
    }
    return static_cast<IThink_ST_BubbleManager*>(a_object->m_think);
}

static inline IScript* ScriptOf(const GameObject* a_object) {
    return a_object->m_script;
}

static inline gmUserObject* ScriptUserOf(GameObject* a_object) {
    IScript* script = a_object->GetOrCreateScript();
    return script->GetUserObject();
}

static inline Vector3 UnitVector(const Vector3& a_vector) {
    float len = VectorLength(a_vector);
    Vector3 unit(a_vector);
    if (len == 0.0f) {
        unit.x = unit.y = unit.z = 0.0f;
    } else {
        unit *= 1.0f / len;
    }
    return unit;
}

// MatrixHelpers.h's SetMatrixPos changes the code here
static inline void SetMatrixPosition(RwMatrixTag* a_matrix, const Vector3& a_position) {
    a_matrix->pos.x = a_position.x;
    a_matrix->pos.y = a_position.y;
    a_matrix->pos.z = a_position.z;
}

static inline void SetBubbleVelocity(IMovePhysics* a_mover, const Vector3& a_velocity) {
    a_mover->SetVelocity(0.0f, &a_velocity);
}

static inline void SetBubbleAcceleration(IMovePhysics* a_mover, const Vector3& a_acceleration) {
    a_mover->SetAcceleration(&a_acceleration);
}

static inline IThink_ST_Player* GetSTPlayer(GameObject* a_object) {
    return static_cast<IThink_ST_Player*>(a_object->m_think);
}

inline IThink_ST_BubbleManager::IThink_ST_BubbleManager() : IThink(0, UPDATE_IN_SHOWN_ZONE, 0) {
    m_playerCount = 0;
    m_dirtyBubble = 0;
    m_dirtyBubbleModel = GameObjectHandle();
    m_isFrozen = 0.0f;
}

// 0x80127890
IThink_ST_BubbleManager::~IThink_ST_BubbleManager() {
}

// 0x8012792C
IThink_ST_BubbleManager* CreateIThink_ST_BubbleManager(GameObject* a_object,
                                                       IThink_ST_BubbleManagerData* a_data) {
    IThink_ST_BubbleManager* part = (IThink_ST_BubbleManager*)MemAlloc(sizeof(IThink_ST_BubbleManager), 0);
    new (part) IThink_ST_BubbleManager;
    part->SetOwner(a_object);
    part->m_spawnDepth = a_data->m_spawnDepth;
    part->m_topHeight = a_data->m_topHeight;
    part->m_swayAmount = a_data->m_swayAmount;
    part->m_swayRate = a_data->m_swayRate;
    part->m_driftSpeed = a_data->m_driftSpeed;
    part->m_evilBubbleTime = a_data->m_evilBubbleTime;
    for (int i = 0; i < ARRAY_SIZE(part->m_pointTypes); i++) {
        part->m_pointTypes[i] = a_data->m_pointTypes[i];
    }
    part->m_bobAmount = a_data->m_bobAmount;
    part->m_bobRate = a_data->m_bobRate;
    part->m_badBubbleHeight = a_data->m_badBubbleHeight;
    part->m_badBubbleDropTime = a_data->m_badBubbleDropTime;
    for (int i = 0; i < ARRAY_SIZE(part->m_badTypes); i++) {
        part->m_badTypes[i] = a_data->m_badTypes[i];
    }
    part->m_tornadoRadius = a_data->m_tornadoRadius;
    part->m_tornadoPull = a_data->m_tornadoPull;
    part->m_shadowName = a_data->m_shadowName;
    part->m_centreName = a_data->m_centreName;
    BindSTBubbleManagerLib(g_scriptMachine);
    return part;
}

// 0x80127B8C
void IThink_ST_BubbleManager::DeleteBubble(ST_Bubble* a_bubble, bool a_destroy) {
    if (a_bubble != 0) {
        GameObject* object = LookUpHandle(a_bubble->m_object);
        if (object != 0 && a_destroy) {
            object->Destroy();
        }
        if (a_bubble->m_shadow != 0) {
            GameObject* shadow = LookUpHandle(a_bubble->m_shadow->m_object);
            if (shadow != 0) {
                shadow->Destroy();
            }
            delete a_bubble->m_shadow;
        }
        delete a_bubble;
    }
}

// 0x80127C74
void IThink_ST_BubbleManager::Release() {
    DestroyAllBubbles(false);
    this->~IThink_ST_BubbleManager();
    MemFree(this);
}

// 0x80127CC4
bool IThink_ST_BubbleManager::Activate() {
    m_isTornadoOn = false;
    GameObject* centre = IComponent::m_owner->m_world->FindObject(m_centreName);
    if (centre != 0) {
        RwMatrixTag* matrix = RwFrameGetLTM(centre->m_frame);
        m_centre.x = matrix->pos.x;
        m_centre.y = matrix->pos.y;
        m_centre.z = matrix->pos.z;
    } else {
        m_centre.z = 0.0f;
        m_centre.y = 0.0f;
        m_centre.x = 0.0f;
    }
    return true;
}

// 0x80127D44
void IThink_ST_BubbleManager::AddPlayer(const GameObjectHandle& a_player) {
    if (m_playerCount < ARRAY_SIZE(m_players)) {
        m_players[m_playerCount] = a_player;
        m_playerCount++;
    }
}

// 0x80127D70
GameObject* IThink_ST_BubbleManager::FindNearestPlayer(const Vector3& a_position, GameObjectHandle a_exclude) {
    float best = 100000.0f;
    GameObject* found = 0;
    for (int i = 0; i < ARRAY_SIZE(m_players); i++) {
        if (!(m_players[i] == a_exclude)) {
            GameObject* player = LookUpHandle(m_players[i]);
            if (player != 0 && player->m_think != 0 && GetSTPlayer(player)->CanBeHit()) {
                RwMatrixTag& matrix = player->m_frame->modelling;
                float dist = Distance(matrix.pos, a_position);
                if (dist < best) {
                    best = dist;
                    found = player;
                }
            }
        }
    }
    return found;
}

// 0x80127F64
void IThink_ST_BubbleManager::Update(float a_dt) {
    UpdatePointBubbles(a_dt);
    if (!m_isFrozen) {
        UpdateBadBubbles(a_dt);
        UpdateDirtyBubble(a_dt);
    }
}

// Inlined into gmfST_BM_Freeze
void IThink_ST_BubbleManager::FreezeAll(int a_on) {
    m_isFrozen = (float)(a_on == 1);
    for (int i = 0; i < ARRAY_SIZE(m_players); i++) {
        GameObject* player = GetObject(m_players[i]);
        if (player != 0 && player->m_think != 0) {
            if (a_on == 1) {
                GetSTPlayer(player)->Freeze(10000.0f);
            } else {
                GetSTPlayer(player)->Freeze(0.01f);
            }
        }
    }
}

static inline Vector3 SquaredComponents(const Vector3& a_vector) {
    return Vector3(a_vector.x * a_vector.x, a_vector.y * a_vector.y, a_vector.z * a_vector.z);
}

static inline Vector3 Divided(const Vector3& a_vector, float a_divisor) {
    float inverse = 1.0f / a_divisor;
    return Vector3(a_vector.x * inverse, a_vector.y * inverse, a_vector.z * inverse);
}

// The pull that keeps a bubble going round at a_velocity, about v^2 / r
static inline float CentripetalForce(const Vector3& a_velocity, float a_radius) {
    return sqrtf(Divided(SquaredComponents(a_velocity), a_radius).LengthSquared());
}

// A quarter turn about the y axis, flattened
static inline void TurnQuarter(Vector3& a_vector) {
    float oldZ = a_vector.z;
    a_vector.z = -a_vector.x;
    a_vector.x = oldZ;
    a_vector.y = 0.0f;
}

// 0x80127FCC
// They rise and sway, then drift across the top until they leave the box (an evil one until its time
// is up). A tornado would swirl them round its centre (leftover)
void IThink_ST_BubbleManager::UpdatePointBubbles(float a_dt) {
    if (m_isTornadoOn) {
        m_tornadoTime += a_dt;
        if (m_tornadoTime >= m_tornadoDuration) {
            m_isTornadoOn = false;
        }
    }
    for (int i = 0; i < (int)m_pointBubbles.m_size; i++) {
        ST_Bubble* bubble = m_pointBubbles[i];
        UpdateShadow(bubble);
        GameObject* object = LookUpHandle(bubble->m_object);
        if (object == 0 || (m_isFrozen && bubble->m_kind != ST_BUBBLE_MULTI)) {
            continue;
        }
        Vector3 pos(object->GetMatrix().pos);
        IMovePhysics* mover = static_cast<IMovePhysics*>(object->m_move);
        switch (bubble->m_state) {
        case ST_STATE_RISING: {
            // A burst's speed dies away
            bubble->m_time += m_swayRate * a_dt;
            float sway = m_swayAmount * cosf(bubble->m_time);
            bubble->m_velocity += bubble->m_acceleration * a_dt;
            float speed = VectorLength(bubble->m_velocity);
            if (speed < 0.1f) {
                bubble->m_acceleration.x = bubble->m_acceleration.y = bubble->m_acceleration.z = 0.0f;
                bubble->m_velocity.x = bubble->m_velocity.y = bubble->m_velocity.z = 0.0f;
            }
            SetBubbleVelocity(mover,
                              bubble->m_velocity + Vector3(sway, m_pointTypes[bubble->m_kind].m_riseSpeed, 0.0f));
            if (m_isTornadoOn && pos.y > m_pointTypes[bubble->m_kind].m_radius) {
                // Caught by the tornado: pushed round it and a little inwards
                bubble->m_state = ST_STATE_BLOWN;
                SetBubbleVelocity(mover, Vector3(0.0f, 0.0f, 0.0f));
                Vector3 toCentre(m_tornadoCentre.x - pos.x, 0.0f, m_tornadoCentre.z - pos.z);
                Vector3 swirl(toCentre);
                TurnQuarter(swirl);
                NormalizeVector(&swirl);
                swirl *= 0.9f * m_tornadoRadius;
                swirl += toCentre;
                NormalizeVector(&swirl);
                swirl *= m_tornadoPull;
                mover->SetAcceleration(&swirl);
            }
            if (m_pointTypes[bubble->m_kind].m_riseSpeed * a_dt + pos.y >= m_topHeight) {
                // At the top: it sets off towards the middle, up to 45 degrees to either side
                bubble->m_time = 0.0f;
                SetBubbleAcceleration(mover, Vector3(0.0f, 0.0f, 0.0f));
                if (bubble->m_kind == ST_BUBBLE_EVIL) {
                    bubble->m_velocity.x = bubble->m_velocity.y = bubble->m_velocity.z = 0.0f;
                } else {
                    bubble->m_velocity = m_centre - pos;
                    bubble->m_velocity.y = 0.0f;
                    NormalizeVector(&bubble->m_velocity);
                    bubble->m_velocity *= m_driftSpeed;
                    float spread = 0.7853982f;
                    RwMatrixTag turn;
                    turn.flags = 0;
                    ST_SetYRotation(&turn, RandRange(-spread, spread));
                    ST_RotateVector(&turn, &bubble->m_velocity);
                }
                pos.y = m_topHeight;
                Matrix matrix = object->GetMatrix();
                //! @bug: the wrong way round (matrix.pos = pos was meant), so the bubble isn't moved to
                //! m_topHeight; it stays just below it
#if FIX_BUGS
                matrix.pos = pos;
#else
                pos = matrix.pos;
#endif
                matrix.flags &= ~MATRIX_IDENTITY;
                RwFrameTransform(object->m_frame, &matrix, 0);
                bubble->m_state = ST_STATE_DRIFTING;
            }
            break;
        }
        case ST_STATE_DRIFTING: {
            bool done = false;
            if (bubble->m_kind == ST_BUBBLE_EVIL) {
                bubble->m_time += a_dt;
                float sway = m_swayAmount * cosf(m_swayRate * bubble->m_time);
                SetBubbleVelocity(mover, Vector3(sway, 0.0f, 0.0f));
                if (bubble->m_time > m_evilBubbleTime) {
                    done = true;
                }
            } else {
                bubble->m_time += m_bobRate * a_dt;
                if (IsOutOfBounds(pos)) {
                    done = true;
                }
                float bob = m_bobAmount * cosf(bubble->m_time);
                if (pos.y > m_topHeight + m_bobAmount) {
                    bubble->m_velocity.y = 2.0f * (m_topHeight - pos.y);
                } else if (pos.y < m_topHeight - m_bobAmount) {
                    bubble->m_velocity.y = 2.0f * (m_topHeight - pos.y);
                } else {
                    bubble->m_velocity.y *= 0.7f;
                }
                SetBubbleVelocity(mover, bubble->m_velocity + Vector3(0.0f, bob, 0.0f));
            }
            if (done) {
                m_pointBubbles.RemoveAt(i);
                IScript* script = ScriptOf(IComponent::m_owner);
                if (script != 0) {
                    if (gmCallScript::BeginObject("OnPointBubbleExpire", &script->m_table,
                                                  script->GetUserObject(), true)) {
                        gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
                        gmCallScript::AddParamUser(ScriptUserOf(object));
                        gmCallScript::AddParamInt(bubble->m_kind);
                        gmCallScript::End();
                    }
                }
                DeleteBubble(bubble, false);
                i--;
            } else if (m_isTornadoOn) {
                bubble->m_state = ST_STATE_BLOWN;
                SetBubbleVelocity(mover, Vector3(0.0f, 0.0f, 0.0f));
                Vector3 toCentre(m_tornadoCentre.x - pos.x, 0.0f, m_tornadoCentre.z - pos.z);
                Vector3 swirl(toCentre);
                TurnQuarter(swirl);
                NormalizeVector(&swirl);
                swirl *= 0.9f * m_tornadoRadius;
                swirl += toCentre;
                NormalizeVector(&swirl);
                swirl *= m_tornadoPull;
                mover->SetAcceleration(&swirl);
            }
            break;
        }
        case ST_STATE_BLOWN:
            if (!m_isTornadoOn) {
                SetBubbleAcceleration(mover, Vector3(0.0f, 0.0f, 0.0f));
                bubble->m_state = ST_STATE_RISING;
                bubble->m_velocity.x = bubble->m_velocity.y = bubble->m_velocity.z = 0.0f;
            } else {
                Vector3 toCentre(m_tornadoCentre.x - pos.x, 0.0f, m_tornadoCentre.z - pos.z);
                float dist = VectorLength(toCentre);
                if (dist <= m_tornadoRadius) {
                    bubble->m_velocity = *mover->GetVelocity();
                    bubble->m_state = ST_STATE_CIRCLING;
                }
            }
            break;
        case ST_STATE_CIRCLING:
            if (!m_isTornadoOn) {
                SetBubbleAcceleration(mover, Vector3(0.0f, 0.0f, 0.0f));
                bubble->m_state = ST_STATE_RISING;
                bubble->m_velocity.x = bubble->m_velocity.y = bubble->m_velocity.z = 0.0f;
            } else {
                Vector3 toCentre = m_tornadoCentre - pos;
                toCentre.y = 0.0f;
                float force = CentripetalForce(bubble->m_velocity, m_tornadoRadius);
                NormalizeVector(&toCentre);
                toCentre *= force;
                mover->SetAcceleration(&toCentre);
            }
            break;
        }
    }
}

// 0x801296A4
// A new one goes down to its height, then drifts across until it leaves the box or gets a player
// near it. A mine (a leftover) chases the nearest player and explodes
void IThink_ST_BubbleManager::UpdateBadBubbles(float a_dt) {
    for (int i = 0; i < (int)m_badBubbles.m_size; i++) {
        ST_Bubble* bubble = m_badBubbles[i];
        UpdateShadow(bubble);
        GameObject* object = LookUpHandle(bubble->m_object);
        if (object == 0) {
            continue;
        }
        Vector3 pos(object->GetMatrix().pos);
        IMovePhysics* mover = static_cast<IMovePhysics*>(object->m_move);
        switch (bubble->m_state) {
        case ST_STATE_DROPPING: {
            // At its height it sets off towards the middle, up to 60 degrees to either side
            bubble->m_time += a_dt;
            float rise = (m_topHeight - m_badBubbleHeight) * cosf(1.5707964f * (bubble->m_time / m_badBubbleDropTime));
            pos.y = m_badBubbleHeight + rise;
            Matrix matrix = object->GetMatrix();
            SetMatrixPosition(&matrix, pos);
            matrix.flags &= ~MATRIX_IDENTITY;
            RwFrameTransform(object->m_frame, &matrix, 0);
            if (bubble->m_time >= m_badBubbleDropTime) {
                bubble->m_time = 0.0f;
                bubble->m_state++;
                bubble->m_velocity = m_centre - pos;
                bubble->m_velocity.y = 0.0f;
                NormalizeVector(&bubble->m_velocity);
                bubble->m_velocity *= m_badTypes[bubble->m_kind].m_speed;
                Matrix turn;
                turn.flags = 0;
                float spread = 1.0471976f;
                ST_SetYRotation(&turn, RandRange(-spread, spread));
                ST_RotateVector(&turn, &bubble->m_velocity);
            }
            break;
        }
        case ST_STATE_BAD_DRIFTING: {
            bubble->m_time += m_bobRate * a_dt;
            if (IsOutOfBounds(pos)) {
                m_badBubbles.RemoveAt(i);
                IScript* script = ScriptOf(IComponent::m_owner);
                if (script != 0) {
                    if (gmCallScript::BeginObject("OnBadBubbleExpire", &script->m_table,
                                                  script->GetUserObject(), true)) {
                        gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
                        gmCallScript::AddParamUser(ScriptUserOf(object));
                        gmCallScript::End();
                    }
                }
                DeleteBubble(bubble, false);
                i--;
                break;
            }
            float bob = m_bobAmount * cosf(bubble->m_time);
            SetBubbleVelocity(mover, bubble->m_velocity + Vector3(0.0f, bob, 0.0f));
            // The nearest player near enough to set it off
            int nearest = -1;
            float best;
            if (bubble->m_kind == ST_BAD_LIGHTNING || bubble->m_kind == ST_BAD_MINE) {
                best = m_badTypes[bubble->m_kind].m_reachOrPoints;
            } else {
                best = m_badTypes[bubble->m_kind].m_radius;
            }
            for (int j = 0; j < ARRAY_SIZE(m_players); j++) {
                GameObject* player = LookUpHandle(m_players[j]);
                if (player != 0) {
                    Vector3 offset(player->GetMatrix().pos);
                    offset -= pos;
                    offset.y = 0.0f;
                    float dist = VectorLength(offset);
                    if (dist < best) {
                        best = dist;
                        nearest = j;
                    }
                }
            }
            if (nearest < 0) {
                break;
            }
            switch (bubble->m_kind) {
            case ST_BAD_TRAPPER:
            case ST_BAD_MINI_DIRTY: {
                GameObject* player = LookUpHandle(m_players[nearest]);
                if (player == 0) {
                    break;
                }
                IThink_ST_Player* think = GetSTPlayer(player);
                if (think != 0) {
                    think->Trap(m_badTypes[bubble->m_kind].m_strength, m_badTypes[ST_BAD_TRAPPER].m_duration);
                    m_badBubbles.RemoveAt(i);
                    IScript* script = ScriptOf(IComponent::m_owner);
                    if (script != 0) {
                        if (gmCallScript::BeginObject("OnTrapPlayer", &script->m_table,
                                                      script->GetUserObject(), true)) {
                            gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
                            gmCallScript::AddParamUser(ScriptUserOf(object));
                            gmCallScript::AddParamUser(ScriptUserOf(player));
                            gmCallScript::AddParamInt(bubble->m_kind == ST_BAD_TRAPPER ? 1 : 0);
                            gmCallScript::End();
                        }
                    }
                    DeleteBubble(bubble, false);
                    i--;
                }
                break;
            }
            case ST_BAD_LIGHTNING: {
                GameObject* player = LookUpHandle(m_players[nearest]);
                if (player != 0) {
                    IThink_ST_Player* think = GetSTPlayer(player);
                    if (think != 0) {
                        think->Zap(m_badTypes[ST_BAD_LIGHTNING].m_duration);
                    }
                }
                m_badBubbles.RemoveAt(i);
                IScript* script = ScriptOf(IComponent::m_owner);
                if (script != 0) {
                    if (gmCallScript::BeginObject("OnZapPlayer", &script->m_table,
                                                  script->GetUserObject(), true)) {
                        gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
                        gmCallScript::AddParamUser(ScriptUserOf(object));
                        gmCallScript::AddParamUser(ScriptUserOf(player));
                        gmCallScript::AddParamFloat(m_badTypes[ST_BAD_LIGHTNING].m_duration);
                        gmCallScript::End();
                    }
                }
                DeleteBubble(bubble, false);
                i--;
                break;
            }
            case ST_BAD_MINE:
                bubble->m_time = 0.0f;
                bubble->m_state = ST_STATE_CHASING;
                break;
            }
            break;
        }
        case ST_STATE_CHASING: {
            bubble->m_time += a_dt;
            float dist[4];  // to each player in a mine's reach (-1 if out of it)
            float best = 10000.0f;
            Vector3 target(0.0f, 0.0f, 0.0f);
            for (int j = 0; j < ARRAY_SIZE(dist); j++) {
                dist[j] = -1.0f;
                GameObject* player = LookUpHandle(m_players[j]);
                if (player != 0) {
                    Vector3 playerPosition(player->GetMatrix().pos);
                    Vector3 offset = playerPosition - pos;
                    offset.y = 0.0f;
                    float length = VectorLength(offset);
                    if (playerPosition.y > -1.0f && length < best) {
                        best = length;
                        target = playerPosition;
                    }
                    if (bubble->m_kind == ST_BAD_MINE) {
                        if (length < m_badTypes[bubble->m_kind].m_reachOrPoints) {
                            dist[j] = length;
                        }
                    } else if (length < m_badTypes[bubble->m_kind].m_radius) {
                        bubble->m_state = ST_STATE_BAD_DRIFTING;
                    }
                }
            }
            bubble->m_velocity = target - pos;
            bubble->m_velocity.y = 0.0f;
            best = NormalizeVector(&bubble->m_velocity);
            bubble->m_velocity *= m_badTypes[bubble->m_kind].m_speed;
            SetBubbleVelocity(mover, bubble->m_velocity);
            if (bubble->m_kind == ST_BAD_MINE) {
                if (bubble->m_time > m_badTypes[bubble->m_kind].m_duration || best < 0.25f) {
                    // It explodes, knocking the players away, harder the nearer they are
                    for (int j = 0; j < ARRAY_SIZE(dist); j++) {
                        if (dist[j] >= 0.0f) {
                            GameObject* player = LookUpHandle(m_players[j]);
                            if (player != 0) {
                                IThink_ST_Player* think = GetSTPlayer(player);
                                if (think != 0) {
                                    Vector3 push(player->GetMatrix().pos);
                                    push -= pos;
                                    push.y = 0.0f;
                                    float length = NormalizeVector(&push);
                                    float closeness = length / m_badTypes[bubble->m_kind].m_reachOrPoints;
                                    closeness = 1.0f - closeness;
                                    closeness *= m_badTypes[bubble->m_kind].m_strength;
                                    push *= closeness;
                                    think->Knock(push, true);
                                }
                            }
                        }
                    }
                    m_badBubbles.RemoveAt(i);
                    IScript* script = ScriptOf(IComponent::m_owner);
                    if (script != 0) {
                        if (gmCallScript::BeginObject("OnMineExplode", &script->m_table,
                                                      script->GetUserObject(), true)) {
                            gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
                            gmCallScript::AddParamUser(ScriptUserOf(object));
                            gmCallScript::End();
                        }
                    }
                    DeleteBubble(bubble, false);
                    i--;
                }
            } else if (bubble->m_time > m_badTypes[bubble->m_kind].m_duration) {
                bubble->m_state = ST_STATE_BAD_DRIFTING;
            }
            break;
        }
        }
    }
}

// 0x8012A4B0
// It follows its path, hitting the players it touches; the model seen is kept there, facing the
// camera
void IThink_ST_BubbleManager::UpdateDirtyBubble(float a_dt) {
    if (m_dirtyBubble == 0) {
        return;
    }
    UpdateShadow(m_dirtyBubble);
    m_dirtyBubble->m_time += a_dt;
    GameObject* dirty = LookUpHandle(m_dirtyBubble->m_object);
    GameObject* model = LookUpHandle(m_dirtyBubbleModel);
    if (dirty == 0) {
        return;
    }
    if (model == 0) {
        return;
    }
    dirty->m_render->m_enabled = false;
    Matrix matrix = dirty->GetMatrix();
    Vector3 pos(matrix.pos);
    IMoveSpline* path = static_cast<IMoveSpline*>(dirty->m_move);
    switch (m_dirtyBubble->m_state) {
    case ST_DIRTY_NEW:
        m_dirtyBubble->m_state++;
        break;
    case ST_DIRTY_MOVING: {
        for (int i = 0; i < ARRAY_SIZE(m_players); i++) {
            GameObject* player = LookUpHandle(m_players[i]);
            if (player != 0 && player->m_collide != 0) {
                if (player->m_collide->m_object->TestSphere(&pos.x, 0, m_badTypes[ST_BAD_DIRTY].m_radius) &&
                    player->m_think != 0) {
                    GetSTPlayer(player)->HitByDirtyBubble(pos, m_badTypes[ST_BAD_DIRTY].m_strength);
                    IScript* script = IComponent::m_owner->m_script;
                    if (script != 0) {
                        if (gmCallScript::BeginObject("OnDirtyStun", &script->m_table,
                                                      script->GetUserObject(), true)) {
                            gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
                            gmCallScript::AddParamUser(ScriptUserOf(model));
                            gmCallScript::AddParamUser(ScriptUserOf(player));
                            gmCallScript::End();
                        }
                    }
                }
            }
        }
        float endPosition = 0.0f;
        Spline* spline = path->GetSpline();
        if (spline != 0) {
            unsigned int last = spline->m_pointCount - 1;
            endPosition = last;
            endPosition -= 0.25;
        }
        if (path->GetSplinePosition() >= endPosition) {
            IScript* script = IComponent::m_owner->m_script;
            if (script != 0) {
                if (gmCallScript::BeginObject("OnDirtyFinish", &script->m_table,
                                              script->GetUserObject(), true)) {
                    gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
                    gmCallScript::AddParamUser(ScriptUserOf(model));
                    gmCallScript::End();
                }
            }
            DeleteBubble(m_dirtyBubble, true);
            m_dirtyBubble = 0;
        }
        break;
    }
    }
#if AVOID_UB
    Vector3 target = pos + Vector3(matrix.at);  // with no camera it goes on facing the same way
#else
    Vector3 target;  // left unset if there's no camera
#endif
    GameObject* camera = IComponent::m_owner->m_world->FindObject("CAM_01");
    if (camera != 0) {
        target = camera->GetMatrix().pos;
    }
    Vector3 up(0.0f, 1.0f, 0.0f);
    TransformLookAt(reinterpret_cast<Transform*>(&matrix), &pos, &target, &up);
    matrix.flags &= ~MATRIX_IDENTITY;
    RwFrameTransform(model->m_frame, &matrix, 0);
}

// 0x8012ADA4
// The shadow is made the first time, and finds the ground again every tenth step
void IThink_ST_BubbleManager::UpdateShadow(ST_Bubble* a_bubble) {
    GameObject* object = LookUpHandle(a_bubble->m_object);
    if (object != 0 && a_bubble->m_shadow != 0) {
        GameObject* shadow = LookUpHandle(a_bubble->m_shadow->m_object);
        if (shadow != 0) {
            Matrix matrix = object->GetMatrix();
            Vector3 pos(matrix.pos);
            a_bubble->m_shadow->m_groundCheckCount++;
            if (a_bubble->m_shadow->m_groundCheckCount >= 10) {
                float ground = 0.0f;
                a_bubble->m_shadow->m_groundCheckCount = 0;
                ZoneCollisionWorld* collision = IComponent::m_owner->m_world->m_collisionWorld;
                if (collision != 0) {
                    CollisionHit hit;
                    Vector3 bottom(pos);
                    bottom.y = -100.0f;
                    if (collision->CastSegment(&pos, &bottom, &hit, GROUP_OBJECT,
                                               (unsigned int)IComponent::m_owner->m_zones[0])) {
                        ground = hit.m_point.y;
                    }
                }
                pos.y = ground;
                SetMatrixPosition(&matrix, pos);
                ScaleAxes(matrix, 2.0f * a_bubble->m_shadow->m_radius, 1.0f, 2.0f * a_bubble->m_shadow->m_radius);
                RwMatrixOptimize(&matrix, 0);
                matrix.flags &= ~MATRIX_IDENTITY;
                RwFrameTransform(shadow->m_frame, &matrix, 0);
            } else {
                Matrix shadowMatrix = shadow->GetMatrix();
                Vector3 shadowPosition(shadowMatrix.pos);
                shadowPosition.x = pos.x;
                shadowPosition.z = pos.z;
                shadowMatrix.pos.x = shadowPosition.x;
                shadowMatrix.pos.y = shadowPosition.y;
                shadowMatrix.pos.z = shadowPosition.z;
                shadowMatrix.flags &= ~MATRIX_IDENTITY;
                RwFrameTransform(shadow->m_frame, &shadowMatrix, 0);
            }
        } else {
            // No shadow yet: one is made if the bubble is above the ground
            Matrix matrix = object->GetMatrix();
            Vector3 pos(matrix.pos);
            float ground = 0.0f;
            ZoneCollisionWorld* collision = IComponent::m_owner->m_world->m_collisionWorld;
            if (collision != 0) {
                CollisionHit hit;
                Vector3 bottom(pos);
                bottom.y = -100.0f;
                if (collision->CastSegment(&pos, &bottom, &hit, GROUP_OBJECT,
                                           (unsigned int)IComponent::m_owner->m_zones[0])) {
                    ground = hit.m_point.y;
                }
            }
            if (pos.y >= ground) {
                GameObject* created = IComponent::m_owner->m_world->CreateObject(
                    m_shadowName, 0, IComponent::m_owner->m_zones[0]->m_data->m_name, false);
                if (created != 0) {
                    pos.y = ground;
                    SetMatrixPosition(&matrix, pos);
                    ScaleAxes(matrix, 2.0f * a_bubble->m_shadow->m_radius, 1.0f, 2.0f * a_bubble->m_shadow->m_radius);
                    RwMatrixOptimize(&matrix, 0);
                    matrix.flags &= ~MATRIX_IDENTITY;
                    RwFrameTransform(created->m_frame, &matrix, 0);
                    a_bubble->m_shadow->m_object = created->m_handle;
                }
            }
        }
    }
}

// 0x8012B318
String IThink_ST_BubbleManager::AddPointBubble(const char* a_name, int a_kind, int a_powerUpType) {
    String none("");
    if (a_kind < 0 || a_kind >= ARRAY_SIZE(m_pointTypes)) {
        return none;
    }
    GameObject* where = IComponent::m_owner->m_world->FindObject(a_name);
    if (where != 0) {
        GameObject* object =
            IComponent::m_owner->m_world->CreateObject(
                m_pointTypes[a_kind].m_templateName, 0, IComponent::m_owner->m_zones[0]->m_data->m_name, false);
        if (object != 0) {
            Matrix matrix = where->GetMatrix();
            SetMatrixPosition(&matrix, Vector3(matrix.pos.x, -m_spawnDepth, matrix.pos.z));
            matrix.flags &= ~MATRIX_IDENTITY;
            RwFrameTransform(object->m_frame, &matrix, 0);
            ST_Bubble* bubble = new ST_Bubble;
            bubble->m_object = object->m_handle;
            bubble->m_kind = a_kind;
            bubble->m_powerUpType = a_powerUpType;
            bubble->m_time = 0.0f;
            bubble->m_shadow = new ST_BubbleShadow(m_pointTypes[a_kind].m_radius);
            m_pointBubbles.Add(bubble);
            return String(object->m_name);
        }
    }
    return none;
}

// 0x8012B5D4
String IThink_ST_BubbleManager::AddBadBubble(Vector3& a_position, int a_kind) {
    String none("");
    if (a_kind < 0 || a_kind >= ARRAY_SIZE(m_badTypes)) {
        return none;
    }
    GameObject* object = IComponent::m_owner->m_world->CreateObject(
        m_badTypes[a_kind].m_templateName, 0, IComponent::m_owner->m_zones[0]->m_data->m_name, true);
    if (object != 0) {
        Matrix matrix = object->GetMatrix();
        matrix.pos.x = a_position.x;
        matrix.pos.y = a_position.y;
        matrix.pos.z = a_position.z;
        matrix.flags &= ~MATRIX_IDENTITY;
        RwFrameTransform(object->m_frame, &matrix, 0);
        ST_Bubble* bubble = new ST_Bubble;
        bubble->m_object = object->m_handle;
        bubble->m_kind = a_kind;
        bubble->m_powerUpType = -1;
        bubble->m_state = ST_STATE_DROPPING;
        bubble->m_velocity.x = 0.0f;
        bubble->m_velocity.y = 0.0f;
        bubble->m_velocity.z = 0.0f;
        bubble->m_time = 0.0f;
        bubble->m_shadow = new ST_BubbleShadow(m_badTypes[a_kind].m_radius);
        m_badBubbles.Add(bubble);
        return String(object->m_name);
    }
    return none;
}

// 0x8012B888
// They fly off along a_direction (a random way if it has no length), slowing down
void IThink_ST_BubbleManager::AddBubbleExplosion(int a_count, Vector3& a_position, int a_kind, int a_powerUpType,
                                                 Vector3* a_direction, float a_speed, float a_deceleration) {
    if (a_kind < 0 || a_kind >= ARRAY_SIZE(m_pointTypes)) {
        return;
    }
    for (int i = 0; i < a_count; i++) {
        GameObject* object =
            IComponent::m_owner->m_world->CreateObject(
                m_pointTypes[a_kind].m_templateName, 0, IComponent::m_owner->m_zones[0]->m_data->m_name, false);
        if (object != 0) {
            Matrix matrix = object->GetMatrix();
            matrix.pos.x = a_position.x;
            matrix.pos.y = a_position.y;
            matrix.pos.z = a_position.z;
            matrix.flags &= ~MATRIX_IDENTITY;
            RwFrameTransform(object->m_frame, &matrix, 0);
            ST_Bubble* bubble = new ST_Bubble;
            bubble->m_object = object->m_handle;
            bubble->m_kind = a_kind;
            bubble->m_powerUpType = a_powerUpType;
            bubble->m_time = 0.0f;
            bubble->m_shadow = new ST_BubbleShadow(m_pointTypes[a_kind].m_radius);
            float randomZ = RandRange(-1.0f, 1.0f);
            float randomX = RandRange(-1.0f, 1.0f);
            Vector3 direction(randomX, 0.0f, randomZ);
            a_direction->y = 0.0f;
            if (sqrtf(a_direction->LengthSquared()) > 0.000001f) {
                direction = *a_direction;
            }
            NormalizeVector(&direction);
            bubble->m_velocity.x = direction.x * a_speed;
            bubble->m_velocity.y = direction.y * a_speed;
            bubble->m_velocity.z = direction.z * a_speed;
            bubble->m_acceleration.x = direction.x * -a_deceleration;
            bubble->m_acceleration.y = direction.y * -a_deceleration;
            bubble->m_acceleration.z = direction.z * -a_deceleration;
            m_pointBubbles.Add(bubble);
        }
    }
}

// 0x8012BDB8
// Pops the point bubbles in the cone, hits the Dirty Bubble and frees trapped players. A bubble
// that's partly in the cone counts
int IThink_ST_BubbleManager::PopBubbles(GameObject* a_player, float a_range, float a_angle, float a_height) {
    int total = -1;
    Matrix matrix = a_player->GetMatrix();
    Vector3 facing(matrix.at);
    Vector3 from(matrix.pos);
    from.y += a_height;
    for (int i = 0; i < (int)m_pointBubbles.m_size; i++) {
        ST_Bubble* const bubble = ElementAt(m_pointBubbles, i);
        GameObject* object = LookUpHandle(bubble->m_object);
        if (object != 0) {
            Vector3 offset(object->GetMatrix().pos);
            offset -= from;
            float dist = VectorLength(offset);
            if (dist < a_range + m_pointTypes[bubble->m_kind].m_radius) {
                Vector3 direction = UnitVector(offset);
#if AVOID_UB
                float angleOff = 57.295776f * (float)acos(Clamp(Dot(facing, direction), -1.0f, 1.0f));
#else
                float angleOff = 57.295776f * (float)acos(Dot(facing, direction));
#endif
                if (angleOff < 90.0f) {
                    float outside = angleOff - a_angle / 2.0f;
                    if (outside < 0.0f ||
                        dist * (float)sin(0.017453292f * outside) < m_pointTypes[bubble->m_kind].m_radius) {
                        if (total == -1) {
                            total = m_pointTypes[bubble->m_kind].m_points;
                        } else {
                            total += m_pointTypes[bubble->m_kind].m_points;
                        }
                        m_pointBubbles.RemoveAt(i);
                        IScript* script = IComponent::m_owner->m_script;
                        if (script != 0) {
                            if (gmCallScript::BeginObject("OnBubblePlayerPop", &script->m_table,
                                                          script->GetUserObject(), true)) {
                                gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
                                gmCallScript::AddParamUser(ScriptUserOf(object));
                                gmCallScript::AddParamUser(a_player->m_script->GetUserObject());
                                gmCallScript::AddParamInt(bubble->m_powerUpType);
                                gmCallScript::AddParamInt(bubble->m_kind);
                                gmCallScript::End();
                            }
                        }
                        DeleteBubble(bubble, false);
                        i--;
                    }
                }
            }
        }
    }
    // The Dirty Bubble takes a few hits before it pops
    bool hit = false;
    if (m_dirtyBubble != 0) {
        GameObject* object = LookUpHandle(m_dirtyBubble->m_object);
        if (object != 0) {
            Vector3 offset(object->GetMatrix().pos);
            offset -= from;
            float dist = VectorLength(offset);
            if (dist < a_range + m_badTypes[ST_BAD_DIRTY].m_radius) {
                Vector3 direction = UnitVector(offset);
#if AVOID_UB
                float angleOff = 57.295776f * (float)acos(Clamp(Dot(facing, direction), -1.0f, 1.0f));
#else
                float angleOff = 57.295776f * (float)acos(Dot(facing, direction));
#endif
                if (angleOff < 90.0f) {
                    float outside = angleOff - a_angle / 2.0f;
                    if (outside < 0.0f ||
                        dist * (float)sin(0.017453292f * outside) < m_badTypes[ST_BAD_DIRTY].m_radius) {
                        hit = true;
                    }
                }
            }
        }
    }
    if (hit) {
        IScript* script = ScriptOf(IComponent::m_owner);
        GameObject* model = LookUpHandle(m_dirtyBubbleModel);
        m_dirtyBubbleHits++;
        if (m_dirtyBubbleHits >= (int)m_badTypes[ST_BAD_DIRTY].m_duration) {
            if (total == -1) {
                total = (int)m_badTypes[ST_BAD_DIRTY].m_reachOrPoints;
            } else {
                total += (int)m_badTypes[ST_BAD_DIRTY].m_reachOrPoints;
            }
            if (script != 0 && model != 0) {
                if (gmCallScript::BeginObject("OnPopDirtyBubble", &script->m_table,
                                              script->GetUserObject(), true)) {
                    gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
                    gmCallScript::AddParamUser(ScriptUserOf(model));
                    gmCallScript::End();
                }
            }
            DeleteBubble(m_dirtyBubble, true);
            m_dirtyBubble = 0;
        } else {
            if (script != 0 && model != 0) {
                if (gmCallScript::BeginObject("OnHitDirtyBubble", &script->m_table,
                                              script->GetUserObject(), true)) {
                    gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
                    gmCallScript::AddParamUser(ScriptUserOf(model));
                    gmCallScript::End();
                }
            }
        }
    }
    // Trapped players
    for (int i = 0; i < ARRAY_SIZE(m_players); i++) {
        GameObject* object = LookUpHandle(m_players[i]);
        if (object != 0) {
            IThink_ST_Player* const think = GetSTPlayer(object);
            if (think != 0 && think->IsTrapped()) {
                Vector3 offset(object->GetMatrix().pos);
                offset -= from;
                float dist = VectorLength(offset);
                if (dist < a_range + m_badTypes[ST_BAD_TRAPPER].m_radius) {
                    Vector3 direction = UnitVector(offset);
#if AVOID_UB
                    float angleOff = 57.295776f * (float)acos(Clamp(Dot(facing, direction), -1.0f, 1.0f));
#else
                    float angleOff = 57.295776f * (float)acos(Dot(facing, direction));
#endif
                    if (angleOff < 90.0f) {
                        float outside = angleOff - a_angle / 2.0f;
                        if (outside < 0.0f ||
                            dist * (float)sin(0.017453292f * outside) < m_badTypes[ST_BAD_TRAPPER].m_radius) {
                            think->PopTrapBubble();
                            if (total == -1) {
                                total = (int)m_badTypes[ST_BAD_TRAPPER].m_reachOrPoints;
                            } else {
                                total += (int)m_badTypes[ST_BAD_TRAPPER].m_reachOrPoints;
                            }
                            IScript* script = IComponent::m_owner->m_script;
                            if (script != 0) {
                                if (gmCallScript::BeginObject("OnTrapperPlayerPop", &script->m_table,
                                                              script->GetUserObject(), true)) {
                                    gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
                                    gmCallScript::AddParamUser(ScriptUserOf(object));
                                    gmCallScript::AddParamUser(a_player->m_script->GetUserObject());
                                    gmCallScript::End();
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    return total;
}

// 0x8012D4A4
GameObject* IThink_ST_BubbleManager::FindNearestTarget(const Vector3& a_position, float a_height) {
    float best = 100000.0f;
    GameObject* found = 0;
    for (int i = 0; i < (int)m_pointBubbles.m_size; i++) {
        GameObject* object = LookUpHandle(ElementAt(m_pointBubbles, i)->m_object);
        if (object != 0) {
            const Vector3 position(object->m_frame->modelling.pos);
            if (position.y > 0.0f && position.y < a_height) {
                float dist = Distance(position, a_position);
                if (dist < best) {
                    best = dist;
                    found = object;
                }
            }
        }
    }
    if (m_dirtyBubble != 0) {
        GameObject* object = LookUpHandle(m_dirtyBubble->m_object);
        if (object != 0) {
            const Vector3 position(object->m_frame->modelling.pos);
            if (position.y > 0.0f && position.y < a_height) {
                float dist = Distance(position, a_position);
                if (dist < best) {
                    best = dist;
                    found = object;
                }
            }
        }
    }
    for (int i = 0; i < ARRAY_SIZE(m_players); i++) {
        GameObject* object = LookUpHandle(m_players[i]);
        if (object != 0 && object->m_think != 0 && GetSTPlayer(object)->IsTrapped()) {
            const Vector3 position(object->m_frame->modelling.pos);
            if (position.y > 0.0f && position.y < a_height) {
                float dist = Distance(position, a_position);
                if (dist < best) {
                    best = dist;
                    found = object;
                }
            }
        }
    }
    return found;
}

// 0x8012D9D0
GameObject* IThink_ST_BubbleManager::FindNearestBadBubble(const Vector3& a_position, float a_range) {
    float best = a_range;
    GameObject* found = 0;
    for (int i = 0; i < (int)m_badBubbles.m_size; i++) {
        GameObject* object = LookUpHandle(ElementAt(m_badBubbles, i)->m_object);
        if (object != 0) {
            RwMatrixTag& matrix = object->m_frame->modelling;
            float dist = Distance(matrix.pos, a_position);
            if (dist < best) {
                best = dist;
                found = object;
            }
        }
    }
    if (m_dirtyBubble != 0) {
        GameObject* object = LookUpHandle(m_dirtyBubble->m_object);
        if (object != 0) {
            RwMatrixTag& matrix = object->m_frame->modelling;
            if (Distance(matrix.pos, a_position) < best) {
                found = object;
            }
        }
    }
    return found;
}

// 0x8012DCE8
// The box is taken as unrotated; true if there's no WorldBox
bool IThink_ST_BubbleManager::IsOutOfBounds(const Vector3& a_position) {
    GameObject* worldBox = IComponent::m_owner->m_world->FindObject("WorldBox");
    if (worldBox != 0) {
        const Vector3 position(worldBox->m_frame->modelling.pos);
        OrientedBox box;
        box.m_center.x = position.x;
        box.m_center.y = position.y;
        box.m_center.z = position.z;
        box.m_axes[0] = Vector3(1.0f, 0.0f, 0.0f);
        box.m_axes[1] = Vector3(0.0f, 1.0f, 0.0f);
        box.m_axes[2] = Vector3(0.0f, 0.0f, 1.0f);
        const Vector3* extent = worldBox->m_collide->m_object->GetExtent();
        box.m_halfExtents.x = extent->x;
        box.m_halfExtents.y = extent->y;
        box.m_halfExtents.z = extent->z;
        return !SphereTouchesOrientedBox(0.0001f, reinterpret_cast<const Vector3Inline*>(&a_position), &box);
    }
    return true;
}

// 0x8012DE10
int IThink_ST_BubbleManager::CountPlayersInHole(GameObjectHandle a_hole, GameObjectHandle a_exclude) {
    int count = 0;
    for (int i = 0; i < ARRAY_SIZE(m_players); i++) {
        if (!(m_players[i] == a_exclude)) {
            GameObject* player = LookUpHandle(m_players[i]);
            if (player != 0) {
                IThink_ST_Player* think = GetSTPlayer(player);
                if (think != 0 && a_hole == think->m_hole) {
                    count++;
                }
            }
        }
    }
    return count;
}

// Stand-in for stripped code that used these strings; what it did is a guess
void ST_SpawnMiniDirtyBubble(GameObject* a_object, String& a_name) {
    a_name += "1";
    IScript* script = a_object->m_script;
    if (script != 0 &&
        gmCallScript::BeginObject("OnMiniDirtySpawn", &script->m_table, script->GetUserObject())) {
        gmCallScript::End();
    }
}

// 0x8012DEF8
void IThink_ST_BubbleManager::DestroyAllBubbles(bool a_tell) {
    unsigned int i;
    for (i = 0; i < m_pointBubbles.m_size; i++) {
        if (a_tell) {
            IScript* script = ScriptOf(IComponent::m_owner);
            GameObject* object = LookUpHandle(m_pointBubbles.m_data[i]->m_object);
            if (script != 0 && object != 0) {
                if (gmCallScript::BeginObject("OnPointBubbleForceDestroy", &script->m_table,
                                              script->GetUserObject(), true)) {
                    gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
                    gmCallScript::AddParamUser(ScriptUserOf(object));
                    gmCallScript::AddParamInt(m_pointBubbles.m_data[i]->m_kind);
                    gmCallScript::End();
                }
            }
            DeleteBubble(m_pointBubbles.m_data[i], false);
        } else {
            DeleteBubble(m_pointBubbles.m_data[i], true);
        }
    }
    if (m_pointBubbles.m_data != 0) {
        delete[] m_pointBubbles.m_data;
        m_pointBubbles.m_data = 0;
    }
    m_pointBubbles.m_capacity = 0;
    m_pointBubbles.m_size = 0;
    for (i = 0; i < m_badBubbles.m_size; i++) {
        if (a_tell) {
            IScript* script = ScriptOf(IComponent::m_owner);
            GameObject* object = LookUpHandle(m_badBubbles.m_data[i]->m_object);
            if (script != 0 && object != 0) {
                if (gmCallScript::BeginObject("OnBadBubbleForceDestroy", &script->m_table,
                                              script->GetUserObject(), true)) {
                    gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
                    gmCallScript::AddParamUser(ScriptUserOf(object));
                    gmCallScript::AddParamInt(m_badBubbles.m_data[i]->m_kind);
                    gmCallScript::End();
                }
            }
            DeleteBubble(m_badBubbles.m_data[i], false);
        } else {
            DeleteBubble(m_badBubbles.m_data[i], true);
        }
    }
    if (m_badBubbles.m_data != 0) {
        delete[] m_badBubbles.m_data;
        m_badBubbles.m_data = 0;
    }
    m_badBubbles.m_capacity = 0;
    m_badBubbles.m_size = 0;
    if (m_dirtyBubble != 0) {
        DeleteBubble(m_dirtyBubble, true);
        GameObject* model = LookUpHandle(m_dirtyBubbleModel);
        if (model != 0) {
            model->Destroy();
        }
    }
    m_dirtyBubble = 0;
}

// 0x8012E8F8
// ST_AddPointBubble(holeName, kind, powerUpType = -1): returns the new bubble's name
int gmfST_AddPointBubble(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    IThink_ST_BubbleManager* manager = GetBubbleManager((GameObject*)a_thread->ThisUser_NoChecks());
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_STRING_PARAM(name, 0);
    GM_CHECK_INT_PARAM(kind, 1);
    GM_INT_PARAM(powerUpType, 2, -1);
    a_thread->PushNewString(manager->AddPointBubble(name, kind, powerUpType).CStr());
    return GM_OK;
}

// 0x8012EA68
// ST_AddBadBubble(position, kind): returns the new bubble's name
int gmfST_AddBadBubble(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    IThink_ST_BubbleManager* manager = GetBubbleManager((GameObject*)a_thread->ThisUser_NoChecks());
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_USER_PARAM(Vector3*, GM_VECTOR3, position, 0);
    GM_CHECK_INT_PARAM(kind, 1);
    a_thread->PushNewString(manager->AddBadBubble(*position, kind).CStr());
    return GM_OK;
}

// 0x8012EBB0
// ST_AddBubbleExplosion(count, position, kind, speed, deceleration, direction)
int gmfST_AddBubbleExplosion(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(6);
    IThink_ST_BubbleManager* manager = GetBubbleManager((GameObject*)a_thread->ThisUser_NoChecks());
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(count, 0);
    GM_CHECK_USER_PARAM(Vector3*, GM_VECTOR3, position, 1);
    GM_CHECK_INT_PARAM(kind, 2);
    GM_CHECK_FLOAT_PARAM(speed, 3);
    GM_CHECK_FLOAT_PARAM(deceleration, 4);
    GM_CHECK_USER_PARAM(Vector3*, GM_VECTOR3, direction, 5);
    if (direction != 0) {
        manager->AddBubbleExplosion(count, *position, kind, -1, direction, speed, deceleration);
    } else {
        Vector3 none;
        none.x = none.y = none.z = 0.0f;
        manager->AddBubbleExplosion(count, *position, kind, -1, &none, speed, deceleration);
    }
    return GM_OK;
}

// 0x8012EDB0
// ST_SpawnDirtyBubble(path): makes the Dirty Bubble on the spline called path
int gmfST_SpawnDirtyBubble(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GameObject* owner = (GameObject*)a_thread->ThisUser_NoChecks();
    IThink_ST_BubbleManager* manager = GetBubbleManager(owner);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_STRING_PARAM(path, 0);
    const char* room = manager->IComponent::m_owner->m_zones[0]->m_data->m_name;
    String modelName(manager->m_badTypes[ST_BAD_DIRTY].m_templateName);
    modelName += "1";
    GameObject* follower = manager->IComponent::m_owner->m_world->CreateObject(
        manager->m_badTypes[ST_BAD_DIRTY].m_templateName, 0, room, false);
    GameObject* model =
        manager->IComponent::m_owner->m_world->CreateObject(modelName.CStr(), 0, room, false);
    manager->m_dirtyBubble = 0;
    if (follower != 0 && model != 0) {
        manager->m_dirtyBubble = new ST_Bubble;
        manager->m_dirtyBubble->m_object = follower->m_handle;
        manager->m_dirtyBubbleModel = model->m_handle;
        follower->m_render->m_enabled = false;
        manager->m_dirtyBubble->m_kind = ST_BAD_DIRTY;
        manager->m_dirtyBubble->m_velocity = Vector3(0.0f, 0.0f, 0.0f);
        manager->m_dirtyBubble->m_state = ST_DIRTY_NEW;
        manager->m_dirtyBubble->m_time = 0.0f;
        manager->m_dirtyBubble->m_shadow = 0;
        if (follower->m_move != 0) {
            static_cast<IMoveSpline*>(follower->m_move)->SetSpline(path);
        }
    }
    manager->m_dirtyBubbleHits = 0;
    return GM_OK;
}

// 0x8012F010
// ST_StartTornado(time, centre): a leftover, no script calls it
int gmfST_StartTornado(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    IThink_ST_BubbleManager* manager = GetBubbleManager((GameObject*)a_thread->ThisUser_NoChecks());
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_FLOAT_PARAM(time, 0);
    GM_CHECK_USER_PARAM(Vector3*, GM_VECTOR3, centre, 1);
    manager->m_isTornadoOn = true;
    manager->m_tornadoDuration = time;
    manager->m_tornadoTime = 0.0f;
    manager->m_tornadoCentre.x = centre->x;
    manager->m_tornadoCentre.y = centre->y;
    manager->m_tornadoCentre.z = centre->z;
    return GM_OK;
}

static inline IThink_ST_BubbleManager* GetBubbleManagerOf(gmThread* a_thread) {
    return GetBubbleManager((GameObject*)a_thread->ThisUser_NoChecks());
}

// 0x8012F16C
// ST_BM_Freeze(on)
int gmfST_BM_Freeze(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    IThink_ST_BubbleManager* manager = GetBubbleManagerOf(a_thread);
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(on, 0);
    manager->FreezeAll(on);
    return GM_OK;
}

// 0x8012F2F0
// ST_DestroyAllBubbles()
int gmfST_DestroyAllBubbles(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    IThink_ST_BubbleManager* manager = GetBubbleManager((GameObject*)a_thread->ThisUser_NoChecks());
    if (manager == 0) {
        return GM_EXCEPTION;
    }
    manager->DestroyAllBubbles(true);
    return GM_OK;
}

gmFunctionEntry s_ST_BubbleManagerLib[] = {
    {"ST_AddPointBubble", gmfST_AddPointBubble},
    {"ST_AddBadBubble", gmfST_AddBadBubble},
    {"ST_AddBubbleExplosion", gmfST_AddBubbleExplosion},
    {"ST_SpawnDirtyBubble", gmfST_SpawnDirtyBubble},
    {"ST_StartTornado", gmfST_StartTornado},
    {"ST_BM_Freeze", gmfST_BM_Freeze},
    {"ST_DestroyAllBubbles", gmfST_DestroyAllBubbles},
};

// 0x8012F398
void BindSTBubbleManagerLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_ST_BubbleManagerLib, ARRAY_SIZE(s_ST_BubbleManagerLib));
}
