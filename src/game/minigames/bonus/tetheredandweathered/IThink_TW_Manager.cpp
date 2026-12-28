// Tethered & Weathered: The manager (TW_Manager): changes and gusts the wind, spawns and blows clams
// and debris past the players, and lets the players catch the clams. Its tumbleweeds and jellyfish
// are leftovers: the script turns both off.
// The file name is made up (the original's isn't known). The gmf functions are named after their
// script functions (real); the other names are made up. Unknown things keep their address names.
#include "game/minigames/bonus/tetheredandweathered/IThink_TW_Manager.h"
#include "game/system/SBLevel.h"
#include "game/objects/IMoveFly.h"
#include "game/minigames/bonus/tetheredandweathered/IThink_TW_GroundPlayer.h"
#include "game/minigames/bonus/tetheredandweathered/IThink_TW_KitePlayer.h"
#include "game/util/RenderMatrix.h"
#include "engine/world/World.h"
#include "engine/world/Zone.h"
#include "engine/memory/EngineHeap.h"
#include "engine/math/MatrixUtil.h"
#include "engine/objects/parts/IPfx.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>
#include <new>
#include <stdlib.h>
#include "game/util/ObjectUtil.h"
#include "game/util/Rotation.h"
#include "game/minigames/bonus/tetheredandweathered/TWScriptCalls.h"
#include "engine/macros.h"
#include "game/system/GameObjectType.h"
#include "engine/scripts/ScriptThis.h"
#include "engine/world/ObjectWorld.h"

extern gmFunctionEntry s_TW_ManagerLib[8];  // at the end of the file

// 0x80007C74
// Inline here, so it's never called
inline Vector3::Vector3() {
}

extern "C" {
RwFrame* RwFrameTransform(RwFrame* frame, const RwMatrixTag* a_matrix, int combine);
RwMatrixTag* RwMatrixOptimize(RwMatrixTag* a_matrix, const void* tolerance);
}

// Angles are in radians
static inline void SetRotationY(RenderMatrix& a_matrix, float a_angle) {
    a_matrix.SetIdentity();
    float sine = sinf(a_angle);
    float cosine = cosf(a_angle);
    a_matrix.m_matrix.right.x = cosine;
    a_matrix.m_matrix.at.z = cosine;
    a_matrix.m_matrix.at.x = sine;
    a_matrix.m_matrix.right.z = -sine;
}

static inline void SetScale(RenderMatrix& a_matrix, const Vector3& a_scale) {
    a_matrix.SetIdentity();
    a_matrix.m_matrix.right.x = a_scale.x;
    a_matrix.m_matrix.up.y = a_scale.y;
    a_matrix.m_matrix.at.z = a_scale.z;
}

static inline float Random(float a_min, float a_max) {
    float fraction = rand() / 32767.0f;
    float value = fraction * (a_max - a_min) + a_min;
    return value;
}

// Turns two axes by the same angle, given its cosine and sine
static inline void TurnAxes(Vector3& a_first, Vector3& a_second, float a_cosine, float a_sine) {
    // the declaration order is needed to match
    float oldZ, oldY, negSine, oldX;
    negSine = -a_sine;
    oldX = a_first.x;
    a_first.x = oldX * a_cosine + a_second.x * negSine;
    a_second.x = oldX * a_sine + a_second.x * a_cosine;
    oldY = a_first.y;
    a_first.y = oldY * a_cosine + a_second.y * negSine;
    a_second.y = oldY * a_sine + a_second.y * a_cosine;
    oldZ = a_first.z;
    a_first.z = oldZ * a_cosine + a_second.z * negSine;
    a_second.z = oldZ * a_sine + a_second.z * a_cosine;
}

static inline void RotateY(RenderMatrix& a_matrix, float a_angle) {
    float sine = sin(a_angle);
    float cosine = cos(a_angle);
    TurnAxes(reinterpret_cast<Vector3&>(a_matrix.m_matrix.right),
             reinterpret_cast<Vector3&>(a_matrix.m_matrix.at), cosine, sine);
}

static inline void Normalize(Vector3& a_vector) {
    float length = sqrtf(a_vector.LengthSquared());
    if (length == 0.0f) {
        a_vector.z = 0.0f;
        a_vector.x = 0.0f;
        a_vector.y = 0.0f;
    } else {
        a_vector *= 1.0f / length;
    }
}

static inline void SetNormalized(Vector3& a_out, const Vector3& a_vector) {
    float length = a_vector.Magnitude();
    if (length == 0.0f) {
        a_out.x = a_out.y = a_out.z = 0.0f;
    } else {
        a_out = a_vector * (1.0f / length);
    }
}

// Only x and y: the game is played in that plane
static inline bool IsZeroXY(const Vector3& a_vector) {
    return a_vector.x == 0.0f && 0.0f == a_vector.y;
}
static inline bool IsFlat(Vector3 a_vector) {
    bool zero = false;
    if (IsZeroXY(a_vector)) {
        zero = true;
    }
    return zero;
}

static inline IThink_TW_KitePlayer* GetKite(GameObject* a_object) {
    return (IThink_TW_KitePlayer*)a_object->m_think;
}

// Counts one more clam on the kite, if it has room
static inline bool TakeClam(IThink_TW_KitePlayer* a_kite) {
    if (a_kite->m_clamCount >= a_kite->m_maxClams) {
        return false;
    }
    a_kite->m_clamCount++;
    return true;
}

// 0x8011154C
IThink_TW_Manager::~IThink_TW_Manager() {}

