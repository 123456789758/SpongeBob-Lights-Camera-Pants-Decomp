// Weight & Sea: The lifter's think part (Larry's and Don's): the weights on the two ends of the bar,
// the loadouts they're to make, lifting or dropping the bar, and the WS_Lifter_ script functions.
// Those script function names are real (scripts); the other names and the file name are made up.

#include "game/minigames/goolagoon/weightandsea/IThink_WS_Lifter.h"
#include "game/players/IThinkPlayer.h"
#include "game/util/ObjectUtil.h"
#include "game/minigames/goolagoon/weightandsea/IThink_WS_Manager.h"
#include "game/UnlockIds.h"
#include "engine/objects/GameObject.h"
#include "engine/objects/parts/IMove.h"
#include "engine/objects/parts/IMoveBiPed.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/animation/AnimControllerEntry.h"
#include "engine/objects/parts/Module.h"
#include "engine/files/ResourceSystem.h"
#include "engine/memory/EngineHeap.h"
#include "game/system/GameObjectType.h"
#include "engine/macros.h"
#include "gmCallScript.h"

inline Vector3::Vector3() {}

// The think part of the object (NULL if it isn't a lifter)
static inline IThink_WS_Lifter* GetWSLifter(GameObject* a_object)
{
    if (a_object == 0) {
        return 0;
    }
    if (a_object->GetType() != GOT_WS_LIFTER) {
        return 0;
    }
    return static_cast<IThink_WS_Lifter*>(a_object->m_think);
}

inline void IThink_WS_Lifter::CheckLoadOutFits(int a_index, bool& a_fits) const
{
    int j;
    if (m_letters1[0] != 0) {
        j = strlen(m_letters1);
        int length = j;
        if (length <= (int)strlen(m_loadOuts[a_index].m_side1)) {
            for (j = 0; j < length; j++) {
                if (m_letters1[j] != m_loadOuts[a_index].m_side1[j]) {
                    a_fits = false;
                    break;
                }
            }
        } else {
            a_fits = false;
        }
    }
    if (m_letters2[0] != 0 && a_fits) {
        j = strlen(m_letters2);
        int length = j;
        if (length <= (int)strlen(m_loadOuts[a_index].m_side2)) {
            for (j = 0; j < length; j++) {
                if (m_letters2[j] != m_loadOuts[a_index].m_side2[j]) {
                    a_fits = false;
                    break;
                }
            }
        } else {
            a_fits = false;
        }
    }
}

static inline int CountLoadOutsLeft(const IThink_WS_Lifter* a_lifter)
{
    int count = 0;
    for (int i = 0; i < ARRAY_SIZE(a_lifter->m_loadOuts); i++) {
        if (a_lifter->m_loadOuts[i].m_isLeft) {
            count++;
        }
    }
    return count;
}

static inline bool AnyLoadOutLeft(const IThink_WS_Lifter* a_lifter)
{
    bool any = false;
    for (int i = 0; i < ARRAY_SIZE(a_lifter->m_loadOuts); i++) {
        if (a_lifter->m_loadOuts[i].m_isLeft) {
            any = true;
            break;
        }
    }
    return any;
}

// Whether the bar's cleared after a lift: there's another loadout to make
static inline bool ShouldClearBar(IThink_WS_Lifter* a_lifter)
{
    return AnyLoadOutLeft(a_lifter) && a_lifter->m_clearsBarAfterLift;
}

// Throws off the last weight put on the first or the second end
static inline void ThrowOffFromSide1(IThink_WS_Lifter* a_lifter)
{
    GameObject* manager = GetObject(a_lifter->m_manager);
    if (manager != 0 && manager->GetType() == GOT_WS_MANAGER) {
        static_cast<IThink_WS_Manager*>(manager->m_think)
            ->ThrowOffOutermost(a_lifter->GetLifterObject(), a_lifter->m_barEndBone1);
    }
    if (strlen(a_lifter->m_letters1) != 0) {
        a_lifter->m_letters1[strlen(a_lifter->m_letters1) - 1] = 0;
        a_lifter->m_weightCounts[0]--;
    }
}

static inline void ThrowOffFromSide2(IThink_WS_Lifter* a_lifter)
{
    GameObject* manager = GetObject(a_lifter->m_manager);
    if (manager != 0 && manager->GetType() == GOT_WS_MANAGER) {
        static_cast<IThink_WS_Manager*>(manager->m_think)
            ->ThrowOffOutermost(a_lifter->GetLifterObject(), a_lifter->m_barEndBone2);
    }
    if (strlen(a_lifter->m_letters2) != 0) {
        a_lifter->m_letters2[strlen(a_lifter->m_letters2) - 1] = 0;
        a_lifter->m_weightCounts[1]--;
    }
}

static inline void ThrowOffAllWeights(IThink_WS_Lifter* a_lifter, GameObject* a_object)
{
    GameObject* manager = LookUpHandle(a_lifter->m_manager);
    if (manager != 0 && manager->GetType() == GOT_WS_MANAGER) {
        static_cast<IThink_WS_Manager*>(manager->m_think)->ThrowOffAll(a_object);
    }
    a_lifter->m_weightCounts[1] = 0;
    a_lifter->m_weightCounts[0] = 0;
    a_lifter->m_letters1[0] = 0;
    a_lifter->m_letters2[0] = 0;
}

// Keeps an animation playing
static inline void PlayAnim(AnimController& a_controller, IAnimate* a_anim,
                            AnimControllerEntry* a_entry)
{
    a_controller.BeginUpdate(a_anim);
    a_entry->m_weight = 1.0f;
    a_controller.EndUpdate();
}

