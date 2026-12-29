// Jellyfish Jamboree: The think part of an extractor. It travels along its path, picks the
// nearest jellyfish launched at it, turns its arm, grabs the jellyfish as the animation meets it,
// turns it to the jar, squeezes it and lets it go, telling the object's script at each step.
// The file name is made up (the original's isn't known). The names are made up, except the names of
// the values read from the script (real (script)).
#include "engine/macros.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/IThink_JJ_Extractor.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/JJExtractor.h"
#include "game/system/CallScriptFunction.h"
#include "game/util/RenderMatrix.h"
#include "game/minigames/jellyfishfields/jellyfishjamboree/JJJellyfish.h"
#include "game/util/Geometry2D.h"
#include "game/minigames/downtown/ropeburn/RBWinch.h"
#include "game/util/MotionUtil.h"
#include "game/system/SBLevel.h"
#include "game/minigames/bonus/tetheredandweathered/TWGroundPlayer.h"
#include "game/UnlockIds.h"
#include "engine/math/Vector3Normalize.h"
#include "engine/physics/CollisionWorld.h"
#include "engine/objects/parts/Module.h"
#include "engine/objects/parts/IMoveFrame.h"
#include "engine/world/World.h"
#include "engine/math/Quaternion.h"
#include "engine/math/Origin.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>
#include <new>
#include "engine/physics/SphereTests.h"
#include "game/system/GameObjectType.h"
#include "engine/math/VectorSet.h"

void JJ_SetUpExtractorAnims(void* a_data);
void JJ_OnExtractorAnimEvent(void* a_data, AnimControllerEntry* a_entry, const char* a_event);
int gmfJJ_SetMoveParams(gmThread* a_thread);
void BindJJExtractorLib(gmMachine* a_machine);

inline Vector3::Vector3() {}

// The way the extractors travel along their path
Vector3 g_jjExtractorTravelDirection(1.0f, 0.0f, 0.0f);

// 0x8017C9DC
IThink_JJ_Extractor::IThink_JJ_Extractor() : IThink(0, UPDATE_IN_SHOWN_ZONE, 0) {
    m_hasHandOffset = false;
    m_jamCapacity = 0.0f;
    m_idleReturnTurnSpeed = 0.0f;
    m_grabJellyfishTurnSpeed = 0.0f;
    m_minTurnAngle = 0.0f;
    m_maxTurnAngle = 0.0f;
    m_playerRange = 0.0f;
    m_jellyfishRange = 0.0f;
    m_squeezeTime = 0.0f;
    m_dockingReturnTurnSpeed = 0.0f;
    m_preEmptiveGrabAnimProgress = 0.0f;
    m_scriptedState = false;
    m_mustFinishGrab = false;
    m_hasSqueezed = false;
    m_state = JJ_EXTRACTOR_IDLE;
    unk1C4 = 0.0f;
    m_squeezedTime = 0.0f;
    m_isReleaseAnimStarted = false;
    m_isGrabEndStarted = false;
    m_isGrabbing = false;
    m_armLength = 0.0f;
    m_animController.SetBlendTimes(0.1f, 0.1f);
    m_animController.m_owner = reinterpret_cast<AnimControllerOwner*>(this);
    m_animController.m_setupCallback = JJ_SetUpExtractorAnims;
    m_animController.m_eventCallback = JJ_OnExtractorAnimEvent;
    for (int i = 0; i < ARRAY_SIZE(m_anims); i++) {
        m_animController.AddEntry(&m_anims[i]);
    }
    m_animController.Reset();
    m_targetDirection = Vector3(0.0f, 0.0f, 0.0f);
    m_turnSpeed = 0.0f;
    m_isAtJar = false;
    m_pathFactor = 0.0f;
    m_pathSpeed = 0.0f;
    m_pathLoop = 0.0f;
}

// 0x8017CB54
IThink_JJ_Extractor::~IThink_JJ_Extractor() {
}

// 0x8017CBFC
IThink* CreateIThink_JJ_Extractor(GameObject* a_object, ObjectData* a_data) {
    IThink_JJ_Extractor* part = (IThink_JJ_Extractor*)MemAlloc(sizeof(IThink_JJ_Extractor), 0);
    new (part) IThink_JJ_Extractor;
    part->SetOwner(a_object);
    BindJJExtractorLib(g_scriptMachine);
    return part;
}

