// Tethered & Weathered: The kite's think part: flies it by wind and tilt on its rope, falls and
// crashes, goes back to the runner to be launched again, trails a tail for clams, and its script
// functions.
// The file name is made up (the original's isn't known). The gmf functions are named after their
// script functions (real); the other names are made up. Unknown things keep their address names.
#include "game/minigames/bonus/tetheredandweathered/IThink_TW_KitePlayer.h"
#include "game/effects/FxP2P.h"
#include "game/system/SBLevel.h"
#include "game/objects/IMoveFly.h"
#include "game/minigames/bonus/tetheredandweathered/TWKitePlayer.h"
#include "game/minigames/bonus/tetheredandweathered/TWGroundPlayer.h"
#include "game/minigames/bonus/tetheredandweathered/IThink_TW_Manager.h"
#include "game/minigames/bonus/tetheredandweathered/TWRotationX.h"
#include "game/UnlockIds.h"
#include "engine/physics/Transform.h"
#include "engine/physics/CollisionObject.h"
#include "engine/system/GameLoop.h"
#include "engine/input/Gamepad.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/objects/parts/IRenderPart.h"
#include "engine/input/Input.h"
#include "game/rendering/Viewport.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/memory/EngineHeap.h"
#include "engine/math/MatrixUtil.h"
#include "engine/files/ResourceSystem.h"
#include "game/system/GameObjectType.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "engine/math/VectorSet.h"
#include "engine/math/MatrixHelpers.h"
#include <math.h>
#include <new>
#include <stdlib.h>
#include <string.h>

inline Vector3::Vector3() {}

extern "C" {
RwMatrixTag* RwFrameGetLTM(RwFrame* frame);
RwFrame* RwFrameTransform(RwFrame* frame, const RwMatrixTag* a_matrix, int combine);
}

// FollowCameraMode.cpp: a length, and normalizing (returns the old length); called, not inlined
float VectorLength(const Vector3& a_vector);
float NormalizeVector(Vector3* a_vector);

void BindTWKitePlayerLib(gmMachine* a_machine);

// A flag of the effects (FxP2P.cpp)
extern signed char g_p2pStateFlag;

// The least rate the climb speed changes at
float g_minClimbEase = 0.5f;

// The object data of the kite's think part
struct IThink_TW_KitePlayerData : public TWKitePlayerData {
    /* 0xDC */ float m_foldSpeed;
    /* 0xE0 */ float m_catchHeight;
    /* 0xE4 */ float m_yaw;
    /* 0xE8 */ float m_minTilt;
    /* 0xEC */ float m_maxTilt;
    /* 0xF0 */ float m_tiltSpeed;
    /* 0xF4 */ float m_ropeLength;
    /* 0xF8 */ float m_tiltWindFactor;
    /* 0xFC */ float m_windFactor;
    /* 0x100 */ float m_liftFactor;
    /* 0x104 */ float m_minHeight;
    /* 0x108 */ float m_crashHeight;
    /* 0x10C */ float m_sink;
    /* 0x110 */ float m_driftTimeMin;
    /* 0x114 */ float m_driftTimeMax;
    /* 0x118 */ float m_driftRange;
    /* 0x11C */ float m_driftSpeed;
    /* 0x120 */ float m_stunTime;
    /* 0x124 */ float m_fallDelay;
    /* 0x128 */ float unk128;  // only copied to unk634
    /* 0x12C */ float m_pushDrag;
    /* 0x130 */ int unk130;    // only copied to unk63C
    /* 0x134 */ float m_pickUpDistance;
    /* 0x138 */ float m_launchSpeed;
    /* 0x13C */ float m_fallGravity;
    /* 0x140 */ int m_maxClams;
    /* 0x144 */ int m_tailLength;
    /* 0x148 */ float m_tailSegmentLength;
    /* 0x14C */ float m_tailPointMass;
    /* 0x150 */ float m_tailWindFactor;
    /* 0x154 */ float m_tailGravity;
    /* 0x158 */ const char* m_tailEffectName;
    /* 0x15C */ float m_aiDropReach;
    /* 0x160 */ float m_aiDropMinX;
    /* 0x164 */ float m_aiDropMaxX;
    /* 0x168 */ float unk168;  // only copied to unk69C
    /* 0x16C */ float unk16C;  // only copied to unk6A0
    /* 0x170 */ float m_aiClimbSpeed;
};

static inline void SetZero(Vector3& a_vector) {
    a_vector.x = a_vector.y = a_vector.z = 0.0f;
}

// Returns the length it had (a zero vector stays zero)
static inline float NormalizeByComponents(Vector3& a_vector) {
    float length = sqrtf(a_vector.x * a_vector.x + a_vector.y * a_vector.y + a_vector.z * a_vector.z);
    if (length == 0.0f) {
        SetZero(a_vector);
        return length;
    }
    a_vector *= 1.0f / length;
    return length;
}

static inline float GetFloorUnder(GameObject* a_object, const Vector3& a_position) {
    return TW_GetFloorHeight(a_object, &a_position.x);
}

static inline float GetMinHeight(const IThink_TW_KitePlayer* a_kite) {
    return a_kite->m_minHeight;
}

static inline float Sign(float a_value) {
    float sign = 0.0f;
    if (a_value > sign) {
        sign = 1.0f;
    } else if (a_value < -0.0f) {
        sign = -1.0f;
    }
    return sign;
}

// The manager (which has the wind) of a kite object
static inline IThink_TW_Manager* GetManagerPart(GameObject* a_kite) {
    return static_cast<IThink_TW_Manager*>(GetObject(static_cast<TWKitePlayer*>(a_kite)->m_manager)->m_think);
}

// A matrix as plain floats, so it's copied whole
struct TW_MatrixWords {
    /* 0x00 */ float m_words[16];
};

static inline void CopyMatrix(RwMatrixTag* a_out, const RwMatrixTag& a_matrix) {
    *reinterpret_cast<TW_MatrixWords*>(a_out) = reinterpret_cast<const TW_MatrixWords&>(a_matrix);
}

// The harder it blows and the more the kite's tilted, the faster
inline float IThink_TW_KitePlayer::GetWindSpeed(float a_wind) {
    return a_wind * (m_tiltWindFactor * fabsf(sinf(m_tilt)) + m_windFactor) * fabsf(a_wind);
}

static inline void TurnTo(IMoveFly* a_mover, const Vector3& a_direction) {
    a_mover->SetTarget(&a_direction);
}

