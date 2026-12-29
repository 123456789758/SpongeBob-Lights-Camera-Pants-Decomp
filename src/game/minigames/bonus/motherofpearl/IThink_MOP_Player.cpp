// Mother of Pearl: The player's think part: it keeps the player in the trench of a quarter of the
// arena, steers it from a pad or by an AI that runs to where the pearls are heading, smacks back
// the pearls close by, and gives the scripts functions to control it.
// The file name is made up (the original's isn't known). The gmf functions are named after their
// script functions (real); the other names are made up. Unknown things keep their address names.
#include "game/minigames/bonus/motherofpearl/MOPPlayer.h"
#include "game/minigames/bonus/motherofpearl/IThink_MOP_Player.h"
#include "game/minigames/bonus/motherofpearl/IThink_MOP_Clamu.h"
#include "game/rendering/Viewport.h"
#include "engine/system/GameLoop.h"
#include "engine/input/Gamepad.h"
#include "engine/animation/AnimBlender.h"
#include "engine/objects/parts/IMoveBiPed.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/memory/EngineHeap.h"
#include "engine/camera/FollowCameraMode.h"
#include "gmCallScript.h"
#include "gmMachine.h"
#include "gmThread.h"
#include "game/UnlockIds.h"
#include "game/system/GameObjectType.h"
#include "game/system/SBGame.h"
#include "gmVector3Lib.h"
#include "engine/macros.h"

inline Vector3::Vector3() {}

const char* g_clamuName = "Clamu";

static inline IThink_MOP_Clamu* GetClamuPart(GameObject* a_clamu) {
    return static_cast<IThink_MOP_Clamu*>(a_clamu->m_think);
}

inline IThink_MOP_Clamu* FindClamu(GameObject* a_object) {
    return GetClamuPart(a_object->m_world->FindObject(g_clamuName));
}

// Whether a button went down or up this frame (Gamepad::JustPressed takes an int, which compiles
// differently here)
inline bool IsPressed(Gamepad* a_pad, unsigned char a_button) {
    int bit = a_pad->m_buttonMap != 0 ? a_pad->m_buttonMap[a_button] : a_button;
    return (a_pad->m_buttons & (1 << bit)) != 0 && (a_pad->m_prevButtons & (1 << bit)) == 0;
}
// Likewise not Gamepad::JustReleased
inline bool IsReleased(Gamepad* a_pad, unsigned char a_button) {
    int bit = a_pad->m_buttonMap != 0 ? a_pad->m_buttonMap[a_button] : a_button;
    return (a_pad->m_buttons & (1 << bit)) == 0 && (a_pad->m_prevButtons & (1 << bit)) != 0;
}

// 0x80244088
IThink_MOP_Player::IThink_MOP_Player()
    : m_moveSpeed(0.0f), m_height(0.0f), m_smackAim(0.0f), m_arenaRadius(0.0f), m_aiSpeed(0.0f), m_trenchMin(0.0f),
      m_trenchMax(0.0f), m_trenchFirstEnd(0.0f, 0.0f), m_trenchSecondEnd(0.0f, 0.0f), m_isAtNegativeZ(false),
      m_isAtPositiveX(false), m_collisionRectangleLength(0.0f), m_groundHeight(0.0f), m_botError(0.0f),
      m_smackStrength(0.0f), m_startposLoc(0.0f, 0.0f, 0.0f), m_trenchEdgeOffset(0.0f) {
    unk3F0 = 0.0f;
    unk3F4 = 0.0f;
    unk3F8 = 0.0f;
    m_isAtNegativeZ = false;
    m_isAtPositiveX = false;
    m_targetPearl = 0;
    unk400 = 0.0f;
    unk404 = 0.0f;
    m_botSmackChance = 0.0f;
    m_isHeightPending = true;
    m_movementState = false;
    m_switchTimer = 0.0f;
#if AVOID_UB || FIX_BUGS
    m_state = STATE_SCRIPTED;  // unset until the factory asks for STATE_PLAYING, which reads it
#endif
}

// 0x80244198
void IThink_MOP_Player::ResolveTrenchRestrictions() {
    Matrix matrix = GetPlayerObject()->m_frame->modelling;
    Vector3 position = matrix.pos;
    if (position.x > 0.0f) {
        m_isAtPositiveX = true;
        if (position.z > 0.0f) {
            m_trenchFirstEnd = FlatVector(m_trenchMax, m_trenchMin);
            m_trenchSecondEnd = FlatVector(m_trenchMin, m_trenchMax);
            m_isAtNegativeZ = false;
        } else {
            m_trenchFirstEnd = FlatVector(m_trenchMin, -m_trenchMax);
            m_trenchSecondEnd = FlatVector(m_trenchMax, -m_trenchMin);
            m_isAtNegativeZ = true;
        }
    } else {
        m_isAtPositiveX = false;
        if (position.z > 0.0f) {
            m_trenchFirstEnd = FlatVector(-m_trenchMin, m_trenchMax);
            m_trenchSecondEnd = FlatVector(-m_trenchMax, m_trenchMin);
            m_isAtNegativeZ = false;
        } else {
            m_trenchFirstEnd = FlatVector(-m_trenchMax, -m_trenchMin);
            m_trenchSecondEnd = FlatVector(-m_trenchMin, -m_trenchMax);
            m_isAtNegativeZ = true;
        }
    }
}

