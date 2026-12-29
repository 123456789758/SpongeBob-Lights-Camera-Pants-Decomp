// The Bouncers: A thrown package's think part: its states, the arcs and spin of its flight, and the
// timing the object manager and computer players plan with.
// The file name is made up (the original's isn't known). The names are made up, except
// IThink_TB_Object and the state names.

#include "engine/memory/EngineHeap.h"
#include "engine/macros.h"
#include "engine/math/Origin.h"
#include "engine/objects/parts/Module.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/objects/parts/IRenderPart.h"
#include "game/minigames/krustykrab/thebouncers/IThink_TB_Object.h"
#include "game/minigames/krustykrab/thebouncers/TBPlayer.h"
#include "game/minigames/krustykrab/thebouncers/IThink_TB_TeamManager.h"
#include "game/minigames/krustykrab/thebouncers/TBObjectManager.h"
#include "engine/physics/Transform.h"
#include "engine/animation/AnimControllerEntry.h"
#include "game/minigames/bonus/tetheredandweathered/FSM.h"
#include "game/minigames/krustykrab/thebouncers/TBObject.h"
#include "game/minigames/krustykrab/thebouncers/IThink_TB_ObjectManager.h"
#include "game/minigames/krustykrab/thebouncers/IThink_TB_Player.h"
#include "engine/math/MatrixHelpers.h"

// The vector's default constructor
inline Vector3::Vector3() {}

#pragma explicit_zero_data on
// The bounds of the clamps
static float s_legTimeMin = 0.0f;
static float s_searchUpMin = 0.0f;
static float s_searchUpMax = 1.0f;
static float s_searchDownMin = 0.0f;
static float s_searchDownMax = 1.0f;
#pragma explicit_zero_data off

// An angle brought between 0 and a full turn
static inline float WrapAngle(float a_angle) {
    if (a_angle >= 6.2831855f) {
        return a_angle - 6.2831855f * (float)(int)(0.15915494f * a_angle);
    }
    if (a_angle < 0.0f) {
        a_angle -= 6.2831855f * (float)(int)(0.15915494f * a_angle - 1.0f);
        if (a_angle == 6.2831855f) {
            return 0.0f;
        }
        return a_angle;
    }
    return a_angle;
}

static inline Vector3 Difference(Vector3 a_left, Vector3 a_right) {
    return a_left - a_right;
}

inline IThink_TB_ObjectManager* IThink_TB_Object::GetObjectManager() {
    TBObjectManager* manager = static_cast<TBObjectManager*>(LookUpHandle(m_objectManager));
    return manager != 0 ? static_cast<IThink_TB_ObjectManager*>(manager->m_think) : 0;
}

inline IThink_TB_TeamManager* IThink_TB_Object::GetTeamManager() {
    return GetObjectManager()->GetTeamManager();
}

static inline Vector3 PositionOf(const Transform& a_transform) {
    return Vector3(a_transform.m_pos.x, a_transform.m_pos.y, a_transform.m_pos.z);
}

inline Transform IThink_TB_Object::GetWorldTransform() const {
    return *reinterpret_cast<const Transform*>(RwFrameGetLTM(GetItem()->m_frame));
}

inline Vector3 IThink_TB_Object::GetPos() const {
    return RwFrameGetLTM(GetItem()->m_frame)->pos;
}

inline Vector3 IThink_TB_Object::GetHalfExtents() const {
    return *GetItem()->m_collide->m_object->GetExtent();
}

inline void IThink_TB_Object::MoveTo(const Vector3& a_pos) {
    GameObject* object = IComponent::m_owner;
    Matrix matrix = object->GetMatrix();
    matrix.pos.x = a_pos.x;
    matrix.pos.y = a_pos.y;
    matrix.pos.z = a_pos.z;
    matrix.flags &= ~MATRIX_IDENTITY;
    RwFrameTransform(object->m_frame, &matrix, 0);
}