// 0x80111660
IThink_TW_Manager* CreateIThink_TW_Manager(GameObject* a_object, TWManagerData* a_data) {
    IThink_TW_Manager* manager = new (MemAlloc(sizeof(IThink_TW_Manager), 0)) IThink_TW_Manager;
    manager->SetOwner(a_object);
    manager->m_windChangeTimeMin = a_data->m_settings.m_windChangeTimeMin;
    manager->m_windChangeTimeMax = a_data->m_settings.m_windChangeTimeMax;
    manager->m_windAcceleration = a_data->m_settings.m_windAcceleration;
    manager->m_gustStrengthMin = a_data->m_settings.m_gustStrengthMin;
    manager->m_gustStrengthMax = a_data->m_settings.m_gustStrengthMax;
    manager->m_gustTimeMin = a_data->m_settings.m_gustTimeMin;
    manager->m_gustTimeMax = a_data->m_settings.m_gustTimeMax;
    manager->m_gustPauseMin = a_data->m_settings.m_gustPauseMin;
    manager->m_gustPauseMax = a_data->m_settings.m_gustPauseMax;
    manager->m_clamSpawnTimeMin = a_data->m_settings.m_clamSpawnTimeMin;
    manager->m_clamSpawnTimeMax = a_data->m_settings.m_clamSpawnTimeMax;
    manager->m_edgeX = a_data->m_settings.m_edgeX;
    manager->m_clamSpeedMin = a_data->m_settings.m_clamSpeedMin;
    manager->m_clamSpeedMax = a_data->m_settings.m_clamSpeedMax;
    manager->m_clamHeightMin = a_data->m_settings.m_clamHeightMin;
    manager->m_clamHeightMax = a_data->m_settings.m_clamHeightMax;
    manager->m_clamCatchRadius = a_data->m_settings.m_clamCatchRadius;
    manager->m_clamBobSpeed = a_data->m_settings.m_clamBobSpeed;
    manager->m_clamThrowSpeed = a_data->m_settings.m_clamThrowSpeed;
    manager->m_clamThrowBoost = a_data->m_settings.m_clamThrowBoost;
    manager->m_clamGravity = a_data->m_settings.m_clamGravity;
    manager->m_clamFallWindFactor = a_data->m_settings.m_clamFallWindFactor;
    manager->m_clamJitterTime = a_data->m_settings.m_clamJitterTime;
    manager->m_clamFlyAwayTime = a_data->m_settings.m_clamFlyAwayTime;
    manager->unk60 = a_data->m_settings.unk60;
    manager->m_clamScatterRiseMin = a_data->m_settings.m_clamScatterRiseMin;
    manager->m_clamScatterRiseMax = a_data->m_settings.m_clamScatterRiseMax;
    manager->unk6C = a_data->m_settings.unk6C;
    manager->m_clamFlyAwayRise = a_data->m_settings.m_clamFlyAwayRise;
    manager->m_clamJitterSpeed = a_data->m_settings.m_clamJitterSpeed;
    manager->m_clamJitterChance = a_data->m_settings.m_clamJitterChance;
    manager->m_tumbleweedSpawnTimeMin = a_data->m_settings.m_tumbleweedSpawnTimeMin;
    manager->m_tumbleweedSpawnTimeMax = a_data->m_settings.m_tumbleweedSpawnTimeMax;
    manager->m_tumbleweedSpeedMin = a_data->m_settings.m_tumbleweedSpeedMin;
    manager->m_tumbleweedSpeedMax = a_data->m_settings.m_tumbleweedSpeedMax;
    manager->m_tumbleweedFloorY = a_data->m_settings.m_tumbleweedFloorY;
    manager->m_tumbleweedKickBounce = a_data->m_settings.m_tumbleweedKickBounce;
    manager->m_tumbleweedBounceMin = a_data->m_settings.m_tumbleweedBounceMin;
    manager->m_tumbleweedBounceMax = a_data->m_settings.m_tumbleweedBounceMax;
    manager->m_tumbleweedGravity = a_data->m_settings.m_tumbleweedGravity;
    manager->m_tumbleweedBounciness = a_data->m_settings.m_tumbleweedBounciness;
    manager->m_tumbleweedHitRadius = a_data->m_settings.m_tumbleweedHitRadius;
    manager->m_jellyfishWindFactor = a_data->m_settings.m_jellyfishWindFactor;
    manager->m_jellyfishMinY = a_data->m_settings.m_jellyfishMinY;
    manager->m_jellyfishMaxY = a_data->m_settings.m_jellyfishMaxY;
    manager->m_jellyfishDriftTimeMin = a_data->m_settings.m_jellyfishDriftTimeMin;
    manager->m_jellyfishDriftTimeMax = a_data->m_settings.m_jellyfishDriftTimeMax;
    manager->m_jellyfishDriftSpeed = a_data->m_settings.m_jellyfishDriftSpeed;
    manager->m_jellyfishDriftRangeX = a_data->m_settings.m_jellyfishDriftRangeX;
    manager->m_jellyfishDriftRangeY = a_data->m_settings.m_jellyfishDriftRangeY;
    manager->unkC8 = a_data->m_settings.unkC8;
    manager->unkCC = a_data->m_settings.unkCC;
    manager->unkD0 = a_data->m_settings.unkD0;
    manager->unkD4 = a_data->m_settings.unkD4;
    manager->unkD8 = a_data->m_settings.unkD8;
    manager->m_debrisSpawnTimeMin = a_data->m_settings.m_debrisSpawnTimeMin;
    manager->m_debrisSpawnTimeMax = a_data->m_settings.m_debrisSpawnTimeMax;
    manager->m_debrisSpeedMin = a_data->m_settings.m_debrisSpeedMin;
    manager->m_debrisSpeedMax = a_data->m_settings.m_debrisSpeedMax;
    manager->m_debrisHeightMin = a_data->m_settings.m_debrisHeightMin;
    manager->m_debrisHeightMax = a_data->m_settings.m_debrisHeightMax;
    manager->m_debrisWindFactor = a_data->m_settings.m_debrisWindFactor;
    manager->m_throwBoostMinX = a_data->m_settings.m_throwBoostMinX;
    manager->m_throwBoostMaxX = a_data->m_settings.m_throwBoostMaxX;
    BindTWManagerLib(g_scriptMachine);
    return manager;
}

// 0x801119B4
void IThink_TW_Manager::Release() {
    this->~IThink_TW_Manager();
    MemFree(this);
}