// 0x8017CC68
void IThink_JJ_Extractor::Release() {
    this->~IThink_JJ_Extractor();
    MemFree(this);
}

// 0x8017CCAC
Vector3 IThink_JJ_Extractor::GetPositionIn(float a_time, bool a_addReach) {
    Vector3 position = PositionOf(IComponent::m_owner);
    float distance = a_time * static_cast<IMoveFrame*>(IComponent::m_owner->m_move)
                          ->GetSpeed();
    if (a_addReach) {
        distance = 0.75f * GetRange() + distance;
    }
    Vector3 travel(1.0f, 0.0f, 0.0f);
    return position + travel * distance;
}

// 0x8017CD9C
bool IThink_JJ_Extractor::TakeJellyfish(GameObject* a_jellyfish) {
    m_heldJellyfish.Add(a_jellyfish->m_handle);
    m_mustFinishGrab = true;
    SetState(JJ_EXTRACTOR_SQUEEZING, false);
    JJ_CallScriptWithJellyfish(IComponent::m_owner, "OnJellyfishCaught", a_jellyfish);
    return true;
}

// 0x8017CE40
void IThink_JJ_Extractor::SetState(int a_state, bool a_force) {
    if (m_state != a_state || a_force) {
        switch (a_state) {
        case JJ_EXTRACTOR_SQUEEZING:
            m_isAtJar = false;
            m_hasSqueezed = false;
            break;
        case JJ_EXTRACTOR_IDLE:
            m_isGrabbing = false;
            m_isGrabEndStarted = false;
            break;
        case JJ_EXTRACTOR_RELEASING:
            CallScriptFunction(IComponent::m_owner, "OnExtractionEnd");
            break;
        }
        switch (m_state) {
        case JJ_EXTRACTOR_IDLE:
            m_targetDirection = Vector3(0.0f, 0.0f, 0.0f);
            break;
        case JJ_EXTRACTOR_SQUEEZING:
            break;
        case JJ_EXTRACTOR_RELEASING:
            ReleaseJellyfish();
            break;
        }
        unk1C4 = 0.0f;
        m_squeezedTime = 0.0f;
        m_isReleaseAnimStarted = false;
        m_state = a_state;
    }
}

// 0x8017CF3C
void IThink_JJ_Extractor::Update(float a_deltaTime) {
    if (!m_scriptedState) {
        JJExtractor* extractor = GetExtractor();
        extractor->m_isArmSwivelled = false;
        if (!m_hasHandOffset && m_animController.m_isLoaded) {
            MeasureHand();
        }
        switch (m_state) {
        case JJ_EXTRACTOR_RELEASING:
            break;
        case JJ_EXTRACTOR_IDLE:
            StepIdle(a_deltaTime);
            break;
        case JJ_EXTRACTOR_SQUEEZING:
            StepSqueezing(a_deltaTime);
            break;
        }
        MoveAlongPath(a_deltaTime);
        PickJellyfish();
        UpdateAnimations(a_deltaTime);
        TurnArm(a_deltaTime);
    }
}

// 0x8017D010
void IThink_JJ_Extractor::StepSqueezing(float a_deltaTime) {
}

static inline float ToRadians(const float& degrees) { return 0.017453292f * degrees; }

// 0x8017D014
void IThink_JJ_Extractor::TurnArm(float a_deltaTime) {
    if (!IsZero(m_targetDirection)) {
        float angle = ToRadians(GetExtractor()->m_armAngle);
        Vector3 origin(0.0f, 0.0f, 0.0f);
        if (MoveTowards(&angle, HeadingTowards(origin, m_targetDirection),
                        a_deltaTime * (0.017453292f * m_turnSpeed))) {
            m_targetDirection = Vector3(0.0f, 0.0f, 0.0f);
        }
        GetExtractor()->m_armAngle = 57.295776f * angle;
    }
}

