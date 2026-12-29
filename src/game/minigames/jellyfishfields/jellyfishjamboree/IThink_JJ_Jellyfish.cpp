// Jellyfish Jamboree: The jellyfish's think part: it wanders about or scurries away from
// whatever its script says is too near, dances with other jellyfish, is netted, slung out of a net,
// is taken up by an extractor and zaps players. Also the functions its script calls.
// The file name is made up (the original's isn't known). The script parts of the gmf names are real;
// the other names are made up.
#include "engine/macros.h"
#include "game/objects/IMoveFly.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/IThink_JJ_Jellyfish.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/JJJellyfishScriptCalls.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/IThink_JJ_Manager.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/IThink_JJ_Player.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/JJExtractor.h"
#include "game/minigames/downtown/ropeburn/RBWinch.h"
#include "game/system/SBLevel.h"
#include "game/system/CallScriptFunction.h"
#include "game/minigames/bonus/tetheredandweathered/TWGroundPlayer.h"
#include "game/util/RenderMatrix.h"
#include "game/rendering/Viewport.h"
#include "game/UnlockIds.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/JJJellyfish.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/JJManager.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/JJPlayer.h"
#include "engine/math/Vector3Normalize.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/physics/CollisionWorld.h"
#include "engine/physics/CollisionObject.h"
#include "engine/objects/parts/IRenderPart.h"
#include "engine/memory/EngineHeap.h"
#include "engine/math/Origin.h"
#include "game/system/GameObjectType.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "gmVector3Lib.h"
#include "engine/math/VectorSet.h"
#include <math.h>
#include <new>

#pragma explicit_zero_data on

// The default constructor is inlined in this file (OrientedBoxTests.cpp has the copy that's linked)
inline Vector3::Vector3() {}

// Where a_object is
static inline const Vector3& GetMatrixPosition(GameObject* a_object) {
    return reinterpret_cast<const Vector3&>(a_object->GetMatrix().pos);
}

static inline void SetFrameMatrix(GameObject* a_object, const RenderMatrix& a_matrix) {
    RwFrameTransform(a_object->m_frame, &a_matrix.m_matrix, 0);
}

// Moves a_object to a_position
static inline void SetObjectPosition(GameObject* a_object, const Vector3& a_position) {
    RenderMatrix matrix = GetRenderMatrix(a_object);
    matrix.SetPosition(a_position);
    SetFrameMatrix(a_object, matrix);
}

// Whether a_object was drawn this frame
static inline bool WasDrawn(GameObject* a_object) {
    return a_object->m_render->m_drawnFrame == a_object->m_world->m_drawFrame;
}

// a_object's world
static inline SBLevel* GetLevel(GameObject* a_object) {
    return static_cast<SBLevel*>(a_object->m_world);
}

// 0x8017F308
IThink_JJ_Jellyfish::IThink_JJ_Jellyfish()
    : m_danceOrientationStartSet(false), m_hasLastPosition(false), m_netResponseRange(0.0f),
        m_playerResponseRange(0.0f), m_scurryDistance(0.0f), m_tractorBeamSpeed(0.0f),
      m_milkedSpeedModifier(0.0f), m_dancingTurnSpeed(0.0f), m_technoBeatBoxSpeedModifier(0.0f), m_minTimeToZap(0.0f), m_autoTargetLaunchDeceleration(0.0f), m_launchDeceleration(0.0f),
      m_breakOutSpeed(0.0f), m_minTimeBetweenDance(0.0f), m_dancingRadius(0.0f), m_wanderingHeight(0.0f), m_launchedHeight(0.0f), m_scurrySpeedModifier(0.0f),
      m_playerZapDistanceLimit(0.0f), m_playableAreaMinX(0.0f), m_playableAreaMaxX(0.0f), m_playableAreaMinZ(0.0f), m_playableAreaMaxZ(0.0f) {
    m_closestHeightError = 3.4028235e38f;
    m_mustReaim = false;
    m_netDistance = 0.0f;
    m_extractorDistance = 0.0f;
    m_stateFrames = 0;
    m_aiState = AIS_WANDERING;
    m_scriptedState = false;
    m_danceTime = 0.0f;
    m_dancePartner.m_value = 0;
    m_milkedTarget = g_origin;
    m_isScurrying = false;
    m_scurryFrom.m_value = 0;
    m_baseTurnSpeed = 0.0f;
    m_baseTopSpeed = 0.0f;
    m_baseThrustAccel = 0.0f;
    m_baseThrustDecel = 0.0f;
    m_animSpeed = 1.0f;
    m_zapTarget.m_value = 0;
    m_extractor.m_value = 0;
    m_launchTarget.m_value = 0;
    m_launcher.m_value = 0;
    m_spinSpeed = 0.0f;
    m_age = 0.0f;
    m_visibleTime = 0.0f;
    m_clearCheckTime = 0.0f;
    m_lastMove.x = 0.0f;
    m_lastMove.y = 0.0f;
    m_lastMove.z = 0.0f;
    m_isInClear = false;
    memset(&m_push, 0, sizeof(m_push));
}

// 0x8017F484
IThink_JJ_Jellyfish::~IThink_JJ_Jellyfish() {
}

// 0x8017F4FC
IThink_JJ_Jellyfish* CreateIThink_JJ_Jellyfish(GameObject* a_object, JellyfishData* a_data) {
    IThink_JJ_Jellyfish* part = (IThink_JJ_Jellyfish*)MemAlloc(sizeof(IThink_JJ_Jellyfish), 0);
    new (part) IThink_JJ_Jellyfish;
    part->SetOwner(a_object);
    part->SetData(a_data);
    BindJJJellyfishLib(g_scriptMachine);
    return part;
}

// 0x8017F580
void IThink_JJ_Jellyfish::Release() {
    this->~IThink_JJ_Jellyfish();
    MemFree(this);
}

// 0x8017F5C4
bool IThink_JJ_Jellyfish::IsPursuable(float a_minVisibleTime) {
    if (m_visibleTime <= a_minVisibleTime) {
        return false;
    }
    return !IsDrawn() ? false : IsInClear() != 0;
}

// 0x8017F630
bool IThink_JJ_Jellyfish::IsDrawn() {
    int drawn = WasDrawn(IComponent::m_owner);
    return drawn;
}

