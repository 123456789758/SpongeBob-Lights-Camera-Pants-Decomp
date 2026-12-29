// Mother of Pearl: The Clamu's think part: it jumps the Clamu around the arena, has it spit pearls
// (one at a time or several in a row), rolls the pearls along the floor and bounces them off the
// barrier, the players and each other, and tells the object's script what happened. With its script
// functions.
// The file name is made up (the original's isn't known). The gmf functions are named after their
// script functions (real); the other names are made up. Unknown things keep their address names.
#include "game/system/SBLevel.h"
#include "game/util/RenderMatrix.h"
#include "game/minigames/bonus/motherofpearl/MOPClamu.h"
#include "game/minigames/bonus/motherofpearl/IThink_MOP_Clamu.h"
#include "game/minigames/bonus/motherofpearl/IThink_MOP_Player.h"
#include "game/UnlockIds.h"
#include "engine/animation/AnimBlender.h"
#include "engine/animation/AnimControllerEntry.h"
#include "engine/objects/parts/Module.h"
#include "engine/objects/parts/IMovePhysics.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/camera/FollowCameraMode.h"
#include "engine/world/Zone.h"
#include "engine/math/Vector3Normalize.h"
#include "engine/math/MatrixUtil.h"
#include "engine/memory/EngineHeap.h"
#include "game/system/GameObjectType.h"
#include "gmVector3Lib.h"
#include "gmCallScript.h"
#include "gmMachine.h"
#include "gmThread.h"
#include "engine/macros.h"
#include "engine/math/VectorSet.h"
#include "engine/math/MatrixHelpers.h"

int gmRandomInt(int a_min, int a_max);
// An empty debug function in the engine
void DebugDrawSphere(const Vector3* a_center, int a_color, float a_radius);

extern gmFunctionEntry s_MOP_ClamuLib[11];

inline Vector3::Vector3() {}

// Marks a turn angle not yet given a value
float g_unassignedAngle = -1.0f;

static inline IThink_MOP_Player* GetPlayer(const GameObjectHandle& a_handle) {
    return static_cast<IThink_MOP_Player*>(GetObject(a_handle)->m_think);
}

static inline gmUserObject* GetScriptObject(GameObject* a_object) {
    return a_object->GetOrCreateScript()->GetUserObject();
}

// NULL if the object isn't the Clamu
static inline IThink_MOP_Clamu* GetClamu(GameObject* a_object) {
    if (a_object == 0) {
        return 0;
    }
    if (a_object->GetType() != GOT_MOP_CLAMU) {
        return 0;
    }
    return static_cast<IThink_MOP_Clamu*>(a_object->m_think);
}

// 0x8024E434
// Shuffles the angles it turns to
IThink_MOP_Clamu::IThink_MOP_Clamu()
    : m_arenaRadius(0.0f), m_trenchInnerRadius(0.0f), m_trenchFall(0.0f), m_initialReleaseTime(0.0f),
      m_initialPearlSpeed(0.0f), m_maxPearls(0), m_maxMultiPearls(0), m_initialMultiReleaseTime(0.0f),
      m_groundHeight(0.0f), m_radius(0.0f), m_clamuBounce(0.0f), m_barrierBounce(0.0f), m_playerBounce(0.0f),
      m_smackAim(0.0f), m_inversePearlSpeed(0.0f), m_trenchMax(0.0f), m_trenchMin(0.0f), m_centrePull(0.0f),
      m_smackStrength(0.0f), m_minPearlSpeed(0.0f), m_maxPearlSpeed(0.0f), m_spawnDistance(0.0f), m_smackReach(0.0f),
      m_minSmackSpeed(0.0f), m_maxSmackSpeed(0.0f), m_minBarrierSpeed(0.0f), m_pearlTemplate(""),
      m_multiPearlTemplate(""), m_pearlSize(0.0f), m_barrierWidth(0.0f) {
    m_animController.m_setupCallback = SetUpAnimations;
    m_animController.m_eventCallback = OnAnimationEvent;
    m_animController.m_owner = reinterpret_cast<AnimControllerOwner*>(this);
    m_animController.Reset();

    m_position.x = 0.0f;
    m_position.y = 0.0f;
    m_position.z = 0.0f;
    m_isTurning = false;
    m_turnTime = 0.0f;
    m_startAngle = 0.0f;
    m_targetAngle = 0.0f;
    m_multiPearlCount = 0;
    m_isMultiShot = false;
    m_multiPearlIndex = 0;
    unk228[0].x = 0.0f;
    unk228[0].y = -5.0f;
    unk228[1].x = 5.0f;
    unk228[1].y = 0.0f;
    unk228[2].x = 0.0f;
    unk228[2].y = 5.0f;
    unk228[3].x = -5.0f;
    unk228[3].y = 0.0f;
    m_isJumping = false;
    m_jumpTime = 0.0f;
    m_jumpDuration = 0.0f;
    m_arePearlsStopped = false;
    m_isGrowing = false;
    m_fullRadius = 0.0f;
    m_isFirstPearlPending = true;
    m_canFire = false;
    m_drawSpheres = 0;
    m_scale.x = 0.0f;
    m_scale.y = 0.0f;
    m_scale.z = 0.0f;

    for (int i = 0; i < ANGLE_COUNT; i++) {
        m_turnAngles.Add(g_unassignedAngle);
    }
    float angle = 0.0f;
    for (int count = 0; count < ANGLE_COUNT;) {
        int index = gmRandomInt(0, ANGLE_COUNT);
        while (m_turnAngles.m_data[index] == -1.0f) {
            m_turnAngles.m_data[index] = angle;
            angle += 0.02f * 3.1415927f;
            count++;
        }
    }
    m_angleTimer = 0.0f;
    m_angleInterval = 1.8f;
    m_angleIndex = 0;
#if AVOID_UB || FIX_BUGS
    m_state = STATE_SCRIPTED;  // unset until the factory asks for STATE_PLAYING, which reads it
#endif
}

