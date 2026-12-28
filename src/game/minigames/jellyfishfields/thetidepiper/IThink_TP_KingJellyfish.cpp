// The Tide Piper: King Jellyfish: during its sentinel hover it wanders, goes for the best player,
// knocks down those in reach and saves the jellyfish near it. With the scripts' functions.
// The file name is made up (the original's isn't known). The script parts of the gmf names are
// real; the other names are made up.
#include "game/minigames/jellyfishfields/thetidepiper/IThink_TP_KingJellyfish.h"
#include "game/system/SBLevel.h"
#include "game/system/SBZone.h"
#include "game/minigames/jellyfishfields/thetidepiper/IThink_TP_Player.h"
#include "game/minigames/jellyfishfields/thetidepiper/IThink_Jellyfish.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/world/World.h"
#include "engine/memory/EngineHeap.h"
#include "game/system/CallScriptFunction.h"
#include "game/UnlockIds.h"
#include "game/system/GameObjectType.h"
#include "engine/macros.h"
#include "gmCallScript.h"
#include "engine/math/Vector3Normalize.h"

extern "C" RwFrame* RwFrameTransform(RwFrame* frame, const RwMatrixTag* matrix, int combine);

void TP_NameKingJellyfishAnims(void* a_data);

inline Vector3::Vector3() {}

static inline void CopyVector(Vector3* a_result, const RwV3d* a_vector)
{
    a_result->x = a_vector->x;
    a_result->y = a_vector->y;
    a_result->z = a_vector->z;
}

// 0x802B8354
IThink_TP_KingJellyfish::~IThink_TP_KingJellyfish()
{
}

inline IThink_TP_KingJellyfish::IThink_TP_KingJellyfish()
{
    m_animController.m_setupCallback = TP_NameKingJellyfishAnims;
    m_animController.m_eventCallback = OnAnimControlEvent;
    m_animController.m_owner = (AnimControllerOwner*)this;
    m_animController.Reset();
    m_placeTime = 0.0f;
    m_cooldownTime = 0.0f;
    m_isScripted = false;
    unk1E8 = 0;
    m_destination.z = 0.0f;
    m_destination.y = 0.0f;
    m_destination.x = 0.0f;
    m_isSentinel = false;
    m_isLeaving = false;
    m_canZap = true;
    m_isZapping = false;
    m_stayTime = 0.0f;
}

// 0x802B83BC
IThink_TP_KingJellyfish* CreateIThink_TP_KingJellyfish(GameObject* a_object, ObjectData* a_data)
{
    IThink_TP_KingJellyfish* part = (IThink_TP_KingJellyfish*)MemAlloc(sizeof(IThink_TP_KingJellyfish), 0);
    new (part) IThink_TP_KingJellyfish;
    part->SetOwner(a_object);
    LoadAnimControlData(part, a_data);
    BindTPKingJellyfishLib(g_scriptMachine);
    return part;
}

// 0x802B84CC
void IThink_TP_KingJellyfish::Update(float a_dt)
{
    if (m_anims[0].m_anim == 0) {
        m_animController.BeginUpdate(GetKing()->m_animate);
        m_anims[0].m_weight = 1.0f;
        m_animController.EndUpdate();
    } else {
        if (m_anims[1].m_lastWeight > 0.0f) {
            float phase = m_anims[1].m_blend != 0 ? m_anims[1].m_blend->GetPhase() : 0.0f;
            if (phase < 0.99f) {
                SetWeights(-1.0f, 1.0f, -1.0f);
            } else {
                SetWeights(-1.0f, -1.0f, 1.0f);
                m_isZapping = false;
            }
        } else if (m_stayTime > 0.0) {
            SetWeights(-1.0f, -1.0f, 1.0f);
        } else {
            SetWeights(1.0f, -1.0f, -1.0f);
        }
        if (m_isScripted) {
            StepScripted(a_dt);
        } else {
            IMoveBiPed* mover = static_cast<IMoveBiPed*>(GetKing()->m_move);
            Bob(a_dt, mover);
            if (m_isSentinel) {
                Hunt(a_dt, mover);
            } else if (m_isLeaving && !(mover->GetFlags() & MOVE_STATE_TO_TARGET)) {
                mover->SetFlags(0);
                CallScriptFunction(GetKing(), "OnReachedEndHoverTarget");
                m_isLeaving = false;
            }
            IThink_AnimControl::Update(a_dt);
        }
    }
}