// 0x8017F654
bool IThink_JJ_Jellyfish::RemoveIfUnseen() {
    if (m_age <= 5.0f) {
        return false;
    }
    bool remove = !(m_stateFrames <= 2 ? true : WasDrawn(IComponent::m_owner));
    switch (m_aiState) {
    case AIS_MILKED: {
        if (Distance(GetMatrixPosition(IComponent::m_owner), m_milkedTarget) <= 0.5f) {
            remove = true;
        }
        break;
    }
    case AIS_LAUNCHED:
        if (IsAimedAtExtractor()) {
            remove = false;
        }
        break;
    case AIS_WANDERING:
        break;
    default:
        remove = false;
        break;
    }
    if (remove) {
        GameObject* object = IComponent::m_owner;
        SBLevel* world = GetLevel(object);
        GameObjectHandle handle(object);
        if (world->m_destroyQueue.Find(handle) == -1) {
            world->m_destroyQueue.Add(handle);
        }
        return true;
    }
    return false;
}

// 0x8017F918
void IThink_JJ_Jellyfish::ReleaseFromExtractor(const Vector3& a_target) {
    SetState(AIS_MILKED, false);
    m_milkedTarget = GetMatrixPosition(IComponent::m_owner);
    m_milkedTarget.y += 100.0f;
    m_milkedTarget.x += RandRange(-50.0f, 50.0f);
    IMoveFly* mover = GetMover();
    mover->SetSpeed(0.0f);
    mover->SetTarget(&m_milkedTarget);
    mover->SetFlags(MOVE_STATE_TO_TARGET);
    mover->SetScriptFlags(MOVE_OPT_UNSCALED);
    CallScriptFunction(IComponent::m_owner, "OnExtractorRelease");
    SpeedUp(m_milkedSpeedModifier);
}

// 0x8017FA4C
void IThink_JJ_Jellyfish::SetNetted(GameObject* a_player, bool a_netted) {
    if (a_netted) {
        SetState(AIS_CAPTURED, false);
        m_netter = a_player->m_handle;
    } else {
        SetState(AIS_WANDERING, false);
        m_netter.m_value = 0;
    }
}

// 0x8017FAB4
void IThink_JJ_Jellyfish::SetState(int a_state, bool a_force) {
    if (m_aiState != a_state || a_force) {
        int& current = m_aiState;
        int old = current;
        current = a_state;
        IMoveFly* mover = GetMover();
        switch (old) {
        case AIS_CAPTURED:
            m_isInClear = false;
            m_netter.m_value = 0;
            IComponent::m_owner->m_render->Enable(true);
            if (IComponent::m_owner->m_collide != 0) {
                IComponent::m_owner->m_collide->Enable(true);
            }
            JJ_CallScriptWithFlag(IComponent::m_owner, "UpdateCapturedState", false);
            break;
        case AIS_WANDERING:
            StopScurrying();
            break;
        case AIS_DANCING:
            RestoreSpeeds();
            break;
        case AIS_ZAPPING:
            m_zapTarget.m_value = 0;
            break;
        case AIS_LAUNCHED:
            m_launcher.m_value = 0;
            break;
        case AIS_EXTRACTOR_POSITIONING:
        case AIS_TECHNO_BEATBOX_GATHER:
            RestoreSpeeds();
            break;
        }
        switch (a_state) {
        case AIS_CAPTURED:
            m_push.m_isActive = false;
            m_netDistance = 3.4028235e38f;
            if (IComponent::m_owner->m_collide != 0) {
                IComponent::m_owner->m_collide->Enable(false);
            }
            JJ_CallScriptWithFlag(IComponent::m_owner, "UpdateCapturedState", true);
            if (m_isScurrying) {
                StopScurrying();
            }
            break;
        case AIS_WANDERING:
            m_closestHeightError = 3.4028235e38f;
            mover->SetFlags(0);
            mover->SetScriptFlags(MOVE_OPT_UNSCALED);
            break;
        case AIS_DANCING:
            m_danceOrientationStartSet = false;
            m_danceTime = 0.0f;
            if (mover != 0) {
                mover->SetTurnSpeed(m_dancingTurnSpeed);
            }
            break;
        case AIS_ZAPPING:
            mover->SetFlags(0);
            mover->SetSpeed(0.0f);
            mover->SetAcceleration(0.0f);
            break;
        case AIS_TECHNO_BEATBOX_GATHER:
            SpeedUp(m_technoBeatBoxSpeedModifier);
            break;
        case AIS_EXTRACTOR_POSITIONING:
            if (IComponent::m_owner->m_collide != 0) {
                IComponent::m_owner->m_collide->Enable(false);
            }
            break;
        case AIS_EXTRACTING:
            mover->SetTurnSpeed(720.0f);
            break;
        case AIS_LAUNCHED:
            m_age = 5.0f;
            break;
        case AIS_SPLATTING:
            CallScriptFunction(IComponent::m_owner, "OnSplatBegin");
            break;
        }
        if (a_state != 0) {
            m_whirlpool.Reset();
        }
        m_stateFrames = 0;
        m_stateTime = 0.0f;
        JJ_CallScriptWithState(IComponent::m_owner, "OnStateChanged", static_cast<int>(a_state));
    }
}