// 0x800F8B90
IThink_TW_KitePlayer::IThink_TW_KitePlayer() {
    m_climbSpeed = 0.0f;
    m_tilt = 0.0f;
    m_facing = 1.0f;
    m_targetFacing = 1.0f;
    m_planeZ = 0.0f;
    m_ropeTight = false;
    m_looseVelocity.x = m_looseVelocity.y = m_looseVelocity.z = 0.0f;
    m_clamCount = 0;
    m_tailEffect = 0;
    m_tailLength = 0;
    m_state = STATE_FLY;
    m_hasControl = true;
    m_aiTimer = 0.0f;
    m_drift.z = 0.0f;
    m_drift.y = 0.0f;
    m_drift.x = 0.0f;
    m_driftTimer = 0.0f;
    m_driftTarget.z = 0.0f;
    m_driftTarget.y = 0.0f;
    m_driftTarget.x = 0.0f;
    m_stunTimer = 0.0f;
#if FIX_BUGS
    m_fallTimer = 0.0f;
#endif
    m_steerDirection = 0.0f;
    unk568 = 0;
    m_push.z = 0.0f;
    m_push.y = 0.0f;
    m_push.x = 0.0f;
    m_tailBone = 0;
    m_ropeBone = 0;
    m_kiteModel = 0;
    m_modelScale.x = 1.0f;
    m_modelScale.y = 1.0f;
    m_modelScale.z = 1.0f;
    m_warpPhase1 = 0.0f;
    m_warpPhase2 = 0.0f;
    m_warpPhase3 = 0.0f;
    m_warpLevel = 0.25f;
    m_targetWarpLevel = 0.25f;
    SetIdentity(&m_modelMatrix.m_matrix);
    m_foldSpeed = 0.0f;
    m_catchHeight = 0.0f;
    m_changeOverComplete = false;
    m_upTurnSpeed = 0.0f;
}

// 0x800F8D20
IThink_TW_KitePlayer::~IThink_TW_KitePlayer() {
}

// 0x800F8DBC
IThink_TW_KitePlayer* CreateIThink_TW_KitePlayer(GameObject* a_object, ObjectData* a_data) {
    IThink_TW_KitePlayerData* data = static_cast<IThink_TW_KitePlayerData*>(a_data);
    IThink_TW_KitePlayer* part = (IThink_TW_KitePlayer*)MemAlloc(sizeof(IThink_TW_KitePlayer), 0);
    new (part) IThink_TW_KitePlayer;
    part->SetOwner(a_object);
    part->SetUp(reinterpret_cast<IThinkPlayerData*>(a_data), true);
    part->m_foldSpeed = data->m_foldSpeed;
    part->m_catchHeight = data->m_catchHeight;
    part->m_yaw = 0.017453292f * data->m_yaw;
    part->m_minTilt = 0.017453292f * data->m_minTilt;
    part->m_maxTilt = 0.017453292f * data->m_maxTilt;
    part->m_tiltSpeed = 0.017453292f * data->m_tiltSpeed;
    part->m_ropeLength = data->m_ropeLength;
    part->m_tiltWindFactor = data->m_tiltWindFactor;
    part->m_windFactor = data->m_windFactor;
    part->m_liftFactor = data->m_liftFactor;
    part->m_minHeight = data->m_minHeight;
    part->m_crashHeight = data->m_crashHeight;
    part->m_sink = data->m_sink;
    part->m_driftTimeMin = data->m_driftTimeMin;
    part->m_driftTimeMax = data->m_driftTimeMax;
    part->m_driftRange = data->m_driftRange;
    part->m_driftSpeed = data->m_driftSpeed;
    part->m_stunTime = data->m_stunTime;
    part->m_fallDelay = data->m_fallDelay;
    part->unk634 = data->unk128;
    part->m_pushDrag = data->m_pushDrag;
    part->unk63C = data->unk130;
    part->m_pickUpDistance = data->m_pickUpDistance;
    part->m_launchSpeed = data->m_launchSpeed;
    part->m_fallGravity = data->m_fallGravity;
    part->m_maxClams = data->m_maxClams;
    part->m_tailLength = data->m_tailLength;
    part->m_tailSegmentLength = data->m_tailSegmentLength;
    part->m_tailPointMass = data->m_tailPointMass;
    part->m_tailWindFactor = data->m_tailWindFactor;
    part->m_tailGravity = data->m_tailGravity;
    part->m_tailEffectName = data->m_tailEffectName;
    part->m_aiDropReach = data->m_aiDropReach;
    part->m_aiDropMinX = data->m_aiDropMinX;
    part->m_aiDropMaxX = data->m_aiDropMaxX;
    part->unk69C = data->unk168;
    part->unk6A0 = data->unk16C;
    part->m_aiClimbSpeed = data->m_aiClimbSpeed;
    for (int i = 0; i < part->m_tailLength; i++) {
        part->m_tail.AddNew();
        SetZero(part->m_tail.m_data[i].m_position);
        SetZero(part->m_tail.m_data[i].m_velocity);
    }
    BindTWKitePlayerLib(g_scriptMachine);
    return part;
}

// 0x800F9038
// Finds the effect that draws the tail, and gathers the tail at the kite
bool IThink_TW_KitePlayer::Activate() {
    bool on = IThinkPlayer::Activate();
    if (m_tailEffectName != 0) {
        ResourceFile* resource = FindResource(m_tailEffectName);
        if (resource != 0) {
            m_tailEffect = static_cast<FxP2P*>(resource->GetData());
            if (m_tailEffect != 0) {
                m_tailEffect->SetLineCount(1);
            }
        }
    }
    GameObject* object = IComponent::m_owner;
    Vector3 position(object->m_frame->modelling.pos);
    for (int i = m_tailLength - 1; i >= 0; i--) {
        m_tail[i].m_position = position;
    }
    m_upTurnSpeed = 57.295776f * static_cast<IMoveFly*>(IComponent::m_owner->m_move)->m_upTurnSpeed;
    return on;
}