// 0x8024433C
IThink_MOP_Player::~IThink_MOP_Player() {
}

// 0x802443C0
IThink_MOP_Player* CreateIThink_MOP_Player(MOPPlayer* a_object, MOP_PlayerData* a_data) {
    IThink_MOP_Player* player = static_cast<IThink_MOP_Player*>(MemAlloc(sizeof(IThink_MOP_Player), 0));
    ConstructIThink_MOP_Player(player);
    player->SetOwner(a_object);
    player->SetUp(a_data, true);
    player->m_moveSpeed = a_data->m_moveSpeed;
    player->m_height = a_data->m_height;
    player->SetCollisionRectangleLength(a_data->m_collisionRectangleLength);
    player->m_botError = player->GetCurveValue(0, true, player->m_difficulty);
    player->m_aiSpeed = 4.0f * player->GetCurveValue(1, true, player->m_difficulty) + 1.0f;
    player->m_botSmackChance = player->GetCurveValue(2, true, player->m_difficulty);
    //! @bug: nothing has set m_state yet, and SetScriptedState does nothing if the new memory happens
    //! to hold the state asked for
    player->SetScriptedState(IThink_MOP_Player::STATE_PLAYING);
    BindMOPPlayerLib(g_scriptMachine);
    return player;
}

// 0x802444C0
void IThink_MOP_Player::Release() {
    this->~IThink_MOP_Player();
    MemFree(this);
}

// 0x80244504
// Takes the sizes of the arena and the trench from the Clamu
bool IThink_MOP_Player::Activate() {
    bool isActivated = IThinkPlayer::Activate();
    IThink_MOP_Clamu* clamu = FindClamu(GetPlayerObject());
    m_arenaRadius = clamu->m_arenaRadius;
    m_smackAim = clamu->m_smackAim;
    m_groundHeight = clamu->m_groundHeight;
    m_trenchMin = clamu->m_trenchMin;
    m_trenchMax = clamu->m_trenchMax;
    m_smackStrength = clamu->m_smackStrength;
    fn_80244710();
    return isActivated;
}

// 0x8024458C
void IThink_MOP_Player::UpdateAim() {
    IThink_MOP_Clamu* clamu = FindClamu(GetPlayerObject());
    float radius = clamu->m_trenchInnerRadius;
    Matrix matrix = GetPlayerObject()->m_frame->modelling;
    Vector3 position = matrix.pos;
    FlatVector hit;
    FlatVector direction;
    FlatVector start;
    FlatVector centre;
    float distance;
    direction.x = position.x;
    direction.y = position.z;
    centre.x = centre.y = 0.0f;
    start.x = start.y = 0.0f;
    MOP_IntersectCircle(radius, &start, &direction, &centre, &hit, &distance);
    float height = m_groundHeight;
    if (m_padIndex >= 0) {
        Vector3 aim = Vector3(0.0f, height, 0.0f) - position;
        NormalizeVector(&aim);
    }
}

// 0x80244710
void IThink_MOP_Player::fn_80244710() {
    unk40C = 0.5f + m_botError;
}

// 0x80244724
void IThink_MOP_Player::SetScriptedState(int a_state) {
    if (a_state != m_state) {
        switch (a_state) {
            case STATE_PLAYING:
                if (GetPlayerObject()->m_move->GetType() == 3) {
                    IMove* mover = GetPlayerObject()->m_move;
                    mover->SetScriptFlags(MOVE_OPT_TOP_SPEED);
                    mover->SetFlags(0);
                }
                break;
            case STATE_SCRIPTED:
                if (GetPlayerObject()->m_move->GetType() == 3) {
                    IMove* mover = GetPlayerObject()->m_move;
                    mover->SetScriptFlags(MOVE_OPT_UNSCALED);
                    mover->SetFlags(0);
                }
                break;
        }
        m_state = a_state;
    }
}

