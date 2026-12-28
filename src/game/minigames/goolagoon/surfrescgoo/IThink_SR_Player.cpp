// Surf Resc-Goo: The player's think part: walking about on the pier by the pad or the computer,
// casting a fishing line, reeling items in and keeping score, and the SR_ script functions. Those
// script function names are real (scripts); the other names and the file name are made up.

#include "game/minigames/goolagoon/surfrescgoo/IThink_SR_Player.h"
#include "game/minigames/goolagoon/surfrescgoo/IThink_SR_Manager.h"
#include "game/players/IThinkPlayer.h"
#include "game/objects/IThink_Line.h"
#include "game/ui/widgets/ObjectWidget.h"
#include "game/system/SBLevel.h"
#include "game/system/SBZone.h"
#include "game/rendering/Viewport.h"
#include "engine/math/Vector3Normalize.h"
#include "engine/physics/CollisionObject.h"
#include "engine/physics/CollisionWorld.h"
#include "engine/system/GameLoop.h"
#include "engine/camera/Camera.h"
#include "engine/input/Gamepad.h"
#include "engine/objects/parts/Module.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/objects/parts/IMoveBiPed.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/memory/EngineHeap.h"
#include "game/system/CallScriptFunction.h"
#include "game/UnlockIds.h"
#include "game/minigames/goolagoon/surfrescgoo/SRPlayerScriptCalls.h"
#include "game/system/GameObjectType.h"
#include "engine/macros.h"
#include "engine/scripts/ScriptThis.h"

// The button that casts, through the pad's button map
static const int BUTTON_CAST = 0x66;  // A

inline Vector3::Vector3() {}

#pragma explicit_zero_data on
// The range of the cast power
float g_srCastPowerMin = 0.0f;
float g_srCastPowerMax = 1.0f;
// The default offsets of the point on an item the hook goes for (items set their own)
float g_srItemHookOffsetX = 0.0f;
float g_srItemHookOffsetY = 0.0f;
float g_srItemHookOffsetZ = 0.0f;
// The range of how far along its flight the hook is
float g_srHookFlightMin = 0.0f;
float g_srHookFlightMax = 1.0f;
// The default offsets of a caught item from the hook (items set their own)
float g_srCatchOffsetX = 0.0f;
float g_srCatchOffsetY = 0.0f;
float g_srCatchOffsetZ = 0.0f;
// The range of the computer's cast power
float g_srBotCastPowerMin = 0.0f;
float g_srBotCastPowerMax = 1.0f;
// The shortest time reeling takes
float g_srReelTimeMin = 0.01f;
// The range of the cast power a script's given
float g_srScriptCastPowerMin = 0.0f;
float g_srScriptCastPowerMax = 1.0f;
#pragma explicit_zero_data reset

// Whether the line's let go: the button's released, or the computer's power reaches its item's
// distance (off by a quarter if it's to miss)
static inline bool HasReleasedCast(IThink_SR_Player* a_player) {
    if (a_player->m_padIndex >= 0) {
        Gamepad* pad = g_input->GetPad(a_player->m_padIndex, INPUT_GAME);
        if (pad != 0 && pad->JustReleased(BUTTON_CAST)) {
            return true;
        }
    } else {
        IThink_SR_Manager* manager = a_player->GetManager();
        if (manager != 0) {
            float power = manager->GetItemDistance(a_player->m_targetItem);
            if (a_player->m_isBotMiss) {
                if (power < 0.25f) {
                    power += 0.25f;
                } else {
                    power -= 0.25f;
                }
            }
            if (a_player->m_castPower >= power) {
                return true;
            }
        }
    }
    return false;
}

// 0x802138F8
IThink_SR_Player::~IThink_SR_Player() {
}

// 0x8021397C
IThink_SR_Player* CreateIThink_SR_Player(GameObject* a_object, IThink_SR_PlayerData* a_data) {
    IThink_SR_Player* player = (IThink_SR_Player*)MemAlloc(sizeof(IThink_SR_Player), 0);
    new (player) IThink_SR_Player;
    player->SetOwner(a_object);
    player->SetUp(a_data, true);
    player->m_managerName = a_data->m_managerName;
    player->m_lineLength = a_data->m_lineLength;
    player->m_hookName = a_data->m_hookName;
    player->m_lineName = a_data->m_lineName;
    player->m_rodBone = a_data->m_rodBone;
    player->m_rodName = a_data->m_rodName;
    player->m_gravity = a_data->m_gravity;
    player->m_catchRadius = a_data->m_catchRadius;
    player->m_fullPowerTime = a_data->m_fullPowerTime;
    player->m_castWidth = a_data->m_castWidth;
    player->m_reelSpeed = a_data->m_reelSpeed;
    player->m_reelHeight = a_data->m_reelHeight;
    //! @bug: nothing has set m_state yet, so this tests whatever the memory held. Were that
    //! STATE_SCRIPTED, the mover wouldn't be set up; STATE_REELING would leave the player reeling
    player->ScriptedStateEnable(IThink_SR_Player::STATE_SCRIPTED);
    BindSRPlayerLib(g_scriptMachine);
    return player;
}