// 0x8017FDC0
void IThink_JJ_Jellyfish::ReadProperties() {
    m_netResponseRange = pow(GetScriptFloat(IComponent::m_owner, "m_netResponseRange", 0.3f), 2.0f);
    m_playerResponseRange = pow(GetScriptFloat(IComponent::m_owner, "m_playerResponseRange", 0.5f), 2.0f);
    m_scurryDistance = GetScriptFloat(IComponent::m_owner, "m_scurryDistance", 1.0f);
    m_tractorBeamSpeed = GetScriptFloat(IComponent::m_owner, "m_tractorBeamSpeed", 7.0f);
    m_milkedSpeedModifier = GetScriptFloat(IComponent::m_owner, "m_milkedSpeedModifier", 3.0f);
    m_dancingTurnSpeed = GetScriptFloat(IComponent::m_owner, "m_dancingTurnSpeed", 1080.0f);
    m_technoBeatBoxSpeedModifier = GetScriptFloat(IComponent::m_owner, "m_technoBeatBoxSpeedModifier", 1.8f);
    m_minTimeToZap = GetScriptFloat(IComponent::m_owner, "m_minTimeToZap", 2.0f);
    m_autoTargetLaunchDeceleration = GetScriptFloat(IComponent::m_owner, "m_autoTargetLaunchDeceleration", 0.0f);
    m_launchDeceleration = GetScriptFloat(IComponent::m_owner, "m_launchDeceleration", -1.0f);
    m_breakOutSpeed = GetScriptFloat(IComponent::m_owner, "m_breakOutSpeed", 0.5f);
    m_minTimeBetweenDance = GetScriptFloat(IComponent::m_owner, "m_minTimeBetweenDance", 4.0f);
    m_dancingRadius = GetScriptFloat(IComponent::m_owner, "m_dancingRadius", 0.9f);
    m_wanderingHeight = GetScriptFloat(IComponent::m_owner, "m_wanderingHeight", 1.0f);
    m_launchedHeight = GetScriptFloat(IComponent::m_owner, "m_launchedHeight", 1.5f);
    m_scurrySpeedModifier = GetScriptFloat(IComponent::m_owner, "m_scurrySpeedModifier", 2.5f);
    m_playerZapDistanceLimit = GetScriptFloat(IComponent::m_owner, "m_playerZapDistanceLimit", 2.0f);
    m_playableAreaMinX = GetScriptFloat(IComponent::m_owner, "m_playableAreaMinX", -7.0f);
    m_playableAreaMaxX = GetScriptFloat(IComponent::m_owner, "m_playableAreaMaxX", 5.5f);
    m_playableAreaMinZ = GetScriptFloat(IComponent::m_owner, "m_playableAreaMinZ", -2.0f);
    m_playableAreaMaxZ = GetScriptFloat(IComponent::m_owner, "m_playableAreaMaxZ", 6.5f);
}

// 0x801800A0
bool IThink_JJ_Jellyfish::IsInClear() {
    return m_isInClear;
}

// 0x801800A8
void IThink_JJ_Jellyfish::fn_vt44() {
    ReadProperties();
    SetState(m_aiState, true);
}

// Plays the swim animation at a_speed
static inline void SetAnimSpeed(IThink_JJ_Jellyfish* a_jellyfish, float a_speed) {
    if (a_speed != a_jellyfish->m_animSpeed) {
        a_jellyfish->m_animSpeed = a_speed;
        a_jellyfish->SetThrustAnimSpeed(a_speed);
    }
}

// 0x801800E4
void IThink_JJ_Jellyfish::Update(float a_dt) {
    if (m_scriptedState || JJ_GetManagerThink(GetManagerObject())->m_scriptedState) {
        IMoveFly* mover = GetMover();
        if (mover != 0) {
            mover->SetFlags(0);
        }
        SetAnimSpeed(this, 1.0f);
        return;
    }
    m_stateTime += a_dt;
    m_age += a_dt;
    m_clearCheckTime += a_dt;
    m_danceTime += a_dt;
    if (WasDrawn(IComponent::m_owner)) {
        m_visibleTime += a_dt;
    }
    if (m_aiState == AIS_CAPTURED) {
        StepCaptured(a_dt);
        return;
    }
    if (RemoveIfUnseen()) {
        return;
    }
    IMoveFly* mover = GetMover();
    // Checks once a second whether it's clear of the whirlpools and the high ground
    if (m_clearCheckTime > 1.0f) {
        if (GetManagerObject() != 0 && JJ_GetManagerThink(GetManagerObject()) != 0) {
            Vector3 position = GetMatrixPosition(IComponent::m_owner);
            if (JJ_GetManagerThink(GetManagerObject())->IsBlocked(&position, 0)) {
                m_isInClear = false;
            } else {
                m_isInClear = true;
            }
        } else {
            m_isInClear = false;
        }
        m_clearCheckTime = 0.0f;
    }
    // The beat box (a leftover power-up) calls wandering and dancing jellyfish over
    if (m_aiState == AIS_DANCING || m_aiState == AIS_WANDERING) {
        if (!m_whirlpool.HasOccupant() && JJ_GetManagerThink(GetManagerObject())->IsBeatBoxOn(0)) {
            SetState(AIS_TECHNO_BEATBOX_GATHER, false);
        }
    } else if (m_aiState == AIS_TECHNO_BEATBOX_GATHER) {
        if (!JJ_GetManagerThink(GetManagerObject())->IsBeatBoxOn(0)) {
            SetState(AIS_WANDERING, false);
        }
    }
    switch (m_aiState) {
    case AIS_EXTRACTOR_POSITIONING:
        StepExtractorPositioning(a_dt);
        break;
    case AIS_SPLATTING:
        StepSplatting(a_dt);
        break;
    case AIS_LAUNCHED:
        StepLaunched(a_dt);
        break;
    case AIS_LAUNCH_MISSED:
        StepLaunchMissed(a_dt);
        break;
    case AIS_DANCING:
        StepDancing(a_dt);
        break;
    case AIS_WANDERING:
        if (!m_whirlpool.HasOccupant()) {
            StepWandering(a_dt);
        }
        break;
    case AIS_TECHNO_BEATBOX_GATHER:
        if (!m_whirlpool.HasOccupant()) {
            StepBeatBoxGather(a_dt);
        }
        break;
    case AIS_MILKED:
        StepMilked(a_dt);
        break;
    case AIS_ZAPPING:
        StepZapping(a_dt);
        break;
    }
    if (mover != 0) {
        float oldAcceleration = mover->GetAcceleration();
        IThink_Jellyfish::Update(a_dt);
        bool wandering = m_aiState == AIS_WANDERING && !m_whirlpool.HasOccupant();
        // Over its speed limit, a wandering one slows twice as hard instead of thrusting
        if (wandering) {
            if (mover->GetAcceleration() > 0.0f && oldAcceleration < 0.0f) {
                float limit = 0.3f;
                if (m_isScurrying) {
                    limit = 0.6f;
                }
                if (mover->GetSpeed() > limit) {
                    mover->SetAcceleration(2.0f * oldAcceleration);
                }
            }
        }
        if (mover->GetFlags() != 0 && !(mover->GetScriptFlags() & MOVE_OPT_UNSCALED)) {
            mover->AddScriptFlags(MOVE_OPT_UNSCALED);
        }
    }
    m_stateFrames++;
    Vector3 position = GetMatrixPosition(IComponent::m_owner);
    if (m_hasLastPosition) {
        m_lastMove = position - m_lastPosition;
    } else {
        m_lastMove = Vector3(0.0f, 0.0f, 0.0f);
    }
    m_lastPosition = position;
    m_hasLastPosition = true;
    StepPush(a_dt);
}