inline const TBObjectBounce* IThink_TB_Object::GetBounce() {
    TBObject* const item = GetItem();
    if (m_square == 0) {
        return &item->m_bounces[TB_BOUNCE_FIRST];
    }
    //! @bug: on the way to the finish m_square is still the last square's number, one less than
    //! the count, so that leg takes the middle bounce's height and spin (only its duration is the
    //! last bounce's). Every delivery flies lower than the last bounce's data asks
    if (m_square == GetTeamManager()->GetSquareCount()) {
        return &item->m_bounces[TB_BOUNCE_LAST];
    }
    return &item->m_bounces[TB_BOUNCE_MIDDLE];
}

// 0x801D8428
IThink_TB_Object::IThink_TB_Object()
    : IThink(0, UPDATE_BY_OWNER, 0),
      m_from(g_origin),
      m_to(g_origin),
      m_pos(g_origin),
      m_arc(0.0f),
      m_duration(0.0f),
      m_time(0.0f),
      m_height(0.0f),
      m_spin(g_origin),
      m_startAngles(g_origin),
      m_angles(g_origin),
      m_square(-1),
      m_isPastCatchHeight(false),
      m_kind(-1),
      m_areTimesKnown(false),
      m_firstFlightTime(0.0f),
      m_lastFlightTime(0.0f),
      m_middleFlightTime(0.0f),
      m_firstCatchTime(0.0f),
      m_middleCatchTime(0.0f),
      m_isFrozen(false),
      unk22D(false) {
    m_objectManager.m_value = 0;
    FSMTable* table = GetFSMTable();
    FSMDef* def;
    if ((def = table->FindDef("IThink_TB_Object")) == 0) {
        def = table->CreateDef("IThink_TB_Object", 0);
        def->AddState("None", new FSMState("None", 0, 0, 0));
        def->AddState(
            "BounceToHittingZone",
            new FSMState(
                "BounceToHittingZone",
                static_cast<FSMBegin>(&IThink_TB_Object::EnterBounceToHittingZone), 0,
                static_cast<FSMStep>(&IThink_TB_Object::StepBounceToHittingZone)));
        def->AddState(
            "HittingZone",
            new FSMState(
                "HittingZone", static_cast<FSMBegin>(&IThink_TB_Object::EnterHittingZone),
                0, static_cast<FSMStep>(&IThink_TB_Object::StepHittingZone)));
        def->AddState(
            "FallToGroundFromTray",
            new FSMState(
                "FallToGroundFromTray",
                static_cast<FSMBegin>(&IThink_TB_Object::EnterFallToGroundFromTray), 0,
                static_cast<FSMStep>(&IThink_TB_Object::StepFallToGroundFromTray)));
        def->AddState(
            "FallToGroundPastTrayHeight",
            new FSMState(
                "FallToGroundPastTrayHeight",
                static_cast<FSMBegin>(&IThink_TB_Object::EnterFallToGroundPastTrayHeight), 0,
                static_cast<FSMStep>(&IThink_TB_Object::StepFallToGroundPastTrayHeight)));
        def->AddState(
            "FinalBounce",
            new FSMState(
                "FinalBounce", static_cast<FSMBegin>(&IThink_TB_Object::EnterFinalBounce),
                0, static_cast<FSMStep>(&IThink_TB_Object::StepFinalBounce)));
        def->AddState(
            "FadeOut",
            new FSMState(
                "FadeOut", static_cast<FSMBegin>(&IThink_TB_Object::EnterFadeOut), 0,
                static_cast<FSMStep>(&IThink_TB_Object::StepFadeOut)));
    } else {
        def->m_refCount++;
    }
    Init(def);
    m_animController.SetBlendTimes(0.1f, 0.1f);
    m_animController.m_owner = reinterpret_cast<AnimControllerOwner*>(this);
    m_animController.m_setupCallback = SetUpItemAnimations;
    for (int i = 0; i < ARRAY_SIZE(m_anims); i++) {
        m_animController.AddEntry(&m_anims[i]);
    }
    m_animController.Reset();
}