// 0x80213B18
void IThink_SR_Player::Release() {
    if (m_catch != 0) {
        delete m_catch;
    }
    this->~IThink_SR_Player();
    MemFree(this);
}

// Makes a_matrix the identity, a component at a time
static inline void SetIdentity(Transform& a_matrix) {
    a_matrix.m_right.x = 1.0f;
    a_matrix.m_up.x = 0.0f;
    a_matrix.m_at.x = 0.0f;
    a_matrix.m_pos.x = 0.0f;
    a_matrix.m_right.y = 0.0f;
    a_matrix.m_up.y = 1.0f;
    a_matrix.m_at.y = 0.0f;
    a_matrix.m_pos.y = 0.0f;
    a_matrix.m_right.z = 0.0f;
    a_matrix.m_up.z = 0.0f;
    a_matrix.m_at.z = 1.0f;
    a_matrix.m_pos.z = 0.0f;
    a_matrix.m_flags = 0;
    a_matrix.m_pad1 = 0;
    a_matrix.m_pad2 = 0;
    a_matrix.m_pad3 = 0;
}

// 0x80213B70
// Finds the manager, makes the hook, rod and line, and puts the rod in its hand
bool IThink_SR_Player::Activate() {
    GameObject* object;
    World* world;
    GameObject* manager;
    const char* zoneName;
    GameObject* hook;
    GameObject* rod;
    bool activated;
    activated = IThinkPlayer::Activate();
    object = GetPlayerObject();
    world = object->m_world;
    m_walkTarget = AsVector3(object->m_frame->modelling.pos);
    manager = world->FindObject(m_managerName);
    if (manager != 0) {
        m_manager = manager->m_handle;
    }
    zoneName = object->m_zones[0]->m_data->m_name;
    hook = world->CreateObject(m_hookName, 0, zoneName, false);
    if (hook != 0) {
        m_hook = hook->m_handle;
    }
    rod = world->CreateObject(m_rodName, 0, zoneName, false);
    if (rod != 0) {
        m_rod = rod->m_handle;
        Transform transform;
        SetIdentity(transform);
        transform.m_flags &= ~MATRIX_IDENTITY;
        RwFrameTransform(rod->m_frame, reinterpret_cast<const RwMatrixTag*>(&transform), 0);
        object->GetOrCreateHierarchy()->AddChild(rod->GetOrCreateHierarchy(), m_rodBone);
    }
    Line* line = static_cast<Line*>(world->CreateObject(m_lineName, 0, zoneName, false));
    if (line != 0) {
        line->m_startObject = rod;
        line->m_endObject = hook;
    }
    // Curve 0: as the difficulty rises, a pad player's hook must get closer to catch and the
    // computer player's needn't get as close
    float scale = GetCurveValue(0, false, m_difficulty);
    if (m_padIndex < 0) {
        scale *= -1.0f;
    }
    m_catchRadius -= m_catchRadius * scale;
    return activated;
}

// 0x80213D64
// A script's state change while reeling waits until the hook's in
void IThink_SR_Player::ScriptedStateEnable(int a_state) {
    if (a_state == STATE_SCRIPTED) {
        if (m_state == STATE_CASTING) {
            CallScriptFunction(GetPlayerObject(), "OnCastInterruptedByScriptedState");
        }
        if (m_state == STATE_REELING && !m_isScriptedPending) {
            m_isScriptedPending = true;
            return;
        }
        m_isScriptedPending = false;
    }
    if (a_state != m_state) {
        IMoveBiPed* mover = static_cast<IMoveBiPed*>(GetPlayerObject()->m_move);
        mover->SetScriptFlags(0);
        mover->SetTopSpeed(0.0f);
        mover->SetFlags(0);
        switch (a_state) {
        case STATE_WALKING:
            mover->SetScriptFlags(MOVE_OPT_DIRECTION | MOVE_OPT_STOP_AT_TARGET | MOVE_OPT_TOP_SPEED |
                                  MOVE_OPT_UNSCALED);
            m_hookVelocity.x = m_hookVelocity.y = m_hookVelocity.z = 0.0f;
            m_targetTime = 0.0f;
            break;
        case STATE_SCRIPTED:
            mover->SetScriptFlags(MOVE_OPT_UNSCALED);
            mover->SetTopSpeed(m_topSpeed);
            break;
        case STATE_CASTING:
            mover->StopPhysics();
            mover->SetSpeed(0.0f);
            mover->SetScriptFlags(MOVE_OPT_DIRECTION | MOVE_OPT_STOP_AT_TARGET | MOVE_OPT_UNSCALED);
            m_animController.FadeOutAll(0.01f);
            m_castTimer = 0.0f;
            m_swingTime = m_anims[ANIM_PULL_BACK].m_anim != 0
                              ? m_anims[ANIM_PULL_BACK].m_anim->m_duration
                              : 0.0f;
            break;
        case STATE_UNUSED:
            break;
        case STATE_FAILED_CAST:
            mover->StopPhysics();
            mover->SetSpeed(0.0f);
            mover->SetScriptFlags(MOVE_OPT_DIRECTION | MOVE_OPT_STOP_AT_TARGET | MOVE_OPT_UNSCALED);
            m_animController.FadeOutAll(0.01f);
            m_castTimer = 0.0f;
            break;
        }
        m_state = a_state;
        m_step = CAST_PULL_BACK;
    }
}