// 0x801119F8
void IThink_TW_Manager::Update(float a_dt) {
    SBLevel* level = (SBLevel*)g_world;
    m_playerCount = level->m_playerObjects.m_size;
    m_playerPositions.Resize(m_playerCount);
    m_players.Resize(m_playerCount);
    for (int i = 0; i < m_playerCount; i++) {
        GameObjectHandle player = level->m_playerObjects[i];
        m_players[i] = LookUpHandle(player);
        if (m_players[i] != 0) {
            const RwV3d& position = RwPositionOf(m_players[i]);
            Vector3& stored = m_playerPositions[i];
            stored.x = position.x;
            stored.y = position.y;
            stored.z = position.z;
        }
    }
    if (m_windChangeEnabled) {
        UpdateWind(a_dt);
    }
    UpdateClams(a_dt);
    UpdateTumbleweeds(a_dt);
    UpdateJellyfish(a_dt);
    UpdateTimedObjects(a_dt);
    UpdateDebris(a_dt);
}

// 0x80111B90
float TW_GetFloorHeight(GameObject* a_object, const float* a_position) {
    return GetFloorHeight(a_object, a_position[0], a_position[2], -20.0f);
}

// 0x80111BBC
// Turns the wind round now and then (telling the script), and starts and fades the gusts
void IThink_TW_Manager::UpdateWind(float a_dt) {
    m_windChangeTimer -= a_dt;
    if (m_windChangeTimer <= 0.0f) {
        m_windChangeTimer = Random(m_windChangeTimeMin, m_windChangeTimeMax);
        if (m_wind > 0.0f) {
            m_targetWind = -1.0f;
        } else {
            m_targetWind = 1.0f;
        }
        // "OBJ_Windplane" is turned to face the way the wind blows
        GameObject* plane = IComponent::m_owner->m_world->FindObject("OBJ_Windplane");
        if (plane != 0) {
            Vector3 scale;
            MatrixGetScale(&plane->m_frame->modelling, &scale);
            Vector3 position = RwPositionOf(plane);
            RenderMatrix matrix;
            matrix.SetIdentity();
            SetScale(matrix, scale);
            float angle = m_wind < 0.0f ? 3.1415927f : 0.0f;
            RotateY(matrix, angle);
            SetPosition(matrix, position);
            SetObjectTransform(plane, matrix);
        }
        IScript* script = IComponent::m_owner->m_script;
        if (script != 0) {
            if (gmCallScript::BeginObject("OnWindChange", &script->m_table, script->GetUserObject(),
                                          false)) {
                gmCallScript::AddParamFloat(m_targetWind);
                gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
                gmCallScript::End();
            }
        }
    }
    // Eases the wind towards the target
    float before = m_wind;
    m_windTurned = false;
    if (m_wind < m_targetWind) {
        m_wind = m_windAcceleration * a_dt + m_wind;
        if (m_wind > m_targetWind) {
            m_wind = m_targetWind;
        }
        if (before < 0.0f) {
            if (m_wind >= 0.0f) {
                m_windTurned = true;
            }
        }
    } else if (m_wind > m_targetWind) {
        m_wind = m_wind - m_windAcceleration * a_dt;
        if (m_wind < m_targetWind) {
            m_wind = m_targetWind;
        }
        if (before > 0.0f) {
            if (m_wind <= 0.0f) {
                m_windTurned = true;
            }
        }
    }
    // The gusts
    m_gustTimer -= a_dt;
    if (m_gustStrength > 0.0f) {
        if (m_gustTimer <= 0.0f) {
            m_gustStrength = 0.0f;
            m_gustTimer = Random(m_gustPauseMin, m_gustPauseMax);
            m_gustFade = 1.0f;
        }
        if (m_gustFade > 0.0f) {
            m_gustFade = m_gustFade - 5.0f * a_dt;
            if (m_gustFade < 0.0f) {
                m_gustFade = 0.0f;
            }
        }
    } else {
        if (m_gustTimer <= 0.0f) {
            m_gustStrength = Random(m_gustStrengthMin, m_gustStrengthMax);
            m_gustTimer = Random(m_gustTimeMin, m_gustTimeMax);
            m_gustFade = 0.0f;
        }
    }
    if (m_gustFade < 1.0f) {
        m_gustFade = 5.0f * a_dt + m_gustFade;
        if (m_gustFade > 1.0f) {
            m_gustFade = 1.0f;
        }
    }
}