// 0x8024E6DC
IThink_MOP_Clamu::~IThink_MOP_Clamu() {
    DeleteAllPearls();
}

// 0x8024E77C
IThink_MOP_Clamu* CreateIThink_MOP_Clamu(MOPClamu* a_object, MOP_ClamuData* a_data) {
    IThink_MOP_Clamu* clamu = (IThink_MOP_Clamu*)MemAlloc(sizeof(IThink_MOP_Clamu), 0);
    new (clamu) IThink_MOP_Clamu;
    clamu->SetOwner(a_object);
    clamu->m_arenaRadius = a_data->m_arenaRadius;
    clamu->m_trenchFall = a_data->m_trenchFall;
    clamu->m_trenchMax = a_data->m_trenchMax;
    clamu->m_trenchMin = a_data->m_trenchMin;
    clamu->m_barrierWidth = a_data->m_barrierWidth;
    clamu->m_initialReleaseTime = clamu->m_normalPearlReleaseFrequency = clamu->m_releaseTime = a_data->m_releaseTime;
    clamu->m_initialPearlSpeed = clamu->m_pearlSpeed = a_data->m_pearlSpeed;
    clamu->m_maxPearls = a_data->m_maxPearls;
    clamu->m_maxMultiPearls = a_data->m_maxMultiPearls;
    clamu->m_initialMultiReleaseTime = clamu->m_multiPearlReleaseFrequency = a_data->m_releaseTime;
    clamu->m_groundHeight = a_data->m_groundHeight;
    clamu->m_minPearlSpeed = a_data->m_minPearlSpeed;
    clamu->m_maxPearlSpeed = a_data->m_maxPearlSpeed;
    clamu->m_spawnDistance = a_data->m_spawnDistance;
    clamu->m_minSmackSpeed = a_data->m_minSmackSpeed;
    clamu->m_maxSmackSpeed = a_data->m_maxSmackSpeed;
    clamu->m_radius = clamu->m_fullRadius = a_data->m_radius;
    clamu->m_clamuBounce = a_data->m_clamuBounce;
    clamu->m_barrierBounce = a_data->m_barrierBounce;
    clamu->m_playerBounce = a_data->m_playerBounce;
    clamu->m_smackAim = a_data->m_smackAim;
    clamu->m_centrePull = a_data->m_centrePull;
    clamu->m_smackStrength = a_data->m_smackStrength;
    clamu->m_trenchInnerRadius = a_data->m_trenchInnerRadius;
    clamu->m_smackReach = a_data->m_smackReach;
    clamu->m_pearlSize = a_data->m_pearlSize;
    clamu->m_drawSpheres = a_data->m_drawSpheres;
    clamu->m_pearlTemplate = a_data->m_pearlTemplate;
    clamu->m_multiPearlTemplate = a_data->m_multiPearlTemplate;
    clamu->m_inversePearlSpeed = 1.0f / clamu->m_initialPearlSpeed;
    clamu->m_position = Vector3(0.0f, clamu->m_groundHeight, 0.0f);
    clamu->m_minBarrierSpeed = 1.5f * clamu->m_minSmackSpeed;
    //! @bug: nothing has set m_state yet, and SetScriptedState does nothing if the new memory happens
    //! to hold the state asked for
    clamu->SetScriptedState(IThink_MOP_Clamu::STATE_PLAYING);
    BindMOPClamuLib(g_scriptMachine);
    LoadAnimControlData(clamu, a_data);
    return clamu;
}

// 0x8024E93C
void IThink_MOP_Clamu::Release() {
    this->~IThink_MOP_Clamu();
    MemFree(this);
}

// 0x8024E980
// Also notes the object's scale
bool IThink_MOP_Clamu::Activate() {
    IThink_AnimControl::Activate();
    if (IComponent::m_owner != 0 && IComponent::m_owner->m_animate != 0) {
        IComponent::m_owner->m_animate->m_controller = &m_animController;
    }
    Matrix matrix = IComponent::m_owner->m_frame->modelling;
    MatrixGetScale(&matrix, &m_scale);
    return true;
}

// 0x8024EA74
inline void IThink_MOP_Clamu::SetScriptedState(int a_state) {
    if (a_state != m_state) {
        switch (a_state) {
            case STATE_PLAYING: {
                IMove* mover = IComponent::m_owner->m_move;
                mover->SetScriptFlags(MOVE_OPT_DIRECTION | MOVE_OPT_TOP_SPEED);
                mover->SetFlags(0);
                break;
            }
            case STATE_SCRIPTED: {
                IMove* mover = IComponent::m_owner->m_move;
                mover->SetScriptFlags(MOVE_OPT_UNSCALED);
                mover->SetFlags(0);
                m_canFire = true;
                break;
            }
        }
        m_state = a_state;
    }
}

// 0x8024EB54
void IThink_MOP_Clamu::Update(float a_dt) {
    switch (m_state) {
        case STATE_PLAYING:
            UpdatePlaying(a_dt);
            break;
        case STATE_SCRIPTED:
            UpdateScripted();
            break;
    }
    UpdatePearls(a_dt);
}

// 0x8024EBBC
void IThink_MOP_Clamu::SetUpAnimations(void* a_part) {
    IThink_MOP_Clamu* clamu = static_cast<IThink_MOP_Clamu*>(a_part);
    clamu->m_anims[ANIM_IDLE].m_flags = ANIM_CYCLE;
    clamu->m_anims[ANIM_IDLE].m_name = "Idle";
    clamu->m_anims[ANIM_JUMP].m_flags = ANIM_BLEND_OUT_AFTER;
    clamu->m_anims[ANIM_JUMP].m_name = "Jump";
    clamu->m_anims[ANIM_JUMP].m_blendOutTime = 0.25f;
    clamu->m_anims[ANIM_SPIT].m_flags = ANIM_BLEND_OUT_AFTER;
    clamu->m_anims[ANIM_SPIT].m_name = "Spit";
    clamu->m_anims[ANIM_SPIT].m_blendOutTime = 0.25f;
}