// 0x8024483C
void IThink_MOP_Player::Update(float a_dt) {
    UpdateAim();
    if (m_isHeightPending) {
        Matrix matrix = GetPlayerObject()->GetMatrix();
        Vector3 position = matrix.pos;
        position.y += m_height;
        matrix.pos.x = position.x;
        matrix.pos.y = position.y;
        matrix.pos.z = position.z;
        matrix.flags &= ~MATRIX_IDENTITY;
        RwFrameTransform(GetPlayerObject()->m_frame, &matrix, 0);
        m_height = position.y;
        m_isHeightPending = false;
    }
    switch (m_state) {
        case STATE_PLAYING:
            UpdatePlaying(a_dt);
            break;
        case STATE_SCRIPTED:
            UpdateScripted(a_dt);
            break;
    }
    UpdateEffects(a_dt);
}

// 0x802449C4
void IThink_MOP_Player::NameAnimations() {
    m_anims[ANIM_IDLE].m_flags = ANIM_CYCLE;
    m_anims[ANIM_IDLE].m_name = "Idle";
    m_anims[ANIM_HIT].m_flags = ANIM_BLEND_OUT_AFTER;
    m_anims[ANIM_HIT].m_name = "Hit";
    m_anims[ANIM_HIT].m_blendOutTime = 20.0f;
    m_anims[ANIM_STEP_LEFT].m_flags = ANIM_CYCLE;
    m_anims[ANIM_STEP_LEFT].m_name = "Step_L";
    m_anims[ANIM_STEP_RIGHT].m_flags = ANIM_CYCLE;
    m_anims[ANIM_STEP_RIGHT].m_name = "Step_R";
}

// 0x80244A64
void IThink_MOP_Player::OnAnimationEvent(AnimControllerEntry* a_anim, const char* a_event) {
    IThinkPlayer::OnAnimationEvent(a_anim, a_event);
}

static inline Gamepad* GetPlayerPad(int a_padIndex) {
    Gamepad* pad = g_input->GetPad(a_padIndex, INPUT_GAME);
    return pad;
}

static inline void ClearTarget(IMoveBiPed* a_mover) {
    Vector3 zero;
    zero.x = zero.y = zero.z = 0.0f;
    a_mover->SetTarget(&zero);
}

// Has the mover go the way from one point to the other
static inline void MoveBetween(IMoveBiPed* a_mover, const Vector3& a_from, const Vector3& a_to) {
    Vector3 offset;
    offset.x = a_to.x - a_from.x;
    offset.y = a_to.y - a_from.y;
    offset.z = a_to.z - a_from.z;
    a_mover->MoveBy(&offset, 0);
}

static inline float GetPlaySpeed(const AnimController& a_controller) {
    return a_controller.m_playSpeed;
}

// 0x80244A84
void IThink_MOP_Player::UpdatePlaying(float a_dt) {
    m_switchTimer += a_dt;
    GameObject* object = GetPlayerObject();
    IMoveBiPed* mover = GetMover();
    IThink_MOP_Clamu* clamu = FindClamu(object);
    if (m_padIndex < 0 && !clamu->m_arePearlsStopped) {
        UpdateAI(a_dt);
        return;
    }
    Viewport* view = ViewportAt(m_viewIndex);
    Camera* camera = view != 0 ? view->GetCamera() : 0;
    Gamepad* pad = GetPlayerPad(m_padIndex);
    if (pad != 0) {
        float stickX = (float)pad->GetAxis(0) / 127.0f;
        float stickY = (float)pad->GetAxis(1) / 127.0f;
        if (!clamu->m_arePearlsStopped && camera != 0) {
            RwMatrixTag* ltm = RwFrameGetLTM(camera->m_frame);
            Vector3 forward(ltm->at);
            Vector3 right(ltm->right);
            Vector3 move(0.0f, 0.0f, 0.0f);
            Vector3 flat;
            flat.x = forward.x;
            flat.y = 0.0f;
            flat.z = forward.z;
            NormalizeVector(&flat);
            flat *= -stickY;
            move += flat;
            flat.x = right.x;
            flat.y = 0.0f;
            flat.z = right.z;
            NormalizeVector(&flat);
            flat *= -stickX;
            move += flat;
            float playSpeed = GetPlaySpeed(m_animController);
            move *= m_topSpeed;
            float speed = playSpeed * VectorLength(move);
            if (speed < m_topSpeed / 10.0f) {
                speed = 0.0f;
            }
            if (speed > 1e-6f) {
                Matrix matrix = object->m_frame->modelling;
                Vector3 position = matrix.pos;
                Vector3 next = position + move * a_dt * m_moveSpeed;
                NormalizeVector(&next);
                next *= m_arenaRadius;
                next.y = m_height;
                ClampToTrench(&next);
                ClearTarget(mover);
                MoveBetween(mover, position, next);
                mover->SetFlags(MOVE_STATE_TURN_TO_TARGET);
                PlayStepAnim(&position, &next);
                m_movementState = true;
            } else {
                mover->SetFlags(0);
                PlayIdleAnim();
                m_movementState = false;
            }
        }
        for (int i = ACTION_B_FA; i <= ACTION_B_FD; i++) {
            if (IsPressed(pad, i)) {
                IScript* script = object->m_script;
                if (script != 0 && gmCallScript::BeginObject("OnButtonPressed", &script->m_table,
                                                             script->GetUserObject(), true)) {
                    gmCallScript::Thread()->m_user = (int)object;
                    gmCallScript::AddParamInt(i - ACTION_B_FA);
                    gmCallScript::End();
                }
            }
            if (IsReleased(pad, i)) {
                IScript* script = object->m_script;
                if (script != 0 && gmCallScript::BeginObject("OnButtonReleased", &script->m_table,
                                                             script->GetUserObject(), true)) {
                    gmCallScript::Thread()->m_user = (int)object;
                    gmCallScript::AddParamInt(i - ACTION_B_FA);
                    gmCallScript::End();
                }
            }
        }
    } else {
        mover->SetFlags(0);
        PlayIdleAnim();
        m_movementState = false;
    }
}