// Starts one
static inline void StartAnim(AnimController& a_controller, IAnimate* a_anim,
                             AnimControllerEntry* a_entry)
{
    a_controller.BeginUpdate(a_anim);
    a_controller.FadeOutAll(0.01f);
    a_entry->m_weight = 1.0f;
    a_controller.EndUpdate();
}

// Back to idling, with the mover free again
static inline void BecomeIdle(IThink_WS_Lifter* a_lifter, GameObject* a_object)
{
    IMove* mover = a_object->m_move;
    if (a_lifter->m_state != IThink_WS_Lifter::STATE_IDLE) {
        mover->SetScriptFlags(0);
        mover->SetFlags(0);
        a_lifter->m_state = IThink_WS_Lifter::STATE_IDLE;
    }
}

static inline void BecomeIdle(IThink_WS_Lifter* a_lifter)
{
    BecomeIdle(a_lifter, a_lifter->GetLifterObject());
}

static inline void SetAnimName(AnimControllerEntry& a_entry, int a_flags, const char* a_name)
{
    a_entry.m_flags = a_flags;
    a_entry.m_name = a_name;
}

// Pushes the object along a_away, the way to it from a point, until it's a_radius from there
static inline void PushOutTo(GameObject* a_object, Vector3& a_away, float a_radius)
{
    float length = sqrtf(a_away.LengthSquared());
    if (length < a_radius && length > 1e-6f) {
        a_away *= 1.0f / length;
        a_away *= a_radius - length;
        IMoveBiPed* mover = static_cast<IMoveBiPed*>(a_object->m_move);
        if (mover != 0) {
            mover->MoveBy(&a_away, true);
        }
    }
}

// Inlined into the factory
IThink_WS_Lifter::IThink_WS_Lifter() : m_readyStep(0), m_liftStep(0), m_liftAnim(0), m_failStep(0), m_failAnim(0)
{
    m_state = STATE_IDLE;
    m_weightCounts[1] = 0;
    m_weightCounts[0] = 0;
    m_letters1[0] = 0;
    m_letters2[0] = 0;
    m_hintLoadOut = rand() % LOADOUT_COUNT;
    m_lastSide = 0;
    m_clearsBarAfterLift = true;
}

// 0x8019D8E4
IThink_WS_Lifter::~IThink_WS_Lifter()
{
}

// 0x8019D968
IThink_WS_Lifter* CreateIThink_WS_Lifter(GameObject* a_object, IThink_WS_LifterData* a_data)
{
    IThink_WS_Lifter* lifter = (IThink_WS_Lifter*)MemAlloc(sizeof(IThink_WS_Lifter), 0);
    new (lifter) IThink_WS_Lifter;
    lifter->SetOwner(a_object);
    lifter->SetUpLifter(a_data);
    lifter->m_managerName = a_data->m_managerName;
    lifter->m_barEndBone1 = a_data->m_barEndBone1;
    lifter->m_barEndBone2 = a_data->m_barEndBone2;
    lifter->m_barCentreBone = a_data->m_barCentreBone;
    lifter->m_zoneRadius = a_data->m_zoneRadius;
    BindWSLifterLib(g_scriptMachine);
    return lifter;
}

// 0x8019DAE0
void IThink_WS_Lifter::SetUpLifter(IThink_WS_LifterData* a_data)
{
    SetUpAnimations();
    IMove* mover = GetLifterObject()->m_move;
    if (mover != 0 && mover->GetType() == 3) {
        GetLifterObject()->m_move->SetScriptFlags(MOVE_OPT_DIRECTION | MOVE_OPT_TOP_SPEED);
        m_topSpeed = static_cast<IMoveBiPed*>(GetLifterObject()->m_move)->GetTopSpeed();
        static_cast<IMoveBiPed*>(GetLifterObject()->m_move)->SetTopSpeed(0.0f);
    }
    memcpy(&m_animSetName, &a_data->m_animSetName, sizeof(m_animSetName));
    m_soundPrefix = a_data->m_soundPrefix;
}

// 0x8019DBB0
void IThink_WS_Lifter::Release()
{
    this->~IThink_WS_Lifter();
    MemFree(this);
}

// 0x8019DBF4
bool IThink_WS_Lifter::Activate()
{
    bool activated = IThinkPlayer::Activate();
    GameObject* manager = GetLifterObject()->m_world->FindObject(m_managerName);
    if (manager != 0 && manager->GetType() == GOT_WS_MANAGER) {
        m_manager = manager;
    }
    return activated;
}

// 0x8019DC74
void IThink_WS_Lifter::Update(float a_dt)
{
    FixImpossibleLoad();
    switch (m_state) {
    case STATE_IDLE:
        UpdateIdle(a_dt);
        break;
    case STATE_WAITING:
        UpdateWaiting(a_dt);
        break;
    case STATE_READYING:
        UpdateReadying(a_dt);
        break;
    case STATE_LIFTING:
        UpdateLifting(a_dt);
        break;
    case STATE_FAILING:
        UpdateFailing(a_dt);
        break;
    }
    UpdateEffects(a_dt);
}

// 0x8019DD40
void IThink_WS_Lifter::UpdateIdle(float a_dt)
{
    PlayAnim(m_animController, GetLifterObject()->m_animate, &m_anims[ANIM_IDLE]);
}

