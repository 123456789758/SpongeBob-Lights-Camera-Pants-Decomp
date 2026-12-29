// Rubble Rabble: The think part of a team's conveyer (IThink_RR_Conveyer): rocks ride its belt from
// both ends to the crusher in the middle; pebbles go through, drop to the lower belt and score,
// bigger rocks jam it (horse apples don't) until the lever ejects them or the hammer breaks them. Also
// the scripts' RR_Conveyer_* functions.
// The file name is made up (the original's isn't known). The script functions' names are real; the
// other names are made up.
#include "game/minigames/jail/rubblerabble/IThink_RR_Conveyer.h"
#include "game/util/RenderMatrix.h"
#include "game/minigames/jail/rubblerabble/IThink_RR_Player.h"
#include "engine/physics/CollisionWorld.h"
#include "engine/physics/CollisionObject.h"
#include "engine/world/World.h"
#include "engine/math/MatrixUtil.h"
#include "engine/memory/EngineHeap.h"
#include "engine/objects/parts/IPfx.h"
#include "game/system/GameObjectType.h"
#include "game/system/CallScriptFunction.h"
#include "engine/macros.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "gmVector3Lib.h"
#include "engine/math/MatrixHelpers.h"
#include <math.h>
#include <new>
#include <stdlib.h>

// 0x80007C74
// The vector's default constructor, inline here (the original never calls it)
inline Vector3::Vector3() {
}

extern "C" RwMatrixTag* RwMatrixOptimize(RwMatrixTag* a_matrix, const void* a_tolerance);

// The think part of the object, or NULL if it isn't a conveyer
static inline IThink_RR_Conveyer* GetConveyerThink(GameObject* a_object) {
    if (a_object == 0) {
        return 0;
    }
    if (a_object->GetType() != GOT_RR_CONVEYER) {
        return 0;
    }
    return (IThink_RR_Conveyer*)a_object->m_think;
}

static inline float AbsDifference(float a_from, float a_to) {
    a_from -= a_to;
    return fabsf(a_from);
}

// 0x8011BED4
// Frees the rock records
IThink_RR_Conveyer::~IThink_RR_Conveyer() {
    if (m_beltRocks.m_size != 0) {
        for (unsigned int i = 0; i < m_beltRocks.m_size; i++) {
            delete m_beltRocks[i];
        }
    }
    m_beltRocks.Clear();
    if (m_lowerRocks.m_size != 0) {
        for (unsigned int i = 0; i < m_lowerRocks.m_size; i++) {
            delete m_lowerRocks[i];
        }
    }
    m_lowerRocks.Clear();
    if (m_debris.m_size != 0) {
        for (unsigned int i = 0; i < m_debris.m_size; i++) {
            delete m_debris[i];
        }
    }
    m_debris.Clear();
}

// 0x8011C0A4
// Makes a conveyer's think part from its object's data
IThink_RR_Conveyer* CreateIThink_RR_Conveyer(GameObject* a_object, IThink_RR_ConveyerData* a_data) {
    IThink_RR_Conveyer* think = (IThink_RR_Conveyer*)MemAlloc(sizeof(IThink_RR_Conveyer), 0);
    new (think) IThink_RR_Conveyer;
    think->SetOwner(a_object);
    think->m_settings.m_leftEndName = a_data->m_leftEndName;
    think->m_settings.m_rightEndName = a_data->m_rightEndName;
    think->m_settings.m_centerName = a_data->m_centerName;
    think->m_settings.m_lowerStartName = a_data->m_lowerStartName;
    think->m_settings.m_lowerEndName = a_data->m_lowerEndName;
    think->m_settings.m_beltSpeed = a_data->m_beltSpeed;
    think->m_settings.m_lowerBeltSpeed = a_data->m_lowerBeltSpeed;
    think->m_settings.m_jamSize = a_data->m_jamSize;
    think->m_settings.unk30 = a_data->unk98;
    think->m_settings.m_leverRange = a_data->m_leverRange;
    think->m_settings.m_hitReach = a_data->m_hitReach;
    think->m_settings.m_shakeX = a_data->m_shakeX;
    think->m_settings.m_shakeY = a_data->m_shakeY;
    think->m_settings.m_shakeZ = a_data->m_shakeZ;
    think->m_settings.m_maxOffsetZ = a_data->m_maxOffsetZ;
    think->m_settings.m_scoreDelay = a_data->m_scoreDelay;
    think->m_jammedRock = 0;
#if FIX_BUGS
    think->m_jamThreadId = GM_INVALID_THREAD;
#endif
    BindRRConveyerLib(g_scriptMachine);
    return think;
}

// 0x8011C27C
void IThink_RR_Conveyer::Release() {
    this->~IThink_RR_Conveyer();
    MemFree(this);
}