// 0x800F91E4
// Runs its state (flying, falling, going back, carried, launched), then its animations and model
void IThink_TW_KitePlayer::Update(float a_dt) {
    IMoveFly* mover = static_cast<IMoveFly*>(IComponent::m_owner->m_move);
    IAnimate* anim;
    mover->m_upTurnSpeed = 0.017453292f * m_upTurnSpeed;
    if (!IComponent::m_owner->m_collide->m_isInWorld) {
        // Out of the collision world, the collision object still follows the frame
        IMovePos moverPosition = mover->GetPosition();
        RwFrame* frame = IComponent::m_owner->m_frame;
        CollisionObject* collisionObject = IComponent::m_owner->m_collide->m_object;
        Vector3 offset(frame->modelling.pos.x - moverPosition.x, frame->modelling.pos.y - moverPosition.y,
                       frame->modelling.pos.z - moverPosition.z);
        if (collisionObject != 0) {
            collisionObject->m_movement = offset;
        }
    }
    UpdateTail(a_dt);
    bool turn = false;
    if (m_state == STATE_SCRIPTED) {
        UpdateScripted(a_dt);
        return;
    }
    if (m_hasControl && m_state == STATE_FLY) {
        UpdateControl(&turn, a_dt);
    }
    GameObject* model = LookUpHandle(m_kiteModel);
    if (model != 0) {
        Matrix matrix = model->GetMatrix();
        TransformRemoveScale((Transform*)&matrix, 0);
        ScaleAxes(matrix, m_modelScale);
        matrix.flags &= ~MATRIX_IDENTITY;
        RwFrameTransform(model->m_frame, &matrix, 0);
    }
    CollisionObject* ground;
    TWKitePlayer* self = static_cast<TWKitePlayer*>(IComponent::m_owner);
    anim = self->m_animate;
    IThink_TW_Manager* manager = static_cast<IThink_TW_Manager*>(GetObject(self->m_manager)->m_think);
    GameObject* runner = LookUpHandle(self->m_runner);
    IThink_TW_GroundPlayer* runnerPart = static_cast<IThink_TW_GroundPlayer*>(runner->m_think);
    RwMatrixTag* ltm = RwFrameGetLTM(self->m_frame);
    Vector3 position(ltm->pos);
    Vector3 runnerPosition(RwFrameGetLTM(runner->m_frame)->pos);
    if (m_state == STATE_FLY || m_state == STATE_ZAPPED) {
        // Turns to where it's to face, telling the script whether that's into the wind
        float blow = GetManagerPart(self)->GetWind();
        float blowWay = Sign(blow);
        float way = Sign(ltm->at.x);
        bool against = way != blowWay;
        if (turn && m_targetFacing != m_facing) {
            IScript* script = self->m_script;
            if (script != 0 && gmCallScript::BeginObject("OnChangeDir", &script->m_table,
                                                         script->GetUserObject())) {
                gmCallScript::AddParamInt(against);
                gmCallScript::Thread()->m_user = (int)self;
                gmCallScript::End();
            }
            m_facing = m_targetFacing;
        }
        if (m_facing != way) {
            TurnTo(mover, Vector3(0.01f * m_facing, sinf(m_tilt), cosf(m_tilt)));
        } else {
            TurnTo(mover, Vector3(m_facing * (cosf(m_yaw) * cosf(m_tilt)),
                                  sinf(m_tilt), sinf(m_yaw)));
        }
        mover->SetScriptFlags(MOVE_OPT_DIRECTION);
        mover->SetFlags(MOVE_STATE_TURN_TO_TARGET);
        // The wind takes it along and its tilt lifts it. On a tight rope, facing into the wind, it
        // swings up (or down) round the runner instead.
        Vector3 start(position);
        position.x = start.x - m_drift.x;
        position.y = start.y - m_drift.y;
        position.z = start.z - m_drift.z;
        float speed = blow * (m_tiltWindFactor * fabsf(sinf(m_tilt)) + m_windFactor) * fabsf(blow);
        float along;
        float climb;
        if (m_ropeTight && against && m_state == STATE_FLY) {
            float angle = atan(fabsf((position.y - runnerPosition.y) / (position.x - runnerPosition.x)));
            climb = fabsf(speed);
            if (m_tilt < 0.0f) {
                climb = -climb;
            }
            along = speed * sinf(angle);
        } else {
            along = speed;
            climb = m_liftFactor * ((cosf(m_tilt) - 1.0f) - m_sink);
        }
        position.x += along * a_dt;
        float ease = 0.2f * fabsf(m_climbSpeed - climb);
        MoveTowards(&m_climbSpeed, climb, g_minClimbEase > ease ? g_minClimbEase : ease);
        position.y += m_climbSpeed * a_dt;
        // The push wears off
        position += m_push * a_dt;
        float push = VectorLength(m_push);
        float drag = a_dt * m_pushDrag;
        if (drag >= push) {
            m_push.x = m_push.y = m_push.z = 0.0f;
        } else {
            m_push -= m_push * (drag / push);
        }
        // Keeps it on the rope
        Vector3 away = position - runnerPosition;
        float dist = NormalizeVector(&away);
        if (0.2f + dist > m_ropeLength) {
            m_ropeTight = true;
        } else {
            m_ropeTight = false;
        }
        if (dist > m_ropeLength) {
            position = runnerPosition + away * m_ropeLength;
        }
        // Drifts about, further in a stronger wind
        m_driftTimer -= a_dt;
        if (m_driftTimer <= 0.0f) {
            m_driftTimer = RandRange(m_driftTimeMin, m_driftTimeMax);
            float reach = m_driftRange * fabsf(blow);
            m_driftTarget = Vector3(RandRange(-reach, reach), RandRange(-reach, reach), 0.0f);
        }
        Vector3 drift = m_driftTarget - m_drift;
        float left = NormalizeVector(&drift);
        float step = m_driftSpeed * (a_dt * fabsf(blow));
        if (step > left) {
            step = left;
        }
        drift *= step;
        m_drift += drift;
        position += m_drift;
        // Stays above the runner
        float lowest = runnerPosition.y - 0.01f;
        position.y = position.y > lowest ? position.y : lowest;
        Push(position - start);
        if (m_state == STATE_FLY &&
            position.y < GetFloorUnder(IComponent::m_owner, position) + GetMinHeight(this)) {
            // Too near the ground: it falls
            m_state = STATE_FALL;
            DropClams(true);
            m_looseVelocity.x = m_looseVelocity.y = m_looseVelocity.z = 0.0f;
            //! @bug: m_stunTime also times the fall, which loses the stun duration from the data:
            //! after a fall, a stun lasts as long as that fall did. Nothing uses this: nothing zaps the kite.
#if FIX_BUGS
            m_fallTimer = 0.0f;
#else
            m_stunTime = 0.0f;
#endif
            IScript* script = self->m_script;
            if (script != 0 && gmCallScript::BeginObject("OnMinimumHeight", &script->m_table,
                                                         script->GetUserObject())) {
                gmCallScript::Thread()->m_user = (int)self;
                gmCallScript::End();
            }
        }
    }
    if (m_state == STATE_FALL) {
        // The model folds up (at once when it's on something)
        ground = IComponent::m_owner->m_collide->m_object->m_ground;
        if (model != 0) {
            Matrix matrix;
            matrix.flags = 0;
            CopyMatrix(&matrix, model->GetMatrix());
            Vector3 scale;
            MatrixGetScale(&matrix, &scale);
            TransformRemoveScale((Transform*)&matrix, 0);
            float size = NormalizeVector(&scale) - a_dt * m_foldSpeed;
            if (size < 0.001f || ground != 0) {
                size = 0.001f;
            }
            scale *= size;
            ScaleAxes(matrix, scale);
            matrix.flags &= ~MATRIX_IDENTITY;
            RwFrameTransform(model->m_frame, &matrix, 0);
        }
        if (ground != 0 || position.y <= m_crashHeight) {
            m_state = STATE_CRASHED;
            DropClams(true);
            IScript* script = self->m_script;
            if (script != 0 && gmCallScript::BeginObject("OnCrashed", &script->m_table,
                                                         script->GetUserObject())) {
                gmCallScript::Thread()->m_user = (int)self;
                gmCallScript::End();
            }
        } else {
#if FIX_BUGS
            m_fallTimer += a_dt;
            if (m_fallTimer > m_fallDelay)
#else
            m_stunTime += a_dt;
            if (m_stunTime > m_fallDelay)
#endif
            {
                m_looseVelocity.y -= a_dt * m_fallGravity;
                Push(m_looseVelocity * a_dt);
            }
            // Levels out
            if (m_tilt < 0.0f) {
                m_tilt += m_tiltSpeed * a_dt;
                if (m_tilt > 0.0f) {
                    m_tilt = 0.0f;
                }
            } else if (m_tilt > 0.0f) {
                m_tilt -= m_tiltSpeed * a_dt;
                if (m_tilt < 0.0f) {
                    m_tilt = 0.0f;
                }
            }
            if (mover->GetTarget()->x < 0.0f) {
                m_targetFacing = m_facing = -1.0f;
            } else {
                m_targetFacing = m_facing = 1.0f;
            }
            TurnTo(mover, Vector3(m_facing * (cosf(0.1f) * cosf(m_tilt)),
                                  sinf(m_tilt), sinf(0.1f)));
            mover->SetScriptFlags(MOVE_OPT_DIRECTION);
            mover->SetFlags(MOVE_STATE_TURN_TO_TARGET);
        }
    }
    if (m_state == STATE_CRASHED) {
        // Leaves the collision world and heads back
        self->m_collide->Enable(false);
        m_push.x = m_push.y = m_push.z = 0.0f;
        m_state = STATE_RETURN;
    }
    if ((m_state == STATE_RETURN || m_state == STATE_CHANGE_OVER) && ReturnToRunner() &&
        m_state == STATE_CHANGE_OVER) {
        m_changeOverComplete = true;
    }
    if (m_state == STATE_CARRIED) {
        // Sits on the runner's bone
        IAnimate* runnerAnim = runner->m_animate;
        if (runnerAnim != 0) {
            // The original tests it a second time
            if (runnerAnim != 0) {
                if (m_ropeBone <= 0) {
                    if (self->m_hierarchy != 0) {
                        m_ropeBone = self->m_hierarchy->FindBoneId(self->m_ropeBoneName.CStr());
                    }
                }
                float boneX;
                float boneY;
                float boneZ;
                float tilt;
                if (runnerPart->m_carryBone >= 0) {
                    Vector3 bone = runnerAnim->GetBonePosition(runnerPart->m_carryBone, false);
                    boneX = bone.x;
                    boneY = bone.y;
                    boneZ = bone.z;
                    tilt = runnerAnim->GetBonePosition(runnerPart->m_carryBone, true).z;
                } else {
                    tilt = boneZ = boneY = boneX = 0.0f;
                }
                Matrix matrix = self->GetMatrix();
                CopyMatrix(&matrix, runner->GetMatrix());
                Matrix turned;
                turned.flags = 0;
                TW_SetRotationX(&turned, tilt);
                MatrixPrepend(&matrix, &turned);
                matrix.pos.x = boneX;
                matrix.pos.y = boneY;
                matrix.pos.z = boneZ;
                matrix.flags &= ~MATRIX_IDENTITY;
                RwFrameTransform(self->m_frame, &matrix, 0);
            }
        }
        mover->SetFlags(0);
    }
    if (m_state == STATE_LAUNCHED) {
        // Rises and goes with the wind, until it stops rising or the rope is out
        float blow = manager->GetWind();
        float speed = GetWindSpeed(blow);
        m_looseVelocity.y -= a_dt * m_fallGravity;
        m_looseVelocity.x = speed;
        Vector3 away = position - runnerPosition;
        float dist = NormalizeVector(&away);
        if (m_looseVelocity.y <= 0.0f || 0.2f + dist >= m_ropeLength) {
            m_state = STATE_FLY;
            m_drift.x = m_drift.y = m_drift.z = 0.0f;
            m_driftTarget.x = m_driftTarget.y = m_driftTarget.z = 0.0f;
            m_driftTimer = 0.0f;
            self->m_collide->Enable(true);
        } else {
            Push(m_looseVelocity * a_dt);
        }
        if (model != 0) {
            // The model unfolds (whole once it flies)
            Matrix matrix;
            matrix.flags = 0;
            CopyMatrix(&matrix, model->GetMatrix());
            Vector3 scale;
            MatrixGetScale(&matrix, &scale);
            TransformRemoveScale((Transform*)&matrix, 0);
            float size = NormalizeVector(&scale) + a_dt * m_foldSpeed;
            if (size > 1.732f || m_state == STATE_FLY) {
                CopyMatrix(&matrix, m_modelMatrix.m_matrix);
                TransformRemoveScale((Transform*)&matrix, 0);
                size = 1.732f;
            }
            scale *= size;
            ScaleAxes(matrix, scale);
            matrix.flags &= ~MATRIX_IDENTITY;
            RwFrameTransform(model->m_frame, &matrix, 0);
        }
    }
    m_animController.BeginUpdate(anim);
    // Zapped: it starts, it's stunned for a while, and it recovers (a leftover: nothing zaps it)
    if (m_anims[ANIM_ZAPPED_START].m_lastWeight > 0.0f) {
        if (m_anims[ANIM_ZAPPED_START].m_blend != 0 && m_anims[ANIM_ZAPPED_START].GetPhase() < 0.99f) {
            m_anims[ANIM_ZAPPED_START].m_weight = 1.0f;
        } else {
            m_anims[ANIM_ZAPPED_START].m_weight = -1.0f;
            if (m_anims[ANIM_ZAPPED_STUNNED].m_anim != 0) {
                m_anims[ANIM_ZAPPED_STUNNED].m_weight = 1.0f;
                m_stunTimer = 0.0f;
            } else {
                m_state = STATE_FLY;
            }
        }
    }
    if (m_anims[ANIM_ZAPPED_STUNNED].m_lastWeight > 0.0f) {
        m_stunTimer += a_dt;
        if (m_anims[ANIM_ZAPPED_STUNNED].m_blend != 0 && m_stunTimer < m_stunTime) {
            m_anims[ANIM_ZAPPED_STUNNED].m_weight = 1.0f;
        } else {
            m_anims[ANIM_ZAPPED_STUNNED].m_weight = -1.0f;
            if (m_anims[ANIM_ZAPPED_RECOVER].m_anim != 0) {
                m_anims[ANIM_ZAPPED_RECOVER].m_weight = 1.0f;
            } else {
                m_state = STATE_FLY;
            }
        }
    }
    if (m_anims[ANIM_ZAPPED_RECOVER].m_lastWeight > 0.0f) {
        if (m_anims[ANIM_ZAPPED_RECOVER].m_blend != 0 && m_anims[ANIM_ZAPPED_RECOVER].GetPhase() < 0.99f) {
            m_anims[ANIM_ZAPPED_RECOVER].m_weight = 1.0f;
        } else {
            m_anims[ANIM_ZAPPED_RECOVER].m_weight = -1.0f;
            m_state = STATE_FLY;
        }
    }
    // On the ground it runs or stands
    if (m_state == STATE_RETURN || m_state == STATE_CRASHED || m_state == STATE_CHANGE_OVER) {
        if (mover->GetSpeed() > 0.01f) {
            m_anims[ANIM_KITE_RUN].m_weight = 1.0f;
        } else {
            m_anims[ANIM_STAND_IDLE].m_weight = 1.0f;
        }
    } else {
        m_anims[ANIM_KITE_RUN].m_weight = -1.0f;
        m_anims[ANIM_STAND_IDLE].m_weight = -1.0f;
    }
    if (m_state == STATE_FALL) {
        m_anims[ANIM_CRASH].m_weight = 1.0f;
    } else {
        m_anims[ANIM_CRASH].m_weight = -1.0f;
    }
    if (m_state == STATE_FLY || m_state == STATE_LAUNCHED) {
        m_anims[ANIM_IDLE].m_weight = 1.0f;
    } else {
        m_anims[ANIM_IDLE].m_weight = -1.0f;
    }
    if (m_state == STATE_CARRIED) {
        m_anims[ANIM_CARRIED_IDLE].m_weight = 1.0f;
    } else {
        m_anims[ANIM_CARRIED_IDLE].m_weight = -1.0f;
    }
    m_animController.EndUpdate();
    if (m_state != STATE_CARRIED) {
        KeepInPlane();
    }
    if (model != 0) {
        // The model warps, in three waves that run at random speeds
        if (m_warpLevel != m_targetWarpLevel) {
            if (m_targetWarpLevel > m_warpLevel) {
                m_warpLevel += a_dt;
                if (m_warpLevel > m_targetWarpLevel) {
                    m_warpLevel = m_targetWarpLevel;
                }
            } else {
                m_warpLevel -= a_dt;
                if (m_warpLevel < m_targetWarpLevel) {
                    m_warpLevel = m_targetWarpLevel;
                }
            }
        }
        Matrix matrix = model->GetMatrix();
        MatrixGetScale(&matrix, &m_modelScale);
        m_warpPhase1 += a_dt * RandRange(7.0f, 10.0f);
        m_warpPhase2 += a_dt * RandRange(8.0f, 10.0f);
        m_warpPhase3 += a_dt * RandRange(9.0f, 10.0f);
        if (m_warpPhase1 > 6.2831855f) {
            m_warpPhase1 -= 6.2831855f;
        }
        if (m_warpPhase2 > 6.2831855f) {
            m_warpPhase2 -= 6.2831855f;
        }
        if (m_warpPhase3 > 6.2831855f) {
            m_warpPhase3 -= 6.2831855f;
        }
        Vector3 scale(m_modelScale);
        float wave1 = cosf(m_warpPhase1);
        float wave2 = cosf(m_warpPhase2);
        float wave3 = cosf(m_warpPhase3);
        float wave = wave1;
        wave += wave2;
        wave += wave3;
        wave /= 3.0f;
        wave *= m_warpLevel;
        scale.x += m_modelScale.x * wave;
        scale.y -= m_modelScale.y * wave;
        TransformRemoveScale((Transform*)&matrix, 0);
        ScaleAxes(matrix, scale);
        matrix.flags &= ~MATRIX_IDENTITY;
        RwFrameTransform(model->m_frame, &matrix, 0);
    }
    UpdateEffects(a_dt);
    UpdateBlink(true, a_dt);
}

