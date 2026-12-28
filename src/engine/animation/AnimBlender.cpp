// The file name is made up (the original's isn't known).
// Releasing the shared animations (AnimClip.cpp), and the animation blender: a list of
// animations, each on its own interpolator, blended by weight into a hierarchy, with the root's
// translation kept, cleared or eased back in. The names are made up, apart from RenderWare's
// functions.
#include "engine/animation/AnimBlender.h"
#include "engine/memory/EngineHeap.h"
#include "engine/physics/Transform.h"
#include "engine/util/LinkList.h"
#include "engine/math/VectorSet.h"

// The vector's default constructor does nothing
inline Vector3::Vector3() {}

// 0x8001BE4C
void ReleaseAnimClip(AnimClip* a_clip) {
    if (--a_clip->m_refCount == 0) {
        a_clip->~AnimClip();
        MemFree(a_clip);
    }
}

// 0x8001BECC
void AnimEventList::Clear() {
    if (m_data != 0) {
        for (unsigned int i = 0; i < m_size; i++) {
            (&m_data[i])->~AnimEvent();
        }
        operator delete[](m_data);
        m_data = 0;
    }
    m_capacity = 0;
    m_size = 0;
}

// 0x8001BF64
AnimBlender::AnimBlender() {
    m_rootFlags = 0;
    m_heldRootPos.x = m_heldRootPos.y = m_heldRootPos.z = 0.0f;
    m_easeBack = 0.0f;
    m_rootPos.x = m_rootPos.y = m_rootPos.z = 0.0f;
    m_bindPose = 0;
    m_keyFrameType = 0;
}

// 0x8001BFB0
AnimBlender::~AnimBlender() {
    RemoveAll();
    if (m_bindPose != 0) {
        MemFree(m_bindPose);
    }
}

// 0x8001C01C
void AnimBlender::SetHierarchy(RpHAnimHierarchy* a_hierarchy, RpSkin* a_skin, bool a_modelling) {
    m_hierarchy = a_hierarchy;
    RtAnimInterpolatorSetKeyFrameCallBacks(m_hierarchy->interpolator, 1);
    // RenderWare's hierarchy flags: 0x1000 has it write the frames' modelling matrices, 0x4000 keeps the bone
    // matrices in the model's own space, and 0x7000 clears those and 0x2000 (write the frames' LTMs)
    unsigned int flags = m_hierarchy->flags & ~0x7000;
    m_hierarchy->flags = a_modelling ? flags | 0x1000 : flags | 0x4000;
    if (a_modelling) {
        fn_8032C154(m_hierarchy);
    }
    if (a_skin != 0) {
        m_bindPose = (Transform*)MemAlloc(a_hierarchy->numNodes * sizeof(Transform), 0);
        Transform* bindPose = m_bindPose;
        for (int i = 0; i < a_hierarchy->numNodes; i++) {
            const Transform* bone = &RpSkinGetSkinToBoneMatrices(a_skin)[i];
            RwMatrixInvert(&bindPose[i], bone);
        }
    }
}

// What an event callback needs: the blender and the animation
struct AnimEventContext {
    /* 0x00 */ AnimBlender* m_blender;
    /* 0x04 */ AnimInstance* m_anim;
};

// 0x8001C0EC
void OnBlenderEvent(const char* a_event, void* a_data) {
    AnimEventContext* context = (AnimEventContext*)a_data;
    context->m_blender->OnAnimEvent(context->m_anim, a_event);
}

// 0x8001C124
bool AnimBlender::StepAnims(float a_dt) {
    AnimEventContext context;
    context.m_blender = this;
    ListIterator<AnimInstance> it(&m_anims);
    while (it.IsValid()) {
        AnimInstance* anim = *it;
        ++it;
        if (!anim->Update(a_dt)) {
            Remove(anim);
        } else {
            context.m_anim = anim;
            anim->SendEvents(OnBlenderEvent, &context);
        }
    }
    return true;
}

// The weights so far
struct WeightSum {
    WeightSum() { m_total = 0.0f; }
    // Adds one; returns the share of the sum it has
    float Add(float a_weight) {
        float sum = m_total + a_weight;
        float alpha = 1.0f;
        if (m_total > 0.0f) {
            alpha = a_weight / sum;
        }
        m_total = sum;
        return alpha;
    }

    /* 0x00 */ float m_total;
};