// 0x801D8D40
IThink_TB_Object::~IThink_TB_Object() {
    FSMTable* table = GetFSMTable();
    FSMDef* def = table->FindDef("IThink_TB_Object");
    if (--def->m_refCount <= 0) {
        table->RemoveDef("IThink_TB_Object");
    }
}

// 0x801D8E64
IThink* CreateIThink_TB_Object(GameObject* a_object, ObjectData* a_data) {
    IThink_TB_Object* item = (IThink_TB_Object*)MemAlloc(sizeof(IThink_TB_Object), 0);
    new (item) IThink_TB_Object();
    item->SetOwner(a_object);
    return item;
}

// 0x801D8EC8
void IThink_TB_Object::Release() {
    this->~IThink_TB_Object();
    MemFree(this);
}

// 0x801D8F0C
void IThink_TB_Object::Update(float a_dt) {
    GameObject* object = IComponent::m_owner;
    if (!m_areTimesKnown) {
        CalcTimes();
    }
    if (!m_isFrozen) {
        m_animController.BeginUpdate(object->m_animate);
        if (IsState(GetCurrentState(), "FallToGroundFromTray")) {
            m_anims[TB_ITEM_ANIM_FALL].m_weight = 1.0f;
        } else if (IsState(GetCurrentState(), "FadeOut") &&
                   IsState(GetPreviousState(), "FallToGroundFromTray")) {
            m_anims[TB_ITEM_ANIM_FALL_END].m_weight = 1.0f;
        } else {
            m_anims[TB_ITEM_ANIM_IDLE].m_weight = 1.0f;
        }
        m_animController.EndUpdate();
        StepState(a_dt);
    } else {
        m_animController.BeginUpdate(object->m_animate);
        m_anims[TB_ITEM_ANIM_IDLE].m_weight = 1.0f;
        m_animController.EndUpdate();
    }
}

// 0x801D90D8
bool IThink_TB_Object::Activate() {
    GameObject* object = IComponent::m_owner;
    if (object->m_animate != 0) {
        object->m_animate->m_controller = &m_animController;
    }
    object->m_render->Enable(false);
    return true;
}

// 0x801D910C
void IThink_TB_Object::Deactivate() {
    GetObjectManagerObject()->RemoveItem(GameObjectHandle(IComponent::m_owner));
}

// 0x801D915C
void SetUpItemAnimations(void* a_think) {
    IThink_TB_Object* item = static_cast<IThink_TB_Object*>(a_think);
    item->m_anims[TB_ITEM_ANIM_IDLE].m_flags = ANIM_CYCLE;
    item->m_anims[TB_ITEM_ANIM_IDLE].m_name = "Idle";
    item->m_anims[TB_ITEM_ANIM_IDLE].m_blendInTime = 0.0f;
    item->m_anims[TB_ITEM_ANIM_IDLE].m_fadeOutTime = 0.01f;
    item->m_anims[TB_ITEM_ANIM_FALL].m_flags = ANIM_BLEND_OUT_AFTER;
    item->m_anims[TB_ITEM_ANIM_FALL].m_name = "FallToGround";
    item->m_anims[TB_ITEM_ANIM_FALL].m_blendInTime = 0.0f;
    item->m_anims[TB_ITEM_ANIM_FALL].m_fadeOutTime = 0.01f;
    item->m_anims[TB_ITEM_ANIM_FALL].m_blendOutTime = 0.25f;
    item->m_anims[TB_ITEM_ANIM_FALL_END].m_flags = ANIM_CYCLE;
    item->m_anims[TB_ITEM_ANIM_FALL_END].m_name = "FallToGroundEnd";
    item->m_anims[TB_ITEM_ANIM_FALL_END].m_blendInTime = 0.0f;
    item->m_anims[TB_ITEM_ANIM_FALL_END].m_fadeOutTime = 0.01f;
}

// 0x801D9210
inline TBObjectManager* IThink_TB_Object::GetObjectManagerObject() {
    return static_cast<TBObjectManager*>(GetObject(m_objectManager));
}