// 0x8024EC48
void IThink_MOP_Clamu::OnAnimationEvent(void* a_part, AnimControllerEntry* a_anim, const char* a_event) {
}

// Puts a turn about y into an identity matrix
static inline void SetTurnY(Matrix& a_matrix, float a_angle) {
    float sine = sinf(a_angle);
    float cosine = cosf(a_angle);
    a_matrix.right.x = cosine;
    a_matrix.at.z = cosine;
    a_matrix.right.z = -sine;
    a_matrix.at.x = sine;
}

static inline void SetRotationY(Matrix& a_matrix, float a_angle) {
    SetIdentity(a_matrix);
    SetTurnY(a_matrix, a_angle);
}

// 0x8024EC4C
// Goes back to idling, lands a jump, or turns to the next angle and spits a pearl when it gets there
void IThink_MOP_Clamu::UpdatePlaying(float a_dt) {
    m_angleTimer += a_dt;
    if (m_angleTimer > m_angleInterval) {
        if (m_angleIndex < ANGLE_COUNT - 1) {
            m_angleIndex++;
        } else {
            m_angleIndex = gmRandomInt(0, ANGLE_COUNT);
        }
        m_angleTimer = 0.0f;
    }

    GameObject* object = IComponent::m_owner;
    IMovePhysics* mover = static_cast<IMovePhysics*>(object->m_move);
    bool isIdle = false;
    if (object->m_animate != 0) {
        if (m_anims[ANIM_JUMP].m_blend != 0) {
            if (GetPhaseOf(m_anims[ANIM_JUMP].m_blend) > 0.97) {
                isIdle = true;
            }
        } else if (m_anims[ANIM_SPIT].m_blend != 0) {
            if (GetPhaseOf(m_anims[ANIM_SPIT].m_blend) > 0.97) {
                isIdle = true;
            }
        } else {
            isIdle = true;
        }
        if (isIdle) {
            m_animController.BeginUpdate(object->m_animate);
            m_anims[ANIM_IDLE].m_weight = 1.0f;
            m_animController.EndUpdate();
        }
    }

    if (m_isFirstPearlPending && m_canFire) {
        FirePearl(false);
        m_isFirstPearlPending = false;
    }
    if (m_drawSpheres != 0 && !m_isJumping) {
        DebugDrawSphere(&m_position, 0, m_radius);
    }
    if (m_isGrowing) {
        if (m_radius > m_fullRadius) {
            m_radius = m_fullRadius;
            m_isGrowing = false;
        } else {
            m_radius += 2.0f * a_dt;
        }
    }

    if (m_isJumping) {
        m_jumpTime += a_dt;
        if (m_jumpTime > m_jumpDuration) {
            m_isJumping = false;
            m_jumpTime = 0.0f;
            Vector3 gravity(0.0f, 0.0f, 0.0f);
            mover->SetAcceleration(&gravity);
            Vector3 velocity(0.0f, 0.0f, 0.0f);
            mover->SetVelocity(0.0f, &velocity);
            Matrix matrix = object->GetMatrix();
            matrix.pos.x = m_position.x;
            matrix.pos.y = m_position.y;
            matrix.pos.z = m_position.z;
            matrix.flags &= ~MATRIX_IDENTITY;
            RwFrameTransform(object->m_frame, &matrix, 0);
            m_isGrowing = true;
            m_radius = 0.0f;
            CallScript(String("OnClamuLandOnGround"));
        }
    } else {
        if (!m_isTurning) {
            // (a physics mover doesn't read these)
            mover->SetFlags(MOVE_STATE_TO_TARGET | MOVE_STATE_STOP_TO_TURN);
            if (m_isMultiShot) {
                if (m_multiPearlIndex >= m_multiPearlCount) {
                    m_multiPearlIndex = 0;
                    m_isMultiShot = false;
                    m_multiPearlCount = 0;
                    m_releaseTime = m_normalPearlReleaseFrequency;
                } else {
                    m_targetAngle = 6.2831855f / (float)m_multiPearlCount * (float)m_multiPearlIndex;
                    m_multiPearlIndex++;
                }
            } else {
                m_targetAngle = m_turnAngles.m_data[m_angleIndex];
            }
            m_turnTime = 0.0f;
            m_isTurning = true;
        } else {
            m_turnTime += a_dt;
            Matrix matrix = object->m_frame->modelling;
            SetRotationY(matrix, m_turnTime / m_releaseTime * (m_targetAngle - m_startAngle) + m_startAngle);
            matrix.right.x *= m_scale.x;
            matrix.right.y *= m_scale.x;
            matrix.right.z *= m_scale.x;
            matrix.up.x *= m_scale.y;
            matrix.up.y *= m_scale.y;
            matrix.up.z *= m_scale.y;
            matrix.at.x *= m_scale.z;
            matrix.at.y *= m_scale.z;
            matrix.at.z *= m_scale.z;
            matrix.pos.x = m_position.x;
            matrix.pos.y = m_position.y;
            matrix.pos.z = m_position.z;
            matrix.flags &= ~MATRIX_IDENTITY;
            RwFrameTransform(object->m_frame, &matrix, 0);
        }
        if (m_turnTime > m_releaseTime && m_isTurning) {
            m_isTurning = false;
            if (m_isMultiShot) {
                FirePearl(true);
            } else {
                FirePearl(false);
            }
            m_startAngle = m_targetAngle;
        }
    }
}

static inline void SetVector(Vector3* a_vector, float a_x, float a_y, float a_z) {
    a_vector->x = a_x;
    a_vector->y = a_y;
    a_vector->z = a_z;
}