// 0x8017D100
void IThink_JJ_Extractor::ReleaseJellyfish() {
    for (unsigned int i = 0; i < m_heldJellyfish.m_size; i++) {
        GameObject* jellyfish = JJ_LookUp(m_heldJellyfish.m_data[i]);
        Vector3 position = PositionOf(IComponent::m_owner);
        Vector3 handPosition = GetGrabPosition();
        Vector3 direction = Normalized(handPosition - position);
        Vector3 releasePoint = position - direction * 100.0f;
        releasePoint.y = handPosition.y;
        JJ_GetJellyfishThink(jellyfish)->ReleaseFromExtractor(releasePoint);
        int size = static_cast<JJJellyfish*>(jellyfish)->m_size;
        JJ_CallScriptWithSize(IComponent::m_owner, "OnExtractionComplete", size);
    }
    m_heldJellyfish.Resize(0);
}

// 0x8017D3B0
void IThink_JJ_Extractor::StepIdle(float a_deltaTime) {
    if (m_heldJellyfish.m_size != 0) {
        AnimInstance* grab = m_anims[JJ_EXTRACTOR_ANIM_GRAB].m_blend;
        if (grab == 0 || GetPhaseOf(grab) < 0.2f) {
            m_mustFinishGrab = false;
        }
        SetState(JJ_EXTRACTOR_SQUEEZING, false);
    }
}

// 0x8017D420
void IThink_JJ_Extractor::MoveAlongPath(float a_deltaTime) {
    IMoveFrame* mover =
        static_cast<IMoveFrame*>(IComponent::m_owner->m_move);
    m_pathFactor = fmod(m_pathSpeed * a_deltaTime + m_pathFactor, m_pathLoop);
    mover->SetFactor(m_pathFactor);
}

// 0x8017D48C
void IThink_JJ_Extractor::PickJellyfish() {
    Vector3 position = PositionOf(IComponent::m_owner);
    SBLevel* world = static_cast<SBLevel*>(IComponent::m_owner->m_world);
    unsigned int i;
    GameObject* target = 0;
    float best = 3.4028235e38f;
    for (i = 0; i < world->m_jellyfish.m_size; i++) {
        GameObject* jellyfish = JJ_LookUp(JJ_GetHandle(world->m_jellyfish, i));
        if (jellyfish != 0) {
            bool isCandidate = false;
            if (JJ_GetJellyfishThink(jellyfish)->m_aiState == AIS_LAUNCHED) {
                if (!JJ_GetJellyfishThink(jellyfish)->IsAimedAtExtractor() ||
                    JJ_GetJellyfishThink(jellyfish)->IsLaunchedAt(IComponent::m_owner)) {
                    if (IsInRange(jellyfish, GetRangeSq())) {
                        isCandidate = true;
                        GrabJellyfish(jellyfish);
                    } else if (WouldMeet(jellyfish)) {
                        isCandidate = true;
                    }
                }
            } else if (JJ_GetJellyfishThink(jellyfish)->IsPositioningAt(IComponent::m_owner)) {
                isCandidate = true;
            }
            if (isCandidate) {
                const Vector3& toJellyfish = position - PositionOf(jellyfish);
                float distSq = toJellyfish.LengthSquared();
                if (distSq < best) {
                    best = distSq;
                    // Kept, but never read
                    const Vector3& nearest = Vector3(toJellyfish);
                    target = jellyfish;
                }
            }
        }
    }
    if (target != 0 && !JJ_GetJellyfishThink(target)->IsPositioningAt(IComponent::m_owner)) {
        ReturnToIdle();
        TrackJellyfish(target);
    } else if (target == 0 && m_state == JJ_EXTRACTOR_IDLE) {
        m_targetDirection = GetExtractor()->m_homeDirection;
        m_turnSpeed = m_idleReturnTurnSpeed;
    }
}