// 0x801122D0
void IThink_TW_Manager::UpdateClams(float a_dt) {
    IScript* otherScript;
    IScript* script;
    const char* room = GetZoneName(IComponent::m_owner);
    World* world = IComponent::m_owner->m_world;
    if (m_clamsEnabled) {
        m_clamTimer -= a_dt;
        if (m_clamTimer < 0.0f) {
            m_clamTimer = Random(m_clamSpawnTimeMin, m_clamSpawnTimeMax);
            GameObject* clam = world->CreateObject("TMP_Clam", 0, room, false);
            TW_Clam& entry = m_clams.AddNew();
            entry.m_state = TW_Clam::STATE_FLYING;
            entry.m_object = clam;
            entry.m_speed = Random(m_clamSpeedMin, m_clamSpeedMax);
            entry.m_height = Random(m_clamHeightMin, m_clamHeightMax);
            RenderMatrix matrix;
            Vector3 position(m_wind < 0.0f ? m_edgeX - 1.0f : 1.0f - m_edgeX, entry.m_height, 0.0f);
            float angle = m_wind > 0.0f ? 1.5707964f : -1.5707964f;
            SetRotationY(matrix, angle);
            SetPosition(matrix, position);
            SetObjectTransform(clam, matrix);
        }
    }
    for (int i = 0; i < (int)m_clams.m_size; i++) {
        TW_Clam& entry = m_clams[i];
        GameObject* clam = LookUpHandle(entry.m_object);
        if (clam != 0 && clam->m_move != 0) {
            IMoveFly* mover = static_cast<IMoveFly*>(clam->m_move);
            Vector3 clamPosition = RwPositionOf(clam);
            if (entry.m_state == TW_Clam::STATE_FLYING) {
                // Flying with the wind, unless a player has caught it
                if (!TryGrabClam(&entry)) {
                    float lift = m_clamBobSpeed * (float)sin(0.5f * clamPosition.x + entry.m_height);
                    Vector3 velocity(entry.m_speed * GetWind(), lift, 0.0f);
                    mover->MoveBy(velocity * a_dt);
                    if (m_windTurned) {
                        RenderMatrix matrix;
                        float angle = m_wind > 0.0f ? 1.5707964f : -1.5707964f;
                        SetRotationY(matrix, angle);
                        SetPosition(matrix, clamPosition);
                        SetObjectTransform(clam, matrix);
                    }
                    if (fabsf(clamPosition.x) > m_edgeX) {
                        QueueDestroy(world, clam);
                        m_clams.RemoveAt(i);
                        i--;
                    }
                }
            } else if (entry.m_state == TW_Clam::STATE_ON_TAIL) {
                // Follows its pair of tail points
                GameObject* holder = GetObject(entry.m_kite);
                IThink_TW_KitePlayer* kite = GetKite(holder);
                Vector3 point = kite->GetTailPairPosition(entry.m_tailIndex);
                Vector3 direction = kite->GetTailPairDirection(entry.m_tailIndex);
                mover->MoveBy(point - clamPosition);
                if (!IsFlat(direction)) {
                    float turn = 0.017453292f * mover->GetTurnSpeed() * a_dt;
                    RenderMatrix matrix = GetRenderMatrix(clam);
                    Vector3 axis(0.0f, 0.0f, 1.0f);
                    TurnTowards(&matrix.m_matrix, &Vector3(matrix.m_matrix.at),
                                &Vector3(direction.x, direction.y, 0.0f), &axis, turn);
                    RwMatrixOptimize(&matrix.m_matrix, 0);
                    SetObjectTransform(clam, matrix);
                }
            } else if (entry.m_state == TW_Clam::STATE_THROWN) {
                // Falls to the floor, where a runner can collect it
                float floor = 0.1f + GetFloorHeight(IComponent::m_owner, clamPosition.x, clamPosition.z, -20.0f);
                if (clamPosition.y <= floor) {
                    LandClam(&entry, clam);
                } else {
                    entry.m_riseSpeed = entry.m_riseSpeed - m_clamGravity * a_dt;
                    Vector3 velocity(m_clamFallWindFactor * GetWind() + entry.m_speed, entry.m_riseSpeed, 0.0f);
                    Vector3 step = velocity * a_dt;
                    if (clamPosition.y + step.y < floor) {
                        step.y = floor - clamPosition.y;
                    }
                    mover->MoveBy(step);
                    if (TryCollectClam(&clamPosition, clam)) {
                        QueueDestroy(world, clam);
                        m_clams.RemoveAt(i);
                        i--;
                    }
                }
            } else if (entry.m_state == TW_Clam::STATE_ON_GROUND) {
                // Jitters, then is swapped for a new swimming clam that flies away
                float floor = 0.1f + GetFloorHeight(IComponent::m_owner, clamPosition.x, clamPosition.z, -20.0f);
                float jitter = 0.0f;
                float drop = floor - clamPosition.y;
                entry.m_groundTime += a_dt;
                if (entry.m_groundTime > m_clamFlyAwayTime) {
                    entry.m_state = TW_Clam::STATE_FLYING_AWAY;
                    entry.m_riseSpeed = m_clamFlyAwayRise;
                    entry.m_speed = (float)cos(0.5235988f) * Random(m_clamSpeedMin, m_clamSpeedMax);
                    GameObject* old = clam;
                    clam = world->CreateObject("TMP_Clam", 0, room, false);
                    entry.m_object = clam;
                    TW_CallScriptWithObject(clam, "TransferClamProperties", old);
                    QueueDestroy(world, old);
                    RenderMatrix matrix;
                    RenderMatrix tilt;
                    float angle = m_wind > 0.0f ? 1.5707964f : -1.5707964f;
                    SetRotationY(matrix, angle);
                    tilt.SetIdentity();
                    float sine = sin(-0.5235988f);
                    float cosine = cos(-0.5235988f);
                    tilt.m_matrix.up.z = sine;
                    tilt.m_matrix.up.y = cosine;
                    tilt.m_matrix.at.z = cosine;
                    tilt.m_matrix.at.y = -sine;
                    MatrixAppend(&tilt.m_matrix, &matrix.m_matrix);
                    SetPosition(tilt, clamPosition);
                    SetObjectTransform(clam, tilt);
                    otherScript = clam->m_script;
                    script = IComponent::m_owner->m_script;
                    if (otherScript != 0 && script != 0) {
                        if (gmCallScript::BeginObject("OnClamFlyAway", &script->m_table,
                                                      script->GetUserObject(), false)) {
                            gmCallScript::AddParamUser(otherScript->GetUserObject());
                            gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
                            gmCallScript::End();
                        }
                    }
                } else if (entry.m_groundTime > m_clamJitterTime) {
                    if (Random(0.0f, 1.0f) <
                        m_clamJitterChance * ((entry.m_groundTime - m_clamJitterTime) /
                                              (m_clamFlyAwayTime - m_clamJitterTime))) {
                        if (entry.m_speed >= 0.0f) {
                            entry.m_speed = -m_clamJitterSpeed;
                        } else {
                            entry.m_speed = m_clamJitterSpeed;
                        }
                        jitter = entry.m_speed;
                    }
                }
                mover->MoveBy(Vector3(jitter, drop, 0.0f));
                if (TryCollectClam(&clamPosition, clam)) {
                    QueueDestroy(world, clam);
                    m_clams.RemoveAt(i);
                    i--;
                }
            } else if (entry.m_state == TW_Clam::STATE_SCATTERED) {
                // Falls to the floor, where a runner can collect it
                float floor = 0.1f + GetFloorHeight(IComponent::m_owner, clamPosition.x, clamPosition.z, -20.0f);
                if (clamPosition.y <= floor) {
                    LandClam(&entry, clam);
                } else {
                    entry.m_riseSpeed = entry.m_riseSpeed - m_clamGravity * a_dt;
                    Vector3 velocity(m_clamFallWindFactor * GetWind() + entry.m_speed, entry.m_riseSpeed, 0.0f);
                    Vector3 step = velocity * a_dt;
                    if (clamPosition.y + step.y < floor) {
                        step.y = floor - clamPosition.y;
                    }
                    mover->MoveBy(step);
                    if (TryCollectClam(&clamPosition, clam)) {
                        QueueDestroy(world, clam);
                        m_clams.RemoveAt(i);
                        i--;
                    }
                }
            } else if (entry.m_state == TW_Clam::STATE_FLYING_AWAY) {
                // Rises away with the wind, and can be caught again
                if (!TryGrabClam(&entry)) {
                    Vector3 velocity(entry.m_speed * GetWind(), entry.m_riseSpeed, 0.0f);
                    mover->MoveBy(velocity * a_dt);
                    if (m_windTurned) {
                        RenderMatrix matrix;
                        float angle = m_wind > 0.0f ? 1.5707964f : -1.5707964f;
                        SetRotationY(matrix, angle);
                        SetPosition(matrix, clamPosition);
                        SetObjectTransform(clam, matrix);
                    }
                    if (fabsf(clamPosition.x) > m_edgeX || TryCollectClam(&clamPosition, clam)) {
                        QueueDestroy(world, clam);
                        m_clams.RemoveAt(i);
                        i--;
                    }
                }
            }
        } else {
            m_clams.RemoveAt(i);
            i--;
        }
    }
}