// 0x8024F2A8
// Spits a pearl out of the Clamu's back
void IThink_MOP_Clamu::FirePearl(bool a_isMulti) {
    if (m_canFire) {
        int maxPearls = m_isMultiShot ? m_maxMultiPearls : m_maxPearls;
        if ((int)m_pearls.m_size < maxPearls) {
            MOP_Pearl* pearl = new MOP_Pearl;
            GameObject* object =
                a_isMulti ? IComponent::m_owner->m_world->CreateObject(
                            m_multiPearlTemplate, 0, IComponent::m_owner->m_zones[0]->m_data->m_name, true)
                      : IComponent::m_owner->m_world->CreateObject(
                            m_pearlTemplate, 0, IComponent::m_owner->m_zones[0]->m_data->m_name, true);
            pearl->m_object = object->GetHandle();

            Matrix matrix = IComponent::m_owner->m_frame->modelling;
            TurnAboutY(matrix, 3.1415927f);
            SetVector(&pearl->m_velocity, matrix.at.x * m_pearlSpeed, 0.0f, matrix.at.z * m_pearlSpeed);

            float offsetX = matrix.at.x * m_spawnDistance;
            float offsetZ = matrix.at.z * m_spawnDistance;
            Vector3 position(m_position.x + offsetX, 0.0f, m_position.z + offsetZ);
            position.y = m_groundHeight;
            Matrix objectMatrix = object->GetMatrix();
            objectMatrix.pos.x = position.x;
            objectMatrix.pos.y = position.y;
            objectMatrix.pos.z = position.z;
            objectMatrix.flags &= ~MATRIX_IDENTITY;
            RwFrameTransform(object->m_frame, &objectMatrix, 0);

            pearl->m_hasBounced = true;
            pearl->m_bounceTime = 0.0f;
            pearl->m_owner = IComponent::m_owner->GetHandle();
            m_pearls.Add(pearl);
            if (IComponent::m_owner->m_animate != 0) {
                m_animController.BeginUpdate(IComponent::m_owner->m_animate);
                m_animController.FadeOutAll(0.01f);
                m_anims[ANIM_SPIT].m_weight = 1.0f;
                m_animController.EndUpdate();
            }
            CallScriptWithObject(String("OnPearlFired"), object);
        }
    }
}

// 0x8024F6E8
// Also removes the finished ones
void IThink_MOP_Clamu::UpdatePearls(float a_dt) {
    if (!m_arePearlsStopped) {
        for (int i = 0; i < (int)m_pearls.m_size; i++) {
            MOP_Pearl* pearl = m_pearls[i];
            GameObject* object = GetObject(pearl->m_object);
            if (pearl->m_isFinished) {
                m_pearls.RemoveAt(i);
                delete pearl;
                if (object != 0) {
                    object->Destroy();
                }
                i--;
            } else {
                UpdatePearl(a_dt, pearl, object);
            }
        }
    }
}

// 0x8024F810
void IThink_MOP_Clamu::DeleteAllPearls() {
    while ((int)m_pearls.m_size > 0) {
        GameObject* object = GetObject(m_pearls.m_data[0]->m_object);
        MOP_Pearl* pearl = m_pearls.m_data[0];
        m_pearls.RemoveAt(0);
        delete pearl;
        if (object != 0) {
            object->Destroy();
        }
    }
}

// Rotations about z and about x
static inline void SetRotationZ(RenderMatrix& a_matrix, float a_angle) {
    a_matrix.SetIdentity();
    float sine = sinf(a_angle);
    float cosine = cosf(a_angle);
    a_matrix.m_matrix.right.x = cosine;
    a_matrix.m_matrix.up.y = cosine;
    a_matrix.m_matrix.right.y = sine;
    a_matrix.m_matrix.up.x = -sine;
}

// Makes a unit vector (a zero one stays zero), with the squared length given
static inline void MakeUnit(Vector3& a_vector, float a_lengthSq) {
    float length = sqrtf(a_lengthSq);
    if (length == 0.0f) {
        a_vector.x = a_vector.y = a_vector.z = 0.0f;
    } else {
        a_vector *= 1.0f / length;
    }
}

static inline void MakeUnit(Vector3* a_vector) {
    SetUnitLength(*a_vector);
}

static inline float DistanceFromMiddle(const Vector3& a_position, float a_height) {
    return sqrtf((a_position - Vector3(0.0f, a_height, 0.0f)).LengthSquared());
}

static inline FlatVector Flatten(const Vector3& a_vector) {
    return FlatVector(a_vector.x, a_vector.z);
}
static inline float FlatDistance(const FlatVector& a_from, const FlatVector& a_to) {
    const FlatVector& offset = a_from - a_to;
    return sqrtf(offset.x * offset.x + offset.y * offset.y);
}