// 0x80213FB8
void IThink_SR_Player::Update(float a_dt) {
    switch (m_state) {
    case STATE_WALKING:
        UpdateWalking(a_dt);
        break;
    case STATE_SCRIPTED:
        UpdateScripted(a_dt);
        break;
    case STATE_CASTING:
        UpdateCasting(a_dt);
        break;
    case STATE_FAILED_CAST:
        UpdateFailedCast(a_dt);
        break;
    case STATE_REELING:
        UpdateReeling(a_dt);
        break;
    }
    UpdateEffects(a_dt);
}

// 0x80214060
// Just swings the hook and plays the walking
void IThink_SR_Player::UpdateScripted(float a_dt) {
    IAnimate* anim = GetPlayerObject()->m_animate;
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(GetPlayerObject()->m_move);
    SwingHook(a_dt);
    UpdateTopSpeed(&m_anims[ANIM_RUN]);
    PlayMoveAnims(mover, anim);
}

// 0x802140C4
// Walking: by the computer, or by the pad's stick (relative to the camera), casting on a button
void IThink_SR_Player::UpdateWalking(float a_dt) {
    SwingHook(a_dt);
    IAnimate* anim;
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(GetPlayerObject()->m_move);
    anim = GetPlayerObject()->m_animate;
    UpdateTopSpeed(&m_anims[ANIM_RUN]);
    if (m_padIndex >= 0) {
        Viewport* view = ViewportAt(m_viewIndex);
        Camera* camera = view != 0 ? view->GetCamera() : 0;
        Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
        if (pad != 0) {
            float x = pad->GetAxis(0) / 127.0f;
            float y = pad->GetAxis(1) / 127.0f;
            if (camera != 0) {
                const RwMatrixTag* ltm = RwFrameGetLTM(camera->m_frame);
                Vector3 at(ltm->at);
                Vector3 right(ltm->right);
                Vector3 dir(0.0f, 0.0f, 0.0f);
                Vector3 flat = at;
                flat.y = 0.0f;
                Normalize(flat);
                flat *= -y;
                dir += flat;
                flat = right;
                flat.y = 0.0f;
                Normalize(flat);
                flat *= -x;
                dir += flat;
                dir *= m_topSpeed;
                float playSpeed = m_animController.m_playSpeed;
                float speed = sqrtf(dir.LengthSquared()) * playSpeed;
                if (speed > m_topSpeed * playSpeed) {
                    speed = m_topSpeed * playSpeed;
                }
                if (speed < m_topSpeed / 10.0f) {
                    speed = 0.0f;
                }
                Normalize(dir);
                mover->SetTopSpeed(speed);
                if (speed > 0.000001f) {
                    mover->SetTarget(&dir);
                    mover->SetFlags(MOVE_STATE_TO_TARGET);
                } else {
                    mover->SetFlags(0);
                }
                if (pad->IsHeld(BUTTON_CAST)) {
                    if (CanCast()) {
                        ScriptedStateEnable(STATE_CASTING);
                    } else {
                        ScriptedStateEnable(STATE_FAILED_CAST);
                    }
                }
            }
        } else {
            mover->SetFlags(0);
        }
    } else {
        UpdateBotWalking(a_dt);
    }
    PlayMoveAnims(mover, anim);
}

// 0x80214840
// The computer walks level with an item (in x) and casts; after 5 seconds it tries another
void IThink_SR_Player::UpdateBotWalking(float a_dt) {
    m_targetTime += a_dt;
    GameObject* object = GetPlayerObject();
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(object->m_move);
    mover->SetScriptFlags(MOVE_OPT_UNSCALED);
    mover->SetTopSpeed(m_topSpeed);
    mover->SetTurnSpeed(540.0f);
    RestoreTarget(mover);
    IThink_SR_Manager* manager = GetManager();
    if (manager != 0) {
        if (!manager->IsItemAfloat(m_targetItem)) {
            m_targetItem = manager->PickItem(GameObjectHandle());
        }
    }
    GameObject* item = GetObject(m_targetItem);
    if (item == 0) {
        m_targetItem = manager->PickItem(GameObjectHandle());
        item = GetObject(m_targetItem);
    }
    if (item != 0) {
        m_walkTarget.x = item->m_frame->modelling.pos.x;
        mover->SetTarget(&m_walkTarget);
        mover->SetFlags(MOVE_STATE_TO_TARGET);
        if (sqrtf((m_walkTarget - Vector3(object->m_frame->modelling.pos)).LengthSquared()) < 0.5f) {
            if (CanCast()) {
                // Curve 1: the chance of timing the cast well
                float roll = RandRange(0.0f, 1.0f);
                m_isBotMiss = roll > GetCurveValue(1, true, m_difficulty);
                ScriptedStateEnable(STATE_CASTING);
            } else {
                ScriptedStateEnable(STATE_FAILED_CAST);
            }
        } else if (m_targetTime >= 5.0f) {
            m_targetItem = manager->PickItem(m_targetItem);
            m_targetTime = 0.0f;
        }
    }
    SteerBot(a_dt, mover);
}