static inline IScript* GetScript(GameObject* a_object) {
    return a_object->m_script;
}

// 0x80113984
// Bounces the tumbleweeds along with the wind; one that hits a runner without the kite knocks it
// over. Never: the script turns them off.
void IThink_TW_Manager::UpdateTumbleweeds(float a_dt) {
    IScript* otherScript;
    IScript* script;
    World* world = IComponent::m_owner->m_world;
    const char* room = IComponent::m_owner->m_zones[0]->m_data->m_name;
    if (m_tumbleweedsEnabled) {
        m_tumbleweedTimer -= a_dt;
        if (m_tumbleweedTimer < 0.0f) {
            m_tumbleweedTimer = Random(m_tumbleweedSpawnTimeMin, m_tumbleweedSpawnTimeMax);
            GameObject* tumbleweed = world->CreateObject("TMP_Tumbleweed", 0, room, false);
            TW_Tumbleweed& entry = m_tumbleweeds.AddNew();
            entry.m_object = tumbleweed;
            entry.m_topSpeed = Random(m_tumbleweedSpeedMin, m_tumbleweedSpeedMax);
            entry.m_speed = entry.m_topSpeed;
            entry.m_bounceSpeed = Random(m_tumbleweedBounceMin, m_tumbleweedBounceMax);
            entry.m_riseSpeed = entry.m_bounceSpeed;
            RenderMatrix matrix;
            Vector3 position(m_wind < 0.0f ? m_edgeX - 1.0f : 1.0f - m_edgeX, m_tumbleweedFloorY - 0.001f, 0.0f);
            float angle = m_wind > 0.0f ? 3.1415927f : 0.0f;
            SetRotationY(matrix, angle);
            SetPosition(matrix, position);
            SetObjectTransform(tumbleweed, matrix);
        }
    }
    float speedUp = 3.0f * a_dt;
    for (int i = 0; i < (int)m_tumbleweeds.m_size; i++) {
        TW_Tumbleweed& entry = m_tumbleweeds[i];
        GameObject* tumbleweed = LookUpHandle(entry.m_object);
        if (tumbleweed != 0 && tumbleweed->m_move != 0) {
            IMoveFly* mover = static_cast<IMoveFly*>(tumbleweed->m_move);
            Vector3 tumbleweedPosition = RwPositionOf(tumbleweed);
            // Gets back up to its speed
            if (entry.m_speed < 0.0f) {
                if (entry.m_speed > -entry.m_topSpeed) {
                    entry.m_speed = entry.m_speed - speedUp;
                }
            } else if (entry.m_speed < entry.m_topSpeed) {
                entry.m_speed = entry.m_speed + speedUp;
            }
            float lift = 0.0f;
            if (tumbleweedPosition.y < m_tumbleweedFloorY) {
                // Bounces off the floor
                lift = (0.001f + m_tumbleweedFloorY) - tumbleweedPosition.y;
                entry.m_riseSpeed = m_tumbleweedBounciness * fabsf(entry.m_riseSpeed);
                if (entry.m_riseSpeed < entry.m_bounceSpeed) {
                    entry.m_riseSpeed = entry.m_bounceSpeed;
                }
                otherScript = GetScript(tumbleweed);
                script = GetScript(IComponent::m_owner);
                if (otherScript != 0 && script != 0) {
                    if (gmCallScript::BeginObject("OnTumbleweedBounce", &script->m_table,
                                                  script->GetUserObject(), false)) {
                        gmCallScript::AddParamUser(otherScript->GetUserObject());
                        gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
                        gmCallScript::End();
                    }
                }
            } else {
                entry.m_riseSpeed = entry.m_riseSpeed - a_dt * m_tumbleweedGravity;
            }
            mover->MoveBy(Vector3(entry.m_speed * GetWind() * a_dt, entry.m_riseSpeed * a_dt + lift, 0.0f));
            if (m_windTurned) {
                RenderMatrix matrix;
                float angle = m_wind > 0.0f ? 3.1415927f : 0.0f;
                SetRotationY(matrix, angle);
                SetPosition(matrix, tumbleweedPosition);
                SetObjectTransform(tumbleweed, matrix);
            }
            // Runners it runs into
            for (int j = 0; j < m_playerCount; j++) {
                if (m_players[j]->GetType() == GOT_TW_GROUND_PLAYER) {
                    float dx = m_playerPositions[j].x - tumbleweedPosition.x;
                    float dy = (0.2f + m_playerPositions[j].y) - tumbleweedPosition.y;
                    float dx2 = dx * dx;
                    float dy2 = dy * dy;
                    float distance = sqrtf(dx2 + dy2);
                    if (distance <= m_tumbleweedHitRadius) {
                        IThink_TW_GroundPlayer* runner = (IThink_TW_GroundPlayer*)m_players[j]->m_think;
                        if (!runner->HasKite()) {
                            runner->StartTumble();
                        } else {
                            entry.m_riseSpeed = entry.m_bounceSpeed * m_tumbleweedKickBounce;
                            entry.m_speed = entry.m_speed / 100.0f;
                        }
                    }
                }
            }
            if (fabsf(tumbleweedPosition.x) > m_edgeX) {
                QueueDestroy(world, tumbleweed);
                m_tumbleweeds.RemoveAt(i);
                i--;
            }
        } else {
            m_tumbleweeds.RemoveAt(i);
            i--;
        }
    }
}

