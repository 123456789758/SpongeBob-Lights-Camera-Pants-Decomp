// The file name is made up (the original's isn't known).
// IAnimate, an object's animation part: two animations on each set of bones (the newer fading in
// over the older), blended into the hierarchy, with the animations' events passed on to UV
// animations and scripts. Then the script functions for animations.
// The gmf functions' names are real (scripts); the other names are made up, and the functions whose
// purpose is unknown keep their address names.
#include "engine/objects/parts/Module.h"
#include "engine/macros.h"
#include "engine/animation/AnimControllerEntry.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/memory/EngineHeap.h"
#include "engine/files/ResourceSystem.h"
#include "game/rendering/MaterialManager.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>
#include <stdio.h>
#include <new>
#include <stdlib.h>
#include <string.h>

#pragma explicit_zero_data on
float s_minAnimWeight = 0.0f;
#pragma explicit_zero_data off
float s_maxAnimWeight = 1.0f;

// The scripts' type for AnimInstances
gmType GM_ANIMINSTANCE;

// 0x8002A758
IAnimate::~IAnimate() {}

// 0x8002A7D8
void IAnimate::Release() {
    RemoveAll();
    this->~IAnimate();
    MemFree(this);
}

// 0x8002A828
IAnimate* CreateIAnimate() {
    IAnimate* part = (IAnimate*)MemAlloc(sizeof(IAnimate), 0);
    new (part) IAnimate;
    return part;
}

// 0x8002A8C0
void IAnimate::Setup(GameObject* a_object, RpHAnimHierarchy* a_hierarchy, RpSkin* a_skin,
                     bool a_modelling) {
    SetOwner(a_object);
    SetHierarchy(a_hierarchy, a_skin, a_modelling);
    for (int i = 0; i < ARRAY_SIZE(m_playing[0]); i++) {
        m_playing[0][i] = 0;
        m_playing[1][i] = 0;
    }
}

// 0x8002A978
int IAnimate::GetAnimations(AnimInstance** a_out, int a_mask, int a_max) {
    int count = 0;
    for (int i = 0; a_mask != 0; a_mask >>= 1, i++) {
        if ((a_mask & 1) && m_playing[0][i] != 0) {
            a_out[count++] = m_playing[0][i];
            if (count == a_max) {
                return count;
            }
            if (m_playing[1][i] != 0) {
                a_out[count++] = m_playing[1][i];
                if (count == a_max) {
                    return count;
                }
            }
        }
    }
    return count;
}

// 0x8002A9F4
void IAnimate::StopAnimations(float a_time, int a_mask) {
    for (int i = 0; i < ARRAY_SIZE(m_playing[0]); i++) {
        for (int j = 0; j < ARRAY_SIZE(m_playing); j++) {
            AnimInstance* animation = m_playing[j][i];
            if (animation == 0) {
                break;
            }
            animation->m_blendOutTime = 0.001f + a_time;
            if (!(animation->m_flags & ANIM_CYCLE)) {
                animation->SetPhase(1.0f);
            }
        }
    }
    if (a_time < 0.01f) {
        Update(1.0f);
    }
}

// The set of bones an animation moves (the lowest bit of its mask)
static inline int GetBoneSet(unsigned int a_mask) {
    int set = 0;
    while (a_mask >>= 1) {
        set++;
    }
    return set;
}