// Sets any if some loadout can still be made without the last TRIM0 and TRIM1 weights on the ends
// (a macro as the uses share i, j, length and fits)
#define CHECK_LOAD_OUTS(TRIM0, TRIM1)                                    \
    for (i = 0; i < ARRAY_SIZE(m_loadOuts); i++) {                       \
        fits = m_loadOuts[i].m_isLeft;                                   \
        if (fits) {                                                      \
            if (m_letters1[0] != 0) {                                    \
                length = strlen(m_letters1) - (TRIM0);                   \
                if (length <= (int)strlen(m_loadOuts[i].m_side1)) {      \
                    for (j = 0; j < length; j++) {                       \
                        if (m_letters1[j] != m_loadOuts[i].m_side1[j]) { \
                            fits = false;                                \
                            break;                                       \
                        }                                                \
                    }                                                    \
                } else {                                                 \
                    fits = false;                                        \
                }                                                        \
            }                                                            \
            if (m_letters2[0] != 0 && fits) {                            \
                length = strlen(m_letters2) - (TRIM1);                   \
                if (length <= (int)strlen(m_loadOuts[i].m_side2)) {      \
                    for (j = 0; j < length; j++) {                       \
                        if (m_letters2[j] != m_loadOuts[i].m_side2[j]) { \
                            fits = false;                                \
                            break;                                       \
                        }                                                \
                    }                                                    \
                } else {                                                 \
                    fits = false;                                        \
                }                                                        \
            }                                                            \
            if (fits) {                                                  \
                any = true;                                              \
                break;                                                   \
            }                                                            \
        }                                                                \
    }

// 0x8019DD88
void IThink_WS_Lifter::FixImpossibleLoad()
{
    GameObject* object = GetLifterObject();
    if (CountLoadOutsLeft(this) > 0) {
        int i;
        bool any = false;
        int j;
        int length;
        bool fits;
        CHECK_LOAD_OUTS(0, 0);
        if (!any) {
            if (m_lastSide == 0) {
                CHECK_LOAD_OUTS(1, 0);
                if (any) {
                    ThrowOffFromSide1(this);
                } else {
                    CHECK_LOAD_OUTS(0, 1);
                    if (any) {
                        ThrowOffFromSide2(this);
                    } else {
                        ThrowOffAllWeights(this, object);
                    }
                }
            } else {
                CHECK_LOAD_OUTS(0, 1);
                if (any) {
                    ThrowOffFromSide2(this);
                } else {
                    CHECK_LOAD_OUTS(1, 0);
                    if (any) {
                        ThrowOffFromSide1(this);
                    } else {
                        ThrowOffAllWeights(this, object);
                    }
                }
            }
        }
    }
}

// 0x8019E760
void IThink_WS_Lifter::UpdateWaiting(float a_dt)
{
    PlayAnim(m_animController, GetLifterObject()->m_animate, &m_anims[ANIM_IDLE]);
}

// 0x8019E7A8
void IThink_WS_Lifter::UpdateReadying(float a_dt)
{
    IAnimate* anim = GetLifterObject()->m_animate;
    // 0 starts getting ready, 1 waits for it, 2 is ready
    switch (m_readyStep) {
    case 0:
        StartAnim(m_animController, anim, &m_anims[ANIM_TO_READY]);
        m_readyStep = 1;
        break;
    case 1:
        PlayAnim(m_animController, anim, &m_anims[ANIM_TO_READY]);
        if (m_anims[ANIM_TO_READY].GetPhase() > 0.975f) {
            m_readyStep = 2;
        }
        break;
    case 2:
        PlayAnim(m_animController, anim, &m_anims[ANIM_READY]);
        break;
    default:
        PlayAnim(m_animController, anim, &m_anims[ANIM_IDLE]);
        BecomeIdle(this);
        break;
    }
}

// 0x8019E90C
bool IThink_WS_Lifter::IsReady()
{
    if (m_state == STATE_READYING && m_readyStep == 2) {
        return true;
    }
    return false;
}

// 0x8019E934
void IThink_WS_Lifter::UpdateLifting(float a_dt)
{
    IAnimate* anim;
    GameObject* object = IComponent::m_owner;
    anim = object->m_animate;
    if (m_liftAnim == 0) {
        BecomeIdle(this, object);
        return;
    }
    switch (m_liftStep) {
    case 0:
        m_animController.BeginUpdate(anim);
        m_animController.FadeOutAll(0.01f);
        m_liftAnim->m_weight = 1.0f;
        m_animController.EndUpdate();
        m_liftStep = 1;
        break;
    case 1:
        m_animController.BeginUpdate(anim);
        m_liftAnim->m_weight = 1.0f;
        m_animController.EndUpdate();
        if (m_liftAnim->GetPhase() > 0.975f) {
            int lifted = FindMatchingLoadOut();
            if (lifted >= 0) {
                m_loadOuts[lifted].m_isLeft = false;
            }
            if (ShouldClearBar(this)) {
                ThrowOffAllWeights(this, object);
            }
            PlayAnim(m_animController, anim, &m_anims[ANIM_IDLE]);
            BecomeIdle(this);
            CallScript("OnEndLift");
            m_hintLoadOut = rand() % LOADOUT_COUNT;
        }
        break;
    default:
        PlayAnim(m_animController, anim, &m_anims[ANIM_IDLE]);
        BecomeIdle(this);
        break;
    }
}

