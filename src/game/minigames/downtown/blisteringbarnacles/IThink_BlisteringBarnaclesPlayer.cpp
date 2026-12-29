// Blistering Barnacles: a player on the plank: walking, pulling at the pulley ropes and scraping the
// wall, by pad or as a bot, which goes after barnacles in its reach and levels the plank.
// The file name is made up (the original's isn't known). The BlisteringBarnaclesPlayer_ name is real
// (scripts), the rest made up.
#include "game/minigames/downtown/blisteringbarnacles/IThink_BlisteringBarnaclesPlayer.h"
#include "game/minigames/downtown/blisteringbarnacles/IThink_BB_Plank.h"
#include "game/UnlockIds.h"
#include "engine/math/Vector3Normalize.h"
#include "engine/input/Gamepad.h"
#include "engine/objects/parts/Module.h"
#include "engine/objects/parts/IMoveBiPed.h"
#include "game/rendering/Viewport.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/input/Input.h"
#include "engine/memory/EngineHeap.h"
#include "engine/camera/Camera.h"
#include "engine/animation/AnimControllerEntry.h"
#include "engine/world/World.h"
#include "engine/macros.h"
#include "game/system/GameObjectType.h"
#include "gmCallScript.h"
#include "gmMachine.h"
#include "gmThread.h"
#include "engine/math/VectorSet.h"
#include <new>
#include <math.h>

// The pads (GameLoop.cpp)
extern Input* g_input;

inline Vector3::Vector3() {}

// The object of a handle (as LookUpHandle, but taking a copy)
static inline GameObject* ResolveHandle(GameObjectHandle a_handle) {
    GameObjectSlot& slot = g_objectSlots.m_data[a_handle.m_parts.m_slot];
    if (slot.m_generation == a_handle.m_parts.m_generation) {
        return slot.m_object;
    }
    return 0;
}

// a_object's place in the world: its own, plus its parent's if it has one
static inline void GetWorldPosition(GameObject* a_object, Vector3* a_out) {
    const RwV3d& local = a_object->m_frame->modelling.pos;
    a_out->x = local.x;
    a_out->y = local.y;
    a_out->z = local.z;
    IHierarchy* node = a_object->m_hierarchy;
    if (node != 0 && node->GetParent() != 0) {
        *a_out += Vector3(node->GetParent()->GetOwner()->m_frame->modelling.pos);
    }
}

// a_point in a_matrix's space, to the world
static inline Vector3 Transformed(const Vector3& a_point, const RwMatrixTag& a_matrix) {
    Vector3 out;
    out.x = a_matrix.pos.x + (a_point.x * a_matrix.right.x + a_point.y * a_matrix.up.x + a_point.z * a_matrix.at.x);
    out.y = a_matrix.pos.y + (a_point.x * a_matrix.right.y + a_point.y * a_matrix.up.y + a_point.z * a_matrix.at.y);
    out.z = a_matrix.pos.z + (a_point.x * a_matrix.right.z + a_point.y * a_matrix.up.z + a_point.z * a_matrix.at.z);
    return out;
}

// The same, into a_out (which may be a_point)
static inline void TransformPoint(Vector3& a_out, const Vector3& a_point, const RwMatrixTag& a_matrix) {
    float movedX = a_matrix.pos.x + (a_point.x * a_matrix.right.x + a_point.y * a_matrix.up.x +
                                     a_point.z * a_matrix.at.x);
    float movedY = a_matrix.pos.y + (a_point.x * a_matrix.right.y + a_point.y * a_matrix.up.y +
                                     a_point.z * a_matrix.at.y);
    float movedZ = a_matrix.pos.z + (a_point.x * a_matrix.right.z + a_point.y * a_matrix.up.z +
                                     a_point.z * a_matrix.at.z);
    a_out.x = movedX;
    a_out.y = movedY;
    a_out.z = movedZ;
}

static inline float GetBucketSpeed(IThink_BB_Plank* a_plank) {
    return a_plank->m_bucket.m_speed;
}

static inline IScript* GetScript(GameObject* a_object) {
    return a_object->m_script;
}

inline void IThink_BlisteringBarnaclesPlayer::SpeedUp(IMoveBiPed* a_mover, const float& a_top, float a_dt) {
    if (m_walkSpeed < a_top) {
        m_walkSpeed += a_dt * a_mover->GetAcceleration();
        if (m_walkSpeed > a_top) {
            m_walkSpeed = a_top;
        }
    }
}

inline void IThink_BlisteringBarnaclesPlayer::SlowDown(IMoveBiPed* a_mover, float a_dt) {
    m_walkSpeed -= a_dt * a_mover->GetDeceleration();
    if (m_walkSpeed < 0.000001f) {
        m_walkSpeed = 0.0f;
    }
}

inline void IThink_BlisteringBarnaclesPlayer::MoveBy(const Vector3& a_offset) {
    GameObject* owner = IComponent::m_owner;
    Matrix matrix = owner->GetMatrix();
    Vector3 position(matrix.pos);
    position += a_offset;
    matrix.pos.x = position.x;
    matrix.pos.y = position.y;
    matrix.pos.z = position.z;
    matrix.flags &= ~MATRIX_IDENTITY;
    RwFrameTransform(owner->m_frame, &matrix, 0);
}

// a_direction gets the way away from the other player (or, while it still has to turn, the point it
// turns to)
inline void IThink_BlisteringBarnaclesPlayer::FaceAway(GameObject* a_object, IMoveBiPed* a_mover,
                                                       const Vector3& a_position, float a_otherX,
                                                       float a_dt, Vector3* a_direction) {
    if (m_walkSpeed > 0.000001f) {
        SlowDown(a_mover, a_dt);
    }
    *a_direction = Vector3(0.0f, 0.0f, 0.0f);
    if (a_otherX < a_position.x) {
        a_direction->x += 1.0f;
    } else {
        a_direction->x -= 1.0f;
    }
    if (Dot(Vector3(a_object->m_frame->modelling.at), *a_direction) < 0.95f) {
        *a_direction += a_position;
        a_mover->SetTarget(a_direction);
        a_mover->SetFlags(MOVE_STATE_TURN_TO_TARGET);
    }
}

inline void IThink_BlisteringBarnaclesPlayer::UpdateLean(int a_above, int a_below) {
    m_bot.m_lean *= 0.95f;
    if (a_above != 0 || a_below != 0) {
        if (a_above > a_below) {
            m_bot.m_lean += 0.05f;
        } else {
            m_bot.m_lean -= 0.05f;
        }
    }
}

// 0x800EF124
IThink_BlisteringBarnaclesPlayer::~IThink_BlisteringBarnaclesPlayer() {
}

inline IThink_BlisteringBarnaclesPlayerSettings::IThink_BlisteringBarnaclesPlayerSettings() {
    m_plankName = 0;
    m_plank = 0;
    m_ropeReach = 0.0f;
    m_grabStick = 0.05f;
    m_letGoStick = 0.15f;
    m_scrapeOffsetY = 0.0f;
    m_scrapeOffsetX = 0.0f;
    m_scrapeRadius = 0.1f;
    m_scrapeBone = 0;
    m_scrapeTimeLeft = 0.0f;
    m_isScrapePending = true;
}

inline IThink_BlisteringBarnaclesPlayerBot::IThink_BlisteringBarnaclesPlayerBot() {
    m_reachBottom = 0.4f;
    m_reachTop = 1.2f;
    m_standOffset = 0.4f;
    m_scrapeWait = 0.0f;
    m_lean = 0.0f;
    m_askDelay = 0.0f;
    m_copiedPull = 0.0f;
    m_reflexTime = 0.0f;
    m_wavePhase = RandRange(0.0f, 6.2831855f);
    m_target = 0;
    m_copiesUp = false;
    m_copiesDown = false;
}

