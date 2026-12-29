// Goo-ladiators: the goo stream's think part: extending, holding and retracting, and what it
// touches.
// The file name is made up (the original's isn't known). The names are made up.
#include "game/minigames/boatingschool/gooladiators/IThink_GL_Stream.h"
#include "game/minigames/boatingschool/gooladiators/IThink_GL_Manager.h"
#include "game/minigames/boatingschool/gooladiators/GLPlayer.h"
#include "game/minigames/boatingschool/gooladiators/IThink_GL_Player.h"
#include "game/util/MotionUtil.h"
#include "engine/physics/Transform.h"
#include "engine/physics/CollisionObject.h"
#include "engine/physics/ZoneCollisionWorld.h"
#include "engine/input/Gamepad.h"
#include "engine/objects/parts/Module.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/objects/parts/IRenderPart.h"
#include "engine/memory/EngineHeap.h"
#include "engine/files/CodeModule.h"
#include "engine/world/World.h"
#include "game/system/GameObjectType.h"
#include "engine/world/ObjectWorld.h"
#include <math.h>
#include <new>

static void NameStreamAnimationsCallback(void* a_data);
static void StreamAnimationEventCallback(void* a_data, AnimControllerEntry* a_entry, const char* a_event);

inline Vector3::Vector3() {}

static inline Transform WorldMatrixOf(GameObject* a_object) {
    return *reinterpret_cast<Transform*>(RwFrameGetLTM(a_object->m_frame));
}

// Limits for GetPush()
#pragma explicit_zero_data on
float g_glMinPushFraction = 0.0f;
float g_glMaxPushFraction = 1.0f;
float g_glMaxStreamPhase = 1.0f;
float g_glMaxCurveTime = 0.99f;
#pragma explicit_zero_data off

// 0x8016B468
// Drops the third blend animation of IThink_AnimControl: it has two
IThink_GL_Stream::IThink_GL_Stream() {
    m_animController.RemoveEntry(&m_anims[GL_STREAM_ANIM_COUNT]);
    m_animController.m_setupCallback = NameStreamAnimationsCallback;
    m_animController.m_eventCallback = StreamAnimationEventCallback;
    m_animController.Reset();
    m_extendSpeed = 1.0f;
    m_isInstant = false;
    unk1E4 = 0.0f;
    unk1E8 = 0.0f;
    unk1EC = 1.0f;
    unk1F0 = 1.0f;
    unk1F4 = 0.0f;
    unk1F8 = 1.0f;
    unk1FC = 0.25f;
    unk200 = 0.25f;
    unk204 = 0.25f;
    m_rider.m_value = 0;
    m_lastHit.m_value = 0;
    m_tipBoneName = 0;
    m_tipBoneId = -1;
    m_tipMargin = 0.5f;
    m_radius = 0.25f;
    m_tipPosition.x = 0.0f;
    m_tipPosition.y = 0.0f;
    m_tipPosition.z = 0.0f;
    m_basePosition.x = 0.0f;
    m_basePosition.y = 0.0f;
    m_basePosition.z = 0.0f;
    m_length = 0.0f;
    m_charge = 0.0f;
    m_strength = 0.0f;
    m_tipStep = 0.0f;
    m_baseSpeed = 0.0f;
    m_pushStrength = 6.0f;
    m_minHitFactor = 0.4f;
    m_bounce = 0.5f;
    m_touchPush = 8.0f;
    m_fullReach = 0.0f;
    m_holdTime = 0.0f;
    m_state = GL_STREAM_IDLE;
    m_curves[GL_STREAM_CURVE_PUSH] = 0;
    m_curves[GL_STREAM_CURVE_HIT] = 0;
}

// 0x8016B59C
IThink_GL_Stream::~IThink_GL_Stream() {
}