// 0x8017D70C
bool IThink_JJ_Extractor::WouldMeet(GameObject* a_jellyfish) const {
    float leadTime = GetAnimDuration(m_anims[JJ_EXTRACTOR_ANIM_GRAB]) * GetPreEmptiveGrabProgress();
    float travelSpeed =
        static_cast<IMoveFrame*>(IComponent::m_owner->m_move)->GetSpeed();
    const Vector3& velocity = g_jjExtractorTravelDirection * travelSpeed;
    float aheadTime = 0.2f + leadTime;
    Vector3 travel;
    SetScaled(travel, velocity, aheadTime);
    Vector3 jellyfishPos = PositionOf(a_jellyfish);
    Vector3 position = PositionOf(IComponent::m_owner);
    if (jellyfishPos.z < position.z) {
        return false;
    }
    Vector3 predicted = JJ_GetJellyfishThink(a_jellyfish)->PredictPosition(leadTime);
    float turnTime = 120.0f / m_grabJellyfishTurnSpeed;
    Vector3 meetPoint = predicted;
    Vector3 jellyfishMove = meetPoint - jellyfishPos;
    float distance = sqrtf(jellyfishMove.x * jellyfishMove.x + jellyfishMove.z * jellyfishMove.z);
    position.y = jellyfishPos.y;
    const Vector3& aheadPosition = position + travel;
    float turnDistance = turnTime * (distance / leadTime);
    float jellyfishReach = 0.1f + (0.1f + (turnDistance + JJ_GetJellyfishThink(a_jellyfish)->GetRadius()));
    float armReach = 0.1f + GetRange();
    return MovingSpheresTouch(reinterpret_cast<const Vector3Inline*>(&position),
                              reinterpret_cast<const Vector3Inline*>(&aheadPosition),
                              reinterpret_cast<const Vector3Inline*>(&jellyfishPos),
                              reinterpret_cast<const Vector3Inline*>(&meetPoint), armReach, jellyfishReach) != 0;
}

// 0x8017DA14
void IThink_JJ_Extractor::ReturnToIdle() {
    if (m_state != JJ_EXTRACTOR_IDLE) {
        if (m_hasSqueezed) {
            SetState(JJ_EXTRACTOR_RELEASING, false);
        }
        SetState(JJ_EXTRACTOR_IDLE, false);
    }
}

// 0x8017DA70
void IThink_JJ_Extractor::TrackJellyfish(GameObject* a_jellyfish) {
    bool isComing = true;
    Vector3 jellyfishPos = PositionOf(a_jellyfish);
    Vector3 position = PositionOf(IComponent::m_owner);
    Vector3 facing = FacingOf(a_jellyfish);
    Vector3 toJellyfish = jellyfishPos - position;
    toJellyfish.y = 0.0f;
    if (Dot(facing, toJellyfish) >= 0.0f) {
        isComing = false;
    }
    if (JJ_GetJellyfishThink(a_jellyfish)->m_whirlpool.HasOccupant()) {
        isComing = false;
    }
    float leadTime = GetAnimDuration(m_anims[JJ_EXTRACTOR_ANIM_GRAB]) * GetPreEmptiveGrabProgress();
    static_cast<IMoveFrame*>(IComponent::m_owner->m_move)->GetSpeed();
    Vector3 predicted = JJ_GetJellyfishThink(a_jellyfish)->PredictPosition(leadTime);
    if (isComing) {
        bool canReach = true;
        // The test of the home direction has no effect left; the line inside it is a guess
        Vector3 meetPoint = predicted;
        Vector3 homeDirection = GetExtractor()->m_homeDirection;
        if (homeDirection.LengthSquared() > 0.0f) {
            meetPoint = predicted;
        }
        Vector3 reachDirection;
        float hitX;
        float hitZ;
        if (JJ_GetJellyfishThink(a_jellyfish)->IsAimedAtExtractor()) {
            reachDirection = toJellyfish;
        } else {
            float radius = GetRange();
            if (FindInterceptOnCircle(&hitX, &hitZ, position.x, position.z, radius, jellyfishPos.x, jellyfishPos.z,
                                      facing.x, facing.z)) {
                reachDirection.x = hitX - position.x;
                reachDirection.z = hitZ - position.z;
            } else {
                // Turn sideways, to the side the jellyfish is heading for
                Vector3 across(-toJellyfish.z, 0.0f, toJellyfish.x);
                canReach = false;
                if (across.x * facing.x + across.z * facing.z < 0.0f) {
                    across.x = -across.x;
                    across.z = -across.z;
                }
                reachDirection = across;
            }
        }
        FaceAngle(GetHeading2D(reachDirection.x, reachDirection.z));
        if (canReach && m_state == JJ_EXTRACTOR_IDLE) {
            const Vector3 jellyfishMove = meetPoint - jellyfishPos;
            Vector3 moveNormal(-jellyfishMove.z, 0.0f, jellyfishMove.x);
            Vector3 armEnd;
            SetSum(armEnd, position, reachDirection * m_armLength);
            float meetDistanceSq = PointSegmentDistanceSq2D(position.x, position.z, jellyfishPos.x, jellyfishPos.z,
                                                            meetPoint.x, meetPoint.z);
            float armFraction;
            float moveFraction;
            //! @bug: compares a squared distance with the range, so only up to about 1.41 units
            //! pass instead of the 2 of m_jellyfishRange
#if FIX_BUGS
            if (m_anims[JJ_EXTRACTOR_ANIM_GRAB].m_blend != 0 && meetDistanceSq <= GetRangeSq())
#else
            if (m_anims[JJ_EXTRACTOR_ANIM_GRAB].m_blend != 0 && meetDistanceSq <= GetRange())
#endif
            {
                m_isGrabbing = true;
            } else if (IntersectLines2D(armFraction, moveFraction, armEnd.x, armEnd.z, moveNormal.x, moveNormal.z,
                                        jellyfishPos.x, jellyfishPos.z, jellyfishMove.x,
                                        jellyfishMove.z) != 2 &&
                       moveFraction >= -0.1f && moveFraction <= 1.1f) {
                m_isGrabbing = true;
            }
        }
    }
}