inline IThink_BlisteringBarnaclesPlayer::IThink_BlisteringBarnaclesPlayer() {
    m_state = STATE_WALKING;
    m_isAtRope = false;
    m_isPullingUp = false;
    m_isPullingDown = false;
    m_pull = 0.0f;
    m_lastPadPull = 0.0f;
    m_bot.m_target = 0;
    m_walkSpeed = 0.0f;
    m_isBlocked = false;
    m_isMovingPlank = false;
    m_side = -1;
}

// 0x800EF1A8
IThink_BlisteringBarnaclesPlayer* CreateIThink_BlisteringBarnaclesPlayer(GameObject* a_owner, ObjectData* a_data) {
    IThink_BlisteringBarnaclesPlayerData* data = static_cast<IThink_BlisteringBarnaclesPlayerData*>(a_data);
    IThink_BlisteringBarnaclesPlayer* player =
        (IThink_BlisteringBarnaclesPlayer*)MemAlloc(sizeof(IThink_BlisteringBarnaclesPlayer), 0);
    new (player) IThink_BlisteringBarnaclesPlayer;
    player->SetOwner(a_owner);
    // (its own data is read as the base class's)
    player->SetUp(reinterpret_cast<IThinkPlayerData*>(a_data), true);
    RwFrame* frame = a_owner->m_frame;
    player->m_startX = frame->modelling.pos.x;
    player->m_startY = frame->modelling.pos.y;
    player->m_startZ = frame->modelling.pos.z;
    player->m_settings.m_plankName = data->m_plankName;
    player->m_settings.m_ropeReach = data->m_ropeReach;
    player->m_settings.m_letGoStick = data->m_letGoStick;
    player->m_settings.m_grabStick = data->m_grabStick;
    player->m_gripMultiplier = data->m_gripMultiplier;
    player->m_settings.m_scrapeOffsetX = data->m_scrapeOffsetX;
    player->m_settings.m_scrapeOffsetY = data->m_scrapeOffsetY;
    player->m_settings.m_scrapeRadius = data->m_scrapeRadius;
    player->m_settings.m_scrapeBone = data->m_scrapeBone;
    player->m_bot.m_reachBottom = data->m_reachBottom;
    player->m_bot.m_reachTop = data->m_reachTop;
    player->m_bot.m_standOffset = data->m_standOffset;
    if (a_owner->m_move != 0 && a_owner->m_move->GetType() == 3) {
        a_owner->m_move->SetScriptFlags(MOVE_OPT_DIRECTION | MOVE_OPT_TOP_SPEED | MOVE_OPT_UNSCALED);
    }
    BindBlisteringBarnaclesPlayerLib(g_scriptMachine);
    return player;
}

// 0x800EF448
void IThink_BlisteringBarnaclesPlayer::Release() {
    this->~IThink_BlisteringBarnaclesPlayer();
    MemFree(this);
}

// 0x800EF48C
bool IThink_BlisteringBarnaclesPlayer::Activate() {
    IThinkPlayer::Activate();
    GameObject* plankObject = GetPlayerObject()->m_world->FindObject(m_settings.m_plankName);
    if (plankObject != 0) {
        m_settings.m_plank = plankObject;
        if (plankObject->GetType() == GOT_BB_PLANK) {
            static_cast<IThink_BB_Plank*>(plankObject->m_think)->AddPlayer(GetPlayerObject());
        }
    }
    return true;
}

// 0x800EF510
void IThink_BlisteringBarnaclesPlayer::SetState(int a_state) {
    if (a_state == m_state) {
        return;
    }
    switch (m_state) {
    case STATE_WALKING:
        m_isPullingUp = false;
        m_isPullingDown = false;
        break;
    case STATE_SCRIPTED: {
        IMoveBiPed* mover = static_cast<IMoveBiPed*>(GetPlayerObject()->m_move);
        mover->SetScriptFlags(MOVE_OPT_DIRECTION | MOVE_OPT_TOP_SPEED | MOVE_OPT_UNSCALED);
        mover->SetTopSpeed(0.0f);
        mover->SetFlags(0);
        mover->SetGripMultiplier(m_gripMultiplier);
        break;
    }
    case STATE_SCRAPING: {
        IMoveBiPed* mover = static_cast<IMoveBiPed*>(GetPlayerObject()->m_move);
        mover->SetScriptFlags(MOVE_OPT_DIRECTION | MOVE_OPT_TOP_SPEED | MOVE_OPT_UNSCALED);
        mover->SetTopSpeed(0.0f);
        mover->SetFlags(0);
        break;
    }
    }
    switch (a_state) {
    case STATE_WALKING:
        break;
    case STATE_SCRIPTED: {
        IMoveBiPed* mover = static_cast<IMoveBiPed*>(GetPlayerObject()->m_move);
        mover->SetScriptFlags(MOVE_OPT_UNSCALED);
        mover->SetTopSpeed(m_anims[ANIM_RUN].m_anim != 0 ? m_anims[ANIM_RUN].m_anim->m_motionSpeed : 0.0f);
        mover->SetFlags(0);
        mover->SetGripMultiplier(1.0f);
        break;
    }
    case STATE_SCRAPING: {
        IMoveBiPed* mover = static_cast<IMoveBiPed*>(GetPlayerObject()->m_move);
        mover->SetScriptFlags(MOVE_OPT_UNSCALED);
        mover->SetTopSpeed(m_anims[ANIM_RUN].m_anim != 0 ? m_anims[ANIM_RUN].m_anim->m_motionSpeed : 0.0f);
        mover->SetFlags(0);
        mover->SetGripMultiplier(1.0f);
        m_settings.m_scrapeTimeLeft = m_anims[ANIM_SCRAPE].m_anim != 0 ? m_anims[ANIM_SCRAPE].m_anim->m_duration : 0.0f;
        m_settings.m_isScrapePending = true;
        break;
    }
    }
    m_state = a_state;
}

// 0x800EF788
void IThink_BlisteringBarnaclesPlayer::Update(float a_dt) {
    switch (m_state) {
    case STATE_WALKING:
        UpdateWalking(a_dt);
        break;
    case STATE_SCRIPTED:
    default:
        UpdateScripted(a_dt);
        break;
    case STATE_SCRAPING:
        UpdateScraping(a_dt);
        break;
    }
    UpdatePosition(a_dt);
    UpdateEffects(a_dt);
}

static inline float ScaleOffset(float a_value, float a_scale, float a_offset) {
    return a_value * a_scale + a_offset;
}