// 0x8011C2C0
// Finds the belt's marker objects
bool IThink_RR_Conveyer::Activate() {
    GameObject* leftEnd = IComponent::m_owner->m_world->FindObject(m_settings.m_leftEndName);
    if (leftEnd != 0) {
        const RwV3d& pos = leftEnd->m_frame->modelling.pos;
        m_leftEndX = pos.x;
        m_leftEndY = pos.y;
        m_leftEndZ = pos.z;
    }
    GameObject* rightEnd = IComponent::m_owner->m_world->FindObject(m_settings.m_rightEndName);
    if (rightEnd != 0) {
        const RwV3d& pos = rightEnd->m_frame->modelling.pos;
        m_rightEndX = pos.x;
        m_rightEndY = pos.y;
        m_rightEndZ = pos.z;
    }
    GameObject* center = IComponent::m_owner->m_world->FindObject(m_settings.m_centerName);
    if (center != 0) {
        const RwV3d& pos = center->m_frame->modelling.pos;
        m_centerX = pos.x;
        m_centerY = pos.y;
        m_centerZ = pos.z;
    }
    GameObject* lowerStart = IComponent::m_owner->m_world->FindObject(m_settings.m_lowerStartName);
    if (lowerStart != 0) {
        const RwV3d& pos = lowerStart->m_frame->modelling.pos;
        m_lowerStartX = pos.x;
        m_lowerStartY = pos.y;
        m_lowerStartZ = pos.z;
    }
    GameObject* lowerEnd = IComponent::m_owner->m_world->FindObject(m_settings.m_lowerEndName);
    if (lowerEnd != 0) {
        const RwV3d& pos = lowerEnd->m_frame->modelling.pos;
        m_lowerEndX = pos.x;
        m_lowerEndY = pos.y;
        m_lowerEndZ = pos.z;
    }
    return true;
}

// 0x8011C3F0
void IThink_RR_Conveyer::Update(float a_dt) {
    UpdateBeltRocks(a_dt);
    UpdateLowerRocks(a_dt);
    UpdateDebris(a_dt);
}

// 0x8011C440
// Adds one of the two players who work at this conveyer
void IThink_RR_Conveyer::AddPlayer(GameObject* a_player) {
    if (m_settings.m_playerCount < ARRAY_SIZE(m_settings.m_players)) {
        m_settings.m_players[m_settings.m_playerCount] = a_player;
        m_settings.m_playerCount++;
    }
}

// 0x8011C490
// The conveyer's other player than a_player
GameObject* IThink_RR_Conveyer::GetOtherPlayer(GameObject* a_player) {
    GameObject* first = LookUpHandle(m_settings.m_players[0]);
    if (first != a_player) {
        return first;
    }
    return LookUpHandle(m_settings.m_players[1]);
}