// 0x8016B604
IThink_GL_Stream* CreateIThink_GL_Stream(GameObject* a_object, GLStreamData* a_data) {
    IThink_GL_Stream* stream = (IThink_GL_Stream*)MemAlloc(sizeof(IThink_GL_Stream), 0);
    new (stream) IThink_GL_Stream;
    stream->SetOwner(a_object);
    stream->m_extendSpeed = a_data->m_extendSpeed;
    stream->unk1E4 = a_data->unkA0;
    stream->unk1E8 = a_data->unkA4;
    stream->unk1EC = a_data->unkA8;
    stream->unk1F0 = a_data->unkAC;
    stream->unk1F4 = a_data->unkB0;
    stream->unk1F8 = a_data->unkB4;
    stream->unk1FC = a_data->unkB8;
    stream->unk200 = a_data->unkBC;
    stream->unk204 = a_data->unkC0;
    stream->m_tipMargin = a_data->m_tipMargin;
    stream->m_tipBoneName = a_data->m_tipBoneName;
    stream->m_pushStrength = a_data->m_pushStrength;
    stream->m_minHitFactor = a_data->m_minHitFactor;
    stream->m_bounce = a_data->m_bounce;
    stream->m_touchPush = a_data->m_touchPush;
    stream->m_radius = a_data->m_radius;
    if (a_object->m_world->m_data != 0) {
        for (int i = 0; i < ARRAY_SIZE(stream->m_curves); i++) {
            if (a_data->m_curveNames[i] != 0) {
                stream->m_curves[i] = static_cast<Curve*>(FindSymbolAddress(a_data->m_curveNames[i]));
            }
        }
    }
    LoadAnimControlData(stream, a_data);
    return stream;
}

// 0x8016B73C
void IThink_GL_Stream::Release() {
    this->~IThink_GL_Stream();
    MemFree(this);
}

// 0x8016B780
bool IThink_GL_Stream::IsOut() {
    return m_state == GL_STREAM_EXTENDING || m_state == GL_STREAM_HOLDING;
}

// 0x8016B7A0
bool IThink_GL_Stream::IsActive() {
    return m_state != GL_STREAM_IDLE;
}

// 0x8016B7B4
void IThink_GL_Stream::Fire(float a_length, float a_charge, float a_strength, int a_colour, bool a_isInstant) {
    GetOwnerObject()->m_render->m_enabled = true;
    m_length = a_length;
    m_charge = a_charge;
    m_strength = a_strength;
    m_state = GL_STREAM_EXTENDING;
    m_animController.BeginUpdate(GetOwnerObject()->m_animate);
    m_anims[GL_STREAM_ANIM_EXTEND].m_weight = 1.0f;
    m_animController.EndUpdate();
    SetAnimPhase(m_anims[GL_STREAM_ANIM_EXTEND], 0.0f);
    GetTipPosition(&m_tipPosition);
    m_tipStep = 0.0f;
    m_lastHit.m_value = 0;
    m_isInstant = a_isInstant;
    m_holdTime = 0.0f;
}

// A moment into the animations
void IThink_GL_Stream::RestartAnims() {
    m_animController.BeginUpdate(GetOwnerObject()->m_animate);
    m_animController.FadeOutAll(0.01f);
}

// 0x8016B87C
// Tries the riders at its base first, then casts from the base to the tip. A rider is hit by the
// tip and only pushed by the rest.
void IThink_GL_Stream::CheckHits(GameObjectHandle* a_hit) {
    if (!IsOut()) {
        return;
    }
    GameObject* rider = Deref<GameObject>(m_rider);
    if (rider == 0 || GL_GetRiderPart(rider)->GetManager() == 0) {
        return;
    }
    Array<CollisionObject*> colliders;
    GL_GetRiderPart(rider)->GetManager()->CollectRiderColliders(&colliders, m_rider);
    Vector3Inline tip;
    if (!GetTipPosition(&tip)) {
        return;
    }
    m_tipStep = sqrtf((tip - m_tipPosition).LengthSquared());
    m_tipPosition = tip;
    Vector3Inline base = GetBasePosition();
    bool isHit = false;
    float fraction = 0.0f;
    GameObject* other = 0;
    ZoneCollisionWorld* world = GetCollisionWorld(GetOwnerObject());
    for (unsigned int i = 0; i < colliders.m_size; i++) {
        CollisionObject* box = colliders.m_data[i];
        if (box != 0 && box->TestSphere(&base.x, 0, m_radius)) {
            isHit = true;
            fraction = 1.0f;
            if (colliders.m_data[i]->m_collide != 0) {
                other = colliders.m_data[i]->m_collide->m_owner;
            }
        }
    }
    CollisionHit collisionHit;
    if (!isHit && world->CastSphereAgainst(m_radius, (const Vector3*)&base,
                                           (const Vector3*)&tip, &collisionHit, &colliders)) {
        isHit = true;
        fraction = collisionHit.m_fraction;
        if (collisionHit.m_object->m_collide != 0) {
            other = collisionHit.m_object->m_collide->m_owner;
        }
    }
    if (isHit && other != 0) {
        bool isSameObject = false;
        if (other->m_handle == m_lastHit) {
            isSameObject = true;
        }
        *a_hit = other->m_handle;
        if (other->GetType() == GOT_GL_PLAYER) {
            GLPlayer* hitRider = static_cast<GLPlayer*>(other);
            Vector3Inline along = tip - base;
            if (IsNearTip(&along, fraction) && !isSameObject) {
                GL_GetRiderPart(hitRider)->HitByGoo(this);
                Retract(fraction);
            } else {
                GL_GetRiderPart(hitRider)->PushByGoo(this);
            }
        }
    }
}