// 0x800EF824
// The stick walks it relative to the camera; at a rope, up and down pull that end of the plank.
// Calls OnMovePlankUp or OnMovePlankDown when an end starts to move.
void IThink_BlisteringBarnaclesPlayer::UpdateWalking(float a_dt) {
    GameObject* owner = GetPlayerObject();
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(owner->m_move);
    IAnimate* anim = owner->m_animate;
    UpdateTopSpeed(&m_anims[ANIM_RUN]);
    bool wasUp = m_isPullingUp;
    bool wasPulling = wasUp | m_isPullingDown;
    m_isPullingUp = false;
    m_isPullingDown = false;
    bool wasMoving = m_isMovingPlank;
    m_isMovingPlank = false;
    if (mover != 0) {
        mover->SetGripMultiplier(m_gripMultiplier);
    }
    if (m_padIndex >= 0) {
        // Steered by a pad
        ViewportManager* viewports = g_viewportManager;
        Viewport* viewport = viewports->GetViewport(m_viewIndex);
        Camera* camera = viewport != 0 ? viewport->GetCamera() : 0;
        Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
        if (pad != 0) {
            float side = pad->GetAxis(0) / 127.0f;
            float forward = pad->GetAxis(1) / 127.0f;
            if (camera != 0) {
                // Walks the way the stick points, as the camera sees it
                RwMatrixTag* ltm = RwFrameGetLTM(camera->m_frame);
                Vector3 cameraAt(ltm->at);
                Vector3 cameraRight(ltm->right);
                Vector3 direction(0.0f, 0.0f, 0.0f);
                Vector3 flat = cameraAt;
                flat.y = 0.0f;
                Normalize(flat);
                flat *= -forward;
                direction += flat;
                flat = cameraRight;
                flat.y = 0.0f;
                Normalize(flat);
                flat *= -side;
                direction += flat;
                direction *= m_topSpeed;
                float playSpeed = m_animController.m_playSpeed;
                direction.z = 0.0f;
                float speed = playSpeed * sqrtf(direction.LengthSquared());
                float top = m_topSpeed * playSpeed;
                if (speed > top) {
                    speed = top;
                }
                if (speed < m_topSpeed / 10.0f) {
                    speed = 0.0f;
                }
                Normalize(direction);
                if (speed > 0.000001f) {
                    mover->SetTarget(&direction);
                    mover->SetFlags(MOVE_STATE_TURN_TO_TARGET);
                    SpeedUp(mover, speed, a_dt);
                } else if (m_walkSpeed > 0.000001f) {
                    SlowDown(mover, a_dt);
                } else {
                    // Standing still, it faces the wall
                    direction.x = 0.0f;
                    direction.y = 0.0f;
                    direction.z = 1.0f;
                    mover->SetTarget(&direction);
                    mover->SetFlags(MOVE_STATE_TURN_TO_TARGET);
                }
            }
            // At a rope it takes hold, until the stick points away from it (further if it
            // was pulling already) or the scrape button is pressed
            bool hold = false;
            if (m_isAtRope) {
                float limit = -m_settings.m_grabStick;
                if (wasPulling) {
                    limit = m_settings.m_letGoStick;
                }
                if (m_isAtRightRope) {
                    if (side > -limit && !pad->JustPressed(BB_ACTION_SCRAPE)) {
                        hold = true;
                    }
                } else if (side < limit && !pad->JustPressed(BB_ACTION_SCRAPE)) {
                    hold = true;
                }
            }
            if (hold) {
                if (m_isAtRope) {
                    bool moved = false;
                    GameObject* plankObject = GetObject(m_settings.m_plank);
                    if (fabsf(forward) < 0.1f) {
                        forward = 0.0f;
                    } else {
                        m_isMovingPlank = true;
                    }
                    // Changing direction counts as starting again
                    if (forward > 0.000001f) {
                        if (wasUp) {
                            wasMoving = false;
                        }
                    } else if (forward < -0.000001f) {
                        if (!wasUp) {
                            wasMoving = false;
                        }
                    }
                    if (plankObject != 0 && plankObject->GetType() == GOT_BB_PLANK) {
                        IThink_BB_Plank* plank = static_cast<IThink_BB_Plank*>(plankObject->m_think);
                        if (m_isAtRightRope) {
                            moved = plank->PullRight(m_soundPrefix.CStr(), forward, a_dt);
                        } else {
                            moved = plank->PullLeft(m_soundPrefix.CStr(), forward, a_dt);
                        }
                    }
                    if (forward > 0.0f) {
                        m_isPullingDown = true;
                    } else {
                        m_isPullingUp = true;
                    }
                    if (moved) {
                        m_pull = fabsf(forward);
                        m_lastPadPull = m_pull;
                        if (!wasMoving && m_isMovingPlank) {
                            if (m_isPullingUp) {
                                IScript* script = owner->m_script;
                                if (script != 0 &&
                                    gmCallScript::BeginObject("OnMovePlankUp", &script->m_table,
                                                              script->GetUserObject(), true)) {
                                    gmCallScript::Thread()->m_user = (int)owner;
                                    gmCallScript::End();
                                }
                            } else {
                                IScript* script = owner->m_script;
                                if (script != 0 &&
                                    gmCallScript::BeginObject("OnMovePlankDown", &script->m_table,
                                                              script->GetUserObject(), true)) {
                                    gmCallScript::Thread()->m_user = (int)owner;
                                    gmCallScript::End();
                                }
                            }
                        }
                    } else {
                        m_pull = 0.0f;
                    }
                    // Stops, facing the plank's middle
                    Vector3 facing(1.0f, 0.0f, 0.0f);
                    if (m_isAtRightRope) {
                        facing.x = -1.0f;
                    }
                    mover->SetTarget(&facing);
                    mover->SetFlags(MOVE_STATE_TURN_TO_TARGET);
                    SlowDown(mover, a_dt);
                }
            } else if (pad->JustPressed(BB_ACTION_SCRAPE)) {
                SetState(STATE_SCRAPING);
            }
        } else {
            mover->SetFlags(0);
        }
        m_animController.BeginUpdate(anim);
        UpdateAnimations(mover, anim);
        m_animController.EndUpdate();
        return;
    }
    // A bot: chooses what to do, and pulls in waves, as deep as the plank wobbles curve says
    m_bot.m_wavePhase += a_dt;
    m_bot.m_wavePhase = fmod(m_bot.m_wavePhase, 6.2831855f);
    UpdateBot(a_dt);
    if (m_isPullingUp || m_isPullingDown) {
        bool moved = false;
        float skill = m_difficulty;
        float wave = cos(m_bot.m_wavePhase);
        float strength = 1.0f - ScaleOffset(wave, 0.5f, 0.5f) * GetCurveValue(CURVE_PLANK_WOBBLES, false, skill);
        GameObject* plankObject = GetObject(m_settings.m_plank);
        if (plankObject != 0 && plankObject->GetType() == GOT_BB_PLANK) {
            IThink_BB_Plank* plank = static_cast<IThink_BB_Plank*>(plankObject->m_think);
            if (m_isAtRightRope) {
                moved = plank->PullRight(m_soundPrefix.CStr(), m_pull * strength, a_dt);
            } else {
                moved = plank->PullLeft(m_soundPrefix.CStr(), m_pull * strength, a_dt);
            }
        }
        if (moved) {
            m_pull = fabsf(m_pull);
            if (m_pull > 0.000001f) {
                m_isMovingPlank = true;
            }
            if (!wasMoving && m_isMovingPlank) {
                if (m_isPullingUp) {
                    IScript* script = owner->m_script;
                    if (script != 0 &&
                        gmCallScript::BeginObject("OnMovePlankUp", &script->m_table,
                                                  script->GetUserObject(), true)) {
                        gmCallScript::Thread()->m_user = (int)owner;
                        gmCallScript::End();
                    }
                } else {
                    IScript* script = owner->m_script;
                    if (script != 0 &&
                        gmCallScript::BeginObject("OnMovePlankDown", &script->m_table,
                                                  script->GetUserObject(), true)) {
                        gmCallScript::Thread()->m_user = (int)owner;
                        gmCallScript::End();
                    }
                }
            }
        } else {
            m_pull = 0.0f;
        }
    }
    m_animController.BeginUpdate(anim);
    UpdateAnimations(mover, anim);
    m_animController.EndUpdate();
}

// 0x800F0CDC
void IThink_BlisteringBarnaclesPlayer::UpdateScripted(float a_dt) {
    GameObject* owner = GetPlayerObject();
    IAnimate* anim = owner->m_animate;
    IMove* mover = owner->m_move;
    m_animController.BeginUpdate(anim);
    UpdateAnimations(mover, anim);
    m_animController.EndUpdate();
}