// 0x802B86A0
void IThink_TP_KingJellyfish::Release()
{
    this->~IThink_TP_KingJellyfish();
    MemFree(this);
}

// 0x802B86E4
bool IThink_TP_KingJellyfish::Activate()
{
    IThink_AnimControl::Activate();
    TPKingJellyfish* king = GetKing();
    GetObjectPosition(&m_hoverStart, king->m_hoverStartName);
    GetObjectPosition(&m_hoverEnd, king->m_hoverEndName);
    RwV3d back;
    if (GetObjectPosition(&back, king->m_boundBackName)) {
        m_boundBackX = back.x;
        m_boundBackZ = back.z;
    }
    RwV3d front;
    if (GetObjectPosition(&front, king->m_boundFrontName)) {
        m_boundFrontX = front.x;
        m_boundFrontZ = front.z;
    }
    GetKing()->m_move->SetScriptFlags(MOVE_OPT_STOP_AT_TARGET);
    Matrix matrix = king->GetMatrix();
    m_hoverStart.y += king->m_hoverHeight;
    matrix.pos = m_hoverStart;
    matrix.flags &= ~MATRIX_IDENTITY;
    RwFrameTransform(king->m_frame, &matrix, 0);
    m_bobAngle = 0.0f;
    return true;
}

void IThink_TP_KingJellyfish::PickRandomPlace(float* a_x, float* a_z)
{
    *a_x = RandRange(m_boundFrontX, m_boundBackX);
    *a_z = RandRange(m_boundFrontZ, m_boundBackZ);
}

// 0x802B888C
void TP_NameKingJellyfishAnims(void* a_data)
{
    NameAnimControlAnims(a_data);
    IThink_TP_KingJellyfish* part = (IThink_TP_KingJellyfish*)a_data;
    part->m_anims[1].m_blendInTime = 0.0f;
    part->m_anims[1].m_flags = ANIM_BLEND_OUT_AFTER;
    part->m_anims[1].m_blendOutTime = 0.4f;
}

// 0x802B88D0
void IThink_TP_KingJellyfish::Bob(float a_dt, IMoveBiPed* a_mover)
{
    TPKingJellyfish* king = GetKing();
    m_bobAngle += king->m_bobSpeed * a_dt;
    m_bobAngle = fmod(m_bobAngle, 6.3f);
    float height = king->m_bobHeight * (float)cos(m_bobAngle);
    Vector3 step(0.0f, height, 0.0f);
    float currentHeight = GetKing()->m_frame->modelling.pos.y;
    step.y += m_hoverStart.y;
    step.y -= currentHeight;
    a_mover->MoveBy(&step, false);
}

// A piper's score. a_offset (made a unit vector) goes from it to the King
static inline float ScorePiper(float a_score, const TPKingJellyfish* a_king, Vector3& a_offset,
                               const Vector3& a_itsFacing, const Vector3& a_facing)
{
    float len = SetUnitLength(a_offset);
    a_score -= a_king->m_piperDistWeight * len;
    a_score += a_king->m_piperFacingWeight * Dot(a_offset, a_itsFacing);
    a_score -= a_king->m_piperKingFacingWeight * Dot(a_offset, a_facing);
    return a_score;
}

// A netter's: higher the more jellyfish it holds
static inline float ScoreNetter(float a_score, const TPKingJellyfish* a_king, const IThink_TP_Player* a_netter,
                                Vector3& a_offset, const Vector3& a_itsFacing, const Vector3& a_facing)
{
    if (a_netter->m_jellyfishCaught > 0) {
        a_score += a_king->m_netterPerJellyfishWeight * a_netter->m_jellyfishCaught + a_king->m_netterCaughtWeight;
    }
    float len = SetUnitLength(a_offset);
    a_score += a_king->m_netterDistWeight * len;
    a_score += a_king->m_netterFacingWeight * Dot(a_offset, a_itsFacing);
    a_score += a_king->m_netterKingFacingWeight * Dot(a_offset, a_facing);
    return a_score;
}