// 0x800FABC8
void IThink_TW_KitePlayer::Deactivate() {
    IThinkPlayer::Deactivate();
    m_tailEffect = 0;
}

// 0x800FABFC
void IThink_TW_KitePlayer::Release() {
    this->~IThink_TW_KitePlayer();
    MemFree(this);
}

// 0x800FAC40
// A chain under wind and gravity, hung from the kite's tail bone
void IThink_TW_KitePlayer::UpdateTail(float a_dt) {
    TWKitePlayer* self = static_cast<TWKitePlayer*>(IComponent::m_owner);
    IThink_TW_Manager* manager = GetManagerPart(self);
    // Wind and weight, on every point
    Vector3 pull(m_tailWindFactor * manager->GetWind(), -m_tailGravity * m_tailPointMass, 0.0f);
    // The pull of the point after
    Vector3 carry;
    SetZero(carry);
    if (m_tailBone <= 0) {
        if (self->m_hierarchy != 0) {
            m_tailBone = self->m_hierarchy->FindBoneId(self->m_tailBoneName.CStr());
        }
    }
    Vector3 anchor;
    // Towards the point before
    Vector3 direction;
    if (self->m_animate != 0) {
        anchor = self->m_animate->GetBonePosition(m_tailBone, false);
    }
    for (int i = m_tailLength - 1; i >= 0; i--) {
        Vector3 force(pull.x + carry.x, pull.y + carry.y, pull.z + carry.z);
        Vector3 away;
        SetZero(away);
        SetZero(direction);  // not needed: it's set just below
        if (i == 0) {
            direction = anchor - m_tail[i].m_position;
        } else {
            direction = m_tail[i - 1].m_position - m_tail[i].m_position;
        }
        float length = NormalizeByComponents(direction);
        if (length > m_tailSegmentLength) {
            // Tight: the segment takes the force and the speed along it
            Vector3& speed = m_tail[i].m_velocity;
            float back = -Dot(force, direction);
            SetVector(away, direction.x * back, direction.y * back, direction.z * back);
            force += away;
            float along = -Dot(speed, direction);
            if (along > 0.0f) {
                speed += direction * along;
            }
        }
        m_tail[i].m_velocity += force * (a_dt / m_tailPointMass);
        if (i > 0) {
            carry = -away;
        }
    }
    for (int i = 0; i < m_tailLength; i++) {
        m_tail[i].m_position += m_tail[i].m_velocity * a_dt;
        if (m_tail[i].m_position.y < 0.1f) {
            m_tail[i].m_position.y = 0.1f;
        }
        if (i == 0) {
            direction = anchor - m_tail[i].m_position;
        } else {
            direction = m_tail[i - 1].m_position - m_tail[i].m_position;
        }
        float length = NormalizeByComponents(direction);
        if (length > m_tailSegmentLength) {
            m_tail[i].m_position += direction * (length - m_tailSegmentLength);
        }
    }
}