// 0x801D9248
void IThink_TB_Object::Throw(Vector3 a_from, int a_kind) {
    GameObject* object = IComponent::m_owner;
    Matrix matrix = object->GetMatrix();
    matrix.pos.x = a_from.x;
    matrix.pos.y = a_from.y;
    matrix.pos.z = a_from.z;
    matrix.flags &= ~MATRIX_IDENTITY;
    RwFrameTransform(object->m_frame, &matrix, 0);
    m_kind = a_kind;
    m_square = -1;
    GetMachine().SetState("BounceToHittingZone", true, 0.0f);
}

// 0x801D9390
void IThink_TB_Object::SetObjectManager(const GameObjectHandle& a_objectManager) {
    m_objectManager = a_objectManager;
}

// 0x801D939C
float IThink_TB_Object::GetProgress() {
    if (IsState(GetCurrentState(), "BounceToHittingZone") ||
        IsState(GetCurrentState(), "HittingZone")) {
        float left = sqrtf((m_to - m_pos).LengthSquared());
        float whole = sqrtf((m_to - m_from).LengthSquared());
        return (whole - left) / whole;
    }
    return 0.0f;
}

// 0x801D96C4
void IThink_TB_Object::StartLeg(float a_duration, float a_height, const Vector3& a_from,
                                const Vector3& a_to, const Vector3& a_spin) {
    m_from = a_from;
    m_to = a_to;
    m_pos = m_from;
    m_arc = 0.0f;
    m_duration = a_duration;
    m_time = 0.0f;
    m_height = a_height;
    m_spin = a_spin;
    m_angles = WrapAngles(m_angles);
    m_startAngles = m_angles;
}

// Sets a_matrix to a turn about the x axis
static inline void SetTurnX(Matrix& a_matrix, float a_angle)
{
    SetIdentity(a_matrix);
    float sine = sinf(a_angle);
    float cosine = cosf(a_angle);
    a_matrix.up.z = sine;
    a_matrix.up.y = cosine;
    a_matrix.at.z = cosine;
    a_matrix.at.y = -sine;
}

// Turns every row of a_matrix about the y axis
static inline void TurnRowsY(Matrix& a_matrix, float a_angle)
{
    float sine = sinf(a_angle);
    float cosine = cosf(a_angle);
    TurnRowAboutY(a_matrix.right, sine, cosine);
    TurnRowAboutY(a_matrix.up, sine, cosine);
    TurnRowAboutY(a_matrix.at, sine, cosine);
    TurnRowAboutY(a_matrix.pos, sine, cosine);
}

// Turns every row of a_matrix about the z axis
static inline void TurnRowsZ(Matrix& a_matrix, float a_angle)
{
    float sine = sinf(a_angle);
    float cosine = cosf(a_angle);
    TurnRowAboutZ(a_matrix.right, sine, cosine);
    TurnRowAboutZ(a_matrix.up, sine, cosine);
    TurnRowAboutZ(a_matrix.at, sine, cosine);
    TurnRowAboutZ(a_matrix.pos, sine, cosine);
}