// 0x8011C4FC
// Moves the rocks along the belt towards the crusher. Pebbles that reach it go through to the lower
// belt, bigger rocks jam it (horse apples don't), and rocks reaching a jammed one are smashed.
void IThink_RR_Conveyer::UpdateBeltRocks(float a_dt) {
    for (int i = 0; i < (int)m_beltRocks.m_size; i++) {
        RR_Rock* rock = m_beltRocks[i];
        rock->m_hasLanded = false;
        GameObject* object = LookUpHandle(rock->m_object);
        if (object != 0) {
            if (rock != m_jammedRock) {
                RenderMatrix matrix = GetRenderMatrix(object);
                TransformRemoveScale(reinterpret_cast<Transform*>(&matrix), 0);
                Vector3 pos(rock->m_size, rock->m_size, rock->m_size);
                ScaleAxes(matrix.m_matrix, pos);
                pos = matrix.m_matrix.pos;
                bool landed = false;
                rock->m_velocity.y += -12.0f * a_dt;
                if (rock->m_velocity.y <= 0.0f) {
                    // Falling: looks for the belt under it
                    Vector3 from(pos.x, pos.y, pos.z);
                    pos += rock->m_velocity * a_dt;
                    from.y += 2.0f;
                    CollisionHit hit;
                    CollisionWorld* collision = object->m_world->m_collisionWorld;
                    if (collision != 0 &&
                        collision->CastSegment(&from, &pos, &hit, GROUP_OBJECT, (unsigned int)object->m_zones[0])) {
                        landed = true;
                        pos = hit.m_point;
                        rock->m_velocity.x = 0.0f;
                        rock->m_velocity.y = 0.0f;
                        rock->m_velocity.z = 0.0f;
                        rock->m_hasLanded = true;
                    }
                } else {
                    pos += rock->m_velocity * a_dt;
                }
                if (rock->m_size > m_settings.m_jamSize) {
                    pos.z = m_leftEndZ + rock->m_offsetZ;
                }
                if (landed) {
                    // On the belt: carried towards the crusher from either end
                    if (pos.x < m_centerX) {
                        if (m_jammedRock != 0 && pos.x + rock->m_size > m_centerX - m_jammedRock->m_size) {
                            IScript* script = GetScriptOf(object);
                            if (script != 0) {
                                if (gmCallScript::BeginObject("OnSmashedByCrusher", &script->m_table,
                                                              script->GetUserObject(), false)) {
                                    gmCallScript::Thread()->m_user = (int)object;
                                    gmCallScript::End();
                                }
                            }
                            continue;
                        }
                        pos.x += a_dt * (m_settings.m_beltSpeed * m_settings.m_speedMultiplier);
                        if (pos.x >= m_centerX) {
                            if (rock->m_size > m_settings.m_jamSize) {
                                IScript* rockScript = GetScriptOf(object);
                                bool isHorseApple = rock->m_isHorseApple;
                                if (rockScript != 0) {
                                    if (gmCallScript::BeginObject("OnJamming", &rockScript->m_table,
                                                                  rockScript->GetUserObject(), false)) {
                                        gmCallScript::Thread()->m_user = (int)object;
                                        gmCallScript::End();
                                    }
                                }
                                if (!isHorseApple) {
                                    m_jammedRock = rock;
                                    IScript* script = IComponent::m_owner->m_script;
                                    if (script != 0) {
                                        if (gmCallScript::BeginObject("OnJammed", &script->m_table,
                                                                      script->GetUserObject(), false)) {
                                            gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
                                            if (rockScript != 0) {
                                                gmCallScript::AddParamUser(rockScript->GetUserObject());
                                            } else {
                                                gmCallScript::AddParamNull();
                                            }
                                            gmCallScript::AddParamFloat(rock->m_size);
#if FIX_BUGS
                                            // taken before End(): the thread may still be waiting when it returns
                                            m_jamThreadId = gmCallScript::Thread()->GetId();
#endif
                                            gmCallScript::End();
                                        }
                                    }
                                    continue;
                                }
                            } else {
                                IScript* script = IComponent::m_owner->m_script;
                                if (script != 0) {
                                    if (gmCallScript::BeginObject("OnScore", &script->m_table,
                                                                  script->GetUserObject(), false)) {
                                        gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
                                        IScript* rockScript =
                                            GetScriptOf(object);
                                        if (rockScript != 0) {
                                            gmCallScript::AddParamUser(rockScript->GetUserObject());
                                        } else {
                                            gmCallScript::AddParamNull();
                                        }
                                        gmCallScript::AddParamFloat(rock->m_size);
                                        gmCallScript::End();
                                    }
                                }
                                pos.x = m_centerX;
                                m_beltRocks.RemoveAt(i);
                                i--;
                                rock->m_scoreDelay = m_settings.m_scoreDelay;
                                m_lowerRocks.Add(rock);
                                rock->m_velocity.x = RandRange(-2.0f, 2.0f);
                            }
                        }
                    } else {
                        pos.x -= a_dt * (m_settings.m_beltSpeed * m_settings.m_speedMultiplier);
                        if (m_jammedRock != 0 && pos.x - rock->m_size < m_centerX + m_jammedRock->m_size) {
                            IScript* script = GetScriptOf(object);
                            if (script != 0) {
                                if (gmCallScript::BeginObject("OnSmashedByCrusher", &script->m_table,
                                                              script->GetUserObject(), false)) {
                                    gmCallScript::Thread()->m_user = (int)object;
                                    gmCallScript::End();
                                }
                            }
                            continue;
                        }
                        if (pos.x <= m_centerX) {
                            if (rock->m_size > m_settings.m_jamSize) {
                                IScript* rockScript = GetScriptOf(object);
                                bool isHorseApple = rock->m_isHorseApple;
                                if (rockScript != 0) {
                                    if (gmCallScript::BeginObject("OnJamming", &rockScript->m_table,
                                                                  rockScript->GetUserObject(), false)) {
                                        gmCallScript::Thread()->m_user = (int)object;
                                        gmCallScript::End();
                                    }
                                }
                                if (!isHorseApple) {
                                    m_jammedRock = rock;
                                    IScript* script = IComponent::m_owner->m_script;
                                    if (script != 0) {
                                        if (gmCallScript::BeginObject("OnJammed", &script->m_table,
                                                                      script->GetUserObject(), false)) {
                                            gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
                                            if (rockScript != 0) {
                                                gmCallScript::AddParamUser(rockScript->GetUserObject());
                                            } else {
                                                gmCallScript::AddParamNull();
                                            }
                                            gmCallScript::AddParamFloat(rock->m_size);
#if FIX_BUGS
                                            // taken before End(): the thread may still be waiting when it returns
                                            m_jamThreadId = gmCallScript::Thread()->GetId();
#endif
                                            gmCallScript::End();
                                        }
                                    }
                                    continue;
                                }
                            } else {
                                IScript* script = IComponent::m_owner->m_script;
                                if (script != 0) {
                                    if (gmCallScript::BeginObject("OnScore", &script->m_table,
                                                                  script->GetUserObject(), false)) {
                                        gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
                                        IScript* rockScript =
                                            GetScriptOf(object);
                                        if (rockScript != 0) {
                                            gmCallScript::AddParamUser(rockScript->GetUserObject());
                                        } else {
                                            gmCallScript::AddParamNull();
                                        }
                                        gmCallScript::AddParamFloat(rock->m_size);
                                        gmCallScript::End();
                                    }
                                }
                                pos.x = m_centerX;
                                m_beltRocks.RemoveAt(i);
                                i--;
                                rock->m_scoreDelay = m_settings.m_scoreDelay;
                                m_lowerRocks.Add(rock);
                                rock->m_velocity.x = RandRange(-2.0f, 2.0f);
                            }
                        }
                    }
                }
                SetPosition(matrix, pos);
                SetObjectTransform(object, matrix);
            } else {
                // The jammed rock shakes in the crusher
                float shakeX = RandRange(-m_settings.m_shakeX, m_settings.m_shakeX);
                float shakeY = RandRange(0.0f, m_settings.m_shakeY);
                float shakeZ = RandRange(-m_settings.m_shakeZ, m_settings.m_shakeZ);
                RenderMatrix matrix = GetRenderMatrix(object);
                TransformRemoveScale(reinterpret_cast<Transform*>(&matrix), 0);
                ScaleAxes(matrix.m_matrix, Vector3(rock->m_size, rock->m_size, rock->m_size));
                SetPosition(matrix, Vector3(m_centerX + shakeX, m_centerY + shakeY, m_centerZ + shakeZ));
                SetObjectTransform(object, matrix);
                rock->m_hasLanded = true;
            }
        } else {
            delete rock;
            m_beltRocks.RemoveAt(i);
            i--;
        }
    }
}