// 0x80245810
const Vector3* IThink_MOP_Player::ClampToTrench(Vector3* a_position) {
    if (m_isAtNegativeZ == 1) {
        if (a_position->x < m_trenchFirstEnd.x - m_trenchEdgeOffset) {
            a_position->x = m_trenchFirstEnd.x - m_trenchEdgeOffset;
        }
    } else if (a_position->x > m_trenchFirstEnd.x + m_trenchEdgeOffset) {
        a_position->x = m_trenchFirstEnd.x + m_trenchEdgeOffset;
    }
    if (m_isAtPositiveX == 1) {
        if (a_position->z < m_trenchFirstEnd.y - m_trenchEdgeOffset) {
            a_position->z = m_trenchFirstEnd.y - m_trenchEdgeOffset;
        }
    } else if (a_position->z > m_trenchFirstEnd.y + m_trenchEdgeOffset) {
        a_position->z = m_trenchFirstEnd.y + m_trenchEdgeOffset;
    }
    if (m_isAtNegativeZ == 1) {
        if (a_position->x > m_trenchSecondEnd.x + m_trenchEdgeOffset) {
            a_position->x = m_trenchSecondEnd.x + m_trenchEdgeOffset;
        }
    } else if (a_position->x < m_trenchSecondEnd.x - m_trenchEdgeOffset) {
        a_position->x = m_trenchSecondEnd.x - m_trenchEdgeOffset;
    }
    if (m_isAtPositiveX == 1) {
        if (a_position->z > m_trenchSecondEnd.y + m_trenchEdgeOffset) {
            a_position->z = m_trenchSecondEnd.y + m_trenchEdgeOffset;
        }
    } else if (a_position->z < m_trenchSecondEnd.y - m_trenchEdgeOffset) {
        a_position->z = m_trenchSecondEnd.y - m_trenchEdgeOffset;
    }
    return a_position;
}

// 0x80245938
bool IThink_MOP_Player::IsInTrench(const Vector3* a_position) {
    bool inX = true;
    bool inZ = true;
    if (m_isAtNegativeZ == 1) {
        if (a_position->x < m_trenchFirstEnd.x) {
            inX = false;
        }
    } else if (a_position->x > m_trenchFirstEnd.x) {
        inX = false;
    }
    if (m_isAtPositiveX == 1) {
        if (a_position->z < m_trenchFirstEnd.y) {
            inZ = false;
        }
    } else if (a_position->z > m_trenchFirstEnd.y) {
        inZ = false;
    }
    if (m_isAtNegativeZ == 1) {
        if (a_position->x > m_trenchSecondEnd.x) {
            inX = false;
        }
    } else if (a_position->x < m_trenchSecondEnd.x) {
        inX = false;
    }
    if (m_isAtPositiveX == 1) {
        if (a_position->z > m_trenchSecondEnd.y) {
            inZ = false;
        }
    } else if (a_position->z < m_trenchSecondEnd.y) {
        inZ = false;
    }
    return (inX || inZ) != 0;
}

// 0x80245A44
MOP_Reach IThink_MOP_Player::CheckReach(const Vector3* a_position) {
    Matrix matrix = GetPlayerObject()->m_frame->modelling;
    Vector3 position = matrix.pos;
    MOP_Reach reach;
    reach.m_player = GetPlayerObject()->m_handle;
    if (a_position->x < position.x + m_collisionRectangleLength &&
        a_position->x > position.x - m_collisionRectangleLength &&
        a_position->z < position.z + m_collisionRectangleLength &&
        a_position->z > position.z - m_collisionRectangleLength) {
        reach.m_isInReach = true;
    }
    return reach;
}