// 0x801805D4
void IThink_JJ_Jellyfish::StepMilked(float a_dt) {
    ICollide* collide = IComponent::m_owner->m_collide;
    if (collide != 0 && !collide->m_isInWorld) {
        IsSphereClear(IComponent::m_owner, 0);
    }
}

// 0x80180614
void IThink_JJ_Jellyfish::StepZapping(float a_dt) {
    GameObject* const player = JJ_LookUp(m_zapTarget);
    if (player != 0 && GetZapTimeLeft() <= 0.0f) {
        JJ_CallScriptWithObject(IComponent::m_owner, "OnZapPlayer", player);
    }
}

// 0x801806C8
void IThink_JJ_Jellyfish::CheckSplat() {
    CollisionWorld* scene;
    SBLevel* const world = GetLevel(IComponent::m_owner);
    if (world == 0) {
        return;
    }
    scene = world->m_collisionWorld;
    if (scene != 0 && m_hasLastPosition) {
        Vector3 from = m_lastPosition;
        Vector3 to = GetMatrixPosition(IComponent::m_owner);
        // Only the players' extractors are tested
        Array<CollisionObject*> shapes;
        for (unsigned int i = 0; i < world->m_playerObjects.m_size; i++) {
            const GameObjectHandle& handle = JJ_GetHandle(world->m_playerObjects, i);
            if (handle.m_value != 0) {
                GameObject* player = JJ_LookUp(handle);
                if (player != 0) {
                    GameObject* extractor = JJ_GetPlayerThink(player)->GetExtractorObject();
                    if (extractor != 0 && extractor->m_collide != 0) {
                        CollisionObject* shape = extractor->m_collide->m_object;
                        if (shape != 0) {
                            shapes.Add(shape);
                        }
                    }
                }
            }
        }
        CollisionHit hit;
        if (scene->CastSphereAgainst(GetRadius(), &from, &to, &hit, &shapes)) {
            IMoveFly* mover = GetMover();
            if (mover != 0) {
                mover->SetSpeed(0.0f);
                mover->SetAcceleration(0.0f);
            }
            SetState(AIS_SPLATTING, false);
        }
    }
}

// 0x801808C0
float IThink_JJ_Jellyfish::GetZapTimeLeft() {
    if (m_aiState != AIS_ZAPPING) {
        return 0.0f;
    }
    return Greater(0.0f, m_minTimeToZap - m_stateTime);
}

// Heads for the extractor it was slung at; true when there's nothing left to head for
static inline bool FollowTarget(IThink_JJ_Jellyfish* a_jellyfish) {
    GameObjectHandle target = a_jellyfish->m_launchTarget;
    return a_jellyfish->SteerToExtractor(target);
}

// 0x801808F4
void IThink_JJ_Jellyfish::StepLaunched(float a_dt) {
    IMoveFly* mover = GetMover();
    if (m_mustReaim) {
        m_mustReaim = false;
        Vector3 position = GetMatrixPosition(IComponent::m_owner);
        GameObject* player = JJ_LookUp(m_launcher);
        Vector3 dir = FacingOf(IComponent::m_owner);
        if (AimFromNet(player, &position, &dir)) {
            Vector3 up(0.0f, 1.0f, 0.0f);
            LookAlong(IComponent::m_owner, dir, up);
        }
        if (m_push.m_isActive) {
            AimFromNet(player, &position, &m_push.m_direction);
        }
        const Vector3& target = position + dir * 100.0f;
        mover->SetTarget(&target);
    }
    float height = GetLaunchedHeight();
    Vector3 current = GetMatrixPosition(IComponent::m_owner);
    if (current.y > height) {
        RenderMatrix matrix = GetRenderMatrix(IComponent::m_owner);
        current.y = height - 0.02f;
        matrix.SetPosition(current);
        SetFrameMatrix(IComponent::m_owner, matrix);
        Vector3 target = *mover->GetTarget();
        target.y = height - 0.02f;
        mover->SetTarget(&target);
        Vector3 up(0.0f, 1.0f, 0.0f);
        Vector3 facing(matrix.m_matrix.at);
        LookAlong(IComponent::m_owner, facing, up);
    }
    if (IsAimedAtExtractor()) {
        if (FollowTarget(this)) {
            ReachExtractor();
            return;
        }
    }
    StepLaunchSpeed(a_dt);
}

// 0x80180C70
void IThink_JJ_Jellyfish::StepLaunchSpeed(float a_dt) {
    IMoveFly* mover = GetMover();
    float deceleration = IsAimedAtExtractor() ? m_autoTargetLaunchDeceleration : m_launchDeceleration;
    float speed = a_dt * deceleration + mover->GetSpeed();
    if (speed >= 0.5f) {
        mover->SetSpeed(speed);
    } else {
        SetState(AIS_WANDERING, false);
    }
}

// 0x80180D34
void IThink_JJ_Jellyfish::StepCaptured(float a_dt) {
    GameObject* object = IComponent::m_owner;
    if (object->m_render->m_enabled) {
        Vector3 net;
        AssignVector(net, JJ_GetPlayerThink(JJ_LookUp(m_netter))->GetNetPosition());
        const Vector3& position = GetMatrixPosition(IComponent::m_owner);
        Vector3 offset;
        SetDifference(offset, position, net);
        if (m_netDistance <= 0.0f) {
            IComponent::m_owner->m_render->Enable(false);
        } else {
            m_netDistance = Lesser(sqrtf(Dot(offset, offset)), m_netDistance);
            MoveTowards(&m_netDistance, 0.0f, a_dt * m_tractorBeamSpeed);
            RenderMatrix matrix = GetRenderMatrix(IComponent::m_owner);
            Normalize(offset);
            SetPosition(matrix, net + offset * m_netDistance);
            SetObjectTransform(IComponent::m_owner, matrix);
        }
    }
}