// 0x8024F8E0
// Keeps its speed in range and it on the floor, handles what it runs into, rolls it and pulls it
// towards the middle
void IThink_MOP_Clamu::UpdatePearl(float a_dt, MOP_Pearl* a_pearl, GameObject* a_object) {
    if (m_drawSpheres != 0) {
        DebugDrawSphere(&a_pearl->m_position, 0, m_pearlSize);
    }
    a_pearl->m_hasTurned = false;
    RenderMatrix matrix = ToRenderMatrix(a_object->m_frame->modelling);
    Vector3 position = matrix.m_matrix.pos;
    Vector3 velocity = a_pearl->m_velocity;
    float lengthSq = velocity.LengthSquared();
    if (sqrtf(lengthSq) < m_minPearlSpeed) {
        MakeUnit(velocity, lengthSq);
        velocity *= m_minPearlSpeed;
    }
    lengthSq = velocity.LengthSquared();
    if (sqrtf(lengthSq) > m_maxPearlSpeed && a_pearl->m_velocity.y == 0.0f) {
        MakeUnit(velocity, lengthSq);
        velocity *= m_maxPearlSpeed;
    }

    if (DistanceFromMiddle(position, m_groundHeight) < m_trenchInnerRadius &&
        position.y != m_groundHeight) {
        position.y = m_groundHeight;
        velocity.y = 0.0f;
    }
    position += velocity *= a_dt;
    float distance = DistanceFromMiddle(position, m_groundHeight);
    FlatVector flatPosition = Flatten(position);
    float fromClamu = FlatDistance(flatPosition, Flatten(m_position));

    if (a_pearl->m_isSmackReported) {
        if (a_pearl->m_smackReportTime > 0.3f) {
            a_pearl->m_isSmackReported = false;
            a_pearl->m_smackReportTime = 0.0f;
        } else {
            a_pearl->m_smackReportTime += a_dt;
        }
    }
    if (a_pearl->m_hasHitBarrier) {
        if (a_pearl->m_barrierTime > 0.5f) {
            a_pearl->m_hasHitBarrier = false;
            a_pearl->m_barrierTime = 0.0f;
        } else {
            a_pearl->m_barrierTime += a_dt;
        }
    }

    if (a_pearl->m_hasBounced) {
        if (a_pearl->m_bounceTime > 1.0f / a_pearl->m_speed) {
            a_pearl->m_hasBounced = false;
            a_pearl->m_bounceTime = 0.0f;
            a_pearl->m_isSmacked = false;
        } else {
            a_pearl->m_bounceTime += a_dt;
        }
    } else if (distance >= m_trenchInnerRadius && distance < 0.3f + m_trenchInnerRadius && distance < m_arenaRadius) {
        FlatVector hit(0.0f, 0.0f);
        float hitDistance = 0.0f;
        FlatVector direction(velocity.x, velocity.z);
        MOP_IntersectCircle(m_arenaRadius, &FlatVector(position.x, position.z), &direction,
                            &FlatVector(0.0f), &hit, &hitDistance);
        MOP_Reach reach = FindPlayerAt(&Vector3(hit.x, m_groundHeight, hit.y));
        if (reach.m_isInReach) {
            BounceOffPlayer(a_pearl, a_object, reach);
            a_pearl->m_hasBounced = true;
            a_pearl->m_bounceTime = 0.0f;
            CallScriptWithObject(String("OnPlayerReflectPearl"), a_object);
        }
    } else {
        float arenaRadius = m_arenaRadius;
        float barrierWidth = m_barrierWidth;
        if (distance >= arenaRadius - barrierWidth && distance < arenaRadius) {
            if (!a_pearl->m_isFinished && !a_pearl->m_hasHitBarrier) {
                MakeUnit(&velocity);
                Vector3 probe = position + velocity * barrierWidth;
                if (!FindTrench(&probe).m_isInTrench) {
                    BounceOffBarrier(a_pearl, a_object);
                    a_pearl->m_hasBounced = true;
                    a_pearl->m_bounceTime = 0.0f;
                    CallScriptWithObject(String("OnPearlBarrierCollide"), a_object);
                }
            }
        } else if (distance >= arenaRadius) {
            if (position.y < 0.0f && !a_pearl->m_isFinished) {
                a_pearl->m_isFinished = true;
            } else {
                MOP_TrenchInfo trench = FindTrench(&position);
                if (trench.m_isInTrench == true) {
                    a_pearl->m_velocity.y += m_trenchFall;
                    IScript* script = IComponent::m_owner->m_script;
                    if (script != 0 && !a_pearl->m_isScored && GetObject(a_pearl->m_object) != 0) {
                        if (gmCallScript::BeginObject("OnPearlInTrench", &script->m_table,
                                                      script->GetUserObject())) {
                            // These two strings are built and not used
                            String ownerName(trench.m_owner.Get()->m_name);
                            String pearlName(a_pearl->m_object.Get()->m_name);
                            gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
                            gmCallScript::AddParamUser(GetScriptObject(GetObject(a_pearl->m_owner)));
                            gmCallScript::AddParamUser(GetScriptObject(GetObject(trench.m_owner)));
                            gmCallScript::AddParamUser(GetScriptObject(GetObject(a_pearl->m_object)));
                            gmCallScript::End();
                            a_pearl->m_isScored = true;
                        }
                    }
                }
            }
        } else if (fromClamu <= m_radius && !m_isJumping) {
            BounceOffClamu(a_pearl, a_object);
            a_pearl->m_hasBounced = true;
            a_pearl->m_bounceTime = 0.0f;
            CallScriptWithObject(String("OnPearlClamuCollide"), a_object);
        }
    }

    // Roll it about z, then x
    RenderMatrix roll;
    float angle = a_pearl->m_velocity.x / (2.0f * m_pearlSize);
    SetRotationZ(roll, -angle * a_dt);
    MatrixAppend(&matrix.m_matrix, &roll.m_matrix);
    angle = a_pearl->m_velocity.z / (2.0f * m_pearlSize);
    SetRotationX(roll, angle * a_dt);
    MatrixAppend(&matrix.m_matrix, &roll.m_matrix);

    Vector3 inwards;
    AssignVector(inwards, Vector3(0.0f, m_groundHeight, 0.0f) - position);
    SetUnitLength(inwards);
    SetScaled(inwards, inwards, m_centrePull);
    inwards.y = 0.0f;
    a_pearl->m_velocity -= inwards * a_dt;

    matrix.m_matrix.pos.x = position.x;
    matrix.m_matrix.pos.y = position.y;
    matrix.m_matrix.pos.z = position.z;
    matrix.m_matrix.flags &= ~MATRIX_IDENTITY;
    RwFrameTransform(a_object->m_frame, &matrix.m_matrix, 0);
    a_pearl->m_position = position;
    a_pearl->m_speed = sqrtf(a_pearl->m_velocity.LengthSquared());
    CollidePearls(a_pearl);
}

// 0x80250F90
// Two pearls that touch swap velocities
void IThink_MOP_Clamu::CollidePearls(MOP_Pearl* a_pearl) {
    for (int i = 0; i < (int)m_pearls.m_size; i++) {
        MOP_Pearl* other = m_pearls[i];
        if (!(other->m_object == a_pearl->m_object)) {
            float distance = sqrtf((a_pearl->m_position - other->m_position).LengthSquared());
            if (distance <= m_pearlSize && !a_pearl->m_hasBounced && !other->m_hasBounced) {
                Vector3 velocity = other->m_velocity;
                other->m_velocity = a_pearl->m_velocity;
                a_pearl->m_velocity = velocity;
                a_pearl->m_hasBounced = true;
                a_pearl->m_bounceTime = 0.0f;
                other->m_hasBounced = true;
                other->m_bounceTime = 0.0f;
            }
        }
    }
}