// 0x800F0D44
// Faces the wall. The button (or the bot's timer) starts another scrape; each one is passed to the
// plank and to the script's OnScraping.
void IThink_BlisteringBarnaclesPlayer::UpdateScraping(float a_dt) {
    GameObject* owner = GetPlayerObject();
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(owner->m_move);
    IAnimate* anim = owner->m_animate;
    m_settings.m_scrapeTimeLeft -= a_dt;
    Vector3 point(owner->m_frame->modelling.pos);
    point.z += 10.0f;
    mover->SetTarget(&point);
    mover->SetFlags(MOVE_STATE_TURN_TO_TARGET);
    m_walkSpeed = m_walkSpeed - a_dt * mover->GetDeceleration();
    if (m_walkSpeed < 0.000001f) {
        m_walkSpeed = 0.0f;
    }
    if (m_padIndex >= 0) {
        Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
        if (pad != 0 && pad->JustPressed(BB_ACTION_SCRAPE)) {
            m_settings.m_scrapeTimeLeft = m_anims[ANIM_SCRAPE].m_anim != 0
                ? m_anims[ANIM_SCRAPE].m_anim->m_duration : 0.0f;
            m_settings.m_isScrapePending = true;
        }
    } else {
        m_bot.m_scrapeWait += a_dt;
        float wait = 1.0f - GetCurveValue(CURVE_SCRAPE_SPEED, false, m_difficulty);
        float duration = m_anims[ANIM_SCRAPE].m_anim != 0 ? m_anims[ANIM_SCRAPE].m_anim->m_duration : 0.0f;
        wait *= duration;
        if (m_bot.m_scrapeWait > wait) {
            GameObject* barnacle = GetObject(m_bot.m_target);
            if (barnacle != 0) {
                Vector3 pos(owner->m_frame->modelling.pos);
                Vector3 barnaclePos(barnacle->m_frame->modelling.pos);
                barnaclePos.x += m_bot.m_standOffset;
                if (fabsf(barnaclePos.x - pos.x) > 0.5f * m_settings.m_scrapeRadius) {
                    SetState(STATE_WALKING);
                } else {
                    float height = barnaclePos.y - pos.y;
                    if (height < m_bot.m_reachBottom || height > m_bot.m_reachTop) {
                        SetState(STATE_WALKING);
                    }
                }
            } else {
                SetState(STATE_WALKING);
            }
            m_settings.m_scrapeTimeLeft = m_anims[ANIM_SCRAPE].m_anim != 0
                ? m_anims[ANIM_SCRAPE].m_anim->m_duration : 0.0f;
            m_settings.m_isScrapePending = true;
            m_bot.m_scrapeWait = 0.0f;
        }
    }
    m_animController.BeginUpdate(anim);
    m_anims[ANIM_SCRAPE].m_weight = 1.0f;
    m_animController.EndUpdate();
    if (m_settings.m_scrapeTimeLeft < 0.0f) {
        SetState(STATE_WALKING);
    }
    if (m_settings.m_isScrapePending) {
        m_settings.m_isScrapePending = false;
        IHierarchy* hierarchy = owner->GetOrCreateHierarchy();
        point = owner->m_frame->modelling.pos;
        if (hierarchy != 0) {
            int bone = hierarchy->FindBoneId(m_settings.m_scrapeBone);
            if (bone >= 0 && anim != 0) {
                point = anim->GetBonePosition(bone, false);
            }
        }
        point.x += m_settings.m_scrapeOffsetX;
        point.y += m_settings.m_scrapeOffsetY;
        GameObject* plankObject = GetObject(m_settings.m_plank);
        if (plankObject != 0 && plankObject->GetType() == GOT_BB_PLANK) {
            IThink_BB_Plank* plank = static_cast<IThink_BB_Plank*>(plankObject->m_think);
            plank->Scrape(&point, owner, m_settings.m_scrapeRadius,
                          GetCurveValue(CURVE_SCRAPE_POWER, false, m_difficulty));
            IScript* script = owner->m_script;
            if (script != 0 &&
                gmCallScript::BeginObject("OnScraping", &script->m_table,
                                          script->GetUserObject(), true)) {
                gmCallScript::Thread()->m_user = (int)owner;
                gmCallScript::End();
            }
        }
    }
}

// 0x800F136C
void IThink_BlisteringBarnaclesPlayer::NameAnimations() {
    m_anims[ANIM_IDLE].m_flags = ANIM_CYCLE;
    m_anims[ANIM_IDLE].m_name = "Idle";
    m_anims[ANIM_WALK].m_flags = ANIM_CYCLE;
    m_anims[ANIM_WALK].m_name = "Walk";
    m_anims[ANIM_RUN].m_flags = ANIM_CYCLE;
    m_anims[ANIM_RUN].m_name = "Run";
    m_anims[ANIM_TURN].m_flags = ANIM_CYCLE;
    m_anims[ANIM_TURN].m_name = "Turn";
    m_anims[ANIM_JUMP].m_flags = ANIM_CYCLE;
    m_anims[ANIM_JUMP].m_name = "Jump";
    m_anims[ANIM_PULLEY_LEFT_UP].m_flags = ANIM_CYCLE;
    m_anims[ANIM_PULLEY_LEFT_UP].m_name = "PulleyLeftUp";
    m_anims[ANIM_PULLEY_LEFT_DOWN].m_flags = ANIM_CYCLE | ANIM_REVERSE;
    m_anims[ANIM_PULLEY_LEFT_DOWN].m_name = "PulleyLeftDown";
    m_anims[ANIM_PULLEY_RIGHT_UP].m_flags = ANIM_CYCLE;
    m_anims[ANIM_PULLEY_RIGHT_UP].m_name = "PulleyRightUp";
    m_anims[ANIM_PULLEY_RIGHT_DOWN].m_flags = ANIM_CYCLE | ANIM_REVERSE;
    m_anims[ANIM_PULLEY_RIGHT_DOWN].m_name = "PulleyRightDown";
    m_anims[ANIM_SCRAPE].m_flags = ANIM_CYCLE;
    m_anims[ANIM_SCRAPE].m_name = "Scrape";
}

// 0x800F14AC
void IThink_BlisteringBarnaclesPlayer::UpdateBot(float a_dt) {
    GameObject* plankObject = GetObject(m_settings.m_plank);
    bool otherHasPad = false;
    if (plankObject != 0 && plankObject->GetType() == GOT_BB_PLANK) {
        IThink_BB_Plank* plank = static_cast<IThink_BB_Plank*>(plankObject->m_think);
        GameObject* other = ResolveHandle(plank->m_rig.m_players[0]);
        if (other == GetPlayerObject()) {
            other = ResolveHandle(plank->m_rig.m_players[1]);
        }
        if (other != 0 && static_cast<IThinkPlayer*>(other->m_think)->m_padIndex >= 0) {
            otherHasPad = true;
        }
    }
    if (otherHasPad) {
        UpdateBotWithPlayer(a_dt);
    } else {
        UpdateBotWithBot(a_dt);
    }
}