// 0x8016BCB0
bool IThink_GL_Stream::IsNearTip(const Vector3Inline* a_along, float a_fraction) {
    Vector3Inline rest = *a_along * (1.0f - a_fraction);
    float margin = m_tipStep + m_tipMargin;
    return rest.LengthSquared() < margin * margin;
}

// 0x8016BCFC
// Tells the rider's script OnGooLaunchBeginRetraction
void IThink_GL_Stream::Retract(float a_fraction) {
    float phase =
        m_anims[GL_STREAM_ANIM_EXTEND].m_blend != 0 ? m_anims[GL_STREAM_ANIM_EXTEND].m_blend->GetPhase() : 0.0f;
    if (a_fraction < 1.0f) {
        phase = phase * a_fraction;
        SetAnimPhase(m_anims[GL_STREAM_ANIM_EXTEND], phase);
    }
    m_state = GL_STREAM_RETRACTING;
    RestartAnims();
    m_anims[GL_STREAM_ANIM_RETRACT].m_weight = 1.0f;
    m_animController.EndUpdate();
    SetAnimPhase(m_anims[GL_STREAM_ANIM_RETRACT], 1.0f - phase);
    GameObject* rider = Deref<GameObject>(m_rider);
    if (rider != 0) {
        GL_GetRiderPart(rider)->CallScriptFloat("OnGooLaunchBeginRetraction", phase);
    }
}

// 0x8016BE50
void IThink_GL_Stream::GetFloorSegment(GL_FloorVector* a_start, GL_FloorVector* a_along) {
    Vector3Inline start;
    Vector3Inline along;
    GetSegment(&start, &along);
    a_start->x = start.x;
    a_start->z = start.z;
    a_along->x = along.x;
    a_along->z = along.z;
}

// 0x8016BEB0
void IThink_GL_Stream::GetSegment(Vector3Inline* a_start, Vector3Inline* a_along) {
    Transform matrix = *reinterpret_cast<Transform*>(RwFrameGetLTM(GetOwnerObject()->m_frame));
    const RwV3d& position = GetOwnerObject()->m_frame->modelling.pos;
    a_start->x = position.x;
    a_start->y = position.y;
    a_start->z = position.z;
    TransformInPlace(a_start, &matrix);
    Vector3Inline tip;
    if (GetTipPosition(&tip)) {
        *a_along = tip - *a_start;
    }
}

// 0x8016BFE8
bool IThink_GL_Stream::GetTipPosition(Vector3Inline* a_position) {
    GameObject* owner = GetOwnerObject();
    if (owner != 0 && m_tipBoneId >= 0) {
        const Vector3& bonePosition = owner->m_animate->GetBonePosition(m_tipBoneId, false);
        a_position->x = bonePosition.x;
        a_position->y = bonePosition.y;
        a_position->z = bonePosition.z;
        return true;
    }
    const RwV3d& position = owner->m_frame->modelling.pos;
    a_position->x = position.x;
    a_position->y = position.y;
    a_position->z = position.z;
    return false;
}

static inline Vector3 Transformed(Vector3 a_vector, const Transform* a_matrix) {
    TransformInPlace(&a_vector, a_matrix);
    return a_vector;
}