// 0x8019ED00
void IThink_WS_Lifter::StartLift(float a_x, float a_y, float a_rangeX, float a_rangeY)
{
    float dx = a_x - 0.5f;
    float dy = a_y - 0.5f;
    if (fabsf(dx) < a_rangeX && fabsf(dy) < a_rangeY) {
        if (m_state != STATE_LIFTING) {
            m_liftStep = 0;
            m_state = STATE_LIFTING;
        }
        //! @bug: the second fabsf(dx) > fabsf(dy) test repeats the first, so its branch never runs:
        //! when the end 2 player's stop is as far off or further, the lift wobbles to a random side
        if (fabsf(dx) < a_rangeX / 2.0f && fabsf(dy) < a_rangeY / 2.0f) {
            m_liftAnim = &m_anims[ANIM_PERFECT_LIFT];
        } else if (fabsf(dx) > fabsf(dy)) {
            m_liftAnim = &m_anims[ANIM_WOBBLY_LIFT_L];
        }
#if FIX_BUGS
        else if (fabsf(dy) > fabsf(dx))
#else
        else if (fabsf(dx) > fabsf(dy))
#endif
        {
            m_liftAnim = &m_anims[ANIM_WOBBLY_LIFT_R];
        } else if (RandRange(0.0f, 1.0f) > 0.5f) {
            m_liftAnim = &m_anims[ANIM_WOBBLY_LIFT_L];
        } else {
            m_liftAnim = &m_anims[ANIM_WOBBLY_LIFT_R];
        }
    } else {
        if (m_state != STATE_FAILING) {
            m_failStep = 0;
            m_state = STATE_FAILING;
        }
        if (dx > a_rangeX) {
            if (dy > a_rangeY) {
                m_failAnim = &m_anims[ANIM_MEDIUM_FAIL];
            } else if (dy < -a_rangeY) {
                m_failAnim = &m_anims[ANIM_LOW_FAIL_L];
            } else {
                m_failAnim = &m_anims[ANIM_HIGH_FAIL_L];
            }
        } else if (dx < -a_rangeX) {
            if (dy > a_rangeY) {
                m_failAnim = &m_anims[ANIM_LOW_FAIL_R];
            } else if (dy < -a_rangeY) {
                m_failAnim = &m_anims[ANIM_LOW_FAIL];
            } else {
                m_failAnim = &m_anims[ANIM_MEDIUM_FAIL_L];
            }
        } else {
            if (dy > a_rangeY) {
                m_failAnim = &m_anims[ANIM_HIGH_FAIL_R];
            } else if (dy < -a_rangeY) {
                m_failAnim = &m_anims[ANIM_MEDIUM_FAIL_R];
            }
        }
    }

    IScript* script = GetLifterObject()->m_script;
    if (script != 0) {
        if (gmCallScript::BeginObject("OnStartLift", &script->m_table, script->GetUserObject(), true)) {
            gmCallScript::Thread()->m_user = (int)GetLifterObject();
            gmCallScript::AddParamInt(FindMatchingLoadOut());
            AnimControllerEntry* anim = m_state == STATE_LIFTING ? m_liftAnim : m_failAnim;
            if (anim != 0) {
                gmCallScript::AddParamString(anim->m_name.CStr());
            } else {
                gmCallScript::AddParamString("");
            }
            int stars = 0;
            if (anim == &m_anims[ANIM_PERFECT_LIFT]) {
                stars = 3;
            } else if (anim == &m_anims[ANIM_WOBBLY_LIFT_L] ||
                       anim == &m_anims[ANIM_WOBBLY_LIFT_R]) {
                stars = 2;
            } else if (anim == &m_anims[ANIM_HIGH_FAIL_L] || anim == &m_anims[ANIM_HIGH_FAIL_R] ||
                       anim == &m_anims[ANIM_MEDIUM_FAIL] ||
                       anim == &m_anims[ANIM_MEDIUM_FAIL_L] ||
                       anim == &m_anims[ANIM_MEDIUM_FAIL_R]) {
                stars = 1;
            }
            gmCallScript::AddParamInt(stars);
            gmCallScript::End();
        }
    }
}

// 0x8019F2D0
void IThink_WS_Lifter::UpdateFailing(float a_dt)
{
    GameObject* object = IComponent::m_owner;
    IAnimate* anim = object->m_animate;
    if (m_failAnim == 0) {
        PlayAnim(m_animController, anim, &m_anims[ANIM_IDLE]);
        BecomeIdle(this);
        return;
    }
    switch (m_failStep) {
    case 0:
        m_animController.BeginUpdate(anim);
        m_animController.FadeOutAll(0.01f);
        m_failAnim->m_weight = 1.0f;
        m_animController.EndUpdate();
        m_failStep = 1;
        break;
    case 1:
        m_animController.BeginUpdate(anim);
        m_failAnim->m_weight = 1.0f;
        m_animController.EndUpdate();
        if (m_failAnim->GetPhase() > 0.975f) {
            ThrowOffAllWeights(this, object);
            PlayAnim(m_animController, anim, &m_anims[ANIM_IDLE]);
            BecomeIdle(this);
            CallScript("OnEndLift");
            m_hintLoadOut = rand() % LOADOUT_COUNT;
        }
        break;
    default:
        PlayAnim(m_animController, anim, &m_anims[ANIM_IDLE]);
        BecomeIdle(this);
        break;
    }
}