// 0x8017DDD4
void IThink_JJ_Extractor::FaceAngle(float a_angle) {
    float low = 0.017453292f * m_minTurnAngle;
    float high = 0.017453292f * m_maxTurnAngle;
    a_angle = Clamp(a_angle, low, high);
    float sine = sinf(a_angle);
    m_targetDirection = Vector3(cosf(a_angle), 0.0f, sine);
    m_turnSpeed = m_grabJellyfishTurnSpeed;
}

// 0x8017DE84
void IThink_JJ_Extractor::GrabJellyfish(GameObject* a_jellyfish) {
    GameObject* extractor = IComponent::m_owner;
    if (a_jellyfish != 0) {
        JJ_GetJellyfishThink(a_jellyfish)->EnterExtractorPositioning(extractor);
        if (m_state == JJ_EXTRACTOR_IDLE && JJ_GetJellyfishThink(a_jellyfish)->m_aiState == AIS_EXTRACTOR_POSITIONING) {
            SetState(JJ_EXTRACTOR_CATCHING, false);
        }
    }
}

// Sets out to the vector rotated
static inline void SetRotated(Vector3& out, const Vector3& vector, const RtQuat& rotation) {
    float xx = rotation.imag.x * rotation.imag.x;
    float xy = rotation.imag.x * rotation.imag.y;
    float xz = rotation.imag.x * rotation.imag.z;
    float xw = rotation.imag.x * rotation.real;
    float yy = rotation.imag.y * rotation.imag.y;
    float yz = rotation.imag.y * rotation.imag.z;
    float yw = rotation.imag.y * rotation.real;
    float zz = rotation.imag.z * rotation.imag.z;
    float zw = rotation.imag.z * rotation.real;
    float rx = 1.0f - 2.0f * (yy + zz);
    float ry = 2.0f * (xy + zw);
    float rz = 2.0f * (xz - yw);
    float ux = 2.0f * (xy - zw);
    float uy = 1.0f - 2.0f * (xx + zz);
    float uz = 2.0f * (yz + xw);
    float ax = 2.0f * (xz + yw);
    float ay = 2.0f * (yz - xw);
    float az = 1.0f - 2.0f * (xx + yy);
    out.x = rx * vector.x + ux * vector.y + ax * vector.z;
    out.y = ry * vector.x + uy * vector.y + ay * vector.z;
    out.z = rz * vector.x + uz * vector.y + az * vector.z;
}

// 0x8017DF08
Vector3 IThink_JJ_Extractor::GetGrabPosition() {
    if (m_hasHandOffset) {
        JJExtractor* extractor = GetExtractor();
        float angle = 0.017453292f * extractor->m_armAngle;
        angle += 1.5707964f;
        while (angle > 3.1415927f) {
            angle -= 6.2831855f;
        }
        while (angle < -3.1415927f) {
            angle += 6.2831855f;
        }
        RtQuat rotation;
        Vector3 up(0.0f, 1.0f, 0.0f);
        QuatFromAxisAngle(&rotation, reinterpret_cast<const RwV3d*>(&up), -angle, 1);
        Vector3 offset;
        SetRotated(offset, m_handOffset, rotation);
        return offset + PositionOf(IComponent::m_owner);
    }
    return g_origin;
}