// 0x802B8994
void IThink_TP_KingJellyfish::Hunt(float a_dt, IMoveBiPed* a_mover)
{
    GameObject* base = GetKing();
    SBLevel* world = (SBLevel*)base->m_world;
    TPKingJellyfish* king = (TPKingJellyfish*)base;
    if (m_stayTime > 0.0f) {
        m_stayTime -= a_dt;
        king->m_move->SetFlags(0);
        return;
    }
    Vector3 position(king->m_frame->modelling.pos);
    Vector3 facing(king->m_frame->modelling.at);
    SetUnitLength(facing);
    if (!m_canZap) {
        m_cooldownTime += a_dt;
        if (m_cooldownTime > king->m_zapCooldown) {
            m_cooldownTime = 0.0f;
            m_canZap = true;
        }
    }
    if (!m_canZap || !(a_mover->GetFlags() & MOVE_STATE_TO_TARGET)) {
        m_placeTime += a_dt;
        if (m_placeTime > king->m_placePeriod) {
            m_placeTime = 0.0f;
            float placeX, placeZ;
            PickRandomPlace(&placeX, &placeZ);
            m_destination = Vector3(placeX, position.y, placeZ);
            a_mover->SetTarget(&m_destination);
            a_mover->SetFlags(MOVE_STATE_TO_TARGET);
        }
    } else if (a_mover->GetFlags() & MOVE_STATE_TO_TARGET) {
        if (m_canZap) {
            GameObjectHandle bestHandle;
            float best = -100000.0f;
            for (int i = 0; i < world->m_playerObjects.m_size; i++) {
                GameObjectHandle handle = world->m_playerObjects[i];
                GameObject* other = GetObject(handle);
                if (king != 0) {  // tests king, not other (no effect: players are never removed)
                    Vector3 otherFacing(other->m_frame->modelling.at);
                    Vector3 otherPosition(other->m_frame->modelling.pos);
                    SetUnitLength(otherFacing);
                    Vector3 offset(position.x - otherPosition.x, otherPosition.y - otherPosition.y,
                                   position.z - otherPosition.z);
                    if (Length(offset) <= king->m_targetRange) {
                        IThink_TP_Player* player = (IThink_TP_Player*)other->m_think;
                        if (player != 0 && !player->m_isKnockedDown && !player->m_isZapped) {
                            if (Length(offset) <= king->m_zapRadius) {
                                a_mover->SetFlags(0);
                                Zap(king, other);
                            } else {
                                float score = 0.0f;
                                if (player->m_isPiper != 0) {
                                    if (handle == m_target) {
                                        score += king->m_sameTargetWeight;
                                    }
                                    score = ScorePiper(score, king, offset, otherFacing, facing);
                                } else {
                                    if (handle == m_target) {
                                        score += king->m_sameTargetWeight;
                                    }
                                    score = ScoreNetter(score, king, player, offset, otherFacing, facing);
                                }
                                if (score > best) {
                                    best = score;
                                    bestHandle = handle;
                                }
                            }
                        }
                    }
                }
            }
            if (bestHandle.m_value != 0) {
                m_target.m_value = bestHandle.m_value;
                GameObject* target = GetObject(m_target);
                if (target != 0) {
                    CopyVector(&m_destination, &target->m_frame->modelling.pos);
                    a_mover->SetTarget(&m_destination);
                    a_mover->SetFlags(MOVE_STATE_TO_TARGET);
                } else {
                    a_mover->SetFlags(0);
                }
            }
        }
        for (int i = 0; i < world->m_jellyfish.m_size; i++) {
            GameObjectHandle handle = world->m_jellyfish[i];
            GameObject* other = GetObject(handle);
            if (other != 0) {
                IThink_Jellyfish* jellyfish = (IThink_Jellyfish*)other->m_think;
                if (jellyfish != 0 && (jellyfish->m_state == TP_JELLYFISH_SWARMING ||
                                       jellyfish->m_state == TP_JELLYFISH_WANDERING)) {
                    Vector3 otherPosition(other->m_frame->modelling.pos);
                    Vector3 offset(position.x - otherPosition.x, otherPosition.y - otherPosition.y,
                                   position.z - otherPosition.z);
                    if (Length(offset) <= king->m_saveRadius) {
                        TP_KingCallWithObject(king, "OnSave", other);
                        CallScriptFunction(other, "OnSavedByKing");
                    }
                }
            }
        }
    }
}