// 0x80245B60
// Runs to where the nearest pearl heading for the trench will reach it
void IThink_MOP_Player::UpdateAI(float a_dt) {
    GameObject* object = GetPlayerObject();
    IMoveBiPed* mover = static_cast<IMoveBiPed*>(object->m_move);
    Matrix matrix = object->m_frame->modelling;
    Vector3 position = matrix.pos;
    Array<MOP_Pearl*> pearls = FindClamu(object)->GetPearls();
    if ((int)pearls.m_size > 0) {
        float bestZ, bestX;
        float previousX;
        float previousZ;
        float bestDistance = 1000.0f;
        MOP_Pearl* bestPearl = 0;
        bool found = false;
        GameObjectHandle bestHandle;
        GameObjectHandle previousHandle;
        bool hasPrevious = false;
        bestX = bestZ = 0.0f;
        for (int i = 0; i < (int)pearls.m_size; i++) {
            MOP_Pearl* pearl = pearls[i];
            Matrix pearlMatrix = GetObject(pearl->m_object)->m_frame->modelling;
            FlatVector hit(0.0f, 0.0f);
            float distance = 0.0f;
            FlatVector direction(pearl->m_velocity.x, pearl->m_velocity.z);
            Vector3 pearlPosition = pearlMatrix.pos;
            FlatVector start;
            FlatVector centre;
            centre.x = centre.y = 0.0f;
            start = FlatVector(pearlPosition.x, pearlPosition.z);
            MOP_IntersectCircle(m_arenaRadius, &start, &direction, &centre, &hit, &distance);
            Vector3 target(hit.x, m_height, hit.y);
            if (IsInTrench(&target) && distance < bestDistance) {
                previousHandle = bestHandle;
                found = true;
                bestPearl = pearl;
                bestDistance = distance;
                previousX = bestX;
                previousZ = bestZ;
                bestX = hit.x;
                bestZ = hit.y;
                bestHandle = pearl->m_object;
            }
        }
        if (bestHandle.m_value != previousHandle.m_value) {
            if (sqrtf(bestX * bestX + bestZ * bestZ) !=
                sqrtf(previousX * previousX + previousZ * previousZ) &&
                sqrtf(previousX * previousX + previousZ * previousZ) > 0.0f) {
                hasPrevious = true;
            }
        }
        if (found) {
            //! @bug: m_targetPearl is never set, so this also holds for the pearl the AI already chose: it
            //! rolls again every 2 seconds, not only for a new or deflected pearl.
            if ((bestHandle.m_value != m_targetPearl.m_value || bestPearl->m_hasTurned == 1) &&
                m_switchTimer > 2.0f) {
#if FIX_BUGS
                m_targetPearl = bestHandle;  // one roll for each pearl
#endif
                if (RandRange(0.0f, 1.0f) > m_botError) {
                    if (hasPrevious) {
                        bestX = previousX;
                        bestZ = previousZ;
                    }
                    m_switchTimer = 0.0f;
                }
            }
            Vector3 next(bestX, m_height, bestZ);
            // The point is built twice: the original's stack has both
            Vector3 step = Vector3(bestX, m_height, bestZ) - position;
            next = position + step * a_dt * m_aiSpeed;
            NormalizeVector(&next);
            next *= m_arenaRadius;
            next.y = m_height;
            ClampToTrench(&next);
            ClearTarget(mover);
            MoveBetween(mover, position, next);
            mover->SetFlags(MOVE_STATE_TURN_TO_TARGET);
            PlayStepAnim(&position, &next);
            m_movementState = true;
        } else {
            PlayIdleAnim();
            m_movementState = false;
        }
    }
}

// 0x802466C0
void MOP_IntersectCircle(float a_radius, const FlatVector* a_start, FlatVector* a_direction,
                         const FlatVector* a_centre, FlatVector* a_out, float* a_distance) {
    a_direction->Normalize();
    FlatVector direction = *a_direction;
    float lengthSquared = direction.LengthSquared();
    FlatVector toCentre = *a_centre - *a_start;
    // Both lengths are unused: only the compare each square root starts with is left of them
    float length = direction.Length();
    float along = toCentre.x * direction.x + toCentre.y * direction.y;
    float secondLength = direction.Length();
    float halfChord = sqrtf(along * along + (a_radius * a_radius - toCentre.LengthSquared()));
    float entry = along - halfChord;
    *a_out = *a_start + direction * entry + direction * halfChord * 2.0f;
    *a_distance = entry * sqrtf(lengthSquared) + 2.0f * (halfChord * sqrtf(lengthSquared));
}