// 0x800F1600
// With a bot partner: goes to the nearest barnacle in reach that the other isn't after or nearer to.
// With none, or with the bucket sliding fast, it goes to its rope and pulls.
void IThink_BlisteringBarnaclesPlayer::UpdateBotWithBot(float a_dt) {
    GameObject* barnacle = GetObject(m_bot.m_target);
    GameObject* owner = GetPlayerObject();
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(owner->m_move);
    mover->SetScriptFlags(MOVE_OPT_UNSCALED);
    mover->SetTopSpeed(m_anims[ANIM_RUN].m_anim != 0 ? m_anims[ANIM_RUN].m_anim->m_motionSpeed : 0.0f);
    m_bot.m_askDelay -= a_dt;
    GameObject* plankObject = GetObject(m_settings.m_plank);
    if (barnacle != 0) {
        if (plankObject != 0 && plankObject->GetType() == GOT_BB_PLANK) {
            IThink_BB_Plank* plank = static_cast<IThink_BB_Plank*>(plankObject->m_think);
            if (!plank->IsBarnacleInReach(barnacle, 0.1f + m_bot.m_reachBottom, m_bot.m_reachTop)) {
                // It's out of reach now
                m_bot.m_target = 0;
                return;
            }
        }
        // Goes to the barnacle it's after, and scrapes when it's there
        m_bot.m_lean = 0.0f;
        Vector3 position(owner->m_frame->modelling.pos);
        Vector3 destination;
        GetWorldPosition(barnacle, &destination);
        destination.x += m_bot.m_standOffset;
        if (fabsf(destination.x - position.x) > 0.5f * m_settings.m_scrapeRadius && !m_isBlocked) {
            destination.z = position.z;
            destination.y = position.y;
            mover->SetTarget(&destination);
            mover->SetFlags(MOVE_STATE_TURN_TO_TARGET);
            SpeedUp(mover, m_topSpeed, a_dt);
        } else {
            SetState(STATE_SCRAPING);
        }
        return;
    }
    // Whether there's nothing to scrape, and whether the other player is in the way of something
    bool idle = false;
    bool blocked = false;
    if (plankObject != 0 && plankObject->GetType() == GOT_BB_PLANK) {
        IThink_BB_Plank* plank = static_cast<IThink_BB_Plank*>(plankObject->m_think);
        plank->FindBarnaclesInReach(0.1f + m_bot.m_reachBottom, m_bot.m_reachTop);
        int count = plank->m_barnaclesInReach.m_size;
        if (count > 0) {
            Vector3 position(owner->m_frame->modelling.pos);
            position.x -= m_bot.m_standOffset;
            GameObject* other = ResolveHandle(plank->m_rig.m_players[0]);
            IThink_BlisteringBarnaclesPlayer* otherPlayer = 0;
            if (other == owner) {
                other = ResolveHandle(plank->m_rig.m_players[1]);
            }
#if AVOID_UB
            Vector3 otherPos = position;  // no one else: the difference isn't used
#else
            Vector3 otherPos;
#endif
            if (other != 0) {
                otherPlayer = static_cast<IThink_BlisteringBarnaclesPlayer*>(other->m_think);
                otherPos = other->m_frame->modelling.pos;
                otherPos.x -= otherPlayer->m_bot.m_standOffset;
            }
            GameObject* nearest = 0;
            float bestDistance = 1000.0f;
            for (int i = 0; i < count; i++) {
                GameObject* candidate = ResolveHandle(plank->m_barnaclesInReach[i]);
                if (candidate == 0) {
                    continue;
                }
                Vector3 candidatePos;
                GetWorldPosition(candidate, &candidatePos);
                Vector3 fromSpot;
                SetDifference(fromSpot, position, candidatePos);
                Vector3 fromOther;
                SetDifference(fromOther, otherPos, candidatePos);
                float distance = sqrtf(fromSpot.LengthSquared());
                if (other != 0) {
                    // Not past the other one
                    if (otherPos.x > position.x) {
                        if (candidatePos.x > otherPos.x - 1.0f) {
                            blocked = true;
                            continue;
                        }
                    } else if (candidatePos.x < 1.0f + otherPos.x) {
                        blocked = true;
                        continue;
                    }
                    // Nor one the other is after, or is nearer to
                    if (otherPlayer != 0) {
                        GameObject* taken = GetObject(otherPlayer->m_bot.m_target);
                        if (taken == candidate || (taken == 0 && Length(fromOther) < distance)) {
                            continue;
                        }
                    }
                }
                if (distance < bestDistance) {
                    bestDistance = distance;
                    nearest = candidate;
                }
            }
            if (nearest != 0) {
                m_bot.m_target = nearest;
            } else {
                m_bot.m_target = 0;
                idle = true;
            }
        } else {
            m_bot.m_target = 0;
            idle = true;
        }
    }
    // (read but not used here)
    GetCurveValue(CURVE_PLANK_ANGLE, false, m_difficulty);
    if (plankObject != 0 && plankObject->GetType() == GOT_BB_PLANK) {
        // The bucket slides too fast: levels the plank
        IThink_BB_Plank* plank = static_cast<IThink_BB_Plank*>(plankObject->m_think);
        float bucketSpeed = GetBucketSpeed(plank);
        if (fabsf(bucketSpeed) > 0.25f) {
            GameObject* other = ResolveHandle(plank->m_rig.m_players[0]);
            if (other == owner) {
                other = ResolveHandle(plank->m_rig.m_players[1]);
            }
            if (other != 0) {
                idle = false;
                m_bot.m_target = 0;
                Vector3 position(owner->m_frame->modelling.pos);
                float otherX = other->m_frame->modelling.pos.x;
                if (!m_isAtRope) {
                    // Walks on, away from the other player
                    Vector3 destination(position);
                    if (otherX < position.x) {
                        destination.x += 1.0f;
                    } else {
                        destination.x -= 1.0f;
                    }
                    mover->SetTarget(&destination);
                    mover->SetFlags(MOVE_STATE_TURN_TO_TARGET);
                    SpeedUp(mover, m_topSpeed, a_dt);
                } else {
                    Vector3 direction;
                    FaceAway(owner, mover, position, otherX, a_dt, &direction);
                    float amount = fabsf(bucketSpeed);
                    float levelPull = amount;
                    if (amount > 1.0f) {
                        levelPull = 1.0f;
                    }
                    if (bucketSpeed > 0.0f) {
                        if (direction.x > 0.0f) {
                            m_isPullingUp = true;
                            m_pull = -levelPull;
                        } else {
                            m_isPullingDown = true;
                            m_pull = levelPull;
                        }
                    } else if (direction.x < 0.0f) {
                        m_isPullingUp = true;
                        m_pull = -levelPull;
                    } else {
                        m_isPullingDown = true;
                        m_pull = levelPull;
                    }
                }
            }
        }
    }
    if (idle && plankObject != 0 && plankObject->GetType() == GOT_BB_PLANK) {
        // Nothing to scrape: pulls towards where more barnacles are
        IThink_BB_Plank* plank = static_cast<IThink_BB_Plank*>(plankObject->m_think);
        GameObject* other = ResolveHandle(plank->m_rig.m_players[0]);
        Vector3 position(owner->m_frame->modelling.pos);
        if (other == owner) {
            other = ResolveHandle(plank->m_rig.m_players[1]);
        }
        if (other != 0) {
            float otherX = other->m_frame->modelling.pos.x;
            if (!m_isAtRope) {
                // Walks on, away from the other player
                Vector3 destination(position);
                if (otherX < position.x) {
                    destination.x += 1.0f;
                } else {
                    destination.x -= 1.0f;
                }
                mover->SetTarget(&destination);
                mover->SetFlags(MOVE_STATE_TURN_TO_TARGET);
                SpeedUp(mover, m_topSpeed, a_dt);
            } else {
                Vector3 direction;
                FaceAway(owner, mover, position, otherX, a_dt, &direction);
                UpdateLean(plank->m_barnaclesAbove, plank->m_barnaclesBelow);
                if (fabsf(m_bot.m_lean) > 0.5f) {
                    if (m_bot.m_lean > 0.0f) {
                        if (!blocked) {
                            m_isPullingUp = true;
                            m_pull = -1.0f;
                        }
                    } else if (!blocked) {
                        m_isPullingDown = true;
                        m_pull = 1.0f;
                    }
                } else {
                    m_isPullingUp = true;
                    m_pull = 0.0f;
                }
            }
        }
    }
}