// 0x8019F5C0
void IThink_WS_Lifter::NameAnimations()
{
    SetAnimName(m_anims[ANIM_IDLE], ANIM_CYCLE, "Idle");
    SetAnimName(m_anims[ANIM_TO_READY], ANIM_BLEND_OUT_AFTER, "ToReady");
    m_anims[ANIM_TO_READY].m_blendOutTime = 0.5f;
    SetAnimName(m_anims[ANIM_READY], ANIM_CYCLE, "Ready");
    SetAnimName(m_anims[ANIM_PERFECT_LIFT], ANIM_BLEND_OUT_AFTER, "PerfectLift");
    m_anims[ANIM_PERFECT_LIFT].m_blendOutTime = 0.5f;
    SetAnimName(m_anims[ANIM_WOBBLY_LIFT_L], ANIM_BLEND_OUT_AFTER, "WobblyLiftL");
    m_anims[ANIM_WOBBLY_LIFT_L].m_blendOutTime = 0.5f;
    SetAnimName(m_anims[ANIM_WOBBLY_LIFT_R], ANIM_BLEND_OUT_AFTER, "WobblyLiftR");
    m_anims[ANIM_WOBBLY_LIFT_R].m_blendOutTime = 0.5f;
    SetAnimName(m_anims[ANIM_HIGH_FAIL_L], ANIM_BLEND_OUT_AFTER, "HighFailL");
    m_anims[ANIM_HIGH_FAIL_L].m_blendOutTime = 0.5f;
    SetAnimName(m_anims[ANIM_HIGH_FAIL_R], ANIM_BLEND_OUT_AFTER, "HighFailR");
    m_anims[ANIM_HIGH_FAIL_R].m_blendOutTime = 0.5f;
    SetAnimName(m_anims[ANIM_MEDIUM_FAIL], ANIM_BLEND_OUT_AFTER, "MediumFail");
    m_anims[ANIM_MEDIUM_FAIL].m_blendOutTime = 0.5f;
    SetAnimName(m_anims[ANIM_MEDIUM_FAIL_L], ANIM_BLEND_OUT_AFTER, "MediumFailL");
    m_anims[ANIM_MEDIUM_FAIL_L].m_blendOutTime = 0.5f;
    SetAnimName(m_anims[ANIM_MEDIUM_FAIL_R], ANIM_BLEND_OUT_AFTER, "MediumFailR");
    m_anims[ANIM_MEDIUM_FAIL_R].m_blendOutTime = 0.5f;
    SetAnimName(m_anims[ANIM_LOW_FAIL], ANIM_BLEND_OUT_AFTER, "LowFail");
    m_anims[ANIM_LOW_FAIL].m_blendOutTime = 0.5f;
    SetAnimName(m_anims[ANIM_LOW_FAIL_L], ANIM_BLEND_OUT_AFTER, "LowFailL");
    m_anims[ANIM_LOW_FAIL_L].m_blendOutTime = 0.5f;
    SetAnimName(m_anims[ANIM_LOW_FAIL_R], ANIM_BLEND_OUT_AFTER, "LowFailR");
    m_anims[ANIM_LOW_FAIL_R].m_blendOutTime = 0.5f;
}

// 0x8019F7D0
void IThink_WS_Lifter::OnAnimationEvent(AnimControllerEntry* a_entry, const char* a_event)
{
    IThinkPlayer::OnAnimationEvent(a_entry, a_event);
    if (m_state == STATE_LIFTING || m_state == STATE_FAILING) {
        if (a_event != 0 && a_entry != 0) {
            CallScript("HandleAnimEvent", a_entry->m_name.CStr(), a_event);
        }
    }
}

// 0x8019F854
int IThink_WS_Lifter::GetSideAt(GameObject* a_object)
{
    Vector3 end0;
    Vector3 end1;
    GetBarPositions(&end0, &end1, 0);
    Vector3 pos(a_object->m_frame->modelling.pos);
    end0 -= pos;
    end0.y = 0.0f;
    if (sqrtf(end0.LengthSquared()) < m_zoneRadius) {
        return 1;
    }
    end1 -= pos;
    end1.y = 0.0f;
    if (sqrtf(end1.LengthSquared()) < m_zoneRadius) {
        return 2;
    }
    return 0;
}

// 0x8019FAFC
int IThink_WS_Lifter::GetNearerSide(GameObject* a_object)
{
    if (!GetLifterObject()->ResourceUser::m_isLoaded) {
        return -1;
    }
    Vector3 end0;
    Vector3 end1;
    GetBarPositions(&end0, &end1, 0);
    Vector3 pos(a_object->m_frame->modelling.pos);
    end0 -= pos;
    end0.y = 0.0f;
    end1 -= pos;
    end1.y = 0.0f;
    float dist1 = sqrtf(end0.LengthSquared());
    float dist2 = sqrtf(end1.LengthSquared());
    return dist1 < dist2 ? 1 : 2;
}

// 0x8019FDA4
void IThink_WS_Lifter::GetSidePositions(int a_end, Vector3* a_pos, Vector3* a_bar)
{
    Vector3 end0;
    Vector3 end1;
    Vector3 mid;
    GetBarPositions(&end0, &end1, &mid);
    if (a_end == 2) {
        *a_pos = end1;
    } else {
        *a_pos = end0;
    }
    *a_bar = mid;
}

// 0x8019FE48
void IThink_WS_Lifter::PushAway(GameObject* a_object, GameObject* a_from, int a_end)
{
    Vector3 end0;
    Vector3 end1;
    Vector3 mid;
    GetBarPositions(&end0, &end1, &mid);
    Vector3 pos(a_object->m_frame->modelling.pos);
    float radius = 0.1f + m_zoneRadius;
    if (a_from == GetLifterObject()) {
        Vector3 other;
        if (a_end == 1) {
            other = end1;
        } else {
            other = end0;
        }
        Vector3 away = pos - other;
        PushOutTo(a_object, away, radius);
    } else {
        Vector3 away = pos - end1;
        PushOutTo(a_object, away, radius);
        away = pos - end0;
        PushOutTo(a_object, away, radius);
    }
}

// 0x801A03D8
void IThink_WS_Lifter::LoadWeight(int a_end, GameObject* a_weight)
{
    GameObject* object = GetObject(m_manager);
    if (object != 0 && object->GetType() == GOT_WS_MANAGER) {
        IThink_WS_Manager* manager = static_cast<IThink_WS_Manager*>(object->m_think);
        const char* bone = m_barEndBone1;
        int side = 0;
        char letter[2];
        letter[1] = 0;
        letter[0] = manager->GetLetter(a_weight);
        if (a_end == 2) {
            bone = m_barEndBone2;
            side = 1;
            strcat(m_letters2, letter);
        } else {
            strcat(m_letters1, letter);
        }
        manager->PutOnBar(a_weight, GetLifterObject(), bone, m_barCentreBone, m_weightCounts[side]);
        m_weightCounts[side]++;
        m_lastSide = side;
    }
    if (FindMatchingLoadOut() > -1 && m_state != STATE_READYING) {
        m_readyStep = 0;
        m_state = STATE_READYING;
    }
}