// 0x8017E12C
bool IThink_JJ_Extractor::IsInRange(GameObject* a_jellyfish, float a_rangeSq) {
    Vector3 position = PositionOf(IComponent::m_owner);
    Vector3 jellyfishPos = PositionOf(a_jellyfish);
    if (jellyfishPos.z < position.z) {
        return false;
    }
    Vector3 toExtractor(position.x - jellyfishPos.x, 0.0f, position.z - jellyfishPos.z);
    return toExtractor.LengthSquared() <= a_rangeSq;
}

// 0x8017E180
float IThink_JJ_Extractor::GetRangeSq() {
    float range = GetRange();
    return range * range;
}

// 0x8017E1A4
float IThink_JJ_Extractor::GetRange() const {
    return m_jellyfishRange;
}

// 0x8017E1AC
bool IThink_JJ_Extractor::Activate() {
    IAnimate* model = IComponent::m_owner->m_animate;
    if (model != 0) {
        model->m_controller = &m_animController;
    }
    return true;
}

// 0x8017E1CC
void IThink_JJ_Extractor::ReadProperties() {
    m_jamCapacity = GetScriptFloat(IComponent::m_owner, "m_jamCapacity", 10.0f);
    m_idleReturnTurnSpeed = GetScriptFloat(IComponent::m_owner, "m_idleReturnTurnSpeed", 60.0f);
    m_grabJellyfishTurnSpeed = GetScriptFloat(IComponent::m_owner, "m_grabJellyfishTurnSpeed", 540.0f);
    m_minTurnAngle = GetScriptFloat(IComponent::m_owner, "m_minTurnAngle", 0.0f);
    m_maxTurnAngle = GetScriptFloat(IComponent::m_owner, "m_maxTurnAngle", 180.0f);
    m_playerRange = GetScriptFloat(IComponent::m_owner, "m_playerRange", 1.5f);
    m_jellyfishRange = GetScriptFloat(IComponent::m_owner, "m_jellyfishRange", 1.25f);
    m_squeezeTime = GetScriptFloat(IComponent::m_owner, "m_squeezeTime", 1.5f);
    m_dockingReturnTurnSpeed = GetScriptFloat(IComponent::m_owner, "m_dockingReturnTurnSpeed", 60.0f);
    m_preEmptiveGrabAnimProgress = GetScriptFloat(IComponent::m_owner, "m_preEmptiveGrabAnimProgress", 0.2f);
}

// 0x8017E334
void IThink_JJ_Extractor::MeasureHand() {
    float phase = GetGrabPhase();
    PlayAnimFromPhase(&m_animController, &m_anims[JJ_EXTRACTOR_ANIM_GRAB], IComponent::m_owner->m_animate, phase);
    PlayAnimFromPhase(&m_animController, &m_anims[JJ_EXTRACTOR_ANIM_GRAB], IComponent::m_owner->m_animate, phase);
    Vector3 position = PositionOf(IComponent::m_owner);
    Vector3 handPosition = GetHandPosition();
    float x, y, z;
    z = handPosition.z - position.z;
    y = handPosition.y - position.y;
    x = handPosition.x - position.x;
    Vector3 offset(x, y, z);
    m_handOffset = offset;
    m_hasHandOffset = true;
    m_armLength = sqrtf(offset.x * offset.x + offset.z * offset.z);
    PlayAnimFromPhase(&m_animController, &m_anims[JJ_EXTRACTOR_ANIM_GRAB], IComponent::m_owner->m_animate, 0.0f);
    SetState(JJ_EXTRACTOR_IDLE, true);
}

// 0x8017E514
void IThink_JJ_Extractor::Deactivate() {
}