// 0x800FB2C4
// Takes the pad's (or the computer's) steering and dropping
void IThink_TW_KitePlayer::UpdateControl(bool* a_turn, float a_dt) {
    bool drop = false;
    float steerY = 0.0f;
    float steerX = 0.0f;
    GameObject* self = IComponent::m_owner;
    GameObject* managerObject = GetObject(static_cast<TWKitePlayer*>(self)->m_manager);
    IThink_TW_Manager* manager = static_cast<IThink_TW_Manager*>(managerObject->m_think);
    if (m_padIndex >= 0) {
        Gamepad* pad = g_input->GetPad(m_padIndex, INPUT_GAME);
        ViewportManager* views = g_viewportManager;
        Viewport* viewport = views->GetViewport(m_viewIndex);
        Camera* camera = viewport != 0 ? viewport->GetCamera() : 0;
        SBLevel* world = static_cast<SBLevel*>(self->m_world);
        if (pad != 0 && camera != 0 && world->m_waitingZones.m_size == 0) {
            steerY = pad->GetAxis(1) / 127.0f;
            steerX = pad->GetAxis(0) / 127.0f;
            if (pad->JustPressed(TW_ACTION_DROP_CLAMS)) {
                drop = true;
            }
            m_targetFacing = -1.0f * Sign(manager->GetWind());
            *a_turn = true;
        } else {
            self->m_move->SetFlags(0);
        }
    } else {
        m_aiTimer += a_dt;
        if (m_aiTimer > GetCurveValue(0, 0, m_difficulty)) {
            UpdateAI(a_turn, &drop, &steerX, &steerY, m_aiTimer);
            m_aiTimer = 0.0f;
        } else {
            SteerToHeight(&steerX, &steerY, m_aiTimer);
        }
    }
    m_steerDirection = steerX > 0.1f ? 1.0f : (steerX < -0.1f ? -1.0f : 0.0f);
    if (drop) {
        DropClams(false);
    }
    if (steerY != 0.0f) {
        m_tilt = -(a_dt * (steerY * m_tiltSpeed) - m_tilt);
        if (m_tilt > m_maxTilt) {
            m_tilt = m_maxTilt;
        } else if (m_tilt < m_minTilt) {
            m_tilt = m_minTilt;
        }
    }
}