// 0x80251160
void IThink_MOP_Clamu::BounceOffClamu(MOP_Pearl* a_pearl, GameObject* a_object) {
    Matrix matrix = a_object->m_frame->modelling;
    FlatVector position;
    position.x = matrix.pos.x;
    position.y = matrix.pos.z;
    FlatVector direction(a_pearl->m_velocity.x, a_pearl->m_velocity.z);
    float speed = VectorLength(a_pearl->m_velocity);
    FlatVector normal(position.x - m_position.x, position.y - m_position.z);
    float dot = normal.x * direction.x + normal.y * direction.y;
    FlatVector bounced = direction - normal * 2.0f * dot;
    bounced.x += 0.05f;
    bounced.y += 0.05f;
    bounced.Normalize();
    speed *= m_clamuBounce;
    bounced.x *= speed;
    bounced.y *= speed;
    a_pearl->m_velocity.x = bounced.x;
    a_pearl->m_velocity.y = 0.0f;
    a_pearl->m_velocity.z = bounced.y;
    a_pearl->m_hasTurned = true;
}

// 0x80251478
// An AI player may smack it on; otherwise a player just reflects it
void IThink_MOP_Clamu::BounceOffPlayer(MOP_Pearl* a_pearl, GameObject* a_object, MOP_Reach a_reach) {
    Matrix matrix = a_object->m_frame->modelling;
    Vector3 position = matrix.pos;
    Vector3 velocity = a_pearl->m_velocity;
    bool isSmacked = false;
    float speed = VectorLength(velocity);
    if (Distance(position, Vector3(0.0f, m_groundHeight, 0.0f)) < m_arenaRadius) {
        GameObject* playerObject = GetObject(a_reach.m_player);
        Matrix playerMatrix = playerObject->m_frame->modelling;
        Vector3 normal = Vector3(0.0f, m_groundHeight, 0.0f) - Vector3(playerMatrix.pos);
#if FIX_BUGS
        SetUnitLength(normal);
#endif
        float dot = normal.x * velocity.x + normal.y * velocity.y + normal.z * velocity.z;
        IThink_MOP_Player* player = static_cast<IThink_MOP_Player*>(playerObject->m_think);
        // Turned back off the player
        //! @bug: normal isn't a unit vector, so this isn't a mirror reflection. The player is several
        //! units from the middle, so the pearl heads almost straight back there whatever angle it came in at.
        Vector3 bounced;
        AssignVector(bounced, velocity - normal * 2.0f * dot);
        SetUnitLength(bounced);
        speed *= m_playerBounce;
        if (speed < m_minSmackSpeed) {
            speed = m_minSmackSpeed;
        }
        if (speed > m_maxSmackSpeed) {
            speed = m_maxSmackSpeed;
        }
        bounced *= speed;
        if (player->GetPadIndex() < 0 && RandRange(0.0f, 1.0f) < player->m_botSmackChance) {
            Vector3 aim = player->GetSmackDirection(&position);
            bounced.x += aim.x;
            bounced.z += aim.z;
            NormalizeVector(&bounced);
            bounced.x *= m_smackStrength;
            bounced.z *= m_smackStrength;
            player->CallOnBotPearlSmack(a_object);
            isSmacked = true;
            if (a_object != 0) {
                player->CallScriptWithObject(String("OnSuccessfulSmack"), a_object);
            }
        }
        a_pearl->m_velocity = Vector3(bounced.x, 0.0f, bounced.z);
        a_pearl->m_position.y = m_groundHeight;
        a_pearl->m_owner = a_reach.m_player;
        a_pearl->m_hasTurned = true;
        a_pearl->m_hasBouncedOffPlayer = true;
        bool isLightHit = false;
        if (player->GetPadIndex() < 0) {
            if (!isSmacked) {
                isLightHit = true;
            }
        } else if (!a_pearl->m_isSmacked) {
            isLightHit = true;
        }
        if (isLightHit) {
            CallScriptWithObjects(String("OnLightPlayerPearlCollide"), a_object, playerObject);
        }
    }
}

// 0x80251C70
void IThink_MOP_Clamu::BounceOffBarrier(MOP_Pearl* a_pearl, GameObject* a_object) {
    Matrix matrix = a_object->m_frame->modelling;
    Vector3 position = matrix.pos;
    Vector3 velocity = a_pearl->m_velocity;
    float speed = VectorLength(velocity);
    Vector3 bounced(0.0f, 0.0f, 0.0f);
    if (position.x > 3.0f || position.x < -3.0f) {
        bounced = Vector3(-velocity.x, 0.0f, 0.8f + velocity.z);
    } else if (position.z > 3.0f || position.z < -3.0f) {
        bounced = Vector3(0.8f + velocity.x, 0.0f, -velocity.z);
    }
    NormalizeVector(&bounced);
    speed *= m_barrierBounce;
    if (speed < m_minBarrierSpeed) {
        speed = m_minBarrierSpeed;
    }
    a_pearl->m_position.y = m_groundHeight;
    bounced *= speed;
    a_pearl->m_velocity = Vector3(bounced.x, 0.0f, bounced.z);
    a_pearl->m_hasTurned = true;
    a_pearl->m_hasHitBarrier = true;
    a_pearl->m_barrierTime = 0.0f;
}