// 0x801D97A0
float IThink_TB_Object::UpdateLeg(float a_dt, bool a_isEaseOut) {
    GameObject* object = IComponent::m_owner;
    m_time = Clamp(m_time + a_dt, s_legTimeMin, m_duration);
    float fraction = m_time / m_duration;
    Vector3 way = m_to;
    way = Difference(way, m_from);
    m_pos = m_from + way * fraction;
    m_arc = m_height * GetArc(fraction);
    float rest = a_isEaseOut ? (1.0f - fraction) * (1.0f - fraction) : fraction * fraction;
    float weight = 1.0f - rest;
    // each axis makes its turns, ending on a half turn
    if (m_spin.x == 0.0f) {
        m_angles.x = LerpAngle(m_startAngles.x, NearestHalfTurn(m_startAngles.x), weight);
    } else {
        float end = NearestHalfTurn(6.2831855f * m_spin.x + m_startAngles.x);
        m_angles.x = weight * (end - m_startAngles.x) + m_startAngles.x;
    }
    if (m_spin.y == 0.0f) {
        m_angles.y = LerpAngle(m_startAngles.y, NearestHalfTurn(m_startAngles.y), weight);
    } else {
        float end = NearestHalfTurn(6.2831855f * m_spin.y + m_startAngles.y);
        m_angles.y = weight * (end - m_startAngles.y) + m_startAngles.y;
    }
    if (m_spin.z == 0.0f) {
        m_angles.z = LerpAngle(m_startAngles.z, NearestHalfTurn(m_startAngles.z), weight);
    } else {
        float end = NearestHalfTurn(6.2831855f * m_spin.z + m_startAngles.z);
        m_angles.z = weight * (end - m_startAngles.z) + m_startAngles.z;
    }
    Matrix matrix = object->m_frame->modelling;
    SetTurnX(matrix, m_angles.x);
    TurnRowsY(matrix, m_angles.y);
    TurnRowsZ(matrix, m_angles.z);
    matrix.flags &= ~MATRIX_IDENTITY;
    RwFrameTransform(object->m_frame, &matrix, 0);
    MoveTo(m_pos + Vector3(0.0f, m_arc, 0.0f));
    return fraction;
}

// A difference of two wrapped angles, the short way round. It was inlined everywhere, so its name
// is made up
static float ShortWay(float a_difference) {
    if (a_difference > 3.1415927f) {
        a_difference -= 6.2831855f;
    } else if (a_difference < -3.1415927f) {
        a_difference = 6.2831855f + a_difference;
    }
    return a_difference;
}

// 0x801D9D20
Vector3 IThink_TB_Object::WrapAngles(const Vector3& a_angles) {
    return Vector3(WrapAngle(a_angles.x), WrapAngle(a_angles.y), WrapAngle(a_angles.z));
}

// 0x801D9F30
float IThink_TB_Object::LerpAngle(float a_from, float a_to, float a_weight) {
    a_to = WrapAngle(a_to);
    float difference = ShortWay(a_to - WrapAngle(a_from));
    return WrapAngle(a_weight * difference + a_from);
}

// 0x801DA15C
float IThink_TB_Object::NearestHalfTurn(float a_angle) {
    int turns = 0;
    bool isNegative;
    if (a_angle < 0.0f) {
        a_angle = fabsf(a_angle);
        isNegative = true;
    } else {
        isNegative = false;
    }
    if (a_angle >= 6.2831855f) {
        turns = (int)(0.15915494f * a_angle);
    }
    a_angle = WrapAngle(a_angle);
    float result;
    if (a_angle <= 1.5707964f) {
        result = 0.0f;
    } else if (a_angle > 1.5707964f && a_angle <= 4.712389f) {
        result = 3.1415927f;
    } else {
        result = 6.2831855f;
    }
    if (turns > 0) {
        result = 6.2831855f * (float)turns + result;
    }
    if (isNegative) {
        result = -result;
    }
    return result;
}

// 0x801DA2C8
inline float IThink_TB_Object::GetArc(float a_fraction) {
    return 1.0f - 4.0f * ((a_fraction - 0.5f) * (a_fraction - 0.5f));
}

// 0x801DA2E4
bool IThink_TB_Object::IsInHittingZone() {
    if (GetProgress() < 0.5f) {
        return false;
    }
    float catchHeight = GetCatchHeight();
    return !(PositionOf(GetWorldTransform()).y < catchHeight);
}

// 0x801DA400
bool IThink_TB_Object::CanStillBeHit() {
    if (IsState(GetCurrentState(), "BounceToHittingZone") ||
        IsState(GetCurrentState(), "HittingZone")) {
        if (GetProgress() <= 0.5f || (GetProgress() > 0.5f && IsInHittingZone()) ||
            (!IsInHittingZone() && (IsState(GetCurrentState(), "HittingZone") ||
                                    IsState(GetNextState(), "BounceToHittingZone")))) {
            return true;
        }
        return false;
    }
    return false;
}

// 0x801DA5F0
float IThink_TB_Object::GetFirstCatchTime() {
    return m_firstCatchTime * GetTeamManager()->m_gameSpeedMultiplier;
}