// 0x8017E518
void IThink_JJ_Extractor::UpdateAnimations(float a_deltaTime) {
    if (IComponent::m_owner != 0) {
        m_animController.BeginUpdate(IComponent::m_owner->m_animate);
        switch (m_state) {
        case JJ_EXTRACTOR_SQUEEZING:
            if (m_isAtJar && IsZero(m_targetDirection)) {
                float phase = 0.0f;
                m_anims[JJ_EXTRACTOR_ANIM_GRAB].SetSpeed(1.0f);
                if (StepAnimToEnd(&m_anims[JJ_EXTRACTOR_ANIM_GRAB], &m_isGrabEndStarted, &phase)) {
                    m_hasSqueezed = true;
                    float time = m_squeezeTime;
                    if (m_squeezedTime <= 0.0f) {
                        CallScriptFunction(IComponent::m_owner, "OnExtractionBegin");
                    }
                    m_squeezedTime += a_deltaTime;
                    float done = m_squeezedTime / time;
                    m_anims[JJ_EXTRACTOR_ANIM_SQUEEZE].m_weight = 1.0f;
                    if (done >= 1.0f) {
                        SetState(JJ_EXTRACTOR_RELEASING, false);
                    }
                }
            } else {
                bool isAtPose = false;
                if (!m_mustFinishGrab) {
                    isAtPose = true;
                    m_anims[JJ_EXTRACTOR_ANIM_IDLE].m_weight = 1.0f;
                } else if (StepGrabAnim(a_deltaTime)) {
                    isAtPose = true;
                }
                if (isAtPose) {
                    if (IsZero(m_targetDirection)) {
                        m_targetDirection = Vector3(GetExtractor()->m_jarOffset);
                        m_turnSpeed = m_dockingReturnTurnSpeed;
                    }
                    m_isAtJar = true;
                }
            }
            break;
        case JJ_EXTRACTOR_RELEASING:
            if (StepAnimToEnd(&m_anims[JJ_EXTRACTOR_ANIM_RELEASE], &m_isReleaseAnimStarted, 0)) {
                m_anims[JJ_EXTRACTOR_ANIM_IDLE].m_weight = 1.0f;
                SetState(JJ_EXTRACTOR_IDLE, false);
            }
            break;
        case JJ_EXTRACTOR_IDLE:
            if (m_isGrabbing) {
                StepGrabAnim(a_deltaTime);
            } else {
                m_anims[JJ_EXTRACTOR_ANIM_IDLE].m_weight = 1.0f;
            }
            break;
        case JJ_EXTRACTOR_CATCHING:
            StepGrabAnim(a_deltaTime);
            break;
        default:
            m_anims[JJ_EXTRACTOR_ANIM_IDLE].m_weight = 1.0f;
            break;
        }
        if (m_heldJellyfish.m_size != 0) {
            CarryJellyfish();
        }
        m_isGrabbing = false;
        m_animController.EndUpdate();
    }
}

// 0x8017E7DC
bool IThink_JJ_Extractor::StepGrabAnim(float a_deltaTime) {
    if (m_anims[JJ_EXTRACTOR_ANIM_GRAB].m_blend == 0) {
        if (m_anims[JJ_EXTRACTOR_ANIM_GRAB].m_blend != 0) {
            m_anims[JJ_EXTRACTOR_ANIM_GRAB].m_blend->SetPhase(0.0f);
        }
    }
    m_anims[JJ_EXTRACTOR_ANIM_GRAB].m_weight = 1.0f;
    m_anims[JJ_EXTRACTOR_ANIM_GRAB].SetSpeed(0.0f);
    float grabPhase = GetGrabPhase();
    if (StepAnim(&m_anims[JJ_EXTRACTOR_ANIM_GRAB], a_deltaTime, grabPhase) >= grabPhase) {
        return true;
    }
    return false;
}

// 0x8017E898
float IThink_JJ_Extractor::GetGrabPhase() {
    return 0.5f;
}

// 0x8017E8A0
float IThink_JJ_Extractor::GetPreEmptiveGrabProgress() const {
    return m_preEmptiveGrabAnimProgress;
}

// 0x8017E8A8
void IThink_JJ_Extractor::CarryJellyfish() {
    for (unsigned int i = 0; i < m_heldJellyfish.m_size; i++) {
        GameObject* jellyfish = JJ_LookUp(m_heldJellyfish.m_data[i]);
        Vector3 handPosition = GetHandPosition();
        RenderMatrix matrix = GetRenderMatrix(jellyfish);
        matrix.m_matrix.pos.x = handPosition.x;
        matrix.m_matrix.pos.y = handPosition.y;
        matrix.m_matrix.pos.z = handPosition.z;
        jellyfish->m_world->MoveObject(jellyfish, jellyfish->m_zones[0], &matrix.m_matrix);
    }
}