// 0x800F23F4
// With a player partner: as with a bot, but it copies the player's pull after a reflex time, and
// asks (OnBotWantToGoUp, OnBotWantToGoDown) when it wants to move the plank
void IThink_BlisteringBarnaclesPlayer::UpdateBotWithPlayer(float a_dt) {
    GameObject* barnacle = GetObject(m_bot.m_target);
    GameObject* owner = GetPlayerObject();
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(owner->m_move);
    mover->SetScriptFlags(MOVE_OPT_UNSCALED);
    mover->SetTopSpeed(m_anims[ANIM_RUN].m_anim != 0 ? m_anims[ANIM_RUN].m_anim->m_motionSpeed : 0.0f);
    m_bot.m_askDelay -= a_dt;
    GameObject* plankObject = LookUpHandle(m_settings.m_plank);
    bool blocked = false;
    m_bot.m_reflexTime += a_dt;
    if (plankObject != 0 && plankObject->GetType() == GOT_BB_PLANK) {
        // Looks at what the player does, every reflex time
        IThink_BB_Plank* plank = static_cast<IThink_BB_Plank*>(plankObject->m_think);
        GameObject* other = ResolveHandle(plank->m_rig.m_players[0]);
        if (other == owner) {
            other = ResolveHandle(plank->m_rig.m_players[1]);
        }
        if (other != 0) {
            IThink_BlisteringBarnaclesPlayer* otherPlayer =
                static_cast<IThink_BlisteringBarnaclesPlayer*>(other->m_think);
            if (m_bot.m_reflexTime > GetCurveValue(CURVE_HUMAN_REFLEX, false, m_difficulty)) {
                m_bot.m_reflexTime = 0.0f;
                m_bot.m_copiesUp = otherPlayer->m_isPullingUp;
                m_bot.m_copiesDown = otherPlayer->m_isPullingDown;
                m_bot.m_copiedPull = otherPlayer->m_lastPadPull;
            }
            if ((m_bot.m_copiesUp || m_bot.m_copiesDown) && fabsf(otherPlayer->m_pull) > 0.000001f) {
                barnacle = 0;
                m_bot.m_target = 0;
            }
        }
    }
    if (barnacle != 0) {
        if (plankObject != 0 && plankObject->GetType() == GOT_BB_PLANK) {
            IThink_BB_Plank* plank = static_cast<IThink_BB_Plank*>(plankObject->m_think);
            if (!plank->IsBarnacleInReach(barnacle, 0.1f + m_bot.m_reachBottom, m_bot.m_reachTop)) {
                // It's out of reach now
                m_bot.m_target = 0;
                return;
            }
        }
        // Goes to the barnacle it's after, and scrapes when it's there
        m_bot.m_lean = 0.0f;
        Vector3 position(owner->m_frame->modelling.pos);
        Vector3 destination;
        GetWorldPosition(barnacle, &destination);
        destination.x += m_bot.m_standOffset;
        if (fabsf(destination.x - position.x) > 0.5f * m_settings.m_scrapeRadius && !m_isBlocked) {
            destination.z = position.z;
            destination.y = position.y;
            mover->SetTarget(&destination);
            mover->SetFlags(MOVE_STATE_TURN_TO_TARGET);
            SpeedUp(mover, m_topSpeed, a_dt);
        } else {
            SetState(STATE_SCRAPING);
        }
        return;
    }
    // Whether there's nothing to scrape
    bool idle = false;
    if (plankObject != 0 && plankObject->GetType() == GOT_BB_PLANK) {
        IThink_BB_Plank* plank = static_cast<IThink_BB_Plank*>(plankObject->m_think);
        plank->FindBarnaclesInReach(0.1f + m_bot.m_reachBottom, m_bot.m_reachTop);
        int count = plank->m_barnaclesInReach.m_size;
        if (count > 0) {
            Vector3 position(owner->m_frame->modelling.pos);
            position.x -= m_bot.m_standOffset;
            GameObject* other = ResolveHandle(plank->m_rig.m_players[0]);
            if (other == owner) {
                other = ResolveHandle(plank->m_rig.m_players[1]);
            }
            Vector3 otherPos;
            if (other != 0) {
                otherPos = other->m_frame->modelling.pos;
                otherPos.x -= static_cast<IThink_BlisteringBarnaclesPlayer*>(other->m_think)->m_bot.m_standOffset;
            }
            GameObject* nearest = 0;
            float bestDistance = 1000.0f;
            for (int i = 0; i < count; i++) {
                GameObject* candidate = ResolveHandle(plank->m_barnaclesInReach[i]);
                if (candidate == 0) {
                    continue;
                }
                Vector3 candidatePos;
                GetWorldPosition(candidate, &candidatePos);
                float distance = Length(position - candidatePos);
                if (other != 0) {
                    // Not past the player
                    if (otherPos.x > position.x) {
                        if (candidatePos.x > otherPos.x - 1.0f) {
                            blocked = true;
                            continue;
                        }
                    } else if (candidatePos.x < 1.0f + otherPos.x) {
                        blocked = true;
                        continue;
                    }
                }
                if (distance < bestDistance) {
                    bestDistance = distance;
                    nearest = candidate;
                }
            }
            if (nearest != 0) {
                m_bot.m_target = nearest;
            } else {
                m_bot.m_target = 0;
                idle = true;
            }
        } else {
            m_bot.m_target = 0;
            idle = true;
        }
    }
    // From the plank angle curve: the bucket speed and slope it puts up with
    float limit = GetCurveValue(CURVE_PLANK_ANGLE, false, m_difficulty);
    // Whether it pulls because the player does
    bool following = false;
    if (plankObject != 0 && plankObject->GetType() == GOT_BB_PLANK) {
        IThink_BB_Plank* plank = static_cast<IThink_BB_Plank*>(plankObject->m_think);
        GameObject* other = ResolveHandle(plank->m_rig.m_players[0]);
        if (other == owner) {
            other = ResolveHandle(plank->m_rig.m_players[1]);
        }
        if (other != 0) {
            if (m_bot.m_copiesUp && fabsf(m_bot.m_copiedPull) > 0.000001f) {
                m_bot.m_target = 0;
                idle = true;
                following = true;
                m_bot.m_askDelay = 0.0f;
                if (fabsf(m_bot.m_copiedPull) > 0.0f) {
                    m_bot.m_lean = 1.0f;
                } else {
                    m_bot.m_lean = 0.0f;
                }
            } else if (m_bot.m_copiesDown && fabsf(m_bot.m_copiedPull) > 0.000001f) {
                m_bot.m_target = 0;
                following = true;
                idle = true;
                m_bot.m_askDelay = 0.0f;
                if (fabsf(m_bot.m_copiedPull) > 0.0f) {
                    m_bot.m_lean = -1.0f;
                } else {
                    m_bot.m_lean = 0.0f;
                }
            }
        }
    }
    // How hard it pulls: less the more the plank slopes
    float pull = 1.0f;
    if (plankObject != 0 && plankObject->GetType() == GOT_BB_PLANK) {
        // The bucket slides too fast: levels the plank
        IThink_BB_Plank* plank = static_cast<IThink_BB_Plank*>(plankObject->m_think);
        float bucketSpeed = GetBucketSpeed(plank);
        float steepness = fabsf(5.0f * plank->GetSlope()) / limit;
        if (steepness > 1.0f) {
            steepness = 1.0f;
        }
        pull = 1.0f - steepness;
        if (fabsf(bucketSpeed) > limit) {
            GameObject* other = ResolveHandle(plank->m_rig.m_players[0]);
            if (other == owner) {
                other = ResolveHandle(plank->m_rig.m_players[1]);
            }
            if (other != 0) {
                idle = false;
                m_bot.m_target = 0;
                Vector3 position(owner->m_frame->modelling.pos);
                float otherX = other->m_frame->modelling.pos.x;
                if (!m_isAtRope) {
                    // Walks on, away from the other player
                    Vector3 destination(position);
                    if (otherX < position.x) {
                        destination.x += 1.0f;
                    } else {
                        destination.x -= 1.0f;
                    }
                    mover->SetTarget(&destination);
                    mover->SetFlags(MOVE_STATE_TURN_TO_TARGET);
                    SpeedUp(mover, m_topSpeed, a_dt);
                } else {
                    Vector3 direction;
                    FaceAway(owner, mover, position, otherX, a_dt, &direction);
                    float amount = fabsf(bucketSpeed);
                    float levelPull = amount;
                    if (amount > 1.0f) {
                        levelPull = 1.0f;
                    }
                    if (bucketSpeed > 0.0f) {
                        if (direction.x > 0.0f) {
                            m_isPullingUp = true;
                            m_pull = -levelPull;
                        } else {
                            m_isPullingDown = true;
                            m_pull = levelPull;
                        }
                    } else if (direction.x < 0.0f) {
                        m_isPullingUp = true;
                        m_pull = -levelPull;
                    } else {
                        m_isPullingDown = true;
                        m_pull = levelPull;
                    }
                }
            }
        }
    }
    if (idle) {
        if (following) {
            pull = m_bot.m_copiedPull;
        }
        if (plankObject != 0 && plankObject->GetType() == GOT_BB_PLANK) {
            // Nothing to scrape: pulls towards where more barnacles are
            IThink_BB_Plank* plank = static_cast<IThink_BB_Plank*>(plankObject->m_think);
            GameObject* other = ResolveHandle(plank->m_rig.m_players[0]);
            Vector3 position(owner->m_frame->modelling.pos);
            if (other == owner) {
                other = ResolveHandle(plank->m_rig.m_players[1]);
            }
            if (other != 0) {
                float otherX = other->m_frame->modelling.pos.x;
                float otherY = other->m_frame->modelling.pos.y;
                if (!m_isAtRope) {
                    // Walks on, away from the other player
                    Vector3 destination(position);
                    if (otherX < position.x) {
                        destination.x += 1.0f;
                    } else {
                        destination.x -= 1.0f;
                    }
                    mover->SetTarget(&destination);
                    mover->SetFlags(MOVE_STATE_TURN_TO_TARGET);
                    SpeedUp(mover, m_topSpeed, a_dt);
                } else {
                    Vector3 direction;
                    FaceAway(owner, mover, position, otherX, a_dt, &direction);
                    int above = plank->m_barnaclesAbove;
                    int below = plank->m_barnaclesBelow;
                    UpdateLean(above, below);
                    if (!blocked && !following && (above != 0 || below != 0) && m_bot.m_askDelay < 0.0f) {
                        m_bot.m_askDelay = 0.5f;
                        if (above != 0) {
                            IScript* script = GetScript(owner);
                            if (script != 0 &&
                                gmCallScript::BeginObject("OnBotWantToGoUp", &script->m_table,
                                                          script->GetUserObject(), true)) {
                                gmCallScript::Thread()->m_user = (int)owner;
                                gmCallScript::End();
                            }
                        } else {
                            IScript* script = GetScript(owner);
                            if (script != 0 &&
                                gmCallScript::BeginObject("OnBotWantToGoDown", &script->m_table,
                                                          script->GetUserObject(), true)) {
                                gmCallScript::Thread()->m_user = (int)owner;
                                gmCallScript::End();
                            }
                        }
                    }
                    // It pulls as hard as it can to catch up with the player
                    if (fabsf(m_bot.m_lean) > 0.5f) {
                        if (m_bot.m_lean > 0.0f) {
                            if (position.y < otherY) {
                                pull = 1.0f;
                            }
                            m_isPullingUp = true;
                            m_pull = -pull;
                        } else {
                            if (position.y > otherY) {
                                pull = 1.0f;
                            }
                            m_isPullingDown = true;
                            m_pull = pull;
                        }
                    } else {
                        m_isPullingUp = true;
                        m_pull = 0.0f;
                    }
                }
            }
        }
    }
}