// 0x801DA66C
float IThink_TB_Object::GetMiddleCatchTime() {
    return m_middleCatchTime * GetTeamManager()->m_gameSpeedMultiplier;
}

// 0x801DA6E8
float IThink_TB_Object::GetTimeToCatch() {
    float catchTime = m_square == 0 ? m_firstCatchTime * GetTeamManager()->m_gameSpeedMultiplier
                                    : m_middleCatchTime * GetTeamManager()->m_gameSpeedMultiplier;
    if (m_time > catchTime) {
        return 0.0f;
    }
    return catchTime - m_time;
}

// 0x801DA7E8
void IThink_TB_Object::SetFrozen(bool a_isFrozen) {
    m_isFrozen = a_isFrozen;
}

// 0x801DA7F0
// The flight and catch times of its kind, once there's a player to take the catch height from
void IThink_TB_Object::CalcTimes() {
    TBObject* item = GetItem();
    IThink_TB_ObjectManager* manager = GetObjectManager();
    if (manager == 0) {
        return;
    }
    IThink_TB_TeamManager* team = manager->GetTeamManager();
    if (team == 0) {
        return;
    }
    float catchHeight = GetCatchHeight();
    Vector3 to;
    // (overwritten before it's read)
    to.x = to.y = to.z = 0.0f;
    Vector3 from = manager->GetEndPos(true);
    to = GetLandingPos(0);
    m_firstFlightTime = 1.0f / item->m_bounces[TB_BOUNCE_FIRST].m_speed * sqrtf((from - to).LengthSquared());
    from = team->GetSquarePos(team->GetSquareCount() - 1);
    from.y = catchHeight;
    to = manager->GetEndPos(false);
    m_lastFlightTime = 1.0f / item->m_bounces[TB_BOUNCE_LAST].m_speed * sqrtf((from - to).LengthSquared());
    from = team->GetSquarePos(0);
    from.y = catchHeight;
    to = GetLandingPos(1);
    m_middleFlightTime = 1.0f / item->m_bounces[TB_BOUNCE_MIDDLE].m_speed * sqrtf((from - to).LengthSquared());
    if (team->GetPlayerObject(0) != 0 && team->GetPlayer(0) != 0) {
        from = manager->GetEndPos(true);
        to = GetLandingPos(0);
        Vector3 way = to - from;
        float fraction = FindArcFraction(item->m_bounces[TB_BOUNCE_FIRST].m_height, catchHeight, from, way);
        m_firstCatchTime = 1.0f / item->m_bounces[TB_BOUNCE_FIRST].m_speed * sqrtf((from - to).LengthSquared());
        m_firstCatchTime *= fraction;
        from = team->GetSquarePos(0);
        from.y = catchHeight;
        Vector3 next = GetLandingPos(1);
        way = next - from;
        fraction = FindArcFraction(item->m_bounces[TB_BOUNCE_MIDDLE].m_height, catchHeight, from, way);
        m_middleCatchTime = 1.0f / item->m_bounces[TB_BOUNCE_MIDDLE].m_speed * sqrtf((from - next).LengthSquared());
        m_middleCatchTime *= fraction;
        m_areTimesKnown = true;
    }
}

// 0x801DB0B4
// A search with a step that halves whenever it turns round
float IThink_TB_Object::FindArcFraction(float a_arcHeight, float a_targetY, const Vector3& a_from,
                                        const Vector3& a_way) {
    bool isGoingUp = true;
    float fraction = 0.5f;
    float step = 0.1f;
    while (true) {
        Vector3 move = a_way * fraction;
        Vector3 pos = a_from;
        pos += move;
        float height = a_arcHeight * GetArc(fraction) + pos.y;
        if (height < 0.01f + a_targetY && height >= a_targetY - 0.01f) {
            return fraction;
        }
        if (height > a_targetY) {
            if (!isGoingUp) {
                step *= 0.5f;
            }
            float next = fraction + step;
            if (next < s_searchUpMin) {
                next = s_searchUpMin;
            } else if (next > s_searchUpMax) {
                next = s_searchUpMax;
            }
            fraction = next;
            isGoingUp = true;
        } else if (height < a_targetY) {
            if (isGoingUp) {
                step *= 0.5f;
            }
            float next = fraction - step;
            if (next < s_searchDownMin) {
                next = s_searchDownMin;
            } else if (next > s_searchDownMax) {
                next = s_searchDownMax;
            }
            fraction = next;
            isGoingUp = false;
        }
    }
}