static inline float GetX(GameObject* a_object) {
    return a_object->m_frame->modelling.pos.x;
}

// A handle's object (NULL if it's gone), through the table's own indexing
static inline GameObject* LookUpObject(const GameObjectHandle& a_handle) {
    const GameObjectSlot& slot = g_objectSlots[a_handle.m_parts.m_slot];
    return slot.m_generation == a_handle.m_parts.m_generation ? slot.m_object : 0;
}

// 0x800FB630
// Heads for the clam it can reach soonest, and drops its clams near the other runner
void IThink_TW_KitePlayer::UpdateAI(bool* a_turn, bool* a_drop, float* a_steerX, float* a_steerY, float a_dt) {
    GameObject* self = IComponent::m_owner;
    IThink_TW_Manager* const manager = GetManagerPart(self);
    GameObject* runner = GetObject(static_cast<TWKitePlayer*>(self)->m_runner);
    RwMatrixTag* ltm = RwFrameGetLTM(self->m_frame);
    float myX = ltm->pos.x;
    float myY = ltm->pos.y;
    float runnerX = RwFrameGetLTM(runner->m_frame)->pos.x;
    float toRunner = runnerX - myX;
    *a_steerX = toRunner > 1.0f ? 1.0f : (toRunner < -1.0f ? -1.0f : 0.0f);
    if (m_ropeTight) {
        int i;
        int best = -1;
        if (m_clamCount < m_maxClams) {
            float nearest = 100000.0f;
            float targetY;
#if FIX_BUGS
            float bestY = 0.0f;  // the chosen clam's height
#endif
            for (i = 0; i < manager->m_clams.m_size; i++) {
                TW_Clam& clam = manager->m_clams[i];
                GameObject* object = LookUpObject(clam.m_object);
                if (object != 0) {
                    float clamX = GetX(object);
                    //! @bug: keeps the last clam's height, not that of the chosen one (best)
                    targetY = object->m_frame->modelling.pos.y;
                    float timeToReach = (myX - clamX) / (clam.m_speed * manager->GetWind());
                    if (timeToReach > 0.0f && timeToReach > fabsf(myY - targetY) / m_aiClimbSpeed &&
                        timeToReach < nearest) {
                        nearest = timeToReach;
                        best = i;
#if FIX_BUGS
                        bestY = targetY;
#endif
                    }
                }
            }
            if (best >= 0) {
#if FIX_BUGS
                targetY = bestY;
#endif
                float slack = 0.5f * manager->m_clamCatchRadius;
                float wantY = myY + m_catchHeight;
                if (targetY > wantY + slack) {
                    *a_steerY = -1.0f;
                } else if (targetY < wantY - slack) {
                    *a_steerY = 1.0f;
                } else {
                    *a_steerY = 0.0f;
                }
            } else {
                float level = 0.7f * m_ropeLength;
                if (myY < level - 0.5f) {
                    *a_steerY = -1.0f;
                } else if (myY > level + 0.5f) {
                    *a_steerY = 1.0f;
                } else {
                    *a_steerY = 0.0f;
                }
            }
        }
    }
    m_targetFacing = -1.0f * Sign(manager->GetWind());
    *a_turn = true;
    if (m_clamCount > 0 && myX > m_aiDropMinX && myX < m_aiDropMaxX) {
        SBLevel* world = static_cast<SBLevel*>(IComponent::m_owner->m_world);
#if AVOID_UB
        float otherX = runnerX;  // no other runner: don't drop
#else
        float otherX;
#endif
        for (int i = 0; i < world->m_playerObjects.m_size; i++) {
            GameObject* object = GetObjectCopy(world->m_playerObjects[i]);
            if (object != 0 && object != runner && object->GetType() == GOT_TW_GROUND_PLAYER) {
                otherX = RwFrameGetLTM(object->m_frame)->pos.x;
                break;
            }
        }
        float reachX = m_aiDropReach * (myX - runnerX) + myX;
        float low = reachX < runnerX ? reachX : runnerX;
        if (reachX > runnerX) {
            runnerX = reachX;
        }
        if (low > otherX || runnerX < otherX) {
            *a_drop = true;
        }
    }
}