// 0x8016C078
void IThink_GL_Stream::UpdateBaseSpeed(float a_dt) {
    RwMatrixTag* ltm = RwFrameGetLTM(GetOwnerObject()->m_frame);
    RwMatrixTag& local = GetOwnerObject()->m_frame->modelling;
    Vector3 position = Transformed(Vector3(local.pos.x, local.pos.y, local.pos.z),
                                   (const Transform*)ltm);
    if (a_dt > 0.0f) {
        m_baseSpeed = sqrtf(Vector3Inline(m_basePosition.x - position.x, m_basePosition.y - position.y,
                                          m_basePosition.z - position.z)
                           .LengthSquared()) /
                 a_dt;
    } else {
        m_baseSpeed = 0.0f;
    }
    m_basePosition.x = position.x;
    m_basePosition.y = position.y;
    m_basePosition.z = position.z;
}

// 0x8016C268
void IThink_GL_Stream::Update(float a_dt) {
}

// Tells the rider its goo is back
static inline void EndGooLaunch(const GameObjectHandle& a_rider) {
    GameObject* rider = Deref<GameObject>(a_rider);
    if (rider != 0) {
        GL_GetRiderPart(rider)->CallOnGooLaunchComplete();
    }
}

// 0x8016C26C
void IThink_GL_Stream::UpdateStream(float a_dt) {
    if (m_fullReach <= 0.0f) {
        if (IsSetReady(m_animController)) {
            MeasureReach();
        } else {
            m_animController.BeginUpdate(GetOwnerObject()->m_animate);
            m_animController.EndUpdate();
        }
    }
    UpdateBaseSpeed(a_dt);
    GameObjectHandle hit;
    hit.m_value = 0;
    switch (m_state) {
    case GL_STREAM_EXTENDING: {
        GameObject* owner = GetOwnerObject();
        if (owner != 0 && owner->m_animate != 0) {
            m_animController.BeginUpdate(owner->m_animate);
            m_anims[GL_STREAM_ANIM_EXTEND].m_weight = 1.0f;
            m_animController.EndUpdate();
            float step = m_extendSpeed * a_dt;
            if (m_isInstant) {
                step = m_length;
            }
            if (AdvanceAnimation(GL_STREAM_ANIM_EXTEND, step, m_length) >= m_length) {
                m_state = GL_STREAM_HOLDING;
            }
            GetOwnerObject()->m_animate->Update(1.0f);
            CheckHits(&hit);
        }
        break;
    }
    case GL_STREAM_HOLDING:
        m_holdTime += a_dt;
        if (m_holdTime >= 0.08f) {
            Retract(1.0f);
        }
        break;
    case GL_STREAM_RETRACTING: {
        m_state = GL_STREAM_IDLE;
        if (GetOwnerObject()->m_render != 0) {
            RestartAnims();
            m_animController.EndUpdate();
            GetOwnerObject()->m_render->m_enabled = false;
        }
        EndGooLaunch(m_rider);
        break;
    }
    }
    m_lastHit = hit;
    GameObject* rider = Deref<GameObject>(m_rider);
    if (rider != 0) {
        GL_GetRiderPart(rider)->GetManager()->CountStreamStep();
    }
}

// 0x8016C5F8
float IThink_GL_Stream::GetExtendDuration() {
    if (m_anims[GL_STREAM_ANIM_EXTEND].m_anim != 0) {
        return m_anims[GL_STREAM_ANIM_EXTEND].m_anim != 0 ? m_anims[GL_STREAM_ANIM_EXTEND].m_anim->m_duration : 0.0f;
    }
    return 0.0f;
}

// 0x8016C620
float IThink_GL_Stream::AdvanceAnimation(int a_anim, float a_step, float a_limit) {
    return StepAnim(&m_anims[a_anim], a_step, a_limit);
}

// 0x8016C650
float IThink_GL_Stream::GetReach(float a_length) {
    return m_fullReach * a_length;
}