// 0x801A050C
bool IThink_WS_Lifter::CanTakeWeight(int a_end, GameObject* a_weight)
{
    int i;
    bool any = false;
    GameObject* object = GetObject(m_manager);
    IThink_WS_Manager* manager = 0;
    if (object != 0 && object->GetType() == GOT_WS_MANAGER) {
        manager = static_cast<IThink_WS_Manager*>(object->m_think);
    }
    if (manager == 0) {
        return false;
    }
    bool fits[LOADOUT_COUNT];
    for (int index = 0; index < ARRAY_SIZE(m_loadOuts); index++) {
        fits[index] = m_loadOuts[index].m_isLeft;
        if (fits[index]) {
            CheckLoadOutFits(index, fits[index]);
            if (fits[index]) {
                any = true;
            }
        }
    }
    if (any) {
        for (i = 0; i < ARRAY_SIZE(fits); i++) {
            if (fits[i]) {
                char added[2];
                added[0] = manager->GetLetter(a_weight);
                added[1] = 0;
                if (a_end == 2) {
                    char onEnd[8];
                    strcpy(onEnd, m_letters2);
                    strcat(onEnd, added);
                    int length = strlen(onEnd);
                    if (length <= (int)strlen(m_loadOuts[i].m_side2)) {
                        int j;
                        for (j = 0; j < length; j++) {
                            if (onEnd[j] != m_loadOuts[i].m_side2[j]) {
                                break;
                            }
                        }
                        if (j >= length) {
                            return true;
                        }
                    }
                } else {
                    char onEnd[8];
                    strcpy(onEnd, m_letters1);
                    strcat(onEnd, added);
                    int length = strlen(onEnd);
                    if (length <= (int)strlen(m_loadOuts[i].m_side1)) {
                        int j;
                        for (j = 0; j < length; j++) {
                            if (onEnd[j] != m_loadOuts[i].m_side1[j]) {
                                break;
                            }
                        }
                        if (j >= length) {
                            return true;
                        }
                    }
                }
            }
        }
    }
    return false;
}

// 0x801A0834
bool IThink_WS_Lifter::CanTakeLetter(int a_end, char a_letter)
{
    int i;
    bool any = false;
    bool fits[LOADOUT_COUNT];
    for (int index = 0; index < ARRAY_SIZE(m_loadOuts); index++) {
        fits[index] = m_loadOuts[index].m_isLeft;
        if (fits[index]) {
            CheckLoadOutFits(index, fits[index]);
            if (fits[index]) {
                any = true;
            }
        }
    }
    if (any) {
        for (i = 0; i < ARRAY_SIZE(fits); i++) {
            if (fits[i]) {
                char added[2];
                added[0] = a_letter;
                added[1] = 0;
                if (a_end == 2) {
                    char onEnd[8];
                    strcpy(onEnd, m_letters2);
                    strcat(onEnd, added);
                    int length = strlen(onEnd);
                    if (length <= (int)strlen(m_loadOuts[i].m_side2)) {
                        int j;
                        for (j = 0; j < length; j++) {
                            if (onEnd[j] != m_loadOuts[i].m_side2[j]) {
                                break;
                            }
                        }
                        if (j >= length) {
                            return true;
                        }
                    }
                } else {
                    char onEnd[8];
                    strcpy(onEnd, m_letters1);
                    strcat(onEnd, added);
                    int length = strlen(onEnd);
                    if (length <= (int)strlen(m_loadOuts[i].m_side1)) {
                        int j;
                        for (j = 0; j < length; j++) {
                            if (onEnd[j] != m_loadOuts[i].m_side1[j]) {
                                break;
                            }
                        }
                        if (j >= length) {
                            return true;
                        }
                    }
                }
            }
        }
    }
    return false;
}

// 0x801A0AE4
int IThink_WS_Lifter::FindMatchingLoadOut()
{
    for (int i = 0; i < ARRAY_SIZE(m_loadOuts); i++) {
        if (m_loadOuts[i].m_isLeft) {
            bool matches = true;
            size_t length = strlen(m_letters1);
            if (length == strlen(m_loadOuts[i].m_side1)) {
                for (int j = 0; j < (int)length; j++) {
                    if (m_letters1[j] != m_loadOuts[i].m_side1[j]) {
                        matches = false;
                        break;
                    }
                }
            } else {
                matches = false;
            }
            if (matches) {
                length = strlen(m_letters2);
                if (length == strlen(m_loadOuts[i].m_side2)) {
                    for (int j = 0; j < (int)length; j++) {
                        if (m_letters2[j] != m_loadOuts[i].m_side2[j]) {
                            matches = false;
                            break;
                        }
                    }
                } else {
                    matches = false;
                }
            }
            if (matches) {
                return i;
            }
        }
    }
    return -1;
}

// 0x801A0C10
float IThink_WS_Lifter::GetBoostWindow()
{
    int i = FindMatchingLoadOut();
    if (i < 0) {
        return 1.0f;
    }
    return m_loadOuts[i].m_boostWindow;
}