// The landing spot relative to a square: a_offsetX along x (the other way for team 'a'), half the
// package's height up
static inline Vector3 LandingOffset(IThink_TB_TeamManager* a_team, float a_offsetX, const RwV3d& a_extent)
{
    Vector3 offset(a_offsetX, 0.5f * a_extent.y, 0.0f);
    if (a_team->IsTeamA()) {
        offset.x = -a_offsetX;
    }
    return offset;
}

// 0x801DB1D8
inline Vector3 IThink_TB_Object::GetLandingPos(int a_square) {
    TBObject* const item = GetItem();
    IThink_TB_TeamManager* team = GetObjectManager()->GetTeamManager();
    float offsetX = a_square == 0 ? item->m_bounces[TB_BOUNCE_FIRST].m_offsetX
                                  : item->m_bounces[TB_BOUNCE_MIDDLE].m_offsetX;
    return team->GetSquarePos(a_square) + LandingOffset(team, offsetX, GetHalfExtents());
}

// 0x801DB308
float IThink_TB_Object::GetCatchHeight() {
    IThink_TB_TeamManager* team = GetTeamManager();
    return team->GetPlayer(0)->GetPos().y +
           static_cast<TBPlayer*>(team->GetPlayerObject(0))->m_catchHeight +
           0.5f * GetHalfExtents().y;
}

// 0x801DB3E8
void IThink_TB_Object::EnterBounceToHittingZone() {
    TBObject* item = GetItem();
    m_square++;
    IThink_TB_TeamManager* team = GetTeamManager();
    Vector3 from = GetPos();
    float duration = m_square == 0 ? m_firstFlightTime * GetTeamManager()->m_gameSpeedMultiplier
                                   : m_middleFlightTime * GetTeamManager()->m_gameSpeedMultiplier;
    // (to refers into a temporary that's gone by the next line; nothing has reused it yet)
#if AVOID_UB
    Vector3 to = GetLandingPos(m_square);
#else
    const RwV3d& to = GetLandingPos(m_square);
#endif
    StartLeg(duration, GetBounce()->m_height, from, (const Vector3&)to,
             (const Vector3&)GetBounce()->m_spin);
    item->m_render->Enable(true);
}

// 0x801DB794
void IThink_TB_Object::StepBounceToHittingZone(float a_dt) {
    UpdateLeg(a_dt, true);
    if (IsInHittingZone()) {
        GetMachine().SetState("HittingZone", true, 0.0f);
    }
}

// 0x801DB814
void IThink_TB_Object::EnterHittingZone() {
    m_isPastCatchHeight = false;
}

// 0x801DB820
// Once it's down to the catch height, the player on its square bounces it on. A player who only
// gets there later is hit from below the tray
void IThink_TB_Object::StepHittingZone(float a_dt) {
    TBObject* item = GetItem();
    IThink_TB_TeamManager* team = GetObjectManager()->GetTeamManager();
    int player = team->FindPlayerOnSquare(m_square);
    float fraction = UpdateLeg(a_dt, true);
    if (fraction == 1.0f) {
        GetTeamManager()->CallScript("OnDeliveryFailure", item, 0);
        GetMachine().SetState("FadeOut", true, 0.0f);
    } else {
        float catchHeight = GetCatchHeight();
        if (PositionOf(GetWorldTransform()).y < catchHeight) {
            if (player != -1) {
                IThink_TB_Player* catcher = team->GetPlayer(player);
                if (m_isPastCatchHeight) {
                    catcher->CallScript("OnHitObjectBelowTray", m_square);
                    GetMachine().SetState("FallToGroundPastTrayHeight", true, 0.0f);
                } else {
                    catcher->StartBounce();
                    catcher->CallScript("OnBounceSuccess", item, m_square);
                    if (m_square < team->GetSquareCount() - 1) {
                        GetMachine().SetState("BounceToHittingZone", true, 0.0f);
                    } else {
                        GetMachine().SetState("FinalBounce", true, 0.0f);
                    }
                }
            } else {
                m_isPastCatchHeight = true;
            }
        }
    }
}