// 0x8001C1EC
bool AnimBlender::ApplyPose() {
    if (IsEmpty(&m_anims) && m_bindPose != 0) {
        Transform* matrix = fn_8032C22C(m_hierarchy);
        for (int i = 0; i < m_hierarchy->numNodes; i++) {
            *matrix = m_bindPose[i];
            matrix++;
        }
        return true;
    }
    WeightSum total;
    ListIterator<AnimInstance> it(&m_anims);
    for (; it.IsValid(); ++it) {
        AnimInstance* anim = *it;
        anim->UpdateInterpolator();
        float alpha = total.Add(anim->m_weight);
        if (alpha > 0.99f) {
            RtAnimInterpolatorCopy(m_hierarchy->interpolator, anim->m_interpolator);
        } else {
            RtAnimInterpolatorBlend(m_hierarchy->interpolator, m_hierarchy->interpolator, anim->m_interpolator, alpha);
        }
    }
    if (m_hierarchy->numNodes >= 1) {
        RpHAnimInterpFrame* frame = (RpHAnimInterpFrame*)m_hierarchy->interpolator->GetFrame(1);
        // The translation, copied as a vector
        m_rootPos = *(const RwV3d*)&frame->translationX;
        m_rootRotX = frame->rotationX;
        m_rootRotY = frame->rotationY;
        m_rootRotZ = frame->rotationZ;
        m_rootRotW = frame->rotationW;
        if (m_rootFlags & ROOT_STILL) {
            if (m_rootFlags & ROOT_HELD) {
                frame->translationX = m_heldRootPos.x;
                frame->translationY = m_heldRootPos.y;
                frame->translationZ = m_heldRootPos.z;
                m_easeBack = 1.0f;
            } else {
                frame->translationX = 0.0f;
                frame->translationY = 0.0f;
                frame->translationZ = 0.0f;
            }
        } else if (m_easeBack > 0.001f) {
            // Ease the root back to where the animations put it
            m_easeBack -= 0.05f;
            if (m_easeBack < 0.0f) {
                m_easeBack = 0.0f;
            }
            frame->translationX *= 1.0f - m_easeBack;
            frame->translationX += m_heldRootPos.x * m_easeBack;
            frame->translationY *= 1.0f - m_easeBack;
            frame->translationY += m_heldRootPos.y * m_easeBack;
            frame->translationZ *= 1.0f - m_easeBack;
            frame->translationZ += m_heldRootPos.z * m_easeBack;
        } else {
            m_heldRootPos = *(const RwV3d*)&frame->translationX;
        }
        if (m_rootFlags & ROOT_UNTURNED) {
            frame->rotationX = 0.0f;
            frame->rotationY = 0.0f;
            frame->rotationZ = 0.0f;
            frame->rotationW = 1.0f;
        }
    }
    RpHAnimHierarchyUpdateMatrices(m_hierarchy);
    return true;
}

// 0x8001C56C
AnimInstance* AnimBlender::Play(AnimClip* a_clip, int a_unused) {
    if (m_keyFrameType == 0) {
        if (m_hierarchy->interpolator->maxInterpKeyFrameSize < a_clip->m_rtAnim->interpInfo->interpKeyFrameSize) {
            return 0;
        }
        m_keyFrameType = a_clip->m_rtAnim->interpInfo->typeID;
        RtAnimInterpolatorSetKeyFrameCallBacks(m_hierarchy->interpolator, m_keyFrameType);
        m_hierarchy->interpolator->currentInterpKeyFrameSize = a_clip->m_rtAnim->interpInfo->interpKeyFrameSize;
    } else if (m_keyFrameType != a_clip->m_rtAnim->interpInfo->typeID) {
        return 0;
    }
    if (a_clip->m_numNodes != m_hierarchy->numNodes) {
        return 0;
    }
    AnimInstance* instance = (AnimInstance*)MemAlloc(sizeof(AnimInstance), 0);
    if (instance->Init(a_clip, a_unused)) {
        instance->m_prev = m_anims.m_prev;
        instance->m_next = &m_anims;
        m_anims.m_prev->m_next = instance;
        m_anims.m_prev = instance;
        return instance;
    }
    MemFree(instance);
    return 0;
}

// 0x8001C6A0
bool AnimBlender::Remove(AnimInstance* a_anim) {
    OnAnimRemoved(a_anim);
    a_anim->Release();
    a_anim->m_next->m_prev = a_anim->m_prev;
    a_anim->m_prev->m_next = a_anim->m_next;
    MemFree(a_anim);
    return true;
}

// 0x8001C704
void AnimBlender::RemoveAll() {
    ListLink* link = m_anims.m_next;
    while (link != &m_anims) {
        Remove(static_cast<AnimInstance*>(link));
        link = m_anims.m_next;
    }
}

// 0x8001C794
bool AnimBlender::GetBoundingSphere(Vector3* a_center, float* a_radius) {
    bool first = true;
    ListIterator<AnimInstance> it(&m_anims);
    for (; it.IsValid(); ++it) {
        AnimInstance* instance = *it;
        if (first) {
            first = false;
            *a_center = instance->m_anim->m_center;
            *a_radius = 0.02f + instance->m_anim->m_radius;
        } else {
            AnimClip* clip = instance->m_anim;
            Vector3 otherCenter = clip->m_center;
            float otherRadius = 0.02f + clip->m_radius;
            Vector3 toOther;
            SetDifference(toOther, otherCenter, *a_center);
            float dist = sqrtf(toOther.LengthSquared());
            if (dist + *a_radius < otherRadius) {
                // It's inside this one
                *a_center = otherCenter;
                *a_radius = otherRadius;
            } else if (dist + otherRadius > *a_radius) {
                // Grow to take this one in too
                float newRadius = 0.5f * (otherRadius + (dist + *a_radius));
                toOther *= (newRadius - *a_radius) / dist;
                *a_center += toOther;
                *a_radius = newRadius;
            }
        }
    }
    return !first;
}