// 0x8011E0B8
// Moves the pebbles that went through: they fall onto the lower belt, score after the delay, ride to
// its end and are destroyed
void IThink_RR_Conveyer::UpdateLowerRocks(float a_dt) {
    float gravity = -12.0f * a_dt;
    for (int i = 0; i < (int)m_lowerRocks.m_size; i++) {
        RR_Rock* rock = m_lowerRocks[i];
        rock->m_hasLanded = false;
        GameObject* object = LookUpHandle(rock->m_object);
        if (object != 0) {
            RenderMatrix matrix = GetRenderMatrix(object);
            TransformRemoveScale(reinterpret_cast<Transform*>(&matrix), 0);
            ScaleAxes(matrix.m_matrix, Vector3(rock->m_size, rock->m_size, rock->m_size));
            Vector3 pos(matrix.m_matrix.pos);
            bool landed = false;
            rock->m_velocity.y += gravity;
            pos += rock->m_velocity * a_dt;
            if (pos.y < m_lowerStartY) {
                pos.y = m_lowerStartY;
                landed = true;
                rock->m_velocity.x = 0.0f;
                rock->m_velocity.y = 0.0f;
                rock->m_velocity.z = 0.0f;
            }
            if (landed) {
                rock->m_hasLanded = true;
                if (rock->m_scoreDelay > 0.0f) {
                    rock->m_scoreDelay -= a_dt;
                    if (rock->m_scoreDelay <= 0.0f) {
                        IScript* script = IComponent::m_owner->m_script;
                        if (script != 0) {
                            if (gmCallScript::BeginObject("OnDelayedScore", &script->m_table,
                                                          script->GetUserObject(), false)) {
                                gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
                                IScript* rockScript = object->m_script;
                                if (rockScript != 0) {
                                    gmCallScript::AddParamUser(rockScript->GetUserObject());
                                } else {
                                    gmCallScript::AddParamNull();
                                }
                                gmCallScript::AddParamFloat(rock->m_size);
                                gmCallScript::End();
                            }
                        }
                    }
                }
                if (pos.z < m_lowerEndZ) {
                    pos.z += a_dt * (m_settings.m_lowerBeltSpeed * m_settings.m_speedMultiplier);
                } else {
                    object->Destroy();
                    delete rock;
                    m_lowerRocks.RemoveAt(i);
                    i--;
                    continue;
                }
            }
            SetPosition(matrix, pos);
            SetObjectTransform(object, matrix);
        } else {
            delete rock;
            m_lowerRocks.RemoveAt(i);
            i--;
        }
    }
}