// 0x80251FBC
// The first player who reaches it (m_isInReach false if none)
MOP_Reach IThink_MOP_Clamu::FindPlayerAt(const Vector3* a_position) {
    SBLevel* level =
        static_cast<SBLevel*>(IComponent::m_owner->m_world);
    const Array<GameObjectHandle>& players = level->GetPlayerObjects();
    MOP_Reach reach;
    for (int i = 0; i < (int)players.Size(); i++) {
        GameObject* playerObject = LookUpHandle(players[i]);
        reach = static_cast<IThink_MOP_Player*>(playerObject->m_think)->CheckReach(a_position);
        if (reach.m_isInReach) {
            return reach;
        }
    }
    return reach;
}

// 0x80252098
MOP_TrenchInfo IThink_MOP_Clamu::FindTrench(const Vector3* a_position) {
    SBLevel* level =
        static_cast<SBLevel*>(IComponent::m_owner->m_world);
    MOP_TrenchInfo trench;
    trench.m_isInTrench = false;
    for (int i = 0; i < (int)level->m_playerObjects.m_size; i++) {
        if (GetPlayer(level->m_playerObjects[i])->IsInTrench(a_position)) {
            trench.m_isInTrench = true;
            break;
        }
    }
    float bestDistance = 1000.0f;
    Vector3 nearest(0.0f, 0.0f, 0.0f);
    for (int j = 0; j < (int)level->m_playerObjects.m_size; j++) {
        Vector3 startPosition = GetPlayer(level->m_playerObjects[j])->m_startposLoc;
        float distance = sqrtf((*a_position - startPosition).LengthSquared());
        if (distance < bestDistance) {
            bestDistance = distance;
            nearest = startPosition;
        }
    }
    int index = 0;
    for (int k = 0; k < (int)level->m_playerObjects.m_size; k++) {
        Vector3 startPosition = GetPlayer(level->m_playerObjects[k])->m_startposLoc;
        if (IsSameVector(nearest, startPosition)) {
            index = k;
            break;
        }
    }
    trench.m_owner = level->m_playerObjects[index];
    return trench;
}

// 0x802523C8
// Puts the Clamu back on the floor, still
void IThink_MOP_Clamu::UpdateScripted() {
    IAnimate* animate = IComponent::m_owner->m_animate;
    IMovePhysics* mover = static_cast<IMovePhysics*>(IComponent::m_owner->m_move);
    m_position.y = m_groundHeight;
    Vector3 velocity(0.0f, 0.0f, 0.0f);
    mover->SetVelocity(0.0f, &velocity);
    Vector3 gravity(0.0f, 0.0f, 0.0f);
    mover->SetAcceleration(&gravity);
    if (m_isJumping) {
        m_isJumping = false;
    }
    m_isGrowing = true;
    m_radius = 0.0f;
    if (animate != 0) {
        m_animController.BeginUpdate(animate);
        m_anims[ANIM_IDLE].m_weight = 1.0f;
        m_animController.EndUpdate();
    }
}

// 0x802524AC
void IThink_MOP_Clamu::CallScript(const String& a_name) {
    IScript* script = IComponent::m_owner->m_script;
    if (script != 0 && gmCallScript::BeginObject(a_name.m_chars, &script->m_table,
                                                 script->GetUserObject(), true)) {
        gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
        gmCallScript::End();
    }
}

// 0x802526DC
void IThink_MOP_Clamu::CallScriptWithObject(const String& a_name, GameObject* a_object) {
    IScript* script = IComponent::m_owner->m_script;
    if (script != 0 && gmCallScript::BeginObject(a_name.m_chars, &script->m_table,
                                                 script->GetUserObject(), true)) {
        if (a_object != 0) {
            gmCallScript::AddParamUser(GetScriptObject(a_object));
        }
        gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
        gmCallScript::End();
    }
}

// 0x8025295C
void IThink_MOP_Clamu::CallScriptWithObjects(const String& a_name, GameObject* a_first,
                                             GameObject* a_second) {
    IScript* script = IComponent::m_owner->m_script;
    if (script != 0 && gmCallScript::BeginObject(a_name.m_chars, &script->m_table,
                                                 script->GetUserObject(), true)) {
        if (a_first != 0) {
            gmCallScript::AddParamUser(GetScriptObject(a_first));
        }
        if (a_second != 0) {
            gmCallScript::AddParamUser(GetScriptObject(a_second));
        }
        gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
        gmCallScript::End();
    }
}

// 0x80252C44
// MOP_Clamu_SetScriptedState(scripted)
int gmfMOP_Clamu_SetScriptedState(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    GM_CHECK_INT_PARAM(scripted, 0);
    IThink_MOP_Clamu* clamu =
        GetClamu(static_cast<GameObject*>(a_thread->ThisUser_NoChecks()));
    if (clamu == 0) {
        return GM_EXCEPTION;
    }
    if (scripted) {
        clamu->SetScriptedState(IThink_MOP_Clamu::STATE_SCRIPTED);
    } else {
        clamu->SetScriptedState(IThink_MOP_Clamu::STATE_PLAYING);
    }
    return GM_OK;
}