// 0x80114458
void IThink_TW_Manager::UpdateJellyfish(float a_dt) {
    World* world = IComponent::m_owner->m_world;
    for (int i = 0; i < (int)m_jellyfish.m_size; i++) {
        TW_Jellyfish& entry = m_jellyfish[i];
        GameObject* jellyfish = GetObject(entry.m_object);
        if (jellyfish != 0 && jellyfish->m_move != 0) {
            IMoveFly* mover = static_cast<IMoveFly*>(jellyfish->m_move);
            Vector3 position = RwPositionOf(jellyfish);
            if (fabsf(position.x) > m_edgeX) {
                QueueDestroy(world, jellyfish);
                m_jellyfish.RemoveAt(i);
                i--;
            } else {
                entry.m_driftTimer -= a_dt;
                if (entry.m_driftTimer <= 0.0f) {
                    // Picks a new offset to drift to
                    entry.m_driftTimer = Random(m_jellyfishDriftTimeMin, m_jellyfishDriftTimeMax);
                    entry.m_driftTarget = Vector3(Random(-m_jellyfishDriftRangeX, m_jellyfishDriftRangeX),
                                                  Random(-m_jellyfishDriftRangeY, m_jellyfishDriftRangeY), 0.0f);
                    entry.m_driftTarget.y =
                        Clamp(position.y + entry.m_driftTarget.y, m_jellyfishMinY, m_jellyfishMaxY) - position.y;
                }
                Vector3 step(0.0f, 0.0f, 0.0f);
                SetNormalized(step, entry.m_driftTarget - entry.m_drift);
                step *= a_dt * m_jellyfishDriftSpeed;
                entry.m_drift += step;
                Vector3 velocity(m_jellyfishWindFactor * GetWind(), 0.0f, 0.0f);
                const Vector3& drift = velocity * a_dt;
                mover->MoveBy(drift + step);
                Vector3 target(position.x + entry.m_speed, position.y, 0.0f);
                mover->SetTarget(&target);
                mover->SetFlags(MOVE_STATE_TO_TARGET);
            }
        } else {
            m_jellyfish.RemoveAt(i);
            i--;
        }
    }
}

// 0x80114A8C
void IThink_TW_Manager::UpdateTimedObjects(float a_dt) {
    World* world = IComponent::m_owner->m_world;
    for (int i = 0; i < (int)m_timedObjects.m_size; i++) {
        TW_TimedObject& entry = m_timedObjects[i];
        GameObject* object = GetObject(entry.m_object);
        if (object != 0) {
            entry.m_timeLeft -= a_dt;
            if (entry.m_timeLeft < 0.0f) {
                QueueDestroy(world, object);
                m_timedObjects.RemoveAt(i);
                i--;
            }
        } else {
            m_timedObjects.RemoveAt(i);
            i--;
        }
    }
}

// 0x80114C70
void IThink_TW_Manager::UpdateDebris(float a_dt) {
    World* world = IComponent::m_owner->m_world;
    const char* room = IComponent::m_owner->m_zones[0]->m_data->m_name;
    if (m_debrisEnabled) {
        m_debrisTimer -= a_dt;
        if (m_debrisTimer < 0.0f) {
            m_debrisTimer = Random(m_debrisSpawnTimeMin, m_debrisSpawnTimeMax);
            GameObject* debris = world->CreateObject("TMP_Debris", 0, room, false);
            TW_Debris& entry = m_debris.AddNew();
            entry.m_object = debris;
            entry.m_speed = Random(m_debrisSpeedMin, m_debrisSpeedMax);
            float spawnY = Random(m_debrisHeightMin, m_debrisHeightMax);
            float spawnZ = Random(-1.0f, 1.0f);
            Vector3 position(1.0f - m_edgeX, spawnY, spawnZ);
            float angle = 3.1415927f;
            if (m_wind < 0.0f) {
                angle = 0.0f;
                position.x = -position.x;
                entry.m_speed = -entry.m_speed;
            }
            Vector3 scale;
            MatrixGetScale(&debris->m_frame->modelling, &scale);
            RenderMatrix matrix;
            matrix.SetIdentity();
            SetScale(matrix, scale);
            RotateY(matrix, angle);
            SetPosition(matrix, position);
            SetObjectTransform(debris, matrix);
        }
    }
    for (int i = 0; i < (int)m_debris.m_size; i++) {
        TW_Debris& entry = m_debris[i];
        GameObject* debris = LookUpHandle(entry.m_object);
        if (debris != 0) {
            RenderMatrix matrix = GetRenderMatrix(debris);
            Vector3 debrisPosition = matrix.m_matrix.pos;
            debrisPosition.x += a_dt * (m_debrisWindFactor * GetWind() + entry.m_speed);
            // Turns round with the wind
            if ((GetWind() > 0.0f && entry.m_speed <= 0.0f) ||
                (GetWind() <= 0.0f && entry.m_speed > 0.0f)) {
                Vector3 scale;
                MatrixGetScale(&matrix.m_matrix, &scale);
                entry.m_speed = -entry.m_speed;
                matrix.SetIdentity();
                SetScale(matrix, scale);
                float angle = GetWind() < 0.0f ? 0.0f : 3.1415927f;
                RotateY(matrix, angle);
            }
            SetPosition(matrix, debrisPosition);
            SetObjectTransform(debris, matrix);
            if (fabsf(debrisPosition.x) > m_edgeX) {
                QueueDestroy(world, debris);
                m_debris.RemoveAt(i);
                i--;
            }
        } else {
            m_debris.RemoveAt(i);
            i--;
        }
    }
}

// 0x801154D4
bool IThink_TW_Manager::Activate() {
    return true;
}

// 0x801154DC
void IThink_TW_Manager::Deactivate() {
}

// 0x801154E0
bool IThink_TW_Manager::TryCollectClam(const Vector3* a_position, GameObject* a_clam) {
    for (int i = 0; i < m_playerCount; i++) {
        if (m_players[i]->GetType() == GOT_TW_GROUND_PLAYER) {
            const Vector3& player = m_playerPositions[i];
            if (1.3f + player.y > a_position->y && fabsf(player.x - a_position->x) < 0.3f) {
                TW_CallScriptWithObject(m_players[i], "OnCollectClam", a_clam);
                return true;
            }
        }
    }
    return false;
}