// 0x8011E700
// Moves the debris thrown off smashed rocks, telling a piece's script when it lands
void IThink_RR_Conveyer::UpdateDebris(float a_dt) {
    float gravity = -12.0f * a_dt;
    for (int i = 0; i < (int)m_debris.m_size; i++) {
        RR_Rock* rock = m_debris[i];
        rock->m_hasLanded = false;
        GameObject* object = LookUpHandle(rock->m_object);
        if (object != 0) {
            RenderMatrix matrix = GetRenderMatrix(object);
            TransformRemoveScale(reinterpret_cast<Transform*>(&matrix), 0);
            Vector3 pos(rock->m_size, rock->m_size, rock->m_size);
            ScaleAxes(matrix.m_matrix, pos);
            pos = matrix.m_matrix.pos;
            rock->m_velocity.y += gravity;
            if (rock->m_velocity.y <= 0.0f) {
                // Falling: looks for the belt under it
                Vector3 from(pos.x, pos.y, pos.z);
                pos += rock->m_velocity * a_dt;
                from.y += 2.0f;
                CollisionHit hit;
                CollisionWorld* collision = object->m_world->m_collisionWorld;
                if (collision != 0 &&
                    collision->CastSegment(&from, &pos, &hit, GROUP_OBJECT, (unsigned int)object->m_zones[0])) {
                    pos = hit.m_point;
                    rock->m_velocity.x = 0.0f;
                    rock->m_velocity.y = 0.0f;
                    rock->m_velocity.z = 0.0f;
                    IScript* script = object->m_script;
                    if (script != 0) {
                        if (gmCallScript::BeginObject("OnFlyOffBeltBounce", &script->m_table,
                                                      script->GetUserObject(), false)) {
                            gmCallScript::Thread()->m_user = (int)object;
                            gmCallScript::End();
                        }
                    }
                }
            } else {
                pos += rock->m_velocity * a_dt;
            }
            SetPosition(matrix, pos);
            SetObjectTransform(object, matrix);
        }
    }
}

// 0x8011EC18
// A player's swing: every rock lying on the belt in reach gets OnPlayerHit (or
// OnPlayerHitWhenJammed) with a_force; with none, the conveyer's OnHitBelt
void IThink_RR_Conveyer::HitRocks(GameObject* a_player, float a_force) {
    bool hit = false;
    float playerX = a_player->m_frame->modelling.pos.x;
    //! @bug: a script can take a rock off m_beltRocks while this loop runs (a horse apple's
    //! OnPlayerHit does at once). RemoveAt moves the last rock into its place and i++ passes it by,
    //! so the swing doesn't test that rock, even if it's in reach.
    for (int i = 0; i < (int)m_beltRocks.m_size; i++) {
        RR_Rock* rock = m_beltRocks[i];
        if (rock->m_hasLanded) {
            GameObject* object = LookUpHandle(rock->m_object);
            if (object == 0) {
                continue;
            }
            float distance = PositionOf(object).x - playerX;
            if (rock->m_velocity.y < 0.000001f && fabsf(distance) <= rock->m_size + m_settings.m_hitReach) {
                hit = true;
                IScript* script = object->m_script;
                if (script != 0) {
                    if (rock == m_jammedRock) {
                        if (gmCallScript::BeginObject("OnPlayerHitWhenJammed", &script->m_table,
                                                      script->GetUserObject(), false)) {
                            gmCallScript::Thread()->m_user = (int)object;
                            IScript* playerScript = a_player->m_script;
                            if (playerScript != 0) {
                                gmCallScript::AddParamUser(playerScript->GetUserObject());
                            } else {
                                gmCallScript::AddParamNull();
                            }
                            gmCallScript::AddParamFloat(a_force);
                            gmCallScript::End();
                        }
                    } else {
                        if (gmCallScript::BeginObject("OnPlayerHit", &script->m_table,
                                                      script->GetUserObject(), false)) {
                            gmCallScript::Thread()->m_user = (int)object;
                            IScript* playerScript = a_player->m_script;
                            if (playerScript != 0) {
                                gmCallScript::AddParamUser(playerScript->GetUserObject());
                            } else {
                                gmCallScript::AddParamNull();
                            }
                            gmCallScript::AddParamFloat(a_force);
                            gmCallScript::End();
                        }
                    }
                }
#if FIX_BUGS
                // The script took this rock off the belt: test the one moved into its place
                if (i < (int)m_beltRocks.m_size && m_beltRocks[i] != rock) {
                    i--;
                }
#endif
            }
        }
    }
    if (!hit) {
        IScript* script = IComponent::m_owner->m_script;
        if (gmCallScript::BeginObject("OnHitBelt", &script->m_table, script->GetUserObject(), false)) {
            gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
            IScript* playerScript = a_player->m_script;
            if (playerScript != 0) {
                gmCallScript::AddParamUser(playerScript->GetUserObject());
            } else {
                gmCallScript::AddParamNull();
            }
            gmCallScript::End();
        }
    }
}

// 0x8011F564
// Whether a horse apple is in reach of a_player's hammer
bool IThink_RR_Conveyer::IsHorseAppleInReach(GameObject* a_player) {
    float playerX = PositionOf(a_player).x;
    for (int i = 0; i < (int)m_beltRocks.m_size; i++) {
        RR_Rock* rock = m_beltRocks[i];
        if (rock->m_isHorseApple) {
            GameObject* object = LookUpHandle(rock->m_object);
            if (object != 0) {
                float distance = PositionOf(object).x;
                distance -= playerX;
                if (fabsf(distance) <= rock->m_size + m_settings.m_hitReach) {
                    return true;
                }
            }
        }
    }
    return false;
}