// 0x800F37B4
void IThink_BlisteringBarnaclesPlayer::UpdateAnimations(IMove* a_mover, IAnimate* a_anim) {
    if (m_isPullingUp) {
        if (m_pull < 0.000001f) {
            if (m_isAtRightRope) {
                if (m_anims[ANIM_PULLEY_RIGHT_DOWN].m_lastWeight > 0.0f) {
                    m_isPullingUp = false;
                    m_isPullingDown = true;
                }
            } else if (m_anims[ANIM_PULLEY_LEFT_DOWN].m_lastWeight > 0.0f) {
                m_isPullingUp = false;
                m_isPullingDown = true;
            }
        }
        if (m_isPullingUp) {
            AnimControllerEntry& upAnim = m_isAtRightRope
                ? m_anims[ANIM_PULLEY_RIGHT_UP] : m_anims[ANIM_PULLEY_LEFT_UP];
            upAnim.m_weight = 1.0f;
            a_anim->SetSpeed(m_pull, BONE_SET_UNK40);
            return;
        }
    }
    if (m_isPullingDown) {
        AnimControllerEntry& downAnim = m_isAtRightRope
            ? m_anims[ANIM_PULLEY_RIGHT_DOWN] : m_anims[ANIM_PULLEY_LEFT_DOWN];
        downAnim.m_weight = 1.0f;
        a_anim->SetSpeed(m_pull, BONE_SET_UNK40);
        return;
    }
    float speed = m_walkSpeed;
    if (m_isBlocked) {
        speed = 0.0f;
    }
    if (m_animController.BlendBySpeed(speed, &m_anims[ANIM_IDLE], &m_anims[ANIM_WALK])) {
        if (speed > 0.001f) {
            m_anims[ANIM_WALK].m_weight = 1.0f;
            m_anims[ANIM_IDLE].m_weight = -1.0f;
            a_anim->SetMotionSpeed(speed, BONE_SET_WALK);
        }
    } else if (!m_animController.BlendBySpeed(speed, &m_anims[ANIM_WALK], &m_anims[ANIM_RUN]) &&
               m_animController.BlendBySpeed(speed, &m_anims[ANIM_RUN], 0)) {
        a_anim->SetMotionSpeed(speed, BONE_SET_RUN);
    }
}

static inline void CopyVector(Vector3& a_out, const RwV3d& a_value) {
    float valueZ, valueY, valueX;
    valueX = a_value.x;
    valueY = a_value.y;
    valueZ = a_value.z;
    SetVector(a_out, valueX, valueY, valueZ);
}

static inline Vector3 Scaled(Vector3 a_value, float a_scale) {
    a_value *= a_scale;
    return a_value;
}