// 0x802B9650
void IThink_TP_KingJellyfish::Zap(TPKingJellyfish* a_king, GameObject* a_target)
{
    m_isZapping = true;
    SetWeights(-1.0f, 1.0f, -1.0f);
    m_canZap = false;
    ((IThink_TP_Player*)a_target->m_think)->KnockDown();
    TP_KingCallWithObject(a_king, "OnZap", a_target);
    CallScriptFunction(a_target, "OnZappedByKing");
    m_stayTime = GetKing()->m_zapStayTime;
}

// 0x802B96F0
// Leftover: nothing for it to do while a script has it
void IThink_TP_KingJellyfish::StepScripted(float a_dt)
{
}

// 0x802B96F4
bool IThink_TP_KingJellyfish::GetObjectPosition(RwV3d* a_position, const char* a_name)
{
    GameObject* object = GetKing()->m_world->FindObject(a_name);
    if (object != 0) {
        *a_position = object->m_frame->modelling.pos;
        return true;
    }
    return false;
}

static inline IThink_TP_KingJellyfish* GetKingPart(GameObject* a_object)
{
    if (a_object != 0 && a_object->GetType() == GOT_TP_KING_JELLYFISH) {
        return static_cast<IThink_TP_KingJellyfish*>(a_object->m_think);
    }
    return 0;
}

// 0x802B975C
// TP_KingJellyfishSetScriptedState(on): no script calls it
int gmfTP_KingJellyfishSetScriptedState(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(on, 0);
    IThink_TP_KingJellyfish* part = GetKingPart((GameObject*)a_thread->ThisUser_NoChecks());
    if (part == 0) {
        return GM_EXCEPTION;
    }
    if ((on != 0) != part->m_isScripted) {
        part->GetKing()->m_move->SetFlags(0);
        part->m_isScripted = on != 0;
    }
    return GM_OK;
}

// 0x802B9860
// TP_StartSentinelHover()
int gmfTP_StartSentinelHover(gmThread* a_thread)
{
    IThink_TP_KingJellyfish* part;
    IMoveBiPed* mover;
    GameObject* object;
    object = (GameObject*)a_thread->ThisUser_NoChecks();
    part = GetKingPart(object);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    float placeX, placeZ;
    part->PickRandomPlace(&placeX, &placeZ);
    mover = static_cast<IMoveBiPed*>(part->GetKing()->m_move);
    Vector3 position(placeX, part->GetKing()->m_frame->modelling.pos.y, placeZ);
    mover->SetTarget(&position);
    mover->SetFlags(MOVE_STATE_TO_TARGET);
    part->m_isSentinel = true;
    return GM_OK;
}

// 0x802B9A00
// TP_EndSentinelHover()
int gmfTP_EndSentinelHover(gmThread* a_thread)
{
    IThink_TP_KingJellyfish* part;
    IMoveBiPed* mover;
    GameObject* object;
    object = (GameObject*)a_thread->ThisUser_NoChecks();
    part = GetKingPart(object);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    mover = static_cast<IMoveBiPed*>(part->GetKing()->m_move);
    mover->SetTarget((const Vector3*)&part->m_hoverEnd);
    mover->SetFlags(MOVE_STATE_TO_TARGET);
    part->m_isSentinel = false;
    part->m_isLeaving = true;
    return GM_OK;
}

// 0x802B9AD4
// TP_IsSentinel(): no script calls it
int gmfTP_IsSentinel(gmThread* a_thread)
{
    IThink_TP_KingJellyfish* part = GetKingPart((GameObject*)a_thread->ThisUser_NoChecks());
    if (part == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(part->m_isSentinel != 0);
    return GM_OK;
}

// 0x802B9BA4
void BindTPKingJellyfishLib(gmMachine* a_machine)
{
    a_machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_TP_KingJellyfishLib, ARRAY_SIZE(s_TP_KingJellyfishLib));
}

gmFunctionEntry s_TP_KingJellyfishLib[] = {
    {"TP_KingJellyfishSetScriptedState", gmfTP_KingJellyfishSetScriptedState},
    {"TP_StartSentinelHover", gmfTP_StartSentinelHover},
    {"TP_EndSentinelHover", gmfTP_EndSentinelHover},
    {"TP_IsSentinel", gmfTP_IsSentinel},
};