// 0x80214C28
// Casting: pulls back (the power rising) until let go, swings the line out and then flies the hook
// to the item (or into the water)
void IThink_SR_Player::UpdateCasting(float a_dt) {
    GameObject* object = GetPlayerObject();
    IAnimate* anim;
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(object->m_move);
    anim = object->m_animate;
    mover->SetFlags(MOVE_STATE_TURN_TO_TARGET);
    mover->SetTarget(&Vector3(0.0f, 0.0f, 1.0f));
    switch (m_step) {
    case CAST_PULL_BACK: {
        m_castTimer += a_dt;
        m_castPower = Clamp(m_castTimer / m_fullPowerTime, g_srCastPowerMin, g_srCastPowerMax);
        if (HasReleasedCast(this)) {
            m_step = CAST_SWING;
            m_castTimer = 0.0f;
            SR_CallScript(GetPlayerObject(), "OnCastReleased", m_castPower);
        }
        if (m_castTimer >= m_fullPowerTime) {
            CallScriptFunction(GetPlayerObject(), "OnCastFullPower");
            m_step = CAST_FULL_POWER;
            m_castPower = 1.0f;
        }
        SwingHook(a_dt);
        m_animController.BeginUpdate(anim);
        SetAnimPhase(m_anims[ANIM_PULL_BACK], m_castPower);
        m_anims[ANIM_PULL_BACK].m_weight = 1.0f;
        m_animController.EndUpdate();
        break;
    }
    case CAST_FULL_POWER:
        if (HasReleasedCast(this)) {
            SR_CallScript(GetPlayerObject(), "OnCastReleased", m_castPower);
            m_step = CAST_SWING;
            m_castTimer = 0.0f;
        }
        SwingHook(a_dt);
        m_animController.BeginUpdate(anim);
        m_anims[ANIM_FULL_POWER].m_weight = 1.0f;
        m_animController.EndUpdate();
        break;
    case CAST_SWING: {
        m_castTimer += a_dt;
        float fraction = m_castTimer / m_swingTime;
        m_animController.BeginUpdate(anim);
        m_anims[ANIM_FULL_POWER].m_weight = -1.0f;
        m_anims[ANIM_PULL_BACK].m_weight = -1.0f;
        m_anims[ANIM_RELEASE].m_weight = 1.0f;
        float start = 1.0f - m_castPower;
        float phase = fraction * (1.0f - start) + start;
        SetAnimPhase(m_anims[ANIM_RELEASE], phase);
        m_anims[ANIM_RELEASE].m_weight = 1.0f;
        m_animController.EndUpdate();
        GameObject* hook = GetObject(m_hook);
        GameObject* rod = GetObject(m_rod);
        if (hook != 0 && rod != 0) {
            Vector3 rodPos(RwFrameGetLTM(rod->m_frame)->pos);
            Matrix matrix = hook->m_frame->modelling;
            float radius = Lerp(m_lineLength, m_lineLength * m_castPower, fraction);
            Vector3 pos = rodPos;
            pos.y += -radius * (float)cos(3.1415927f * fraction);
            pos.z += -radius * (float)sin(3.1415927f * fraction);
            matrix.pos.x = pos.x;
            matrix.pos.y = pos.y;
            matrix.pos.z = pos.z;
            matrix.flags &= ~MATRIX_IDENTITY;
            RwFrameTransform(hook->m_frame, &matrix, 0);
        }
        if (fraction >= 1.0f) {
            m_step = CAST_HOOK_FLIES;
            if (hook != 0) {
                m_hookStartPos = AsVector3(hook->m_frame->modelling.pos);
                IThink_SR_Manager* manager = GetManager();
                if (manager != 0) {
                    m_hookItem = manager->AimCast(m_castPower, m_catchRadius, m_hookStartPos,
                                                  m_hookTargetPos);
                }
                m_castTimer = 0.0f;
            }
        }
        break;
    }
    case CAST_HOOK_FLIES: {
        m_castTimer += a_dt;
        GameObject* hook = GetObject(m_hook);
        if (hook != 0) {
            Matrix matrix = hook->m_frame->modelling;
            Vector3 pos(matrix.pos);
            IThink_SR_Manager* manager = GetManager();
            GameObject* item = GetObject(m_hookItem);
            if (item == 0 || !manager->IsItemAfloat(m_hookItem)) {
                m_hookItem = manager->FindItemNear(m_catchRadius, m_hookTargetPos, pos);
                item = GetObject(m_hookItem);
            } else {
                m_hookTargetPos = AsVector3(item->m_frame->modelling.pos);
            }
            Vector3 goal = m_hookTargetPos;
            if (item != 0 && item->m_script != 0) {
                goal.x += item->m_script->GetFloat("m_hookOffsetX", g_srItemHookOffsetX);
                goal.y += item->m_script->GetFloat("m_hookOffsetY", g_srItemHookOffsetY);
                goal.z += item->m_script->GetFloat("m_hookOffsetZ", g_srItemHookOffsetZ);
            }
            // It falls onto the goal in the time gravity would take
            float height = m_hookStartPos.y - goal.y;
            float fallTime = sqrtf(2.0f * -height / m_gravity);
            float progress = Clamp(m_castTimer / fallTime, g_srHookFlightMin, g_srHookFlightMax);
            pos.x = Lerp(m_hookStartPos.x, goal.x, progress);
            pos.z = Lerp(m_hookStartPos.z, goal.z, progress);
            pos.y = height * (float)cos(1.5707964f * progress) + goal.y;
            matrix.pos.x = pos.x;
            matrix.pos.y = pos.y;
            matrix.pos.z = pos.z;
            matrix.flags &= ~MATRIX_IDENTITY;
            RwFrameTransform(hook->m_frame, &matrix, 0);
            const Vector3& toGoal = pos - goal;
            if (sqrtf(toGoal.LengthSquared()) < 0.1f) {
                m_hookHeight = 0.15f;
                m_catch = manager->CatchItem(m_catchRadius, pos);
                if (m_catch != 0) {
                    GameObject* caught = GetObject(m_catch->m_object);
                    if (caught != 0) {
                        Transform offset;
                        SetIdentity(offset);
                        if (caught->m_script != 0) {
                            float ox = caught->m_script->GetFloat("m_hookOffsetX", g_srCatchOffsetX);
                            float oy = caught->m_script->GetFloat("m_hookOffsetY", g_srCatchOffsetY);
                            float oz = caught->m_script->GetFloat("m_hookOffsetZ", g_srCatchOffsetZ);
                            m_hookHeight = oy;
                            RwMatrixTag* rwOffset = reinterpret_cast<RwMatrixTag*>(&offset);
                            Vector3 point(ox, oy, oz);
                            Vector3 back = point * -1.0f;
                            rwOffset->pos.x = back.x;
                            rwOffset->pos.y = back.y;
                            rwOffset->pos.z = back.z;
                        }
                        RwMatrixTag* rwOffset = reinterpret_cast<RwMatrixTag*>(&offset);
                        rwOffset->flags &= ~MATRIX_IDENTITY;
                        RwFrameTransform(caught->m_frame, rwOffset, 0);
                        hook->GetOrCreateHierarchy()->AddChild(caught->GetOrCreateHierarchy(), "");
                        SR_CallScript(GetPlayerObject(), "OnHookedItem", hook->m_handle, m_catch->m_object);
                    }
                } else {
                    SR_CallScript(GetPlayerObject(), "OnHookSplash", hook->m_handle);
                }
                StartReeling();
            }
        }
        m_animController.BeginUpdate(anim);
        m_anims[ANIM_CAST_IDLE].m_weight = 1.0f;
        m_animController.EndUpdate();
        break;
    }
    }
}