// 0x801DBC60
// Never entered
void IThink_TB_Object::EnterFallToGroundFromTray() {
    TBObject* item = GetItem();
    IThink_TB_TeamManager* team = GetObjectManager()->GetTeamManager();
    int player = team->FindPlayerOnSquare(m_square);
    if (player != -1) {
        team->GetPlayer(player)->StartFall();
    }
    Vector3 pos = GetPos();
    Matrix matrix;
    SetIdentity(matrix);
    matrix.pos.x = pos.x;
    matrix.pos.y = pos.y;
    matrix.pos.z = pos.z;
    matrix.flags &= ~MATRIX_IDENTITY;
    RwFrameTransform(item->m_frame, &matrix, 0);
}

// 0x801DBDA0
void IThink_TB_Object::StepFallToGroundFromTray(float a_dt) {
    TBObject* item = GetItem();
    float phase = m_anims[TB_ITEM_ANIM_FALL].m_blend != 0 ? m_anims[TB_ITEM_ANIM_FALL].m_blend->GetPhase() : 0.0f;
    if (phase > 0.95f) {
        GetTeamManager()->CallScript("OnDeliveryFailure", item, 0);
        GetMachine().SetState("FadeOut", true, 0.0f);
    }
}

// 0x801DBEC0
void IThink_TB_Object::EnterFallToGroundPastTrayHeight() {
    TBObject* item = GetItem();
    Vector3 from = GetPos();
    Vector3 to = GetObjectManager()->GetMissPos(m_square);
    to.y = 0.5f * GetHalfExtents().y + to.y;
    const TBObjectBounce* bounce = &item->m_bounces[TB_BOUNCE_MISS];
    StartLeg(1.0f / bounce->m_speed * sqrtf((from - to).LengthSquared()), bounce->m_height, from, to,
             (const Vector3&)bounce->m_spin);
}

// 0x801DC0E8
void IThink_TB_Object::StepFallToGroundPastTrayHeight(float a_dt) {
    TBObject* item = GetItem();
    if (UpdateLeg(a_dt, true) == 1.0f) {
        GetTeamManager()->CallScript("OnDeliveryFailure", item, 0);
        GetMachine().SetState("FadeOut", true, 0.0f);
    }
}

// 0x801DC1EC
void IThink_TB_Object::EnterFinalBounce() {
    Vector3 from = GetPos();
    float duration = m_lastFlightTime * GetTeamManager()->m_gameSpeedMultiplier;
#if FIX_BUGS
    const TBObjectBounce* bounce = &GetItem()->m_bounces[TB_BOUNCE_LAST];
    StartLeg(duration, bounce->m_height, from, GetObjectManager()->GetEndPos(false), (const Vector3&)bounce->m_spin);
#else
    StartLeg(duration, GetBounce()->m_height, from, GetObjectManager()->GetEndPos(false),
             (const Vector3&)GetBounce()->m_spin);
#endif
}

// 0x801DC410
void IThink_TB_Object::StepFinalBounce(float a_dt) {
    TBObject* item = GetItem();
    if (UpdateLeg(a_dt, true) == 1.0f) {
        GetTeamManager()->CallScript("OnDeliverySuccess", item, 0);
        GetMachine().SetState("FadeOut", true, 0.0f);
    }
}

// 0x801DC514
void IThink_TB_Object::EnterFadeOut()
{
    IComponent::m_owner->m_render->Enable(false);
}

// 0x801DC530
void IThink_TB_Object::StepFadeOut(float a_dt)
{
}