// 0x8011F618
// Whether a rock is jammed and a_player is near enough the crusher to pull the lever
bool IThink_RR_Conveyer::CanPullLever(GameObject* a_player) {
    if (m_jammedRock != 0 && AbsDifference(a_player->m_frame->modelling.pos.x, m_centerX) < m_settings.m_leverRange) {
        return true;
    }
    return false;
}

// 0x8011F658
// Where a_player stands to pull the lever: their position at the crusher's x
void IThink_RR_Conveyer::GetLeverPosition(GameObject* a_player, Vector3* a_position) {
    const RwV3d& pos = a_player->m_frame->modelling.pos;
    a_position->x = pos.x;
    a_position->y = pos.y;
    a_position->z = pos.z;
    a_position->x = m_centerX;
}

// 0x8011F680
// The lever: tells the jammed rock's script to eject it (it flies off and is destroyed 30 frames
// later)
//! @bug: the conveyer's OnJammed script starts a camera shake, which can wait for its track to
//! load, and then asks where the rock is on the screen. If the rock is ejected here, or broken by the
//! hammer (OnPlayerHitWhenJammed), and destroyed during that wait, the game crashes: see the @bug in
//! gmfSBLevelGetScreenPos (SBLevel.cpp).
void IThink_RR_Conveyer::CallOnEjected() {
    if (m_jammedRock != 0) {
        GameObject* rock = LookUpHandle(m_jammedRock->m_object);
        if (rock != 0) {
            IScript* script = rock->m_script;
            if (script != 0) {
                if (gmCallScript::BeginObject("OnEjected", &script->m_table, script->GetUserObject(),
                                              false)) {
                    gmCallScript::Thread()->m_user = (int)rock;
                    gmCallScript::End();
                }
            }
        }
    }
}

// 0x8011F8F4
// The rock a computer player should go for (NULL if none): one big enough to jam, near the crusher and
// large (a_sizeWeight weighs size against distance), away from the other player. Also gives the
// rock's speed along the belt.
GameObject* IThink_RR_Conveyer::FindBestRock(GameObject* a_player, GameObject* a_otherPlayer, float* a_rockSpeed,
                                             float a_sizeWeight) {
    float left = m_leftEndX;
    float right = m_rightEndX;
    GameObject* best = 0;
    float otherX = 0.0f;
    IThink_RR_Player* otherThink = 0;
    if (a_otherPlayer != 0) {
        otherThink = (IThink_RR_Player*)a_otherPlayer->m_think;
        otherX = a_otherPlayer->m_frame->modelling.pos.x;
    }
    float rockX;
    float distanceWeight;
    float bestScore = 1000.0f;
    distanceWeight = 1.0f - a_sizeWeight;
    for (unsigned int i = 0; i < m_beltRocks.m_size; i++) {
        RR_Rock* rock = m_beltRocks.m_data[i];
        if (!rock->m_isHorseApple) {
            GameObject* object = LookUpHandle(rock->m_object);
            if (object != 0) {
                rockX = object->m_frame->modelling.pos.x;
                if (rock->m_size > m_settings.m_jamSize && rockX > left && rockX < right) {
                    float distance = fabsf(rockX - m_centerX);
                    float distancePerSize = distance / rock->m_size;
                    float score = distance * distanceWeight + distancePerSize * a_sizeWeight;
                    if (a_otherPlayer != 0 && fabsf(otherX - rockX) < 0.85f && !otherThink->m_motion.m_isYielding) {
                        score = 1000.0f;
                    }
                    if (score < bestScore) {
                        bestScore = score;
                        best = object;
                        *a_rockSpeed = m_settings.m_beltSpeed * m_settings.m_speedMultiplier;
                        if (rockX > m_centerX) {
                            *a_rockSpeed *= -1.0f;
                        }
                        if (rock == m_jammedRock) {
                            *a_rockSpeed = 0.0f;
                        }
                    }
                }
            }
        }
    }
    return best;
}