// 0x80246B34
void IThink_MOP_Player::SmackPearl() {
    GameObject* pearlObject;
    GameObject* object = GetPlayerObject();
    IThinkPlayerObject* playerObject = static_cast<IThinkPlayerObject*>(object);
    Matrix matrix = playerObject->m_frame->modelling;
    Vector3 position = matrix.pos;
    IThink_MOP_Clamu* clamu = static_cast<IThink_MOP_Clamu*>(playerObject->m_world->FindObject(g_clamuName)->m_think);
    bool isSmacked = false;
    Array<MOP_Pearl*> pearls = clamu->GetPearls();
    if ((int)pearls.m_size > 0) {
        MOP_Pearl* pearl;
        for (int i = 0; i < (int)pearls.m_size; i++) {
            pearl = pearls[i];
            pearlObject = GetObject(pearl->m_object);
            //! @bug: pearlObject is used here and only checked for NULL further down. Nothing destroys the object
            //! of a listed pearl, so it doesn't show
#if FIX_BUGS
            if (pearlObject == 0) {
                continue;
            }
#endif
            Matrix pearlMatrix = pearlObject->m_frame->modelling;
            Vector3 pearlPosition = pearlMatrix.pos;
            float distance = Distance(pearlPosition, position);
            float fromMiddle = 0.3f + Distance(pearlPosition, Vector3(0.0f, clamu->m_groundHeight, 0.0f));
            if (distance < clamu->m_smackReach + (clamu->m_arenaRadius - clamu->m_trenchInnerRadius) &&
                fromMiddle < clamu->m_arenaRadius) {
                CheckReach(&pearlPosition);
                Vector3 velocity = Vector3(0.0f, m_groundHeight, 0.0f) - position;
                Vector3 aim = GetSmackDirection(&pearlPosition);
                velocity.x += aim.x;
                velocity.z += aim.z;
                NormalizeVector(&velocity);
                velocity *= clamu->m_pearlSpeed;
                velocity *= m_smackStrength;
                velocity.y = 0.0f;
                pearl->m_position.y = clamu->m_groundHeight;
                pearl->m_velocity = velocity;
                pearl->m_hasBouncedOffPlayer = false;
                pearl->m_isScored = false;
                pearl->m_hasTurned = true;
                pearl->m_hasBounced = true;
                pearl->m_bounceTime = 0.0f;
                pearl->m_isSmacked = true;
                pearl->m_owner = GetPlayerObject()->GetHandle();
                if (pearlObject != 0) {
                    if (!pearl->m_isSmackReported) {
                        CallScriptWithObject(String("OnSuccessfulSmack"), pearlObject);
                        pearl->m_isSmackReported = true;
                    }
                    isSmacked = true;
                }
            }
        }
        m_animController.BeginUpdate(object->m_animate);
        m_anims[ANIM_HIT].m_weight = 1.0f;
        m_animController.EndUpdate();
    }
    if (!isSmacked) {
        CallScriptWithObject(String("OnUnsuccessfulSmack"), playerObject);
    }
}

// 0x8024737C
// Away from the player
Vector3 IThink_MOP_Player::GetSmackDirection(Vector3* a_pearlPosition) {
    Matrix matrix = GetPlayerObject()->m_frame->modelling;
    Vector3 position = matrix.pos;
    Vector3 direction = *a_pearlPosition - position;
    direction *= m_smackAim;
    return direction;
}

// 0x80247480
void IThink_MOP_Player::CallOnBotPearlSmack(GameObject* a_pearl) {
    m_animController.BeginUpdate(GetPlayerObject()->m_animate);
    m_anims[ANIM_HIT].m_weight = 1.0f;
    m_animController.EndUpdate();
    CallScriptWithObject(String("OnBotPearlSmack"), a_pearl);
}

// 0x80247504
int IThink_MOP_Player::GetPadIndex() {
    return m_padIndex;
}

// 0x8024750C
void IThink_MOP_Player::SetCollisionRectangleLength(float a_length) {
    m_collisionRectangleLength = a_length;
    UpdateAim();
}

// 0x80247530
void IThink_MOP_Player::UpdateScripted(float a_dt) {
    PlayIdleAnim();
}