// 0x801A0C58
GameObject* IThink_WS_Lifter::FindWeightFor(GameObject* a_player, GameObject* a_partner)
{
    GameObject* object = GetObject(m_manager);
    if (object != 0 && object->GetType() == GOT_WS_MANAGER) {
        IThink_WS_Manager* manager = static_cast<IThink_WS_Manager*>(object->m_think);
        GameObject* held = manager->GetHeldWeight(a_partner);
        bool any = false;
        bool fits[LOADOUT_COUNT];
        for (int index = 0; index < ARRAY_SIZE(m_loadOuts); index++) {
            fits[index] = m_loadOuts[index].m_isLeft;
            if (fits[index]) {
                CheckLoadOutFits(index, fits[index]);
                if (fits[index]) {
                    any = true;
                }
            }
        }
        if (any) {
            for (int n = 0; n < ARRAY_SIZE(fits); n++) {
                int i = (n + m_hintLoadOut) % LOADOUT_COUNT;
                if (!fits[i]) {
                    continue;
                }
                // The end with fewer weights comes first
                if (m_weightCounts[0] < m_weightCounts[1]) {
                    if (held != 0) {
                        char letter = manager->GetLetter(held);
                        if (letter == m_loadOuts[i].m_side1[m_weightCounts[0]]) {
                            if (m_weightCounts[1] < (int)strlen(m_loadOuts[i].m_side2)) {
                                return manager->FindLyingWeight(m_loadOuts[i].m_side2[m_weightCounts[1]], a_player);
                            }
                            if (m_weightCounts[0] < (int)strlen(m_loadOuts[i].m_side1) - 1) {
                                return manager->FindLyingWeight(m_loadOuts[i].m_side1[m_weightCounts[0] + 1], a_player);
                            }
                            return 0;
                        }
                        return manager->FindLyingWeight(m_loadOuts[i].m_side1[m_weightCounts[0]], a_player);
                    }
                    return manager->FindLyingWeight(m_loadOuts[i].m_side1[m_weightCounts[0]], a_player);
                } else {
                    if (held != 0) {
                        char letter = manager->GetLetter(held);
                        if (letter == m_loadOuts[i].m_side2[m_weightCounts[1]]) {
                            if (m_weightCounts[0] < (int)strlen(m_loadOuts[i].m_side1)) {
                                return manager->FindLyingWeight(m_loadOuts[i].m_side1[m_weightCounts[0]], a_player);
                            }
                            if (m_weightCounts[1] < (int)strlen(m_loadOuts[i].m_side2) - 1) {
                                return manager->FindLyingWeight(m_loadOuts[i].m_side2[m_weightCounts[1] + 1], a_player);
                            }
                            return 0;
                        }
                        return manager->FindLyingWeight(m_loadOuts[i].m_side2[m_weightCounts[1]], a_player);
                    }
                    return manager->FindLyingWeight(m_loadOuts[i].m_side2[m_weightCounts[1]], a_player);
                }
            }
        }
    }
    return 0;
}

// 0x801A1034
GameObject* IThink_WS_Lifter::FindNextWeight(GameObject* a_player, int a_end)
{
    GameObject* object = GetObject(m_manager);
    if (object != 0 && object->GetType() == GOT_WS_MANAGER) {
        IThink_WS_Manager* manager = static_cast<IThink_WS_Manager*>(object->m_think);
        bool any = false;
        bool fits[LOADOUT_COUNT];
        for (int index = 0; index < ARRAY_SIZE(m_loadOuts); index++) {
            fits[index] = m_loadOuts[index].m_isLeft;
            if (fits[index]) {
                CheckLoadOutFits(index, fits[index]);
                if (fits[index]) {
                    any = true;
                }
            }
        }
        if (any) {
            for (int n = 0; n < ARRAY_SIZE(fits); n++) {
                int i = (n + m_hintLoadOut) % LOADOUT_COUNT;
                if (!fits[i]) {
                    continue;
                }
                if (a_end == 1) {
                    if (m_weightCounts[0] < (int)strlen(m_loadOuts[i].m_side1)) {
                        return manager->FindLyingWeight(m_loadOuts[i].m_side1[m_weightCounts[0]], a_player);
                    }
                    return 0;
                } else {
                    if (m_weightCounts[1] < (int)strlen(m_loadOuts[i].m_side2)) {
                        return manager->FindLyingWeight(m_loadOuts[i].m_side2[m_weightCounts[1]], a_player);
                    }
                    return 0;
                }
            }
        }
    }
    return 0;
}

// 0x801A12D8
int IThink_WS_Lifter::IsWeightWanted(GameObject* a_weight, int a_end)
{
    return CanTakeWeight(a_end, a_weight) != 0;
}

// 0x801A1314
void IThink_WS_Lifter::GetBarPositions(Vector3* a_end1, Vector3* a_end2,
                                       Vector3* a_bar)
{
    GameObject* object;
    IAnimate* anim;
    object = GetLifterObject();
    anim = object->m_animate;
    IHierarchy* shape = object->GetOrCreateHierarchy();
    float height = object->m_frame->modelling.pos.y;
    Vector3 first(0.0f, 0.0f, 0.0f);
    Vector3 second(0.0f, 0.0f, 0.0f);
    Vector3 centre(0.0f, 0.0f, 0.0f);

    int bone = shape->FindBoneId(m_barEndBone1);
    if (bone > -1) {
        Vector3 pos = anim->GetBonePosition(bone, false);
        first.x = pos.x;
        first.y = height;
        first.z = pos.z;
    }
    bone = shape->FindBoneId(m_barEndBone2);
    if (bone > -1) {
        Vector3 pos = anim->GetBonePosition(bone, false);
        second.x = pos.x;
        second.y = height;
        second.z = pos.z;
    }
    bone = shape->FindBoneId(m_barCentreBone);
    if (bone > -1) {
        Vector3 pos = anim->GetBonePosition(bone, false);
        centre.x = pos.x;
        centre.y = height;
        centre.z = pos.z;
    }

    Vector3 dir = first - second;
    float length = sqrtf(dir.LengthSquared());
    if (length > 1e-6f) {
        dir *= 1.0f / length;
    }

    float width = 0.0f;
    GameObject* manager = GetObject(m_manager);
    if (manager != 0 && manager->GetType() == GOT_WS_MANAGER) {
        width = static_cast<IThink_WS_Manager*>(manager->m_think)->m_settings.m_weightThickness;
    }

    *a_end1 = first;
    *a_end1 += dir * (width * m_weightCounts[0] + m_zoneRadius);
    *a_end2 = second;
    *a_end2 -= dir * (width * m_weightCounts[1] + m_zoneRadius);
    if (a_bar != 0) {
        *a_bar = centre;
    }
}