// 0x8017EA0C
Vector3 IThink_JJ_Extractor::GetHandPosition() {
    if (IComponent::m_owner->GetOrCreateHierarchy() != 0) {
        RpHAnimHierarchy* hierarchy = IComponent::m_owner->m_animate->AnimBlender::m_hierarchy;
        int bone = GetExtractor()->m_rightHandBone;
        if (bone >= 0) {
            const Transform& transform = fn_8032C22C(hierarchy)[bone];
            Vector3 position;
            SetTransformed(position, IComponent::m_owner->GetMatrix(), transform.m_pos);
            return position;
        }
    }
    return g_origin;
}

// 0x8017EB30
JJExtractor* IThink_JJ_Extractor::GetExtractor() {
    return static_cast<JJExtractor*>(IComponent::m_owner);
}

// 0x8017EB38
// Sets the animations up
void JJ_SetUpExtractorAnims(void* a_data) {
    IThink_JJ_Extractor* extractor = static_cast<IThink_JJ_Extractor*>(a_data);
    extractor->m_anims[JJ_EXTRACTOR_ANIM_IDLE].m_flags = ANIM_CYCLE;
    extractor->m_anims[JJ_EXTRACTOR_ANIM_IDLE].m_name = "Idle";
    extractor->m_anims[JJ_EXTRACTOR_ANIM_GRAB].m_flags = ANIM_BLEND_OUT_AFTER;
    extractor->m_anims[JJ_EXTRACTOR_ANIM_GRAB].m_blendInTime = 0.05f;
    extractor->m_anims[JJ_EXTRACTOR_ANIM_GRAB].m_blendOutTime = 0.1f;
    extractor->m_anims[JJ_EXTRACTOR_ANIM_GRAB].m_name = "Grab";
    extractor->m_anims[JJ_EXTRACTOR_ANIM_RELEASE].m_flags = ANIM_BLEND_OUT_AFTER;
    extractor->m_anims[JJ_EXTRACTOR_ANIM_RELEASE].m_blendInTime = 0.0f;
    extractor->m_anims[JJ_EXTRACTOR_ANIM_RELEASE].m_blendOutTime = 0.05f;
    extractor->m_anims[JJ_EXTRACTOR_ANIM_RELEASE].m_name = "Release";
    extractor->m_anims[JJ_EXTRACTOR_ANIM_SQUEEZE].m_flags = ANIM_CYCLE;
    extractor->m_anims[JJ_EXTRACTOR_ANIM_SQUEEZE].m_name = "Squeeze";
}

// 0x8017EBF0
void JJ_OnExtractorAnimEvent(void* a_data, AnimControllerEntry* a_entry, const char* a_event) {
}

// The think part of the thread's object (NULL if it isn't an extractor)
static inline IThink_JJ_Extractor* GetThisExtractor(gmThread* a_thread) {
    GameObject* object = static_cast<GameObject*>(a_thread->ThisUser_NoChecks());
    if (object == 0) {
        return 0;
    }
    if (object->GetType() != GOT_JJ_EXTRACTOR) {
        return 0;
    }
    return static_cast<IThink_JJ_Extractor*>(object->m_think);
}

// 0x8017EBF4
// Script: JJ_SetMoveParams(factor, speed, loopLength): how the extractor moves along its path
int gmfJJ_SetMoveParams(gmThread* a_thread) {
    IThink_JJ_Extractor* extractor = GetThisExtractor(a_thread);
    if (extractor == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(3);
    GM_CHECK_FLOAT_PARAM(factor, 0);
    GM_CHECK_FLOAT_PARAM(speed, 1);
    GM_CHECK_FLOAT_PARAM(loopLength, 2);
    extractor->m_pathFactor = factor;
    extractor->m_pathSpeed = speed;
    extractor->m_pathLoop = loopLength;
    return GM_OK;
}

// The scripts' functions
gmFunctionEntry s_JJ_ExtractorLib[] = {
    {"JJ_SetMoveParams", gmfJJ_SetMoveParams},
};

// 0x8017EDB4
void BindJJExtractorLib(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_JJ_ExtractorLib, ARRAY_SIZE(s_JJ_ExtractorLib));
}