// 0x801811A4
void IThink_JJ_Jellyfish::StepExtractorPositioning(float a_dt) {
    GameObject* extractor = JJ_LookUp(m_extractor);
    Vector3 hand;
    AssignVector(hand, JJ_GetExtractorThink(extractor)->GetHandPosition());
    const Vector3& position = GetMatrixPosition(IComponent::m_owner);
    Vector3 offset;
    SetDifference(offset, position, hand);
    m_extractorDistance = Lesser(sqrtf(Dot(offset, offset)), m_extractorDistance);
    m_extractorDistance = Greater(0.0f, m_extractorDistance - m_tractorBeamSpeed * a_dt);
    Normalize(offset);
    SetObjectPosition(IComponent::m_owner, hand + offset * m_extractorDistance);
    if (m_extractorDistance <= 0.0f) {
        ReachExtractor();
    }
}

// 0x80181584
bool IThink_JJ_Jellyfish::SteerToExtractor(const GameObjectHandle& a_target) {
    IMoveFly* mover = GetMover();
    GameObject* target = JJ_LookUp(a_target);
    if (target == 0 || mover == 0) {
        return true;
    }
    if (mover->GetFlags() == 0) {
        return true;
    }
    Vector3 grab = JJ_GetExtractorThink(target)->GetGrabPosition();
    if (DistanceSquared(grab, *mover->GetTarget()) >= 0.25f) {
        mover->SetTarget(&grab);
    }
    return false;
}

// 0x801816F0
void IThink_JJ_Jellyfish::RestoreSpeeds() {
    IMoveFly* mover = GetMover();
    if (mover != 0) {
        mover->SetTopSpeed(m_baseTopSpeed);
        mover->SetTurnSpeed(m_baseTurnSpeed);
    }
    m_thrustAccel = m_baseThrustAccel;
    m_thrustDecel = m_baseThrustDecel;
    m_animSpeed = 1.0f;
    SetThrustAnimSpeed(m_animSpeed);
}

// 0x80181784
bool IThink_JJ_Jellyfish::AimFromNet(GameObject* a_player, const Vector3* a_pos,
                                     Vector3* a_dir) {
    float top = GetLaunchedHeight();
    Vector3 target = JJ_GetPlayerThink(a_player)->GetExtractorPosition();
    GameObject* extractor = JJ_GetPlayerThink(a_player)->GetExtractorObject();
    float range = JJ_GetExtractorThink(extractor)->GetRange();
    target.z += range;
    float dz = target.z - a_pos->z;
    float dy = top - a_pos->y;
    if (dy < 0.0f) {
        return false;
    }
    if (fabsf(dy) > 0.000001f && dz * a_dir->z > 0.0f && fabsf(a_dir->z) > 0.000001f) {
        Normalize(*a_dir);
        float time = dz / a_dir->z;
        if (fabsf(time) > 0.000001f) {
            a_dir->y = Clamp(dy / time, 0.0f, 1.0f);
        } else {
            a_dir->y = 1.0f;
        }
    } else {
        a_dir->y = 0.1f;
    }
    Normalize(*a_dir);
    return true;
}

// 0x80181B54
void IThink_JJ_Jellyfish::StepBeatBoxGather(float a_dt) {
    IThink_JJ_Manager* manager = JJ_GetManagerThink(GetManagerObject());
    Vector3 beatBoxPosition;
    if (manager->IsBeatBoxOn(&beatBoxPosition)) {
        IThink_JJ_Manager* again = JJ_GetManagerThink(GetManagerObject());
        float phase = 0.0f;
        float length = GetThrustAnimLength();
        if (length > 0.0f) {
            phase = GetThrustAnimTime() / length;
        }
        if (!again->m_hasBeatPhase) {
            again->m_beatPhase = phase;
            again->m_hasBeatPhase = true;
        } else {
            float difference = JJ_WrapDifference(phase, again->m_beatPhase, 1.0f);
            float factor = Clamp(2.0f * (0.5f + difference), 0.7f, 1.3f);
            SetThrustAnimSpeed(m_animSpeed * factor);
        }
        JJ_CallScriptWithFloatAndVector(IComponent::m_owner, "OnBeatBoxUpdate", a_dt, beatBoxPosition);
    }
}

// 0x80181C84
void IThink_JJ_Jellyfish::StepWandering(float a_dt) {
    // Stops scurrying once it's far enough from what it's scurrying from
    GameObject* chased = 0;
    if (m_isScurrying) {
        chased = GetObject(m_scurryFrom);
        if (chased != 0) {
            const Vector3& ownPosition = GetMatrixPosition(IComponent::m_owner);
            const Vector3& otherPosition = GetMatrixPosition(chased);
            float dx = ownPosition.x - otherPosition.x;
            float dz = ownPosition.z - otherPosition.z;
            if (sqrtf(dx * dx + dz * dz) >= m_scurryDistance) {
                StopScurrying();
                chased = 0;
            }
        }
    }
    IMoveFly* mover = GetMover();
    // Flung out of a whirlpool, it first has to slow down
    if (!m_whirlpool.HasOccupant() && m_whirlpool.m_isFlung) {
        if (mover != 0 && mover->GetSpeed() <= 1.0f) {
            m_whirlpool.m_isFlung = false;
            RestoreSpeeds();
        }
    } else {
        Vector3 position = GetMatrixPosition(IComponent::m_owner);
        if (m_isScurrying && chased != 0) {
            const Vector3& otherPosition = GetMatrixPosition(chased);
            Vector3 direction(position.x - otherPosition.x, 0.0f, position.z - otherPosition.z);
            if (IsZero(direction)) {
                direction.x = 1.0f;
            }
            Normalize(direction);
            Vector3 target = position + direction;
            target.y = GetWanderingHeight();
            mover->SetFlags(MOVE_STATE_TO_TARGET);
            mover->SetTarget(&target);
        } else {
            // Picks a new spot nearby, or one towards the middle if it has left the playable area
            if (mover->GetFlags() == 0) {
                float angle = RandRange(0.0f, 6.2831855f);
                float distance = RandRange(0.5f, 1.5f);
                if (position.x < m_playableAreaMinX || position.x > m_playableAreaMaxX
                    || position.z < m_playableAreaMinZ || position.z > m_playableAreaMaxZ) {
                    angle = HeadingTowards(position, Vector3(0.0f, 0.0f, 0.0f)) +
                            RandRange(-0.62831855f, 0.62831855f);
                    distance = RandRange(1.2f, 2.2f);
                }
                Vector3 target(position.x + distance * cosf(angle), GetWanderingHeight(),
                               position.z + distance * sinf(angle));
                mover->SetFlags(MOVE_STATE_TO_TARGET);
                mover->SetTarget(&target);
            }
        }
    }
    Vector3 position = GetMatrixPosition(IComponent::m_owner);
    // Lifts it if it's more than 0.2 further below the wandering height than it has been closest
    float heightError = GetWanderingHeight() - position.y;
    float band = 0.2f + m_closestHeightError;
    if (heightError > band) {
        position.y += heightError - Clamp(heightError, -band, band);
        SetObjectPosition(IComponent::m_owner, position);
    } else {
        m_closestHeightError = Lesser(m_closestHeightError, fabsf(heightError));
    }
}