// 0x80215954
// A failed cast: still charges for the computer, and goes back to walking when let go
void IThink_SR_Player::UpdateFailedCast(float a_dt) {
    IAnimate* anim = GetPlayerObject()->m_animate;
    bool isBot = m_padIndex < 0;
    if (isBot) {
        m_castTimer += a_dt;
        m_castPower = Clamp(m_castTimer / m_fullPowerTime, g_srBotCastPowerMin, g_srBotCastPowerMax);
    }
    if (HasReleasedCast(this)) {
        if (isBot) {
            IThink_SR_Manager* manager = GetManager();
            if (manager != 0) {
                m_targetItem = manager->PickItem(m_targetItem);
            }
        }
        ScriptedStateEnable(STATE_WALKING);
    }
    SwingHook(a_dt);
    m_animController.BeginUpdate(anim);
    m_anims[ANIM_FAIL_CAST].m_weight = 1.0f;
    m_animController.EndUpdate();
}

// 0x80215B48
// Puts the hook on the water and works out how long reeling it in takes
void IThink_SR_Player::StartReeling() {
    GameObject* hook = GetObject(m_hook);
    GameObject* rod = GetObject(m_rod);
    if (hook != 0 && rod != 0) {
        Matrix matrix = hook->m_frame->modelling;
        float x = matrix.pos.x;
        float z = matrix.pos.z;
        IThink_SR_Manager* manager = GetManager();
        float y = manager != 0 ? m_hookHeight + manager->GetWaterHeight(z) : m_hookHeight;
        matrix.pos.x = x;
        matrix.pos.y = y;
        matrix.pos.z = z;
        matrix.flags &= ~MATRIX_IDENTITY;
        RwFrameTransform(hook->m_frame, &matrix, 0);
        m_reelStart = Vector3(x, y, z);
        m_reelEnd = Vector3(RwFrameGetLTM(rod->m_frame)->pos);
        m_reelEnd.y = y;
    }
    const Vector3& delta = m_reelEnd - m_reelStart;
    m_reelDuration = sqrtf(delta.LengthSquared()) / m_reelSpeed;
    m_reelDuration = g_srReelTimeMin > m_reelDuration ? g_srReelTimeMin : m_reelDuration;
    m_reelTime = 0.0f;
    ScriptedStateEnable(STATE_REELING);
    CallScriptFunction(GetPlayerObject(), "OnHookRecoilStart");
}