// 0x80247550
// Steps left or right for a move along x, except near the ends of the trench
void IThink_MOP_Player::PlayStepAnim(Vector3* a_from, Vector3* a_to) {
    IAnimate* animate = GetPlayerObject()->m_animate;
    float move = a_to->x - a_from->x;
    if (0.0f != move) {
        FlatVector target(a_to->x, a_to->z);
        if ((target - m_trenchFirstEnd).Length() > 0.5f && (target - m_trenchSecondEnd).Length() > 0.5f) {
            bool isTowardsPositiveX;
            if (move > 0.0f) {
                isTowardsPositiveX = true;
            } else {
                isTowardsPositiveX = false;
            }
            // Which step it is depends on the side of the arena
            bool playsStepLeft = false;
            bool playsStepRight = false;
            if (m_isAtNegativeZ == 1) {
                if (isTowardsPositiveX == 1) {
                    playsStepLeft = true;
                }
                if (isTowardsPositiveX == 0) {
                    playsStepRight = true;
                }
            }
            if (m_isAtNegativeZ == 0) {
                if (isTowardsPositiveX == 0) {
                    playsStepLeft = true;
                }
                if (isTowardsPositiveX == 1) {
                    playsStepRight = true;
                }
            }
            if (playsStepLeft) {
                if (m_anims[ANIM_HIT].m_blend != 0) {
                    if (GetPhaseOf(m_anims[ANIM_HIT].m_blend) > 0.97f) {
                        m_animController.BeginUpdate(animate);
                        m_anims[ANIM_STEP_LEFT].m_weight = 1.0f;
                        m_animController.EndUpdate();
                    }
                } else {
                    m_animController.BeginUpdate(animate);
                    m_anims[ANIM_STEP_LEFT].m_weight = 1.0f;
                    m_animController.EndUpdate();
                }
            } else if (playsStepRight) {
                if (m_anims[ANIM_HIT].m_blend != 0) {
                    if (GetPhaseOf(m_anims[ANIM_HIT].m_blend) > 0.97f) {
                        m_animController.BeginUpdate(animate);
                        m_anims[ANIM_STEP_RIGHT].m_weight = 1.0f;
                        m_animController.EndUpdate();
                    }
                } else {
                    m_animController.BeginUpdate(animate);
                    m_anims[ANIM_STEP_RIGHT].m_weight = 1.0f;
                    m_animController.EndUpdate();
                }
            }
        } else {
            PlayIdleAnim();
        }
    } else {
        PlayIdleAnim();
    }
}

// 0x8024790C
// Once a smack is over
void IThink_MOP_Player::PlayIdleAnim() {
    IAnimate* animate = GetPlayerObject()->m_animate;
    if (m_anims[ANIM_HIT].m_blend != 0) {
        if (GetPhaseOf(m_anims[ANIM_HIT].m_blend) > 0.97f) {
            m_animController.BeginUpdate(animate);
            m_anims[ANIM_IDLE].m_weight = 1.0f;
            m_animController.EndUpdate();
        }
    } else {
        m_animController.BeginUpdate(animate);
        m_anims[ANIM_IDLE].m_weight = 1.0f;
        m_animController.EndUpdate();
    }
}

// NULL if the object isn't a Mother of Pearl player
inline IThink_MOP_Player* GetPlayerPart(GameObject* a_object) {
    if (a_object == 0) {
        return 0;
    }
    if (a_object->GetType() != GOT_MOP_PLAYER) {
        return 0;
    }
    return static_cast<IThink_MOP_Player*>(a_object->m_think);
}

// 0x802479A4
// MOP_Player_SetScriptedState(scripted)
int gmfMOP_Player_SetScriptedState(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    GM_CHECK_INT_PARAM(scripted, 0);
    IThink_MOP_Player* player = GetPlayerPart(static_cast<GameObject*>(a_thread->ThisUser_NoChecks()));
    if (player == 0) {
        return GM_EXCEPTION;
    }
    if (scripted) {
        player->SetScriptedState(IThink_MOP_Player::STATE_SCRIPTED);
    } else {
        player->SetScriptedState(IThink_MOP_Player::STATE_PLAYING);
    }
    return GM_OK;
}