// 0x801155C0
// The clam is swapped for a still one, hung on the kite's tail
bool IThink_TW_Manager::TryGrabClam(TW_Clam* a_clam) {
    GameObject* clam = GetObject(a_clam->m_object);
    Vector3 position = RwPositionOf(clam);
    int found = -1;
    for (int i = 0; i < m_playerCount; i++) {
        if (m_players[i]->GetType() == GOT_TW_KITE_PLAYER) {
            const Vector3& kitePosition = m_playerPositions[i];
            Vector3 toKite(kitePosition.x - position.x,
                           kitePosition.y + GetKite(m_players[i])->m_catchHeight - position.y, 0.0f);
            if (sqrtf(toKite.x * toKite.x + toKite.y * toKite.y) <= m_clamCatchRadius) {
                IThink_TW_KitePlayer* kite = GetKite(m_players[i]);
                if (kite->m_state == 0 && TakeClam(kite)) {
                    found = i;
                    break;
                }
            }
        }
    }
    if (found >= 0) {
        World* world = IComponent::m_owner->m_world;
        const char* room = IComponent::m_owner->m_zones[0]->m_data->m_name;
        a_clam->m_state = TW_Clam::STATE_ON_TAIL;
        a_clam->m_kite = m_players[found]->m_handle;
        GameObject* still = world->CreateObject("TMP_ClamStill", 0, room, false);
        a_clam->m_object = still;
        TW_CallScriptWithObject(still, "TransferClamProperties", clam);
        QueueDestroy(world, clam);
        IThink_TW_KitePlayer* kite = GetKite(GetObject(a_clam->m_kite));
        a_clam->m_tailIndex = kite->m_clamCount - 1;
        Vector3 point = kite->GetTailPairPosition(a_clam->m_tailIndex);
        const Vector3& direction = kite->GetTailPairDirection(a_clam->m_tailIndex);
        Vector3 heading(direction.x, direction.y, 0.0f);
        if (IsFlat(direction)) {
            heading = Vector3(1.0f, 0.0f, 0.0f);
        } else {
            Normalize(heading);
        }
        RenderMatrix matrix;
        TransformLookAt(reinterpret_cast<Transform*>(&matrix), &point, &(point + heading),
                        &Vector3(0.0f, 1.0f, 0.0f));
        SetPosition(matrix, point);
        SetObjectTransform(still, matrix);
        TW_CallScriptWithObjectAndVector(GetObject(a_clam->m_kite), "OnGrabClam", still, &point.x);
        return true;
    }
    return false;
}

// 0x80115BF0
void IThink_TW_Manager::LandClam(TW_Clam* a_clam, GameObject* a_object) {
    a_clam->m_state = TW_Clam::STATE_ON_GROUND;
    a_clam->m_groundTime = 0.0f;
    {
        IScript* otherScript = a_object->m_script;
        IScript* script = IComponent::m_owner->m_script;
        if (otherScript != 0 && script != 0) {
            if (gmCallScript::BeginObject("OnClamLand", &script->m_table, script->GetUserObject(), false)) {
                gmCallScript::AddParamUser(otherScript->GetUserObject());
                gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
                gmCallScript::End();
            }
        }
    }
}

// 0x80115E84
void IThink_TW_Manager::DropClams(GameObject* a_kite, bool a_crashed, float a_direction) {
    if (a_kite == 0) {
        return;
    }
    IScript* otherScript;
    IScript* script;
    for (int i = 0; i < (int)m_clams.m_size; i++) {
        TW_Clam& entry = m_clams[i];
        if (entry.m_state == TW_Clam::STATE_ON_TAIL && entry.m_kite == a_kite->m_handle) {
            GameObject* clam = GetObject(entry.m_object);
            if (clam != 0) {
                if (a_crashed) {
                    entry.m_state = TW_Clam::STATE_SCATTERED;
                    entry.m_speed = Random(-m_clamThrowSpeed, m_clamThrowSpeed);
                    entry.m_riseSpeed = Random(m_clamScatterRiseMin, m_clamScatterRiseMax);
                } else {
                    entry.m_state = TW_Clam::STATE_THROWN;
                    entry.m_riseSpeed = 3.0f * (4 - entry.m_tailIndex);
                    float extra = 0.0f;
                    float kiteX = RwPositionOf(a_kite).x;
                    if (kiteX < m_throwBoostMinX) {
                        extra = m_clamThrowBoost * (m_throwBoostMinX - kiteX);
                    } else if (kiteX > m_throwBoostMaxX) {
                        extra = m_clamThrowBoost * (kiteX - m_throwBoostMaxX);
                    }
                    entry.m_speed = a_direction * (m_clamThrowSpeed + extra);
                    otherScript = clam->m_script;
                    script = IComponent::m_owner->m_script;
                    if (otherScript != 0 && script != 0) {
                        if (gmCallScript::BeginObject("OnClamDropped", &script->m_table, script->GetUserObject(),
                                                      false)) {
                            gmCallScript::AddParamUser(otherScript->GetUserObject());
                            gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
                            gmCallScript::End();
                        }
                    }
                }
            } else {
                m_clams.RemoveAt(i);
                i--;
            }
        }
    }
}

// 0x80116350
bool IThink_TW_Manager::IsTumbleweedNear(const float* a_position, float a_radius) {
    float wind = GetWind();
    for (int i = 0; i < (int)m_tumbleweeds.m_size; i++) {
        GameObject* tumbleweed = GetObject(m_tumbleweeds[i].m_object);
        if (tumbleweed != 0) {
            float tumbleweedX = RwPositionOf(tumbleweed).x;
            if (((wind < 0.0f && tumbleweedX >= a_position[0]) || (wind >= 0.0f && tumbleweedX < a_position[0])) &&
                fabsf(tumbleweedX - a_position[0]) < m_tumbleweedHitRadius + a_radius) {
                return true;
            }
        }
    }
    return false;
}