// 0x80215EA0
// Reeling: swings the hook (and the catch) back to the rod, then scores it
void IThink_SR_Player::UpdateReeling(float a_dt) {
    IAnimate* anim = GetPlayerObject()->m_animate;
    m_reelTime += a_dt;
    if (m_reelTime < m_reelDuration) {
        GameObject* hook = GetObject(m_hook);
        Matrix matrix = hook->m_frame->modelling;
        float fraction = m_reelTime / m_reelDuration;
        Vector3 from = m_reelStart;
        Vector3 to = m_reelEnd;
        Vector3 pos = from + (to - from) * fraction;
        pos.y += m_reelHeight * (float)sin(3.1415927f * fraction);
        matrix.pos.x = pos.x;
        matrix.pos.y = pos.y;
        matrix.pos.z = pos.z;
        matrix.flags &= ~MATRIX_IDENTITY;
        RwFrameTransform(hook->m_frame, &matrix, 0);
    } else {
        CallScriptFunction(GetPlayerObject(), "OnHookRecoilFinish");
        if (m_catch != 0) {
            AddToScore(m_catch->m_points, m_catch->m_isBeachBall);
            GameObject* object = GetObject(m_catch->m_object);
            if (object != 0) {
                object->Destroy();
            }
            delete m_catch;
            m_catch = 0;
        }
        if (m_isScriptedPending) {
            ScriptedStateEnable(STATE_SCRIPTED);
        } else {
            ScriptedStateEnable(STATE_WALKING);
        }
    }
    m_animController.BeginUpdate(anim);
    if (m_step == 0) {
        int wind = ANIM_WIND_START;
        if (m_catch != 0) {
            wind = ANIM_WIND_ITEM;
        }
        m_anims[wind].m_weight = 1.0f;
        float phase = m_anims[wind].m_blend != 0 ? m_anims[wind].m_blend->GetPhase() : 0.0f;
        if (phase > 0.95f) {
            m_step++;
        }
    } else {
        m_anims[ANIM_WIND_LOOP].m_weight = 1.0f;
    }
    m_animController.EndUpdate();
}

// 0x802161CC
// Adds to the score (never below 0) and tells the script
void IThink_SR_Player::AddToScore(int a_points, bool a_isBeachBall) {
    m_score += a_points;
    if (m_score < 0) {
        m_score = 0;
    }
    SR_CallScript(GetPlayerObject(), "OnScore", m_score, a_points, a_isBeachBall != 0);
}

// 0x80216240
// A pendulum from the rod's end, damped
void IThink_SR_Player::SwingHook(float a_dt) {
    GameObject* hook = GetObject(m_hook);
    GameObject* rod = GetObject(m_rod);
    if (rod != 0 && hook != 0) {
        const RwMatrixTag* ltm = RwFrameGetLTM(rod->m_frame);
        Vector3 top(ltm->pos);
        Matrix matrix = hook->m_frame->modelling;
        Vector3 pos(matrix.pos);
        Vector3 dir = Normalized(pos - top);
        m_hookVelocity.y += m_gravity * a_dt;
        float speedSq = m_hookVelocity.LengthSquared();
        float drag = (-1.0f * speedSq) / m_lineLength;
        Vector3 pull(dir.x * drag, dir.y * drag, dir.z * drag);
        m_hookVelocity += pull * a_dt;
        m_hookVelocity -= dir * Dot(m_hookVelocity, dir);
        m_hookVelocity *= 0.95f;
        pos += m_hookVelocity * a_dt;
        dir = Normalized(pos - top);
        pos = top + dir * m_lineLength;
        matrix.pos.x = pos.x;
        matrix.pos.y = pos.y;
        matrix.pos.z = pos.z;
        matrix.flags &= ~MATRIX_IDENTITY;
        RwFrameTransform(hook->m_frame, &matrix, 0);
    }
}

// 0x8021675C
// Not if another player near in x is further out in z or is busy casting or reeling
bool IThink_SR_Player::CanCast() {
    GameObject* self = GetPlayerObject();
    SBLevel* level = static_cast<SBLevel*>(self->m_world);
    Vector3 selfPos(self->m_frame->modelling.pos);
    for (int i = 0; i < level->m_playerObjects.m_size; i++) {
        GameObjectHandle handle = level->m_playerObjects[i];
        if (!(handle == self->m_handle)) {
            GameObject* object = GetObject(handle);
            if (object != 0) {
                Vector3 pos(object->m_frame->modelling.pos);
                if (fabsf(pos.x - selfPos.x) < m_castWidth) {
                    IThink_SR_Player* other = static_cast<IThink_SR_Player*>(object->m_think);
                    if (pos.z > selfPos.z || !other->IsFree()) {
                        CallScriptFunction(GetPlayerObject(), "OnNoCast");
                        return false;
                    }
                }
            }
        }
    }
    CallScriptFunction(GetPlayerObject(), "OnCast");
    return true;
}

// ObjectWorld.h's GetCollisionWorld changes the code here
static inline CollisionWorld* GetCollisionWorld(GameObject* a_object) {
    return a_object->m_world->m_collisionWorld;
}