// 0x80182400
void IThink_JJ_Jellyfish::StepSplatting(float a_dt) {
    Vector3 scale(1.0f, 1.0f, 1.0f);
    if (m_stateTime <= 0.05f) {
        scale.z = 1.0f - m_stateTime / 0.05f;
    } else {
        scale.z = (m_stateTime - 0.05f) / 0.4f;
        if (scale.z >= 1.0f) {
            scale.z = 1.0f;
            SetState(AIS_WANDERING, false);
        }
    }
    scale.z = Greater(0.2f, scale.z);
    scale.x = scale.y = 2.0f - scale.z;
    scale *= GetJellyfish()->m_scale;
    JJ_SquashJellyfish(GetJellyfishObject(), &scale);
}

// 0x801824F8
void IThink_JJ_Jellyfish::StepLaunchMissed(float a_dt) {
    IMoveFly* mover = GetMover();
    if (mover->GetFlags() != 0) {
        mover->SetFlags(0);
    }
    StepLaunchSpeed(a_dt);
    CheckSplat();
}

// 0x80182604
void IThink_JJ_Jellyfish::StepDancing(float a_dt) {
    // The partner, or NULL once it has stopped dancing
    GameObject* other = JJ_LookUp(m_dancePartner);
    GameObject* partner = 0;
    if (other != 0 && JJ_GetJellyfishThink(other)->m_aiState == AIS_DANCING) {
        partner = other;
    }
    if (partner == 0) {
        SetState(AIS_WANDERING, false);
    } else if (m_danceTime < 2.0f) {
        if (!m_danceOrientationStartSet) {
            Vector3 origin(0.0f, 0.0f, 0.0f);
            m_danceOrientationStart = HeadingTowards(origin, FacingOf(IComponent::m_owner));
            m_danceOrientationStartSet = true;
        }
        Vector3 position = GetMatrixPosition(IComponent::m_owner);
        float angle = 3.1415927f * (0.5f * m_danceTime) + m_danceOrientationStart;
        Vector3 target(position.x + cosf(angle), GetWanderingHeight(), position.z + sinf(angle));
        IMoveFly* mover = GetMover();
        if (mover != 0) {
            mover->SetFlags(MOVE_STATE_TO_TARGET);
            mover->SetTarget(&target);
        }
    } else {
        SetState(AIS_WANDERING, false);
    }
}

// Moves a_mover by a_offset, if there is one
static inline void PushMover(IMoveFly* a_mover, const Vector3& a_offset) {
    if (a_mover != 0) {
        a_mover->MoveBy(a_offset);
    }
}

// 0x80182810
void IThink_JJ_Jellyfish::StepPush(float a_dt) {
    if (m_push.m_isActive) {
        m_push.m_speed -= m_push.m_deceleration * a_dt;
        if (m_push.m_speed <= 0.5f) {
            m_push.m_isActive = false;
        } else {
            PushMover(GetMover(), m_push.m_direction * a_dt * m_push.m_speed);
        }
    }
}

// 0x801828C4
void IThink_JJ_Jellyfish::Push(const Vector3* a_dir, float a_speed, float a_deceleration) {
    m_push.m_isActive = true;
    m_push.m_direction = *a_dir;
    Normalize(m_push.m_direction);
    m_push.m_speed = a_speed;
    m_push.m_deceleration = a_deceleration;
}

// 0x80182A34
void IThink_JJ_Jellyfish::StopScurrying() {
    m_isScurrying = false;
    m_scurryFrom.m_value = 0;
    RestoreSpeeds();
}

// 0x80182AD4
bool IThink_JJ_Jellyfish::CanBeNetted() {
    switch (m_aiState) {
    case AIS_WANDERING:
    case AIS_DANCING:
    case AIS_ZAPPING:
    case AIS_LAUNCH_MISSED:
        return true;
    case AIS_LAUNCHED:
        return false;
    }
    return false;
}

// 0x80182B10
float IThink_JJ_Jellyfish::GetDancingRadiusSq() {
    return m_dancingRadius * m_dancingRadius;
}

// 0x80182B1C
float IThink_JJ_Jellyfish::GetRadius() {
    return 0.1f * GetJellyfish()->m_scale;
}

// 0x80182B48
void IThink_JJ_Jellyfish::StartDancing(GameObject* a_partner) {
    SetState(AIS_DANCING, false);
    m_danceTime = 0.0f;
    m_dancePartner = a_partner->m_handle;
}

// 0x80182B98
bool IThink_JJ_Jellyfish::CanDance() {
    if (!IComponent::m_owner->m_isLoaded) {
        return false;
    }
    if (m_aiState != AIS_WANDERING || m_isScurrying || m_whirlpool.HasOccupant()) {
        return false;
    }
    return m_danceTime >= m_minTimeBetweenDance;
}