// 0x8002AAB8
AnimInstance* IAnimate::PlayAnimation(AnimClip* a_animData, int a_unused, bool a_keepPhase) {
    int set = GetBoneSet(a_animData->m_boneMask);
    // Which slot to play it in: an empty one, or the fading one with the lowest weight
    float lowestWeight = 3.4028235e38f;
    int slot = -1;
    for (int i = 0; i < ARRAY_SIZE(m_playing); i++) {
        AnimInstance* current = m_playing[i][set];
        if (current == 0) {
            slot = i;
            break;
        }
        if (current->m_blendOutTime > 0.0f && (slot < 0 || current->m_weight < lowestWeight)) {
            slot = i;
            lowestWeight = current->m_weight;
        }
    }
    if (slot >= 0) {
        AnimInstance* animation = Play(a_animData, a_unused);
        if (animation == 0) {
            return 0;
        }
        float phase;
        if (slot > 0) {
            phase = m_playing[0][set]->GetPhase();
        } else {
            phase = -1.0f;
        }
        if (m_playing[slot][set] != 0) {
            Remove(m_playing[slot][set]);
            slot = -1;
            for (int i = 0; i < ARRAY_SIZE(m_playing); i++) {
                if (m_playing[i][set] == 0) {
                    slot = i;
                    break;
                }
            }
        }
        if (a_keepPhase && phase >= 0.0f) {
            animation->SetPhase(phase);
        }
        m_playing[slot][set] = animation;
        m_blendTime = 1.033335f;
        return animation;
    }
    return 0;
}

// 0x8002AC78
void IAnimate::SetMotionSpeed(float a_time, int a_mask) {
    for (int i = 0; a_mask != 0; a_mask >>= 1, i++) {
        if (a_mask & 1) {
            for (int j = 0; j < ARRAY_SIZE(m_playing); j++) {
                if (m_playing[j][i] == 0) {
                    break;
                }
                m_playing[j][i]->SetMotionSpeed(a_time);
            }
        }
    }
}

// 0x8002AD10
void IAnimate::SetSpeed(float a_speed, int a_mask) {
    for (int i = 0; a_mask != 0; a_mask >>= 1, i++) {
        if ((a_mask & 1) && m_playing[0][i] != 0) {
            m_playing[0][i]->m_speed = a_speed;
            if (m_playing[1][i] != 0) {
                m_playing[1][i]->m_speed = a_speed;
            }
        }
    }
}

// 0x8002AD50
bool IAnimate::IsDone() {
    if (m_controller != 0) {
        if (!m_controller->m_hasSet && IComponent::m_owner != 0 && !IComponent::m_owner->m_isLoaded) {
            return false;
        }
        return m_controller->IsSetLoaded();
    }
    return true;
}

// 0x8002ADB4
void IAnimate::Update(float a_dt) {
    AnimBlender::StepAnims(a_dt);
    if (m_limitsBlendRate) {
        const float step = 0.033335f;
        m_blendTime += a_dt;
        if (m_blendTime >= step) {
            m_blendTime = fmod(m_blendTime, step);
            m_isBlended = false;
        }
    } else {
        m_isBlended = false;
    }
}

// 0x8002AE48
bool IAnimate::ApplyPose() {
    if (!m_isBlended) {
        bool result = AnimBlender::ApplyPose();
        m_isBlended = true;
        // Moves the frames attached to bones to them
        IHierarchy* children = IComponent::m_owner->m_hierarchy;
        if (children != 0) {
            for (IHierarchy* child = children->GetFirstChild(); child != 0; child = child->GetNextSibling()) {
                if (child->m_boneFrame != 0 && AnimBlender::m_hierarchy->numNodes >= child->m_boneIndex) {
                    int index = child->m_boneIndex;
                    BoneMatrixCopy bone = *(BoneMatrixCopy*)&fn_8032C22C(AnimBlender::m_hierarchy)[index];
                    BoneMatrixCopy matrix = *(BoneMatrixCopy*)RwFrameGetLTM(IComponent::m_owner->m_frame);
                    RwMatrixTransform((RwMatrixTag*)&matrix, (RwMatrixTag*)&bone, 1);
                    child->m_boneFrame->modelling = *(RwMatrixTag*)&matrix;
                    RwFrameUpdateObjects(child->m_boneFrame);
                }
            }
        }
        return result;
    }
    return true;
}