// What it collides with
static inline int GetBlockMask(const CollisionObject* a_collision) {
    return a_collision->m_blockMask;
}

// 0x80216888
// Looks round for walls with the probes and walks the clearest way towards where it was going
void IThink_SR_Player::SteerBot(float a_dt, IMoveBiPed* a_mover) {
    if (!(a_mover->GetFlags() & MOVE_STATE_TO_TARGET)) {
        return;
    }
    if (a_dt >= 0.0f && m_steer.m_easeTime >= 0.0f) {
        m_steer.m_easeTime -= a_dt;
    }
    CollisionWorld* world = GetCollisionWorld(GetPlayerObject());
    if (world == 0) {
        return;
    }
    CollisionHit hit;
    Matrix matrix = GetPlayerObject()->m_frame->modelling;
    Vector3 pos(matrix.pos);
    float reach = m_steer.m_probeRange - m_steer.m_probeRadius;
    Vector3 dir = *a_mover->GetTarget();
    dir -= pos;
    float length = sqrtf(dir.LengthSquared());
    if (length - m_steer.m_probeRadius < reach) {
        reach = length - m_steer.m_probeRadius;
    }
    if (reach <= 0.0f) {
        return;
    }
    Normalize(dir);
    int i;
    for (i = 0; i < ARRAY_SIZE(m_probes); i++) {
        m_probes[i].m_isClear = true;
        Vector3 way;
        m_probes[i].GetDirection(&way);
        m_probes[i].m_dot = Dot(way, dir);
        m_probes[i].m_clearDistance = reach;
    }

    // Its own collision object is left out while the probes are cast
    CollisionObject* body = GetPlayerObject()->m_collide->m_object;
    int mask = GetBlockMask(body);
    body->m_blockMask = 0;
    bool allClear = true;
    bool allBlocked = true;
    for (i = 0; i < ARRAY_SIZE(m_probes); i++) {
        Vector3 from(pos);
        from.y += 0.3f;
        Vector3 to;
        m_probes[i].GetDirection(&to);
        to *= reach;
        to += from;
        from.y += m_steer.m_probeRadius;
        to.y += m_steer.m_probeRadius;
        if (world->CastSphere(m_steer.m_probeRadius, &from, &to, &hit, GROUP_OBJECT | GROUP_PLAYER,
                              (unsigned int)GetPlayerObject()->m_zones[0]) &&
            fabsf(hit.m_normal.y) < 0.5f) {
            m_probes[i].m_isClear = false;
            from -= hit.m_point;
            m_probes[i].m_clearDistance = sqrtf(from.LengthSquared());
        }
        allClear &= m_probes[i].m_isClear;
        allBlocked &= !m_probes[i].m_isClear;
    }
    GetPlayerObject()->m_collide->m_object->m_blockMask = mask;

    if (allClear) {
        // It heads back to where it was going
        if (a_dt >= 0.0f && m_steer.m_easeTime > 0.0f) {
            Vector3 target = *a_mover->GetTarget();
            m_steer.m_savedTarget = target;
            m_steer.m_hasSavedTarget = true;
            Vector3 step = target - m_steer.m_easedTarget;
            step *= 2.0f * a_dt;
            step += m_steer.m_easedTarget;
            a_mover->SetTarget(&step);
            m_steer.m_easedTarget = step;
        }
        return;
    }

    int best = -1;
    if (allBlocked) {
        float bestDist = -1.0f;
        for (i = 0; i < ARRAY_SIZE(m_probes); i++) {
            if (m_probes[i].m_clearDistance > bestDist) {
                best = i;
                bestDist = m_probes[i].m_clearDistance;
            }
        }
    } else {
        float bestDot = -1.5f;
        for (i = 0; i < ARRAY_SIZE(m_probes); i++) {
            if (m_probes[i].m_isClear && m_probes[i].m_dot > bestDot) {
                best = i;
                bestDot = m_probes[i].m_dot;
            }
        }
    }
    if (best >= 0) {
        Vector3 way;
        m_probes[best].GetDirection(&way);
        way *= 2.0f * m_steer.m_probeRange;
        way += pos;
        m_steer.m_savedTarget = *a_mover->GetTarget();
        m_steer.m_hasSavedTarget = true;
        if (a_dt >= 0.0f) {
            if (m_steer.m_easeTime <= 0.0f) {
                m_steer.m_easedTarget = m_steer.m_savedTarget;
            }
            m_steer.m_easeTime = 0.5f;
            Vector3 step = way - m_steer.m_easedTarget;
            step *= 2.0f * a_dt;
            step += m_steer.m_easedTarget;
            a_mover->SetTarget(&step);
            m_steer.m_easedTarget = step;
        } else {
            a_mover->SetTarget(&way);
        }
    }
}

// 0x80217344
IThink_SR_Manager* IThink_SR_Player::GetManager() {
    GameObject* object = GetObject(m_manager);
    return object != 0 ? static_cast<IThink_SR_Manager*>(object->m_think) : 0;
}