// 0x800FBA74
// Climbs when it's below its usual height
void IThink_TW_KitePlayer::SteerToHeight(float* a_steerX, float* a_steerY, float a_dt) {
    float level = 0.7f * m_ropeLength;
    if (IComponent::m_owner->m_frame->modelling.pos.y < level - 0.5f) {
        *a_steerY = -1.0f;
        return;
    }
    *a_steerY = 0.0f;
}

// 0x800FBAB4
void IThink_TW_KitePlayer::Launch() {
    if (m_state == STATE_CARRIED) {
        IThink_TW_Manager* manager = GetManagerPart(IComponent::m_owner);
        m_state = STATE_LAUNCHED;
        IComponent::m_owner->m_move->SetFlags(0);
        m_looseVelocity.z = 0.0f;
        m_looseVelocity.x = 0.0f;
        m_looseVelocity.y = m_launchSpeed;
        if (manager->GetWind() > 0.0f) {
            m_facing = -1.0f;
            m_targetFacing = -1.0f;
        } else {
            m_facing = 1.0f;
            m_targetFacing = 1.0f;
        }
        m_tilt = 0.0f;
    }
}

// 0x800FBBB8
// The manager scatters them after a crash, or throws them the way it's steering
void IThink_TW_KitePlayer::DropClams(bool a_crashed) {
    GameObject* self = IComponent::m_owner;
    float direction = m_steerDirection;
    GetManagerPart(self)->DropClams(self, a_crashed, direction);
    if (m_clamCount > 0) {
        IScript* script = self->m_script;
        if (script != 0 && gmCallScript::BeginObject("OnDropClams", &script->m_table,
                                                     script->GetUserObject())) {
            gmCallScript::Thread()->m_user = (int)self;
            gmCallScript::End();
        }
    }
    m_clamCount = 0;
}

// 0x800FBE2C
// Draws the effect once for each point, leading from the one before
void TW_DrawKiteTail(IRender* a_render) {
    IThink_TW_KitePlayer* kite = static_cast<IThink_TW_KitePlayer*>(a_render->IComponent::m_owner->m_think);
    if (kite->m_tailEffect == 0 || kite->m_tailLength == 0) {
        return;
    }
    RwV3d from;
    if (kite->IComponent::m_owner->m_animate != 0) {
        from = kite->IComponent::m_owner->m_animate->GetBonePosition(kite->m_tailBone, false);
    }
    g_p2pStateFlag = -1;
    for (int i = 0; i < kite->m_tailLength; i++) {
        kite->m_tailEffect->SetStart(&from);
        kite->m_tailEffect->SetEnd((const RwV3d*)&kite->m_tail.m_data[i]);
        kite->m_tailEffect->Update(0.001f);
        kite->m_tailEffect->Draw();
        from = kite->m_tail.m_data[i].m_position;
    }
    g_p2pStateFlag = 0;
}

// 0x800FBF54
Vector3 IThink_TW_KitePlayer::GetTailPairPosition(int a_index) {
    return m_tail.m_data[a_index * 2 + 1].m_position;
}

// 0x800FBF84
// From the pair's second point to its first
Vector3 IThink_TW_KitePlayer::GetTailPairDirection(int a_index) {
    return m_tail[a_index * 2].m_position - m_tail[a_index * 2 + 1].m_position;
}

// 0x800FBFD4
void IThink_TW_KitePlayer::KeepInPlane() {
    GameObject* self = IComponent::m_owner;
    if (self->m_move != 0) {
        Push(Vector3(0.0f, 0.0f, m_planeZ - self->m_frame->modelling.pos.z));
    }
}

// 0x800FC028
// Once there, it's carried as soon as the runner has picked it up
bool IThink_TW_KitePlayer::ReturnToRunner() {
    TWKitePlayer* self = static_cast<TWKitePlayer*>(IComponent::m_owner);
    IMoveFly* mover = static_cast<IMoveFly*>(self->m_move);
    GameObject* runner = GetObject(self->m_runner);
    IThink_TW_GroundPlayer* runnerPart = static_cast<IThink_TW_GroundPlayer*>(runner->m_think);
    RwMatrixTag* ltm = &self->m_frame->modelling;
    float myX = ltm->pos.x;
    float myY = ltm->pos.y;
    Vector3 target(runner->m_frame->modelling.pos);
    if (IComponent::m_owner->m_collide->m_isInWorld) {
        IComponent::m_owner->m_collide->Enable(false);
    }
    Vector3 toTarget(target.x - myX, target.y - myY, 0.0f);
    float distance = sqrtf(toTarget.LengthSquared());
    if (distance < m_pickUpDistance) {
        mover->SetFlags(0);
        mover->SetSpeed(0.0f);
        if (runnerPart->PickUpKite() && m_state != STATE_CHANGE_OVER) {
            m_state = STATE_CARRIED;
            IScript* script = self->m_script;
            if (script != 0 && gmCallScript::BeginObject("OnKitePickedUp", &script->m_table,
                                                         script->GetUserObject())) {
                gmCallScript::Thread()->m_user = (int)self;
                gmCallScript::End();
            }
        }
        return true;
    }
    target.y = 0.0f;
    mover->SetScriptFlags(0);
    mover->SetTarget(&target);
    mover->SetFlags(MOVE_STATE_TO_TARGET);
    mover->m_upTurnSpeed = 0.0f;
    return false;
}