// 0x8002B0CC
Vector3 IAnimate::GetBonePosition(int a_bone, bool a_local) {
    ApplyPose();
    //! @bug: lets through a_bone equal to the node count (one past the end), and negative ones.
    //! Nothing uses this: every bone the game asks for exists
#if AVOID_UB || FIX_BUGS
    if (a_bone >= 0 && AnimBlender::m_hierarchy->numNodes > a_bone)
#else
    if (AnimBlender::m_hierarchy->numNodes >= a_bone)
#endif
    {
        BoneMatrixCopy boneMatrix = *(BoneMatrixCopy*)&fn_8032C22C(AnimBlender::m_hierarchy)[a_bone];
        if (a_local) {
            return Vector3(boneMatrix.m_pos);
        }
        BoneMatrixCopy matrix = *(BoneMatrixCopy*)RwFrameGetLTM(IComponent::m_owner->m_frame);
        RwMatrixTransform((RwMatrixTag*)&matrix, (RwMatrixTag*)&boneMatrix, 1);
        return Vector3(matrix.m_pos);
    }
    if (a_local) {
        return Vector3(0.0f, 0.0f, 0.0f);
    }
    RwMatrixTag* ltm = RwFrameGetLTM(IComponent::m_owner->m_frame);
    return Vector3(ltm->pos);
}

// The vector's default constructor does nothing
inline Vector3::Vector3() {}