// 0x8011FA64
// RR_Conveyer_RegisterRock(rock, size, [isDebris], [isHorseApple]): puts a rock on the belt, or a
// piece of debris in flight
int gmfRR_Conveyer_RegisterRock(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    IThink_RR_Conveyer* conveyer = GetConveyerThink(object);
    if (conveyer == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_USER_PARAM(GameObject*, GM_GAMEOBJECT, rockObject, 0);
    float size;
    switch (a_thread->ParamType(1)) {
        case GM_FLOAT:
            size = a_thread->Param(1).m_value.m_float;
            break;
        case GM_INT:
            size = (float)a_thread->Param(1).m_value.m_int;
            break;
        default:
            return GM_EXCEPTION;
    }
    GM_INT_PARAM(isDebris, 2, 0);
    GM_INT_PARAM(isHorseApple, 3, 0);
    if (rockObject != 0) {
        RR_Rock* rock = new RR_Rock;
        rock->m_object = rockObject;
        rock->m_size = size;
        rock->m_offsetZ = RandRange(-conveyer->m_settings.m_maxOffsetZ, conveyer->m_settings.m_maxOffsetZ);
        if (isDebris == 0) {
            conveyer->m_beltRocks.Add(rock);
        } else {
            conveyer->m_debris.Add(rock);
        }
        if (isHorseApple != 0) {
            rock->m_isHorseApple = true;
        }
        RenderMatrix matrix = GetRenderMatrix(rockObject);
        TransformRemoveScale(reinterpret_cast<Transform*>(&matrix), 0);
        ScaleAxes(matrix.m_matrix, Vector3(size, size, size));
        RwMatrixOptimize(&matrix.m_matrix, 0);
        SetObjectTransform(rockObject, matrix);
    }
    return GM_OK;
}

// 0x8011FE6C
// RR_Conveyer_UnregisterRock(rock): takes a rock off the conveyer's lists; taking the jammed one
// off calls the conveyer's OnUnjammed
int gmfRR_Conveyer_UnregisterRock(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    IThink_RR_Conveyer* conveyer = GetConveyerThink((GameObject*)a_thread->ThisUser_NoChecks());
    if (conveyer == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_USER_PARAM(GameObject*, GM_GAMEOBJECT, rockObject, 0);
    unsigned int beltCount = conveyer->m_beltRocks.m_size;
    unsigned int i;
    for (i = 0; i < beltCount; i++) {
        RR_Rock* rock = conveyer->m_beltRocks.m_data[i];
        if (LookUpHandle(rock->m_object) == rockObject) {
            if (rock == conveyer->m_jammedRock) {
                conveyer->m_jammedRock = 0;
                //! @bug: the jammed rock can be taken off while the conveyer's OnJammed script still waits
                //! for the camera shake's track to load. OnUnjammed then runs first, and OnJammed goes on
                //! after it: it stops the crushers and moves the lever again, and if the rock isn't
                //! destroyed yet, starts the screen flash and the alarms. All that stays until the next jam
                //! is cleared. (With the rock destroyed, the game can crash instead: see CallOnEjected.)
#if FIX_BUGS
                // ends OnJammed, which has done nothing yet while it waits (an ended thread's id finds
                // nothing)
                if (conveyer->m_jamThreadId != a_thread->GetId()) {
                    a_thread->GetMachine()->KillThread(conveyer->m_jamThreadId);
                }
#endif
                IScript* script = conveyer->IComponent::m_owner->m_script;
                if (script != 0) {
                    if (gmCallScript::BeginObject("OnUnjammed", &script->m_table,
                                                  script->GetUserObject(), false)) {
                        gmCallScript::Thread()->m_user = (int)conveyer->IComponent::m_owner;
                        gmCallScript::End();
                    }
                }
            }
            conveyer->m_beltRocks.RemoveAt(i);
            delete rock;
            return GM_OK;
        }
    }
    unsigned int lowerCount = conveyer->m_lowerRocks.m_size;
    for (i = 0; i < lowerCount; i++) {
        RR_Rock* rock = conveyer->m_lowerRocks.m_data[i];
        if (LookUpHandle(rock->m_object) == rockObject) {
            conveyer->m_lowerRocks.RemoveAt(i);
            delete rock;
            return GM_OK;
        }
    }
    unsigned int debrisCount = conveyer->m_debris.m_size;
    for (i = 0; i < debrisCount; i++) {
        RR_Rock* rock = conveyer->m_debris.m_data[i];
        if (LookUpHandle(rock->m_object) == rockObject) {
            conveyer->m_debris.RemoveAt(i);
            delete rock;
            return GM_OK;
        }
    }
    return GM_OK;
}

// 0x8012032C
// RR_Conveyer_ApplyImpulseToRock(rock, impulse): adds impulse to a rock's velocity
int gmfRR_Conveyer_ApplyImpulseToRock(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_USER_PARAM(GameObject*, GM_GAMEOBJECT, rockObject, 0);
    GM_CHECK_USER_PARAM(Vector3*, GM_VECTOR3, impulse, 1);
    IThink_RR_Conveyer* conveyer = GetConveyerThink((GameObject*)a_thread->ThisUser_NoChecks());
    if (conveyer == 0) {
        return GM_EXCEPTION;
    }
    unsigned int beltCount = conveyer->m_beltRocks.m_size;
    for (unsigned int i = 0; i < beltCount; i++) {
        RR_Rock* rock = conveyer->m_beltRocks.m_data[i];
        if (LookUpHandle(rock->m_object) == rockObject) {
            rock->m_velocity += *impulse;
            return GM_OK;
        }
    }
    unsigned int debrisCount = conveyer->m_debris.m_size;
    for (unsigned int i = 0; i < debrisCount; i++) {
        RR_Rock* rock = conveyer->m_debris.m_data[i];
        if (LookUpHandle(rock->m_object) == rockObject) {
            rock->m_velocity += *impulse;
            return GM_OK;
        }
    }
    return GM_OK;
}

// 0x80120544
// RR_Conveyer_GetRockVelocity(rock): the velocity of a rock on the belt (the belt's, if it has landed)
int gmfRR_Conveyer_GetRockVelocity(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_USER_PARAM(GameObject*, GM_GAMEOBJECT, rockObject, 0);
    IThink_RR_Conveyer* conveyer = GetConveyerThink((GameObject*)a_thread->ThisUser_NoChecks());
    if (conveyer == 0) {
        return GM_EXCEPTION;
    }
    float velocity[3];
    velocity[0] = 0.0f;
    velocity[1] = 0.0f;
    velocity[2] = 0.0f;
    unsigned int count = conveyer->m_beltRocks.m_size;
    for (unsigned int i = 0; i < count; i++) {
        RR_Rock* rock = conveyer->m_beltRocks.m_data[i];
        GameObject* object = LookUpHandle(rock->m_object);
        if (object == rockObject) {
            if (rock->m_hasLanded) {
                const RwV3d& pos = object->m_frame->modelling.pos;
                velocity[0] = pos.x;
                velocity[1] = pos.y;
                velocity[2] = pos.z;
                if (velocity[0] < conveyer->m_centerX) {
                    velocity[0] = conveyer->m_settings.m_beltSpeed * conveyer->m_settings.m_speedMultiplier;
                    velocity[1] = 0.0f;
                    velocity[2] = 0.0f;
                } else {
                    velocity[0] = -conveyer->m_settings.m_beltSpeed * conveyer->m_settings.m_speedMultiplier;
                    velocity[1] = 0.0f;
                    velocity[2] = 0.0f;
                }
            } else {
                velocity[0] = rock->m_velocity.x;
                velocity[1] = rock->m_velocity.y;
                velocity[2] = rock->m_velocity.z;
            }
            break;
        }
    }
    gmVector3_Push(a_thread, velocity);
    return GM_OK;
}

// 0x8012072C
// RR_Conveyer_SetBeltSpeedMultiplier(multiplier): scales both belts' speeds
int gmfRR_Conveyer_SetBeltSpeedMultiplier(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_FLOAT_PARAM(multiplier, 0);
    IThink_RR_Conveyer* conveyer = GetConveyerThink((GameObject*)a_thread->ThisUser_NoChecks());
    if (conveyer == 0) {
        return GM_EXCEPTION;
    }
    conveyer->m_settings.m_speedMultiplier = multiplier;
    return GM_OK;
}

// 0x80120838
// RR_Conveyer_AppleCloud(apple, range): this conveyer's characters within range of the horse apple
// along the belt start choking
int gmfRR_Conveyer_AppleCloud(gmThread* a_thread) {
    float appleX;
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_USER_PARAM(GameObject*, GM_GAMEOBJECT, apple, 0);
    GM_CHECK_FLOAT_PARAM(range, 1);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    IThink_RR_Conveyer* conveyer = GetConveyerThink(object);
    if (conveyer == 0) {
        return GM_EXCEPTION;
    }
    appleX = apple->m_frame->modelling.pos.x;
    for (int i = 0; i < conveyer->m_settings.m_playerCount; i++) {
        GameObject* player = LookUpHandle(conveyer->m_settings.m_players[i]);
        if (player != 0 && fabsf(player->m_frame->modelling.pos.x - appleX) < range &&
            player->GetType() == GOT_RR_PLAYER) {
            ((IThink_RR_Player*)player->m_think)->SetState(IThink_RR_Player::STATE_CHOKE);
        }
    }
    return GM_OK;
}

// 0x80120A18
// RR_Conveyer_SetScoreDelayTimer(time): how long a pebble waits on the lower belt before it scores
int gmfRR_Conveyer_SetScoreDelayTimer(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_FLOAT_PARAM(time, 0);
    IThink_RR_Conveyer* conveyer = GetConveyerThink((GameObject*)a_thread->ThisUser_NoChecks());
    if (conveyer == 0) {
        return GM_EXCEPTION;
    }
    conveyer->m_settings.m_scoreDelay = time;
    return GM_OK;
}

gmFunctionEntry s_RR_ConveyerLib[] = {
    {"RR_Conveyer_RegisterRock", gmfRR_Conveyer_RegisterRock},
    {"RR_Conveyer_UnregisterRock", gmfRR_Conveyer_UnregisterRock},
    {"RR_Conveyer_ApplyImpulseToRock", gmfRR_Conveyer_ApplyImpulseToRock},
    {"RR_Conveyer_GetRockVelocity", gmfRR_Conveyer_GetRockVelocity},
    {"RR_Conveyer_SetBeltSpeedMultiplier", gmfRR_Conveyer_SetBeltSpeedMultiplier},
    {"RR_Conveyer_AppleCloud", gmfRR_Conveyer_AppleCloud},
    {"RR_Conveyer_SetScoreDelayTimer", gmfRR_Conveyer_SetScoreDelayTimer},
};

// 0x80120B24
// Registers the script functions
void BindRRConveyerLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_RR_ConveyerLib, ARRAY_SIZE(s_RR_ConveyerLib));
}