// 0x80217390
// Plays standing or running for how fast it's going
void IThink_SR_Player::PlayMoveAnims(IMoveBiPed* a_mover, IAnimate* a_anim) {
    m_animController.BeginUpdate(a_anim);
    float speed = sqrtf(a_mover->GetActualVelocity()->LengthSquared());
    if (a_mover->GetFlags() & MOVE_STATE_STOP_TO_TURN) {
        m_anims[ANIM_IDLE].m_weight = 1.0f;
    } else if (m_animController.BlendBySpeed(speed, &m_anims[ANIM_IDLE], &m_anims[ANIM_RUN])) {
        if (speed > 0.001f) {
            m_anims[ANIM_RUN].m_weight = 1.0f;
            m_anims[ANIM_IDLE].m_weight = -1.0f;
            a_anim->SetMotionSpeed(speed, BONE_SET_RUN);
        }
    } else if (m_animController.BlendBySpeed(speed, &m_anims[ANIM_RUN], 0)) {
        a_anim->SetMotionSpeed(speed, BONE_SET_RUN);
    }
    m_animController.EndUpdate();
}

// 0x802175B8
void IThink_SR_Player::NameAnimations() {
    m_anims[ANIM_IDLE].m_flags = ANIM_CYCLE;
    m_anims[ANIM_IDLE].m_name = "Idle";
    m_anims[ANIM_RUN].m_flags = ANIM_CYCLE;
    m_anims[ANIM_RUN].m_name = "Run";
    m_anims[ANIM_PULL_BACK].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_PULL_BACK].m_name = "PullBack";
    m_anims[ANIM_PULL_BACK].m_blendOutTime = 0.1f;
    m_anims[ANIM_FULL_POWER].m_flags = ANIM_CYCLE;
    m_anims[ANIM_FULL_POWER].m_name = "FullPower";
    m_anims[ANIM_RELEASE].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_RELEASE].m_name = "Release";
    m_anims[ANIM_RELEASE].m_blendOutTime = 0.1f;
    m_anims[ANIM_WIND_ITEM].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_WIND_ITEM].m_name = "WindItem";
    m_anims[ANIM_WIND_ITEM].m_blendOutTime = 0.1f;
    m_anims[ANIM_WIND_START].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_WIND_START].m_name = "WindStart";
    m_anims[ANIM_WIND_START].m_blendOutTime = 0.1f;
    m_anims[ANIM_WIND_LOOP].m_flags = ANIM_CYCLE;
    m_anims[ANIM_WIND_LOOP].m_name = "WindLoop";
    m_anims[ANIM_CAST_IDLE].m_flags = ANIM_CYCLE;
    m_anims[ANIM_CAST_IDLE].m_name = "CastIdle";
    m_anims[ANIM_FAIL_CAST].m_flags = ANIM_CYCLE;
    m_anims[ANIM_FAIL_CAST].m_name = "FailCast";
}

// The think part of the script's object (NULL if it isn't a player)
static inline IThink_SR_Player* GetSRPlayer(gmThread* a_thread) {
    GameObject* object = GetThisObject(a_thread);
    if (object == 0) {
        return 0;
    }
    if (object->GetType() != GOT_SR_PLAYER) {
        return 0;
    }
    return static_cast<IThink_SR_Player*>(object->m_think);
}

// 0x80217718
void IThink_SR_Player::OnAnimationEvent(AnimControllerEntry* a_entry, const char* a_event) {
    IThinkPlayer::OnAnimationEvent(a_entry, a_event);
}

// 0x80217738
// SR_AddToScore(points); no script calls it
static int gmfSR_AddToScore(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(points, 0);
    IThink_SR_Player* player = GetSRPlayer(a_thread);
    if (player == 0) {
        return GM_EXCEPTION;
    }
    player->AddToScore(points, false);
    return GM_OK;
}

// 0x8021780C
// SR_GetScore(); no script calls it
static int gmfSR_GetScore(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    IThink_SR_Player* player = GetSRPlayer(a_thread);
    if (player == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(player->m_score);
    return GM_OK;
}

// 0x802178EC
// SR_GetCastPower()
static int gmfSR_GetCastPower(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    IThink_SR_Player* player = GetSRPlayer(a_thread);
    if (player == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushFloat(Clamp(player->m_castPower, g_srScriptCastPowerMin, g_srScriptCastPowerMax));
    return GM_OK;
}

// 0x802179F0
// SR_ScriptedStateEnable(on)
static int gmfSR_ScriptedStateEnable(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    IThink_SR_Player* player = GetSRPlayer(a_thread);
    if (player == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(on, 0);
    if (!on) {
        player->ScriptedStateEnable(IThink_SR_Player::STATE_WALKING);
    } else {
        player->ScriptedStateEnable(IThink_SR_Player::STATE_SCRIPTED);
    }
    return GM_OK;
}

static gmFunctionEntry s_SR_PlayerLib[] = {
    {"SR_AddToScore", gmfSR_AddToScore},
    {"SR_GetScore", gmfSR_GetScore},
    {"SR_GetCastPower", gmfSR_GetCastPower},
    {"SR_ScriptedStateEnable", gmfSR_ScriptedStateEnable},
};

// 0x80217AE0
void BindSRPlayerLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_SR_PlayerLib, ARRAY_SIZE(s_SR_PlayerLib));
}