// 0x80247B50
// MOP_Player_GetPadIndex(): a leftover, no script calls it
int gmfMOP_Player_GetPadIndex(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    IThink_MOP_Player* player = GetPlayerPart(static_cast<GameObject*>(a_thread->ThisUser_NoChecks()));
    if (player == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(player->m_padIndex);
    return GM_OK;
}

// 0x80247C30
// MOP_Player_SmackPearl()
int gmfMOP_Player_SmackPearl(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    IThink_MOP_Player* player = GetPlayerPart(static_cast<GameObject*>(a_thread->ThisUser_NoChecks()));
    if (player == 0) {
        return GM_EXCEPTION;
    }
    player->SmackPearl();
    return GM_OK;
}

// 0x80247CD4
// MOP_Player_SetCollisionRectangleLength(length)
int gmfMOP_Player_SetCollisionRectangleLength(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    IThink_MOP_Player* player = GetPlayerPart(static_cast<GameObject*>(a_thread->ThisUser_NoChecks()));
    if (player == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_FLOAT_PARAM(length, 0);
    player->SetCollisionRectangleLength(length);
    return GM_OK;
}

// 0x80247DE4
// MOP_Player_GetCollisionRectangleLength()
int gmfMOP_Player_GetCollisionRectangleLength(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    IThink_MOP_Player* player = GetPlayerPart(static_cast<GameObject*>(a_thread->ThisUser_NoChecks()));
    if (player == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushFloat(player->m_collisionRectangleLength);
    return GM_OK;
}

// 0x80247EC4
// MOP_Player_ResolveTrenchRestrictions()
int gmfMOP_Player_ResolveTrenchRestrictions(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    IThink_MOP_Player* player = GetPlayerPart(static_cast<GameObject*>(a_thread->ThisUser_NoChecks()));
    if (player == 0) {
        return GM_EXCEPTION;
    }
    player->ResolveTrenchRestrictions();
    return GM_OK;
}

// 0x80247F68
// MOP_Player_GetMovementState(): a leftover, no script calls it
int gmfMOP_Player_GetMovementState(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    IThink_MOP_Player* player = GetPlayerPart(static_cast<GameObject*>(a_thread->ThisUser_NoChecks()));
    if (player == 0) {
        return GM_EXCEPTION;
    }
    if (player->m_movementState) {
        a_thread->PushInt(1);
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x80248088
// MOP_Player_SetStartposLoc(position)
int gmfMOP_Player_SetStartposLoc(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_USER_PARAM(Vector3*, GM_VECTOR3, position, 0);
    IThink_MOP_Player* player = GetPlayerPart(static_cast<GameObject*>(a_thread->ThisUser_NoChecks()));
    if (player == 0) {
        return GM_EXCEPTION;
    }
    player->m_startposLoc = *position;
    return GM_OK;
}

// 0x80248170
// MOP_Player_SetTrenchEdgeOffset(offset): stored negated
int gmfMOP_Player_SetTrenchEdgeOffset(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    IThink_MOP_Player* player = GetPlayerPart(static_cast<GameObject*>(a_thread->ThisUser_NoChecks()));
    if (player == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_FLOAT_PARAM(offset, 0);
    player->m_trenchEdgeOffset = -offset;
    return GM_OK;
}

// 0x80248284
// MOP_Player_GetTrenchEdgeOffset(): as stored, so negated. A leftover, no script calls it
int gmfMOP_Player_GetTrenchEdgeOffset(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    IThink_MOP_Player* player = GetPlayerPart(static_cast<GameObject*>(a_thread->ThisUser_NoChecks()));
    if (player == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushFloat(player->m_trenchEdgeOffset);
    return GM_OK;
}

// 0x80248364
void IThink_MOP_Player::CallScriptWithObject(const String& a_name, GameObject* a_object) {
    IScript* script = GetPlayerObject()->m_script;
    if (script != 0 && gmCallScript::BeginObject(a_name.m_chars, &script->m_table,
                                                 script->GetUserObject(), true)) {
        if (a_object != 0) {
            gmCallScript::AddParamUser(a_object->GetOrCreateScript()->GetUserObject());
        }
        gmCallScript::Thread()->m_user = (int)GetPlayerObject();
        gmCallScript::End();
    }
}

// 0x802485E4
void BindMOPPlayerLib(gmMachine* a_machine) {
    extern gmFunctionEntry s_MOP_PlayerLib[10];
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_MOP_PlayerLib, ARRAY_SIZE(s_MOP_PlayerLib));
}

// 0x80248614
IThink_MOP_Player* ConstructIThink_MOP_Player(IThink_MOP_Player* a_memory) {
    return new (a_memory) IThink_MOP_Player;
}

gmFunctionEntry s_MOP_PlayerLib[] = {
    { "MOP_Player_SetScriptedState", gmfMOP_Player_SetScriptedState },
    { "MOP_Player_GetPadIndex", gmfMOP_Player_GetPadIndex },
    { "MOP_Player_SmackPearl", gmfMOP_Player_SmackPearl },
    { "MOP_Player_SetCollisionRectangleLength", gmfMOP_Player_SetCollisionRectangleLength },
    { "MOP_Player_GetCollisionRectangleLength", gmfMOP_Player_GetCollisionRectangleLength },
    { "MOP_Player_ResolveTrenchRestrictions", gmfMOP_Player_ResolveTrenchRestrictions },
    { "MOP_Player_GetMovementState", gmfMOP_Player_GetMovementState },
    { "MOP_Player_SetStartposLoc", gmfMOP_Player_SetStartposLoc },
    { "MOP_Player_SetTrenchEdgeOffset", gmfMOP_Player_SetTrenchEdgeOffset },
    { "MOP_Player_GetTrenchEdgeOffset", gmfMOP_Player_GetTrenchEdgeOffset },
};