// 0x800F39BC
// Keeps it on its line, between the other player and the pulley at its end of the plank. At a rope
// it's kept a little way off, and right there while it pulls.
void IThink_BlisteringBarnaclesPlayer::UpdatePosition(float a_dt) {
    GameObject* owner = GetPlayerObject();
    IMove* mover = owner->m_move;
    Vector3 leftRope;       // first the step forward
    Vector3 fromLeftRope;   // first the way back to its line
    Vector3 fromRightRope;  // first the way back between its limits
    Vector3 ropeOffset;     // from a rope to where it's kept
    m_isAtRope = false;
    m_isBlocked = false;
    if (mover == 0) {
        return;
    }
    leftRope = Vector3(owner->m_frame->modelling.at);
    leftRope *= m_walkSpeed * a_dt;
    MoveBy(leftRope);
    SetVector(fromLeftRope, 0.0f, 0.0f, m_startZ - owner->m_frame->modelling.pos.z);
    MoveBy(fromLeftRope);
    Vector3 position;
    CopyVector(position, owner->m_frame->modelling.pos);
    GameObject* plankObject = GetObject(m_settings.m_plank);
    // Which side it's on
#if FIX_BUGS
    if (m_side < 0 && plankObject != 0)
#else
    if (m_side < 0)
#endif
    {
        //! @bug: plankObject is read here but only checked for NULL below: without an object of the
        //! plank's name this reads through NULL. Nothing uses this: the level has both planks.
        if (position.x < plankObject->m_frame->modelling.pos.x) {
            m_side = 0;
        } else {
            m_side = 1;
        }
    }
    if (plankObject != 0 && plankObject->GetType() == GOT_BB_PLANK) {
        IThink_BB_Plank* plank = static_cast<IThink_BB_Plank*>(plankObject->m_think);
        GameObject* other = plank->GetOtherPlayer(owner);
        if (other != 0) {
            float otherX = other->m_frame->modelling.pos.x;
            float maxX;
            float minX;
            if (m_side == 0) {
                maxX = otherX - 0.4f;
                Vector3 pulleyPos = Transformed(plank->m_rig.m_rightPulleyOffset, plankObject->m_frame->modelling);
                minX = pulleyPos.x;
                minX += 0.1f;
            } else {
                float margin = 0.4f;
                minX = otherX + margin;
                Vector3 pulleyPos = Transformed(plank->m_rig.m_leftPulleyOffset, plankObject->m_frame->modelling);
                maxX = pulleyPos.x;
                maxX -= 0.1f;
            }
            if (position.x > maxX) {
                fromRightRope.y = fromRightRope.z = 0.0f;
                fromRightRope.x = maxX - position.x;
                MoveBy(fromRightRope);
                if (fabsf(m_walkSpeed) > 0.000001f) {
                    m_isBlocked = true;
                }
            } else if (position.x < minX) {
                fromRightRope.y = fromRightRope.z = 0.0f;
                fromRightRope.x = minX - position.x;
                MoveBy(fromRightRope);
                if (fabsf(m_walkSpeed) > 0.000001f) {
                    m_isBlocked = true;
                }
            }
        }
        float distance;
        // The rope at the left (+x) end
        {
            leftRope = Transformed(plank->m_rig.m_leftPulleyOffset, plankObject->m_frame->modelling);
            SetVector(fromLeftRope, position.x - leftRope.x, 0.0f, 0.0f);
            distance = sqrtf(fromLeftRope.LengthSquared());
            if (distance < m_settings.m_ropeReach) {
                bool isLoose = true;
                if ((m_isPullingUp || m_isPullingDown) && !m_isAtRightRope) {
                    distance = 0.9f * m_settings.m_ropeReach;
                    ropeOffset = fromLeftRope;
                    ropeOffset.y = 0.0f;
                    ropeOffset.z = 0.0f;
                    Normalize(ropeOffset);
                    Matrix rotation = plankObject->m_frame->modelling;
                    rotation.pos.x = 0.0f;
                    rotation.pos.y = 0.0f;
                    rotation.pos.z = 0.0f;
                    TransformPoint(ropeOffset, ropeOffset, rotation);
                    SetScaled(ropeOffset, ropeOffset, 1.0f / fabsf(ropeOffset.x));
                    ropeOffset = Scaled(ropeOffset, distance);
                    Vector3 keptAt = leftRope;
                    keptAt += ropeOffset;
                    SetDifference(fromLeftRope, keptAt, position);
                    MoveBy(fromLeftRope);
                    if (fabsf(m_walkSpeed) > 0.000001f) {
                        m_isBlocked = true;
                    }
                    isLoose = false;
                }
                m_isAtRope = true;
                m_isAtRightRope = false;
                if (isLoose) {
                    float minDistance = 0.9f * m_settings.m_ropeReach;
                    if (distance < minDistance) {
                        float shortfall = minDistance - distance;
                        Normalize(fromLeftRope);
                        fromLeftRope *= shortfall;
                        MoveBy(fromLeftRope);
                        if (fabsf(m_walkSpeed) > 0.000001f) {
                            m_isBlocked = true;
                        }
                    }
                }
            }
        }
        // The rope at the right (-x) end
        {
            Matrix frame = plankObject->m_frame->modelling;
            Vector3 rightRope = Transformed(plank->m_rig.m_rightPulleyOffset, frame);
            SetVector(fromRightRope, position.x - rightRope.x, 0.0f, 0.0f);
            distance = sqrtf(fromRightRope.LengthSquared());
            if (distance < m_settings.m_ropeReach) {
                bool isLoose = true;
                if ((m_isPullingUp || m_isPullingDown) && m_isAtRightRope) {
                    distance = 0.9f * m_settings.m_ropeReach;
                    ropeOffset = fromRightRope;
                    ropeOffset.y = 0.0f;
                    ropeOffset.z = 0.0f;
                    Normalize(ropeOffset);
                    Matrix rotation = plankObject->m_frame->modelling;
                    rotation.pos.x = 0.0f;
                    rotation.pos.y = 0.0f;
                    rotation.pos.z = 0.0f;
                    TransformPoint(ropeOffset, ropeOffset, rotation);
                    SetScaled(ropeOffset, ropeOffset, 1.0f / fabsf(ropeOffset.x));
                    ropeOffset = Scaled(ropeOffset, distance);
                    Vector3 keptAt = rightRope;
                    keptAt += ropeOffset;
                    SetDifference(fromRightRope, keptAt, position);
                    MoveBy(fromRightRope);
                    isLoose = false;
                }
                m_isAtRope = true;
                m_isAtRightRope = true;
                if (isLoose) {
                    float minDistance = 0.9f * m_settings.m_ropeReach;
                    if (distance < minDistance) {
                        float shortfall = minDistance - distance;
                        Normalize(fromRightRope);
                        fromRightRope *= shortfall;
                        MoveBy(fromRightRope);
                    }
                }
            }
        }
    }
}

// a_object's think part (NULL if it isn't a player's object)
static inline IThink_BlisteringBarnaclesPlayer* GetPlayerPart(GameObject* a_object) {
    if (a_object == 0) {
        return 0;
    }
    if (a_object->GetType() != GOT_BLISTERING_BARNACLES_PLAYER_OBJECT) {
        return 0;
    }
    return static_cast<IThink_BlisteringBarnaclesPlayer*>(a_object->m_think);
}

// 0x800F4D78
// BlisteringBarnaclesPlayer_SetScriptedState(scripted)
int gmfBlisteringBarnaclesPlayer_SetScriptedState(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(scripted, 0);
    GameObject* self = (GameObject*)a_thread->ThisUser_NoChecks();
    IThink_BlisteringBarnaclesPlayer* player = GetPlayerPart(self);
    if (player == 0) {
        return GM_EXCEPTION;
    }
    if (scripted != 0) {
        player->SetState(IThink_BlisteringBarnaclesPlayer::STATE_SCRIPTED);
    } else {
        player->SetState(IThink_BlisteringBarnaclesPlayer::STATE_WALKING);
    }
    return GM_OK;
}

gmFunctionEntry s_blisteringBarnaclesPlayerLib[] = {
    {"BlisteringBarnaclesPlayer_SetScriptedState", gmfBlisteringBarnaclesPlayer_SetScriptedState},
};

// 0x800F4E5C
void BindBlisteringBarnaclesPlayerLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_blisteringBarnaclesPlayerLib,
                                   ARRAY_SIZE(s_blisteringBarnaclesPlayerLib));
}