// 0x80116450
bool IThink_TW_Manager::FindNearestClam(float* a_position) {
    float nearest = 1000.0f;
    Vector3 from(a_position[0], a_position[1], a_position[2]);
    for (int i = 0; i < (int)m_clams.m_size; i++) {
        TW_Clam& entry = m_clams[i];
        if (entry.m_state == TW_Clam::STATE_THROWN || entry.m_state == TW_Clam::STATE_ON_GROUND) {
            GameObject* clam = GetObject(entry.m_object);
            if (clam != 0) {
                Vector3 clamPosition = RwPositionOf(clam);
                float distance = fabsf(from.x - clamPosition.x);
                if (distance < nearest) {
                    a_position[0] = clamPosition.x;
                    nearest = distance;
                    a_position[1] = clamPosition.y;
                    a_position[2] = clamPosition.z;
                }
            }
        }
    }
    return nearest < 999.0f;
}

// 0x80116518
void IThink_TW_Manager::ManagerCreateJellyfish(Vector3* a_position, float a_speed) {
    if (m_jellyfishEnabled) {
        GameObject* object = IComponent::m_owner;
        Zone* room;
        World* world = object->m_world;
        room = object->m_zones[0];
        GameObject* jellyfish = world->CreateObject("TMP_Jellyfish", 0, room->m_data->m_name, false);
        TW_Jellyfish& entry = m_jellyfish.AddNew();
        entry.m_object = jellyfish;
        entry.m_speed = a_speed;
        entry.m_drift.x = entry.m_drift.y = entry.m_drift.z = 0.0f;
        entry.m_driftTimer = 0.0f;
        entry.m_driftTarget.x = entry.m_driftTarget.y = entry.m_driftTarget.z = 0.0f;
        Vector3 scale;
        MatrixGetScale(&jellyfish->m_frame->modelling, &scale);
        RenderMatrix matrix;
        matrix.SetIdentity();
        SetScale(matrix, scale);
        SetPosition(matrix, *a_position);
        world->MoveObject(jellyfish, room, &matrix.m_matrix);
        IMoveFly* mover = static_cast<IMoveFly*>(jellyfish->m_move);
        mover->SetTopSpeed(fabsf(entry.m_speed));
    }
}

// NULL if the script's object isn't a manager
static inline IThink_TW_Manager* GetScriptManager(gmThread* a_thread) {
    GameObject* object = GetThisObject(a_thread);
    if (object != 0 && object->GetType() == GOT_TW_MANAGER) {
        return static_cast<IThink_TW_Manager*>(object->m_think);
    }
    return 0;
}

// 0x80116720
// TW_ManagerCreateJellyfish(position, speed): a leftover, no script calls it (and the level has no
// "TMP_Jellyfish")
int gmfTW_ManagerCreateJellyfish(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_USER_PARAM(Vector3*, GM_VECTOR3, pos, 0);
    GM_CHECK_FLOAT_PARAM(speed, 1);
    IThink_TW_Manager* manager = GetScriptManager(a_thread);
    if (manager != 0) {
        manager->ManagerCreateJellyfish(pos, speed);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80116854
// TW_ManagerEnableJellyfish(on)
int gmfTW_ManagerEnableJellyfish(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(on, 0);
    IThink_TW_Manager* manager = GetScriptManager(a_thread);
    if (manager != 0) {
        manager->m_jellyfishEnabled = on != 0;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80116924
// TW_ManagerEnableDebris(on)
int gmfTW_ManagerEnableDebris(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(on, 0);
    IThink_TW_Manager* manager = GetScriptManager(a_thread);
    if (manager != 0) {
        manager->m_debrisEnabled = on != 0;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x801169F4
// TW_ManagerEnableClams(on)
int gmfTW_ManagerEnableClams(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(on, 0);
    IThink_TW_Manager* manager = GetScriptManager(a_thread);
    if (manager != 0) {
        manager->m_clamsEnabled = on != 0;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80116AC4
// TW_ManagerEnableTumbleweed(on)
int gmfTW_ManagerEnableTumbleweed(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(on, 0);
    IThink_TW_Manager* manager = GetScriptManager(a_thread);
    if (manager != 0) {
        manager->m_tumbleweedsEnabled = on != 0;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80116B94
// TW_ManagerEnableWindChange(on)
int gmfTW_ManagerEnableWindChange(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(on, 0);
    IThink_TW_Manager* manager = GetScriptManager(a_thread);
    if (manager != 0) {
        manager->m_windChangeEnabled = on != 0;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80116C64
// TW_ManagerGetWindVelocity(): a leftover, no script calls it
int gmfTW_ManagerGetWindVelocity(gmThread* a_thread) {
    IThink_TW_Manager* manager = GetScriptManager(a_thread);
    if (manager != 0) {
        a_thread->PushFloat(manager->GetWind());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

static inline void DestroyClams(IThink_TW_Manager* manager) {
    for (int i = 0; i < (int)manager->m_clams.m_size; i++) {
        GameObject* clam = GetObject(manager->m_clams[i].m_object);
        if (clam != 0) {
            QueueDestroy(g_world, clam);
        }
    }
    manager->m_clams.Resize(0);
}

// 0x80116D50
// TW_DestroyAllClams()
int gmfTW_DestroyAllClams(gmThread* a_thread) {
    IThink_TW_Manager* manager = GetScriptManager(a_thread);
    if (manager != 0) {
        DestroyClams(manager);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80116EF8
void BindTWManagerLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_TW_ManagerLib, ARRAY_SIZE(s_TW_ManagerLib));
}

// The names are real (scripts)
gmFunctionEntry s_TW_ManagerLib[] = {
    {"TW_ManagerCreateJellyfish", gmfTW_ManagerCreateJellyfish},
    {"TW_ManagerEnableJellyfish", gmfTW_ManagerEnableJellyfish},
    {"TW_ManagerEnableDebris", gmfTW_ManagerEnableDebris},
    {"TW_ManagerEnableClams", gmfTW_ManagerEnableClams},
    {"TW_ManagerEnableTumbleweed", gmfTW_ManagerEnableTumbleweed},
    {"TW_ManagerEnableWindChange", gmfTW_ManagerEnableWindChange},
    {"TW_ManagerGetWindVelocity", gmfTW_ManagerGetWindVelocity},
    {"TW_DestroyAllClams", gmfTW_DestroyAllClams},
};