// 0x8002B2E4
BoneMatrix IAnimate::GetBoneMatrix(int a_bone, bool a_local) {
    ApplyPose();
    //! @bug: lets through a_bone equal to the node count (one past the end), and negative ones.
    //! Nothing uses this: every bone the game asks for exists
#if AVOID_UB || FIX_BUGS
    if (a_bone >= 0 && AnimBlender::m_hierarchy->numNodes > a_bone)
#else
    if (AnimBlender::m_hierarchy->numNodes >= a_bone)
#endif
    {
        BoneMatrixCopy boneMatrix = *(BoneMatrixCopy*)&fn_8032C22C(AnimBlender::m_hierarchy)[a_bone];
        if (a_local) {
            return boneMatrix;
        }
        BoneMatrixCopy matrix = *(BoneMatrixCopy*)RwFrameGetLTM(IComponent::m_owner->m_frame);
        RwMatrixTransform((RwMatrixTag*)&matrix, (RwMatrixTag*)&boneMatrix, 1);
        return matrix;
    }
    if (a_local) {
        return BoneMatrix(0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    }
    return *(BoneMatrixCopy*)RwFrameGetLTM(IComponent::m_owner->m_frame);
}

// 0x8002B66C
void IAnimate::OnAnimRemoved(AnimInstance* a_animation) {
    int set = GetBoneSet(a_animation->m_anim->m_boneMask);
    for (int i = 0; i < ARRAY_SIZE(m_playing); i++) {
        if (m_playing[i][set] == a_animation) {
            // The ones after it move down
            for (; i < ARRAY_SIZE(m_playing) - 1; i++) {
                m_playing[i][set] = m_playing[i + 1][set];
            }
            m_playing[1][set] = 0;
            break;
        }
    }
    if (m_controller != 0) {
        m_controller->OnAnimRemoved(a_animation);
    }
}

// Sets a UV animation's time from a frame number (at 30 a second)
static void SetUVAnimFrame(GameObject* a_object, const char* a_name, float a_time) {
    a_time = a_time * 0.033333335f;
    SetUVAnimTime(a_object->m_render->GetClump(), a_name, a_time);
}

// 0x8002B778
void IAnimate::OnAnimEvent(AnimInstance* a_animation, const char* a_event) {
    if (m_controller != 0) {
        m_controller->OnAnimEvent(a_animation, a_event);
    }
    // The UV animation events (not from animations that are fading out)
    if (strstr(a_event, "UVAnim") != 0 && IComponent::m_owner->m_render != 0 &&
        IComponent::m_owner->m_render->GetClump() != 0 && a_animation != 0 && a_animation->m_blendOutTime < 1e-6f) {
        if (strncmp(a_event, "PlayUVAnim", strlen("PlayUVAnim")) == 0) {
            const char* args = a_event + strlen("PlayUVAnim");
            if (*args != '(') {
                return;
            }
            char* end = strchr(args, ',');
            if (end == 0) {
                return;
            }
            *end = '\0';
            int loop = atoi(end + 1);
            PlayUVAnim(IComponent::m_owner->m_render->GetClump(), args + 1, loop > 0);
            *end = ',';
            return;
        }
        if (strncmp(a_event, "StopUVAnim", strlen("StopUVAnim")) == 0) {
            const char* args = a_event + strlen("StopUVAnim");
            if (*args != '(') {
                return;
            }
            char* end = strchr(args, ')');
            if (end == 0) {
                return;
            }
            *end = '\0';
            StopUVAnim(IComponent::m_owner->m_render->GetClump(), args + 1);
            *end = ')';
            return;
        }
        if (strncmp(a_event, "PauseUVAnim", strlen("PauseUVAnim")) == 0) {
            const char* args = a_event + strlen("PauseUVAnim");
            if (*args != '(') {
                return;
            }
            char* end = strchr(args, ')');
            if (end == 0) {
                return;
            }
            *end = '\0';
            PauseUVAnim(IComponent::m_owner->m_render->GetClump(), args + 1);
            *end = ')';
            return;
        }
        if (strncmp(a_event, "ResumeUVAnim", strlen("ResumeUVAnim")) == 0) {
            const char* args = a_event + strlen("ResumeUVAnim");
            if (*args != '(') {
                return;
            }
            char* end = strchr(args, ')');
            if (end == 0) {
                return;
            }
            *end = '\0';
            ResumeUVAnim(IComponent::m_owner->m_render->GetClump(), args + 1);
            *end = ')';
            return;
        }
        if (strncmp(a_event, "SetUVAnimTime", strlen("SetUVAnimTime")) == 0) {
            const char* args = a_event + strlen("SetUVAnimTime");
            if (*args != '(') {
                return;
            }
            char* end = strchr(args, ',');
            if (end == 0) {
                return;
            }
            *end = '\0';
            float time = atof(end + 1);
            SetUVAnimTime(IComponent::m_owner->m_render->GetClump(), args + 1, time);
            *end = ',';
            return;
        }
        if (strncmp(a_event, "SetUVAnimFrame", strlen("SetUVAnimFrame")) == 0) {
            const char* args = a_event + strlen("SetUVAnimFrame");
            if (*args != '(') {
                return;
            }
            char* end = strchr(args, ',');
            if (end == 0) {
                return;
            }
            *end = '\0';
            SetUVAnimFrame(IComponent::m_owner, args + 1, atof(end + 1));
            *end = ',';
            return;
        }
    }
    // Everything else goes to the object's script
    IScript* script = IComponent::m_owner->m_script;
    if (script != 0) {
        if (gmCallScript::BeginObject("OnAnimEvent", &script->m_table, script->GetUserObject(), false)) {
            gmCallScript::Thread()->m_user = (int)IComponent::m_owner;
            gmCallScript::AddParamString(a_event);
            gmCallScript::End();
        }
    }
}

// 0x8002BE34
// Finds the hierarchy among a frame's children
static RwFrame* FindHierarchyCallback(RwFrame* a_frame, void* a_data) {
    RpHAnimHierarchy* hierarchy = RpHAnimFrameGetHierarchy(a_frame);
    if (hierarchy == 0) {
        RwFrameForAllChildren(a_frame, FindHierarchyCallback, a_data);
        return a_frame;
    }
    *(RpHAnimHierarchy**)a_data = hierarchy;
    return 0;
}

// 0x8002BE98
RpHAnimHierarchy* GetClumpHierarchy(RpClump* a_clump) {
    RpHAnimHierarchy* hierarchy = 0;
    RwFrameForAllChildren(static_cast<RwFrame*>(a_clump->object.parent), FindHierarchyCallback, &hierarchy);
    return hierarchy;
}

// 0x8002BED4
static RpAtomic* SetHierarchyCallback(RpAtomic* a_atomic, void* a_hierarchy) {
    RpSkinAtomicSetHAnimHierarchy(a_atomic, (RpHAnimHierarchy*)a_hierarchy);
    return a_atomic;
}

// 0x8002BF04
bool SetClumpHierarchy(RpClump* a_clump, RpHAnimHierarchy* a_hierarchy) {
    RpClumpForAllAtomics(a_clump, SetHierarchyCallback, a_hierarchy);
    return true;
}

// 0x8002BF34
// Finds the skin of the first atomic that has a geometry
static RpAtomic* FindSkinCallback(RpAtomic* a_atomic, void* a_data) {
    RpGeometry* geometry = a_atomic->geometry;
    if (geometry != 0) {
        *(RpSkin**)a_data = RpSkinGeometryGetSkin(geometry);
        return 0;
    }
    return a_atomic;
}

// 0x8002BF78
RpSkin* GetClumpSkin(RpClump* a_clump) {
    RpSkin* skin = 0;
    RpClumpForAllAtomics(a_clump, FindSkinCallback, &skin);
    return skin;
}

// Stripped from the game: only its strings are left, so what it did is a guess
void PrintAnimEvent(float a_time, const char* a_name) {
    if (a_name == 0) {
        a_name = "";
    }
    printf("%f %s\n", a_time, a_name);
}

// Named after their script functions (real); the gmf prefix is made up

// 0x8002BFB0
// CanAnimate(): whether the object has an animation part
int gmfCanAnimate(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object->m_animate != 0) {
        a_thread->PushInt(1);
    }
    return GM_OK;
}