// 0x80182C20
void IThink_JJ_Jellyfish::PlaceAt(const Vector3& a_pos, Vector3 a_dir) {
    ViewportMatrix matrix;
    Normalize(a_dir);
    matrix.m_right = Vector3Inline(-a_dir.z, 0.0f, a_dir.x);
    matrix.m_up = Vector3Inline(0.0f, 1.0f, 0.0f);
    matrix.m_at = Vector3Inline(a_dir.x, 0.0f, a_dir.z);
    matrix.m_pos.x = a_pos.x;
    matrix.m_pos.y = a_pos.y;
    matrix.m_pos.z = a_pos.z;
    GameObject* object = IComponent::m_owner;
    object->m_world->MoveObject(object, object->m_zones[0], reinterpret_cast<RwMatrixTag*>(&matrix));
    JJ_SetJellyfishSize(GetJellyfishObject(), GetJellyfish()->m_size);
}

// 0x80182E68
float IThink_JJ_Jellyfish::GetWanderingHeight() {
    return m_wanderingHeight;
}

// 0x80182E70
float IThink_JJ_Jellyfish::GetLaunchedHeight() {
    return m_launchedHeight;
}

// 0x80182E78
void IThink_JJ_Jellyfish::Launch(float a_speed, GameObject* a_launcher,
                                 const Vector3& a_pos, Vector3 a_dir,
                                 GameObject* a_target) {
    IMoveFly* mover = GetMover();
    a_speed = Greater(1.0f, a_speed);
    Vector3 position(a_pos);
    if (!AimFromNet(a_launcher, &position, &a_dir)) {
        position.y = m_launchedHeight;
        a_dir.y = 0.0f;
    }
    PlaceAt(position, a_dir);
    JJ_SetJellyfishSize(GetJellyfishObject(), GetJellyfish()->m_size);
    SetState(AIS_LAUNCHED, false);
    mover->SetSpeed(a_speed);
    mover->SetTopSpeed(a_speed);
    mover->SetFlags(MOVE_STATE_TO_TARGET);
    if (a_target != 0) {
        mover->SetScriptFlags(MOVE_OPT_UNSCALED);
        Vector3 targetPosition = JJ_GetExtractorThink(a_target)->GetGrabPosition();
        mover->SetTarget(&targetPosition);
        m_launchTarget = a_target->m_handle;
    } else {
        mover->SetScriptFlags(MOVE_OPT_NO_FACING | MOVE_OPT_UNSCALED);
        const Vector3& targetPosition = position + a_dir * 100.0f;
        mover->SetTarget(&targetPosition);
        m_launchTarget.m_value = 0;
    }
    mover->SetAcceleration(0.0f);
    m_launcher = a_launcher->m_handle;
    JJ_CallScriptWithIntAndObject(IComponent::m_owner, "OnLaunched", a_target != 0, a_launcher);
}

// 0x801830EC
bool IThink_JJ_Jellyfish::IsLaunched() {
    return m_aiState == AIS_LAUNCHED || m_aiState == AIS_LAUNCH_MISSED;
}

// 0x8018310C
void IThink_JJ_Jellyfish::SetExtractor(GameObject* a_extractor) {
    m_extractor = a_extractor->m_handle;
}

// 0x80183118
bool IThink_JJ_Jellyfish::IsPositioningAt(GameObject* a_extractor) {
    if (m_aiState == AIS_EXTRACTOR_POSITIONING) {
        return m_extractor == a_extractor->m_handle;
    }
    return false;
}

// 0x80183144
bool IThink_JJ_Jellyfish::IsLaunchedAt(GameObject* a_extractor) {
    if (IsAimedAtExtractor()) {
        return m_launchTarget == a_extractor->m_handle;
    }
    return false;
}

// 0x801831A0
void IThink_JJ_Jellyfish::EnterExtractorPositioning(GameObject* a_extractor) {
    m_extractor = a_extractor->m_handle;
    SetState(AIS_EXTRACTOR_POSITIONING, false);
    IMoveFly* mover = GetMover();
    mover->SetFlags(0);
    mover->SetSpeed(0.0f);
    mover->SetAcceleration(0.0f);
    CallScriptFunction(IComponent::m_owner, "OnTractorBeamBegin");
    m_extractorDistance = 3.4028235e38f;
}

// 0x80183250
void IThink_JJ_Jellyfish::ReachExtractor() {
    GameObject* extractor = JJ_LookUp(m_extractor);
    if (extractor != 0) {
        if (JJ_GetExtractorThink(extractor)->TakeJellyfish(GetJellyfishObject())) {
            IMoveFly* mover = GetMover();
            if (mover != 0) {
                mover->SetSpeed(0.0f);
                mover->SetAcceleration(0.0f);
            }
            SetState(AIS_EXTRACTING, false);
            JJ_CallScriptWithObjectAndVector(IComponent::GetOwner(), "OnExtractorCatch", extractor,
                                             JJ_GetExtractorThink(extractor)->GetGrabPosition());
        } else {
            SetState(AIS_LAUNCH_MISSED, false);
            JJ_CallScriptWithObjectAndVector(IComponent::GetOwner(), "OnExtractorCatchOccupied", extractor,
                                             JJ_GetExtractorThink(extractor)->GetGrabPosition());
        }
    }
}

// 0x801833C8
GameObject* IThink_JJ_Jellyfish::GetJellyfishObject() {
    return IComponent::m_owner;
}

// The manager's object if the script names none
static inline const char* DefaultManagerName() {
    return "OBJ_manager";
}

// 0x801833D0
GameObject* IThink_JJ_Jellyfish::GetManagerObject() {
    if (m_manager.m_value == 0) {
        const char* defaultName = DefaultManagerName();
        const char* name = IComponent::m_owner->m_script->GetString("m_managerObjectName", defaultName);
        if (name != 0) {
            //! @bug: looks the default name up, not the one m_managerObjectName gives. Nothing goes
            //! wrong in the game, as the jellyfish's script names OBJ_manager too
#if FIX_BUGS
            GameObject* object = IComponent::m_owner->m_world->FindObject(name);
#else
            GameObject* object = IComponent::m_owner->m_world->FindObject(DefaultManagerName());
#endif
            if (object != 0) {
                m_manager = object->m_handle;
                return object;
            }
        }
        return 0;
    }
    return JJ_LookUp(m_manager);
}

// 0x801834A0
bool IThink_JJ_Jellyfish::IsAimedAtExtractor() {
    if (m_aiState != AIS_LAUNCHED) {
        return false;
    }
    return GetObject(m_launchTarget) != 0;
}