// 0x8016C65C
// Along the way the object faces; follows the push curve
GL_FloorVector IThink_GL_Stream::GetPush(float a_fraction) {
    if (!IsOut()) {
        return GL_FloorVector(0.0f, 0.0f);
    }
    a_fraction = Clamp(a_fraction, g_glMinPushFraction, g_glMaxPushFraction);
    float phase =
        m_anims[GL_STREAM_ANIM_EXTEND].m_blend != 0 ? m_anims[GL_STREAM_ANIM_EXTEND].m_blend->GetPhase() : 0.0f;
    float time = Lesser(g_glMaxStreamPhase, phase);
    time *= a_fraction;
    const Vector3Inline& facing = WorldMatrixOf(GetOwnerObject()).m_at;
    Vector3 direction(facing.x, 0.0f, facing.z);
    float length = sqrtf(direction.LengthSquared());
    if (length == 0.0f) {
        direction.x = direction.z = 0.0f;
    } else {
        direction *= 1.0f / length;
    }
    time = Lesser(g_glMaxCurveTime, time);
    GL_FloorVector push = GL_FloorVector(direction.x,
                                         direction.z) * (m_pushStrength * GetCurveValue(GL_STREAM_CURVE_PUSH, false,
                                                                                        time));
    return push * m_strength;
}

// 0x8016C94C
bool IThink_GL_Stream::Activate() {
    bool isActive = IThink_AnimControl::Activate();
    m_animController.SetPlaySpeed(0.0f);
    if (GetOwnerObject() != 0) {
        m_tipBoneId = GetOwnerObject()->GetOrCreateHierarchy()->FindBoneId(m_tipBoneName);
    }
    return isActive;
}

// 0x8016C9B0
void IThink_GL_Stream::MeasureReach() {
    Vector3Inline start = GetBasePosition();
    m_animController.BeginUpdate(GetOwnerObject()->m_animate);
    m_anims[GL_STREAM_ANIM_EXTEND].m_weight = 1.0f;
    m_animController.EndUpdate();
    SetAnimPhase(m_anims[GL_STREAM_ANIM_EXTEND], 1.0f);
    GetOwnerObject()->m_animate->Update(1.0f);
    Vector3Inline tip;
    GetTipPosition(&tip);
    RestartAnims();
    m_anims[GL_STREAM_ANIM_EXTEND].m_weight = 1.0f;
    m_animController.EndUpdate();
    SetAnimPhase(m_anims[GL_STREAM_ANIM_EXTEND], 0.0f);
    GetOwnerObject()->m_animate->Update(1.0f);
    m_fullReach = sqrtf(
        Vector3Inline(start.x - tip.x, 0.0f, start.z - tip.z).LengthSquared());
}

// 0x8016CC44
Vector3Inline IThink_GL_Stream::GetBasePosition() {
    RwMatrixTag* ltm = RwFrameGetLTM(GetOwnerObject()->m_frame);
    RwMatrixTag& local = GetOwnerObject()->m_frame->modelling;
    Vector3Inline position(local.pos.x, local.pos.y, local.pos.z);
    TransformInPlace(&position, (const Transform*)ltm);
    return position;
}

// 0x8016CD04
// The controller's callback to name the animations
static void NameStreamAnimationsCallback(void* a_data) {
    IThink_GL_Stream* stream = static_cast<IThink_GL_Stream*>(a_data);
    stream->m_anims[GL_STREAM_ANIM_EXTEND].m_flags = ANIM_BLEND_OUT_AFTER;
    stream->m_anims[GL_STREAM_ANIM_EXTEND].m_name = "Extend";
    stream->m_anims[GL_STREAM_ANIM_RETRACT].m_flags = ANIM_BLEND_OUT_AFTER;
    stream->m_anims[GL_STREAM_ANIM_RETRACT].m_name = "Retract";
}

// 0x8016CD64
// The animations' events aren't used
static void StreamAnimationEventCallback(void* a_data, AnimControllerEntry* a_entry, const char* a_event) {
}

// 0x8016CD68
float IThink_GL_Stream::GetCurveValue(int a_curve, bool a_isHalved, float a_time) {
    //! @bug: lets 2 to 4 through, past the two curves of m_curves (nothing passes those).
#if AVOID_UB || FIX_BUGS
    if (a_curve < 0 || a_curve >= ARRAY_SIZE(m_curves))
#else
    if (a_curve < 0 || a_curve > 4)
#endif
    {
        return 0.0f;
    }
    float value = 0.0f;
    if (m_curves[a_curve] != 0) {
        value = m_curves[a_curve]->GetValue(a_time);
    }
    if (a_isHalved) {
        return 0.5f * (1.0f + value);
    }
    return value;
}