static inline int GetFlagParam(gmThread* a_thread, int a_param, int a_default) {
    return a_thread->ParamInt(a_param, a_default);
}

static inline IAnimate* GetAnimatePart(GameObject* a_object) {
    IAnimate* animate = a_object->m_animate;
    return animate;
}

// 0x8002C00C
// PlayAnimation(name, stopOthers = 1, cycle = 1, blendIn = 0.1, blendOut = 0, weight = 1): returns
// the AnimInstance
int gmfPlayAnimation(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    int stopOthers = GetFlagParam(a_thread, 1, 1);
    int cycle = GetFlagParam(a_thread, 2, 1);
    float blendIn = a_thread->ParamFloat(3, 0.1f);
    float blendOut = a_thread->ParamFloat(4, 0.0f);
    float weight = a_thread->ParamFloat(5, 1.0f);
    ResourceFile* resource = FindResource(name);
    if (resource != 0) {
        AnimClip* animData = static_cast<AnimClip*>(resource->GetData());
        IAnimate* animate = GetAnimatePart(object);
        if (animate != 0 && animData != 0) {
            if (stopOthers) {
                animate->StopAnimations(0.1f, animData->m_boneMask);
            }
            AnimInstance* animation = animate->PlayAnimation(animData, -1, true);
            if (animation != 0) {
                animation->m_blendInTime = blendIn;
                animation->m_blendOutTime = blendOut;
                animation->m_targetWeight = Clamp(weight, s_minAnimWeight, s_maxAnimWeight);
                if (cycle) {
                    animation->m_flags |= ANIM_CYCLE;
                }
                a_thread->PushUser(animation->GetUserObject());
                return GM_OK;
            }
        }
    }
    return GM_EXCEPTION;
}

// 0x8002C30C
// StopAnimations(time = 0.1): fades all the object's animations out
int gmfStopAnimations(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    float time = a_thread->ParamFloat(0, 0.1f);
    IAnimate* animate = object->m_animate;
    if (animate != 0) {
        animate->StopAnimations(time, BONE_SET_ALL);
        a_thread->PushInt(1);
    }
    return GM_OK;
}