// 0x801834F8
bool IThink_JJ_Jellyfish::Activate() {
    bool activated = IThink_Jellyfish::Activate();
    IMoveFly* mover = GetMover();
    if (mover != 0) {
        m_baseTurnSpeed = mover->GetTurnSpeed();
        m_baseTopSpeed = mover->GetTopSpeed();
    }
    m_baseThrustAccel = m_thrustAccel;
    m_baseThrustDecel = m_thrustDecel;
    return activated;
}

// 0x8018358C
void IThink_JJ_Jellyfish::Deactivate() {
}

// 0x80183590
void IThink_JJ_Jellyfish::AskNearResponse(GameObject* a_object, const char* a_function) {
    if (m_whirlpool.HasOccupant() || m_aiState == AIS_TECHNO_BEATBOX_GATHER) {
        return;
    }
    switch (m_aiState) {
    case AIS_WANDERING:
    case AIS_DANCING: {
        if (BeginScriptCall(IComponent::m_owner, a_function)) {
            int result;
            gmCallScript::SetReturnInt(result);
            gmCallScript::End();
            if (result == 1) {
                SetState(AIS_ZAPPING, false);
                m_zapTarget = a_object->m_handle;
            } else if (result == 2) {
                StartScurrying(a_object);
            }
        }
        break;
    }
    }
}

// 0x80183844
void IThink_JJ_Jellyfish::CallOnPlayerNear(float a_distanceSq, GameObject* a_player) {
    if (a_distanceSq >= m_playerResponseRange) {
        return;
    }
    AskNearResponse(a_player, "OnPlayerNear");
}

// 0x80183880
void IThink_JJ_Jellyfish::CallOnNetNear(float a_distanceSq, GameObject* a_player) {
    if (a_distanceSq >= m_netResponseRange) {
        return;
    }
    AskNearResponse(a_player, "OnNetNear");
}

// 0x801838BC
void IThink_JJ_Jellyfish::StartScurrying(GameObject* a_object) {
    switch (m_aiState) {
    case AIS_DANCING:
        SetState(AIS_WANDERING, false);
    case AIS_WANDERING:
        break;
    default:
        return;
    }
    if (!m_isScurrying) {
        m_isScurrying = true;
        m_scurryFrom = a_object->m_handle;
        SpeedUp(m_scurrySpeedModifier);
    }
}

// 0x80183948
void IThink_JJ_Jellyfish::SpeedUp(float a_multiplier) {
    m_animSpeed = a_multiplier;
    SetThrustAnimSpeed(m_animSpeed);
    m_thrustAccel = a_multiplier * m_thrustAccel;
    IMoveFly* mover = GetMover();
    if (mover != 0) {
        mover->SetAcceleration(a_multiplier * m_thrustAccel);
        mover->SetTopSpeed(a_multiplier * mover->GetTopSpeed());
    }
}

// 0x801839FC
bool IThink_JJ_Jellyfish::TrackWhirlpool(GameObject* a_whirlpool, bool a_isInside, float a_dt) {
    bool idle = false;
    switch (m_aiState) {
    case AIS_WANDERING:
    case AIS_DANCING:
    case AIS_LAUNCH_MISSED:
        idle = true;
        break;
    case AIS_LAUNCHED:
        if (!IsAimedAtExtractor()) {
            idle = true;
        }
        break;
    }
    if (a_isInside && !idle) {
        return false;
    }
    bool tracked = m_whirlpool.Track(a_whirlpool, a_dt, a_isInside);
    if (m_whirlpool.HasArrived()) {
        if (m_aiState == AIS_DANCING) {
            SetState(AIS_WANDERING, false);
        }
        StopScurrying();
    } else if (m_whirlpool.HasLeft()) {
        IMoveFly* mover = GetMover();
        mover->SetScriptFlags(MOVE_OPT_UNSCALED);
        if (m_aiState == AIS_LAUNCHED) {
            m_mustReaim = true;
        } else {
            mover->SetFlags(0);
        }
    }
    return tracked;
}

// 0x80183BFC
bool IThink_JJ_Jellyfish::IsZapping(GameObject* a_player) {
    if (a_player != 0 && m_aiState == AIS_ZAPPING) {
        return a_player->m_handle == m_zapTarget;
    }
    return false;
}

// 0x80183C30
Vector3 IThink_JJ_Jellyfish::PredictPosition(float a_dt) {
    return JJ_PredictPosition(IComponent::m_owner, GetMover(), a_dt);
}

// The object a script function was called on. ScriptThis.h's GetThisObject changes the code here.
static inline GameObject* GetThisObject(gmThread* a_thread) {
    return static_cast<GameObject*>(a_thread->ThisUser_NoChecks());
}

// a_object's think part (NULL if it isn't a jellyfish)
static inline IThink_JJ_Jellyfish* AsJellyfish(GameObject* a_object) {
    if (a_object == 0) {
        return 0;
    }
    if (a_object->GetType() != GOT_JJ_JELLYFISH) {
        return 0;
    }
    return static_cast<IThink_JJ_Jellyfish*>(a_object->m_think);
}

// 0x80183C64
// JJ_JellyfishSetScriptedState(on): whether a script holds it still; no script calls it
int gmfJJ_JellyfishSetScriptedState(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(on, 0);
    IThink_JJ_Jellyfish* part = AsJellyfish(GetThisObject(a_thread));
    if (part == 0) {
        return GM_EXCEPTION;
    }
    part->m_scriptedState = on > 0;
    return GM_OK;
}

// 0x80183D3C
// JJ_EnterWanderingState(): lets it wander again, unless it's in a net
int gmfJJ_EnterWanderingState(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    IThink_JJ_Jellyfish* part = AsJellyfish(GetThisObject(a_thread));
    if (part == 0) {
        return GM_EXCEPTION;
    }
    if (part->m_aiState == AIS_CAPTURED) {
        return GM_OK;
    }
    part->SetState(AIS_WANDERING, false);
    return GM_OK;
}

gmFunctionEntry s_JJ_JellyfishLib[] = {
    {"JJ_EnterWanderingState", gmfJJ_EnterWanderingState},
    {"JJ_JellyfishSetScriptedState", gmfJJ_JellyfishSetScriptedState},
};

// 0x80183DFC
void BindJJJellyfishLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_JJ_JellyfishLib, ARRAY_SIZE(s_JJ_JellyfishLib));
}