// 0x800FC4BC
// Moves it by a_offset, but not below y 0
void IThink_TW_KitePlayer::Push(Vector3 a_offset) {
    GameObject* self = IComponent::m_owner;
    IMoveFly* mover = static_cast<IMoveFly*>(self->m_move);
    float height = self->m_frame->modelling.pos.y;
    if (a_offset.y + height < 0.0f) {
        a_offset.y = -height;
    }
    mover->MoveBy(a_offset);
}

// 0x800FC524
void IThink_TW_KitePlayer::UpdateScripted(float a_dt) {
    m_animController.BeginUpdate(IComponent::m_owner->m_animate);
    m_animController.EndUpdate();
}

// 0x800FC564
void IThink_TW_KitePlayer::NameAnimations() {
    m_anims[ANIM_IDLE].m_name = "Idle";
    m_anims[ANIM_IDLE].m_flags = ANIM_CYCLE;
    m_anims[ANIM_ZAPPED_START].m_name = "ZappedStart";
    m_anims[ANIM_ZAPPED_START].m_blendInTime = 0.1f;
    m_anims[ANIM_ZAPPED_STUNNED].m_name = "ZappedStunned";
    m_anims[ANIM_ZAPPED_STUNNED].m_flags = ANIM_CYCLE;
    m_anims[ANIM_ZAPPED_RECOVER].m_name = "ZappedRecover";
    m_anims[ANIM_ZAPPED_RECOVER].m_blendInTime = 0.1f;
    m_anims[ANIM_CRASH].m_name = "Crash";
    m_anims[ANIM_CRASH].m_blendInTime = 0.1f;
    m_anims[ANIM_KITE_RUN].m_name = "KiteRun";
    m_anims[ANIM_KITE_RUN].m_flags = ANIM_CYCLE;
    m_anims[ANIM_STAND_IDLE].m_name = "StandIdle";
    m_anims[ANIM_STAND_IDLE].m_flags = ANIM_CYCLE;
    m_anims[ANIM_CARRIED_IDLE].m_name = "CarriedIdle";
    m_anims[ANIM_CARRIED_IDLE].m_flags = ANIM_CYCLE;
}

// NULL if the object isn't a kite
static inline IThink_TW_KitePlayer* GetKitePlayerPart(GameObject* a_object) {
    if (a_object != 0 && a_object->GetType() == GOT_TW_KITE_PLAYER) {
        return static_cast<IThink_TW_KitePlayer*>(a_object->m_think);
    }
    return 0;
}

// The same for the script's this object; not interchangeable with the helper above (matching)
static inline IThink_TW_KitePlayer* GetScriptKitePlayer(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0 && object->GetType() == GOT_TW_KITE_PLAYER) {
        return static_cast<IThink_TW_KitePlayer*>(object->m_think);
    }
    return 0;
}

// 0x800FC66C
// TW_KitePlayerSetControl(on): whether the pad or computer steers it
int gmfTW_KitePlayerSetControl(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(on, 0);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    IThink_TW_KitePlayer* kite = GetKitePlayerPart(object);
    if (kite == 0) {
        return GM_EXCEPTION;
    }
    kite->m_hasControl = on != 0;
    return GM_OK;
}

// 0x800FC73C
// TW_KitePlayerSetScriptedState(on): a leftover, no script calls it
int gmfTW_KitePlayerSetScriptedState(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(on, 0);
    IThink_TW_KitePlayer* kite = GetScriptKitePlayer(a_thread);
    if (kite == 0) {
        return GM_EXCEPTION;
    }
    if ((on != 0) != (kite->m_state == IThink_TW_KitePlayer::STATE_SCRIPTED)) {
        kite->IComponent::m_owner->m_move->SetFlags(0);
        if (on != 0) {
            kite->m_state = IThink_TW_KitePlayer::STATE_SCRIPTED;
        } else {
            kite->m_state = IThink_TW_KitePlayer::STATE_FLY;
        }
    }
    return GM_OK;
}

// 0x800FC858
// TW_KitePlayerBeginChangeOver(begin): sends the kite back to its runner for the half-time swap
int gmfTW_KitePlayerBeginChangeOver(gmThread* a_thread) {
    IThink_TW_KitePlayer* kite = GetScriptKitePlayer(a_thread);
    if (kite == 0) {
        return GM_EXCEPTION;
    }
    bool begin = false;
    if (a_thread->GetNumParams() > 0) {
        GM_CHECK_INT_PARAM(flag, 0);
        begin = flag != 0;
    }
    if (begin) {
        if (kite->m_state == IThink_TW_KitePlayer::STATE_CARRIED) {
            kite->m_changeOverComplete = 1;
        } else {
            kite->m_changeOverComplete = 0;
            kite->m_state = IThink_TW_KitePlayer::STATE_CHANGE_OVER;
        }
    }
    return GM_OK;
}

// 0x800FC95C
int gmfTW_KitePlayerIsChangeOverComplete(gmThread* a_thread) {
    IThink_TW_KitePlayer* kite = GetScriptKitePlayer(a_thread);
    if (kite == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(kite->m_changeOverComplete != 0);
    return GM_OK;
}

// 0x800FCA2C
// TW_KitePlayerSetSandyKiteWarpLevel(level): how strongly Sandy's kite model warps. A leftover,
// no script calls it
int gmfTW_KitePlayerSetSandyKiteWarpLevel(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_FLOAT_PARAM(level, 0);
    IThink_TW_KitePlayer* kite = GetScriptKitePlayer(a_thread);
    if (kite == 0) {
        return GM_EXCEPTION;
    }
    kite->m_targetWarpLevel = level;
    return GM_OK;
}

// The names are real (scripts)
gmFunctionEntry s_TW_KitePlayerLib[] = {
    {"TW_KitePlayerSetControl", gmfTW_KitePlayerSetControl},
    {"TW_KitePlayerSetScriptedState", gmfTW_KitePlayerSetScriptedState},
    {"TW_KitePlayerBeginChangeOver", gmfTW_KitePlayerBeginChangeOver},
    {"TW_KitePlayerIsChangeOverComplete", gmfTW_KitePlayerIsChangeOverComplete},
    {"TW_KitePlayerSetSandyKiteWarpLevel", gmfTW_KitePlayerSetSandyKiteWarpLevel},
};

// 0x800FCB30
void BindTWKitePlayerLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_TW_KitePlayerLib, ARRAY_SIZE(s_TW_KitePlayerLib));
}