// 0x8002C404
// SetThinkWhenVisible(on = 1)
int gmfSetThinkWhenVisible(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    int on = a_thread->ParamInt(0, 1);
    IAnimate* animate = object->m_animate;
    if (animate != 0) {
        if (on) {
            animate->IThink::m_updateFlags |= UPDATE_IF_DRAWN;
        } else {
            animate->IThink::m_updateFlags &= ~UPDATE_IF_DRAWN;
        }
    }
    return GM_OK;
}

gmFunctionEntry s_animationLib[] = {
    {"CanAnimate", gmfCanAnimate},
    {"PlayAnimation", gmfPlayAnimation},
    {"StopAnimations", gmfStopAnimations},
    {"SetThinkWhenVisible", gmfSetThinkWhenVisible},
};

// The script functions of AnimInstances (real)

// 0x8002C48C
// The script object is being destroyed: its AnimInstance forgets it
static void AnimInstanceUserDestroyed(gmMachine* a_machine, gmUserObject* a_object, gmuint32 a_mark) {
    if (a_object->m_user == 0) {
        return;
    }
    static_cast<AnimInstance*>(a_object->m_user)->m_userObject = 0;
}

// 0x8002C4A4
// IsValid()
int gmfAnimInstanceIsValid(gmThread* a_thread) {
    AnimInstance* animation = (AnimInstance*)a_thread->ThisUserCheckType(GM_ANIMINSTANCE);
    if (animation != 0) {
        a_thread->PushInt(1);
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x8002C55C
// GetTime()
int gmfAnimInstanceGetTime(gmThread* a_thread) {
    AnimInstance* animation = (AnimInstance*)a_thread->ThisUserCheckType(GM_ANIMINSTANCE);
    if (animation != 0) {
        a_thread->PushFloat(animation->m_time);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8002C5EC
// GetDuration()
int gmfAnimInstanceGetDuration(gmThread* a_thread) {
    AnimInstance* animation = (AnimInstance*)a_thread->ThisUserCheckType(GM_ANIMINSTANCE);
    if (animation != 0) {
        a_thread->PushFloat(animation->m_anim->m_duration);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8002C680
// Stop()
int gmfAnimInstanceStop(gmThread* a_thread) {
    AnimInstance* animation = (AnimInstance*)a_thread->ThisUserCheckType(GM_ANIMINSTANCE);
    if (animation != 0) {
        animation->SetPhase(1.0f);
        animation->m_blendOutTime = 0.0001f;
        return GM_OK;
    }
    return GM_OK;
}

// 0x8002C704
// SetSpeed(speed = 1)
int gmfAnimInstanceSetSpeed(gmThread* a_thread) {
    AnimInstance* animation = (AnimInstance*)a_thread->ThisUserCheckType(GM_ANIMINSTANCE);
    float speed = a_thread->ParamFloat(0, 1.0f);
    if (animation != 0) {
        animation->m_speed = speed;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8002C7D0
// SetProgress(phase = 0)
int gmfAnimInstanceSetProgress(gmThread* a_thread) {
    AnimInstance* animation = (AnimInstance*)a_thread->ThisUserCheckType(GM_ANIMINSTANCE);
    float phase = a_thread->ParamFloat(0, 0.0f);
    if (animation != 0) {
        animation->SetPhase(phase);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8002C8B0
// SetCycle(on = 1)
int gmfAnimInstanceSetCycle(gmThread* a_thread) {
    AnimInstance* animation = (AnimInstance*)a_thread->ThisUserCheckType(GM_ANIMINSTANCE);
    int on = a_thread->ParamInt(0, 1);
    if (animation != 0) {
        if (on) {
            animation->m_flags |= ANIM_CYCLE;
        } else {
            animation->m_flags &= ~ANIM_CYCLE;
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8002C968
// SetReverse(on = 1)
int gmfAnimInstanceSetReverse(gmThread* a_thread) {
    AnimInstance* animation = (AnimInstance*)a_thread->ThisUserCheckType(GM_ANIMINSTANCE);
    int on = a_thread->ParamInt(0, 1);
    if (animation != 0) {
        if (on) {
            animation->m_flags |= ANIM_REVERSE;
        } else {
            animation->m_flags &= ~ANIM_REVERSE;
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8002CA20
// SetRootRotation(on = 1)
int gmfAnimInstanceSetRootRotation(gmThread* a_thread) {
    AnimInstance* animation = (AnimInstance*)a_thread->ThisUserCheckType(GM_ANIMINSTANCE);
    int on = a_thread->ParamInt(0, 1);
    if (animation != 0) {
        if (on) {
            animation->m_flags &= ~ANIM_UNK100;
        } else {
            animation->m_flags |= ANIM_UNK100;
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8002CAD8
// SetBlendOutAfter(on = 1)
int gmfAnimInstanceSetBlendOutAfter(gmThread* a_thread) {
    AnimInstance* animation = (AnimInstance*)a_thread->ThisUserCheckType(GM_ANIMINSTANCE);
    int on = a_thread->ParamInt(0, 1);
    if (animation != 0) {
        if (on) {
            animation->m_flags |= ANIM_BLEND_OUT_AFTER;
        } else {
            animation->m_flags &= ~ANIM_BLEND_OUT_AFTER;
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8002CB90
// SetTarget(weight = 1, blendIn = 0.1, blendOut = 0)
int gmfAnimInstanceSetTarget(gmThread* a_thread) {
    AnimInstance* animation = (AnimInstance*)a_thread->ThisUserCheckType(GM_ANIMINSTANCE);
    float weight = a_thread->ParamFloat(0, 1.0f);
    float blendIn = a_thread->ParamFloat(1, 0.1f);
    float blendOut = a_thread->ParamFloat(2, 0.0f);
    if (animation != 0) {
        animation->m_targetWeight = Clamp(weight, s_minAnimWeight, s_maxAnimWeight);
        animation->m_blendInTime = blendIn;
        animation->m_blendOutTime = blendOut;
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8002CD48
// SetEvents(on = 0)
int gmfAnimInstanceSetEvents(gmThread* a_thread) {
    AnimInstance* animation = (AnimInstance*)a_thread->ThisUserCheckType(GM_ANIMINSTANCE);
    int on = a_thread->ParamInt(0, 0);
    if (animation != 0) {
        if (!on) {
            animation->m_flags |= ANIM_NO_EVENTS;
        } else {
            animation->m_flags &= ~ANIM_NO_EVENTS;
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

gmFunctionEntry s_animInstanceLib[] = {
    {"IsValid", gmfAnimInstanceIsValid},
    {"GetTime", gmfAnimInstanceGetTime},
    {"GetDuration", gmfAnimInstanceGetDuration},
    {"Stop", gmfAnimInstanceStop},
    {"SetSpeed", gmfAnimInstanceSetSpeed},
    {"SetProgress", gmfAnimInstanceSetProgress},
    {"SetCycle", gmfAnimInstanceSetCycle},
    {"SetReverse", gmfAnimInstanceSetReverse},
    {"SetRootRotation", gmfAnimInstanceSetRootRotation},
    {"SetBlendOutAfter", gmfAnimInstanceSetBlendOutAfter},
    {"SetTarget", gmfAnimInstanceSetTarget},
    {"SetEvents", gmfAnimInstanceSetEvents},
};

// 0x8002CE00
void BindAnimInstanceLib(gmMachine* a_machine, int a_type) {
    a_machine->RegisterTypeLibrary(a_type, s_animationLib, ARRAY_SIZE(s_animationLib));
    GM_ANIMINSTANCE = a_machine->CreateUserType("AnimInstance");
    a_machine->RegisterUserCallbacks(GM_ANIMINSTANCE, 0, AnimInstanceUserDestroyed, 0);
    a_machine->RegisterTypeLibrary(GM_ANIMINSTANCE, s_animInstanceLib, ARRAY_SIZE(s_animInstanceLib));
}