// 0x801A1738
void IThink_WS_Lifter::CallScript(const char* a_event)
{
    IScript* script = GetLifterObject()->m_script;
    if (script != 0) {
        if (gmCallScript::BeginObject(a_event, &script->m_table, script->GetUserObject(), true)) {
            gmCallScript::Thread()->m_user = (int)GetLifterObject();
            gmCallScript::End();
        }
    }
}

// 0x801A1968
void IThink_WS_Lifter::CallScript(const char* a_event, const char* a_first, const char* a_second)
{
    IScript* script = GetLifterObject()->m_script;
    if (script != 0) {
        if (gmCallScript::BeginObject(a_event, &script->m_table, script->GetUserObject(), true)) {
            gmCallScript::Thread()->m_user = (int)GetLifterObject();
            gmCallScript::AddParamString(a_first);
            gmCallScript::AddParamString(a_second);
            gmCallScript::End();
        }
    }
}

// 0x801A1C24
// WS_Lifter_SetLoadOut(index, firstEnd, secondEnd, difficulty = 1)
int gmfWS_Lifter_SetLoadOut(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(3);
    GM_CHECK_INT_PARAM(index, 0);
    GM_CHECK_STRING_PARAM(end0, 1);
    GM_CHECK_STRING_PARAM(end1, 2);
    float difficulty = a_thread->ParamFloat(3, 1.0f);
    IThink_WS_Lifter* lifter = GetWSLifter((GameObject*)a_thread->ThisUser_NoChecks());
    if (lifter == 0) {
        return GM_EXCEPTION;
    }
    if (index < 0 || index > ARRAY_SIZE(lifter->m_loadOuts) - 1) {
        return GM_EXCEPTION;
    }
    if (strlen(end0) > 4) {
        return GM_EXCEPTION;
    }
    if (strlen(end1) > 4) {
        return GM_EXCEPTION;
    }
    strcpy(lifter->m_loadOuts[index].m_side1, end0);
    strcpy(lifter->m_loadOuts[index].m_side2, end1);
    lifter->m_loadOuts[index].m_isLeft = true;
    lifter->m_loadOuts[index].m_boostWindow = 1.0f - difficulty;
    return GM_OK;
}

// 0x801A1E14
// WS_Lifter_GetLoadOutsRemaining()
int gmfWS_Lifter_GetLoadOutsRemaining(gmThread* a_thread)
{
    IThink_WS_Lifter* lifter = GetWSLifter((GameObject*)a_thread->ThisUser_NoChecks());
    if (lifter == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(CountLoadOutsLeft(lifter));
    return GM_OK;
}

// 0x801A1F80
// WS_Lifter_IsLoadOutPossible(index)
int gmfWS_Lifter_IsLoadOutPossible(gmThread* a_thread)
{
    IThink_WS_Lifter* lifter = GetWSLifter((GameObject*)a_thread->ThisUser_NoChecks());
    if (lifter == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(index, 0);
    // the script's index isn't checked: it can read past m_loadOuts
#if AVOID_UB
    if (index < 0 || index >= ARRAY_SIZE(lifter->m_loadOuts)) {
        return GM_EXCEPTION;
    }
#endif
    if (lifter->m_loadOuts[index].m_isLeft) {
        if (lifter->m_letters1[0] != 0) {
            int letterCount = strlen(lifter->m_letters1);
            if (letterCount <= (int)strlen(lifter->m_loadOuts[index].m_side1)) {
                for (int i = 0; i < letterCount; i++) {
                    if (lifter->m_letters1[i] != lifter->m_loadOuts[index].m_side1[i]) {
                        a_thread->PushInt(0);
                        return GM_OK;
                    }
                }
            } else {
                a_thread->PushInt(0);
                return GM_OK;
            }
        }
        if (lifter->m_letters2[0] != 0) {
            int letterCount = strlen(lifter->m_letters2);
            if (letterCount <= (int)strlen(lifter->m_loadOuts[index].m_side2)) {
                for (int i = 0; i < letterCount; i++) {
                    if (lifter->m_letters2[i] != lifter->m_loadOuts[index].m_side2[i]) {
                        a_thread->PushInt(0);
                        return GM_OK;
                    }
                }
            } else {
                a_thread->PushInt(0);
                return GM_OK;
            }
        }
        a_thread->PushInt(1);
        return GM_OK;
    }
    a_thread->PushInt(0);
    return GM_OK;
}

// 0x801A2278
// WS_Lifter_SetGameOver(over): despite the name, 1 has the bar cleared after lifts, as it is at
// the start; no script calls it
int gmfWS_Lifter_SetGameOver(gmThread* a_thread)
{
    IThink_WS_Lifter* lifter = GetWSLifter((GameObject*)a_thread->ThisUser_NoChecks());
    if (lifter == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(over, 0);
    lifter->m_clearsBarAfterLift = over == 1;
    return GM_OK;
}

gmFunctionEntry s_WS_LifterLib[] = {
    {"WS_Lifter_SetLoadOut", gmfWS_Lifter_SetLoadOut},
    {"WS_Lifter_GetLoadOutsRemaining", gmfWS_Lifter_GetLoadOutsRemaining},
    {"WS_Lifter_IsLoadOutPossible", gmfWS_Lifter_IsLoadOutPossible},
    {"WS_Lifter_SetGameOver", gmfWS_Lifter_SetGameOver},
};

// 0x801A235C
void BindWSLifterLib(gmMachine* a_machine)
{
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_WS_LifterLib, ARRAY_SIZE(s_WS_LifterLib));
}