// 0x80252DB4
// MOP_Clamu_FireMultiPearl(count): the next count pearls are spread round the circle
int gmfMOP_Clamu_FireMultiPearl(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    IThink_MOP_Clamu* clamu =
        GetClamu(static_cast<GameObject*>(a_thread->ThisUser_NoChecks()));
    if (clamu == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(count, 0);
    clamu->m_multiPearlCount = count;
    clamu->m_isMultiShot = true;
    clamu->m_multiPearlIndex = 0;
    clamu->m_releaseTime = clamu->m_multiPearlReleaseFrequency;
    return GM_OK;
}

// 0x80252EA4
// MOP_Clamu_SetNormalPearlReleaseFrequency(time)
int gmfMOP_Clamu_SetNormalPearlReleaseFrequency(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    IThink_MOP_Clamu* clamu =
        GetClamu(static_cast<GameObject*>(a_thread->ThisUser_NoChecks()));
    if (clamu == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_FLOAT_PARAM(time, 0);
    clamu->m_normalPearlReleaseFrequency = time;
    return GM_OK;
}

// 0x80252FB4
// MOP_Clamu_SetMultiPearlReleaseFrequency(time)
int gmfMOP_Clamu_SetMultiPearlReleaseFrequency(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    IThink_MOP_Clamu* clamu =
        GetClamu(static_cast<GameObject*>(a_thread->ThisUser_NoChecks()));
    if (clamu == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_FLOAT_PARAM(time, 0);
    clamu->m_multiPearlReleaseFrequency = time;
    return GM_OK;
}

// 0x802530C4
// MOP_Clamu_SetPearlSpeed(speed): a leftover, no script calls it
int gmfMOP_Clamu_SetPearlSpeed(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    IThink_MOP_Clamu* clamu =
        GetClamu(static_cast<GameObject*>(a_thread->ThisUser_NoChecks()));
    if (clamu == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_FLOAT_PARAM(speed, 0);
    clamu->m_pearlSpeed = speed;
    return GM_OK;
}

// 0x802531D4
// MOP_Clamu_JumpClamuToPosition(position, time)
int gmfMOP_Clamu_JumpClamuToPosition(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    IMovePhysics* mover;
    GameObject* object = static_cast<GameObject*>(
        static_cast<gmUserObject*>(GM_OBJECT(a_thread->GetThis()->m_value.m_ref))->m_user);
    IThink_MOP_Clamu* clamu = GetClamu(object);
    if (clamu == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_USER_PARAM(Vector3*, GM_VECTOR3, position, 0);
    GM_CHECK_FLOAT_PARAM(time, 1);
    if (!clamu->m_isMultiShot) {
        if (clamu->IComponent::m_owner->m_animate != 0) {
            clamu->m_animController.BeginUpdate(clamu->IComponent::m_owner->m_animate);
            clamu->m_animController.FadeOutAll(0.01f);
            clamu->m_anims[IThink_MOP_Clamu::ANIM_JUMP].m_weight = 1.0f;
            clamu->m_animController.EndUpdate();
        }
        mover = static_cast<IMovePhysics*>(clamu->IComponent::m_owner->m_move);
        Vector3 gravity(0.0f, -9.8f, 0.0f);
        mover->SetAcceleration(&gravity);
        mover->Throw(time, position);
        clamu->m_jumpDuration = time;
        clamu->m_isJumping = true;
        clamu->m_position = *position;
    }
    return GM_OK;
}

static inline IThink_MOP_Clamu* GetThisClamu(gmThread* a_thread) {
    return GetClamu((GameObject*)a_thread->ThisUser_NoChecks());
}

// 0x802533C0
// MOP_Clamu_StopPearls(): freezes the pearls
int gmfMOP_Clamu_StopPearls(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    IThink_MOP_Clamu* clamu = GetThisClamu(a_thread);
    if (clamu == 0) {
        return GM_EXCEPTION;
    }
    clamu->m_arePearlsStopped = true;
    return GM_OK;
}

// 0x80253468
// MOP_Clamu_StartPearls(): moves them on again
int gmfMOP_Clamu_StartPearls(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    IThink_MOP_Clamu* clamu = GetThisClamu(a_thread);
    if (clamu == 0) {
        return GM_EXCEPTION;
    }
    clamu->m_arePearlsStopped = false;
    return GM_OK;
}

// 0x80253510
// MOP_Clamu_GetGroundHeight()
int gmfMOP_Clamu_GetGroundHeight(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    IThink_MOP_Clamu* clamu = GetThisClamu(a_thread);
    if (clamu == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushFloat(clamu->m_groundHeight);
    return GM_OK;
}

// 0x802535F0
// MOP_Clamu_SetMaxPearls(count)
int gmfMOP_Clamu_SetMaxPearls(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    IThink_MOP_Clamu* clamu = GetThisClamu(a_thread);
    if (clamu == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(count, 0);
    clamu->m_maxPearls = count;
    return GM_OK;
}

// 0x802536C8
// MOP_Clamu_DeleteAllPearls()
int gmfMOP_Clamu_DeleteAllPearls(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    IThink_MOP_Clamu* clamu = GetClamu(object);
    if (clamu == 0) {
        return GM_EXCEPTION;
    }
    while ((int)clamu->m_pearls.m_size > 0) {
        MOP_Pearl* pearl = clamu->m_pearls.m_data[0];
        GameObject* pearlObject = GetObject(pearl->m_object);
        clamu->m_pearls.RemoveAt(0);
        delete pearl;
        if (pearlObject != 0) {
            pearlObject->Destroy();
        }
    }
    return GM_OK;
}

// 0x80253810
void BindMOPClamuLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_MOP_ClamuLib, ARRAY_SIZE(s_MOP_ClamuLib));
}

gmFunctionEntry s_MOP_ClamuLib[] = {
    { "MOP_Clamu_SetScriptedState", gmfMOP_Clamu_SetScriptedState },
    { "MOP_Clamu_FireMultiPearl", gmfMOP_Clamu_FireMultiPearl },
    { "MOP_Clamu_SetNormalPearlReleaseFrequency", gmfMOP_Clamu_SetNormalPearlReleaseFrequency },
    { "MOP_Clamu_SetMultiPearlReleaseFrequency", gmfMOP_Clamu_SetMultiPearlReleaseFrequency },
    { "MOP_Clamu_SetPearlSpeed", gmfMOP_Clamu_SetPearlSpeed },
    { "MOP_Clamu_JumpClamuToPosition", gmfMOP_Clamu_JumpClamuToPosition },
    { "MOP_Clamu_StopPearls", gmfMOP_Clamu_StopPearls },
    { "MOP_Clamu_StartPearls", gmfMOP_Clamu_StartPearls },
    { "MOP_Clamu_GetGroundHeight", gmfMOP_Clamu_GetGroundHeight },
    { "MOP_Clamu_SetMaxPearls", gmfMOP_Clamu_SetMaxPearls },
    { "MOP_Clamu_DeleteAllPearls", gmfMOP_Clamu_DeleteAllPearls },
};
