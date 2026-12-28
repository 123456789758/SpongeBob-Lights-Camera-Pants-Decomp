// The file name is made up (the original's isn't known).
// The render part drawing an object's model: once the model is loaded it starts its animation,
// and it keeps the bounding sphere where the object is. Then its script function.
// The gmf functions' names are real (scripts); the other names are made up, and the functions whose
// purpose is unknown keep their address names.
#include "engine/objects/parts/IRenderAnimModel.h"
#include "engine/objects/parts/RenderHelpers.h"
#include "engine/macros.h"
#include "engine/objects/parts/Module.h"
#include "engine/objects/parts/IMoveFrame.h"
#include "engine/math/MatrixUtil.h"
#include "engine/animation/AnimClip.h"
#include "engine/memory/EngineHeap.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "engine/objects/RpClump.h"
#include <stdlib.h>
#include <new>

inline Vector3::Vector3() {}

extern "C" {
RwV3d* RwV3dTransformPoint(RwV3d* a_out, const RwV3d* a_point, const RwMatrixTag* a_matrix);
}

// Where a clump's plugin keeps its bounding sphere
extern int g_clumpDataOffset;

#pragma explicit_zero_data on
float s_minModelAnimWeight = 0.0f;
float s_maxModelAnimWeight = 1.0f;
#pragma explicit_zero_data off

// What the object's data gives the part
struct IRenderAnimModelData {
    /* 0x00 */ int m_kind;
    /* 0x04 */ const char* m_modelName;
    /* 0x08 */ unsigned char m_isShown;
    /* 0x09 */ unsigned char m_isLit;
    /* 0x0C */ const char* m_animName;
    /* 0x10 */ unsigned char m_randomStart;
    /* 0x11 */ unsigned char m_isReversed;
    /* 0x12 */ unsigned char m_movesObject;
    /* 0x13 */ unsigned char m_playsHidden;
    /* 0x14 */ float m_animSpeed;
};

// 0x8004273C
IRender* CreateIRenderAnimModel(GameObject* a_object, PartData* a_data) {
    IRenderAnimModel* part = (IRenderAnimModel*)MemAlloc(sizeof(IRenderAnimModel), 0);
    new (part) IRenderAnimModel(0);
    if (!part->Setup(a_object, a_data)) {
        part->~IRenderAnimModel();
        MemFree(part);
        part = 0;
    }
    return part;
}

// 0x800427D4
IRenderAnimModel::IRenderAnimModel(GameObject* a_object) : IRenderModel(a_object, UPDATE_IN_SHOWN_ZONE) {
    m_animResource = -1;
    m_animHierarchy = 0;
    m_animSpeed = 1.0f;
    m_localCenter.x = m_localCenter.y = m_localCenter.z = 0.0f;
    m_localRadius = 0.0f;
#if AVOID_UB
    // GetBoundingSphere can hand it out before anything has set it
    m_sphere.m_center.x = m_sphere.m_center.y = m_sphere.m_center.z = 0.0f;
    m_sphere.m_radius = 0.0f;
#endif
}

// 0x80042848
bool IRenderAnimModel::Setup(GameObject* a_object, PartData* a_data) {
    if (!SetupModel(a_object, a_data)) {
        return false;
    }
    const IRenderAnimModelData* data = reinterpret_cast<const IRenderAnimModelData*>(a_data);
    m_animResource = a_object->FindResourceIndex(data->m_animName);
    m_animSpeed = data->m_animSpeed;
    m_randomStart = data->m_randomStart != 0;
    m_isReversed = data->m_isReversed != 0;
    m_movesObject = data->m_movesObject != 0;
    m_playsHidden = data->m_playsHidden != 0;
    return true;
}

// 0x80042938
void IRenderAnimModel::Release() {
    this->~IRenderAnimModel();
    MemFree(this);
}

// 0x8004297C
bool IRenderAnimModel::Activate() {
    if (IRenderModel::Activate()) {
        // The model's loaded: gives the object an animation part if it has none
        GetClump();
        RpSkin* skin = GetClumpSkin(GetClump());
        if (IComponent::m_owner->m_animate == 0) {
            IAnimate* anim = CreateIAnimate();
            anim->Setup(IComponent::m_owner, m_animHierarchy, skin, skin == 0);
            if (m_playsHidden) {
                anim->IThink::m_updateFlags |= UPDATE_IF_DRAWN;
            } else {
                anim->IThink::m_updateFlags &= ~UPDATE_IF_DRAWN;
            }
            IComponent::m_owner->SetAnimate(anim);
        }
        StartAnimation();
        return true;
    }
    return false;
}

// 0x80042A70
static RpAtomic* SetAtomicSphere(RpAtomic* a_atomic, void* a_data) {
    a_atomic->worldBoundingSphere = *static_cast<const RwSphere*>(a_data);
    return a_atomic;
}

static inline int GetBiggestAxis(const Vector3& a_vector) {
    float sizeX = fabsf(a_vector.x);
    float sizeY = fabsf(a_vector.y);
    float sizeZ = fabsf(a_vector.z);
    if (sizeX > sizeY) {
        if (sizeX > sizeZ) {
            return 0;
        }
        return 2;
    }
    if (sizeY > sizeZ) {
        return 1;
    }
    return 2;
}

// 0x80042A94
void IRenderAnimModel::Update(float a_dt) {
    IAnimate* animate = IComponent::m_owner->m_animate;
    if (animate != 0) {
        animate->GetBoundingSphere(ToVector(&m_sphere.m_center), &m_sphere.m_radius);
        RwMatrixTag* matrix = RwFrameGetLTM(IComponent::m_owner->m_frame);
        RwV3dTransformPoint(&m_sphere.m_center, &m_sphere.m_center, matrix);
        Vector3 scale;
        MatrixGetScale(matrix, &scale);
        int biggest = GetBiggestAxis(scale);
        m_sphere.m_radius *= scale[biggest];
        RpClumpForAllAtomics(m_clump, SetAtomicSphere, &m_sphere);
        animate->ApplyPose();
    }
}

// 0x80042BB4
bool IRenderAnimModel::GetBoundingSphere(IRenderSphere* a_sphere) {
    IAnimate* animate = IComponent::m_owner->m_animate;
    if (animate != 0) {
        float radius;
        Vector3 center;
#if AVOID_UB
        // with no animation playing they stay unset, so the sphere stays as it was
        if (!animate->GetBoundingSphere(&center, &radius)) {
            *a_sphere = m_sphere;
            return true;
        }
#else
        animate->GetBoundingSphere(&center, &radius);
#endif
        m_sphere.m_center.x = center.x;
        m_sphere.m_center.y = center.y;
        m_sphere.m_center.z = center.z;
        RwMatrixTag* matrix = RwFrameGetLTM(IComponent::m_owner->m_frame);
        RwV3dTransformPoint(&m_sphere.m_center, &m_sphere.m_center, matrix);
        Vector3 scale;
        MatrixGetScale(matrix, &scale);
        int biggest = GetBiggestAxis(scale);
        radius *= scale[biggest];
        m_sphere.m_radius = radius;
    }
    *a_sphere = m_sphere;
    return true;
}

// 0x80042CF0
bool IRenderAnimModel::SetModel(void* a_data) {
    if (IRenderModel::SetModel(a_data)) {
        m_animHierarchy = GetClumpHierarchy(GetClump());
        RpHAnimHierarchy* hierarchy = m_animHierarchy;
        if (hierarchy != 0) {
            SetClumpHierarchy(GetClump(), hierarchy);
            IRenderModel::GetBoundingSphere(&m_sphere);
            // Keeps the sphere relative to the object
            RwMatrixTag inverse;
            RwMatrixInvert(reinterpret_cast<Transform*>(&inverse),
                           reinterpret_cast<const Transform*>(RwFrameGetLTM(IComponent::m_owner->m_frame)));
            RwV3dTransformPoint(&m_localCenter, &m_sphere.m_center, &inverse);
            m_localRadius = m_sphere.m_radius;
            IRenderSphere** sphere = reinterpret_cast<IRenderSphere**>(
                reinterpret_cast<char*>(GetClump()) + g_clumpDataOffset);
            *sphere = &m_sphere;
            return true;
        }
    }
    return false;
}

// 0x80042DD8
void IRenderAnimModel::Unload() {
    IRenderModel::Unload();
    m_animHierarchy = 0;
}

// 0x80042E0C
void IRenderAnimModel::StartAnimation() {
    if (m_animResource >= 0 && IComponent::m_owner->m_animate != 0) {
        GameObject* object = IComponent::m_owner;
        AnimClip* animData = static_cast<AnimClip*>(object->GetResourceData(m_animResource));
        if (animData == 0) {
            return;
        }
        IAnimate* animate = IComponent::m_owner->m_animate;
        AnimInstance* animation = animate->PlayAnimation(animData, -1, true);
        if (animation == 0) {
            return;
        }
        unsigned int mode = ANIM_CYCLE;
        if (m_isReversed) {
            mode |= ANIM_REVERSE;
        }
        if (m_randomStart) {
            animation->SetPhase(RandRange(0.0f, 1.0f));
        }
        if (m_movesObject) {
            // The physics movement part moves the object by the animation's root motion
            IComponent::m_owner->m_animate->m_rootFlags = ROOT_STILL | ROOT_UNTURNED;
            GameObject* owner = IComponent::m_owner;
            if (owner->m_move == 0) {
                owner->SetMove(CreateIMovePhysics(owner, 0));
            }
            IComponent::m_owner->m_move->SetScriptFlags(MOVE_OPT_ROOT_MOVE | MOVE_OPT_ROOT_TURN);
        }
        animation->m_flags = mode;
        animation->m_speed = m_animSpeed;
        float weight = 1.0f;
        animation->m_targetWeight = weight < s_minModelAnimWeight ? s_minModelAnimWeight :
            (weight > s_maxModelAnimWeight ? s_maxModelAnimWeight : weight);
    }
}

// Named after their script functions (real); the gmf prefix is made up

// The object's render part if it's a model part, else NULL
static inline IRenderAnimModel* GetModelPart(GameObject* a_object) {
    if (a_object != 0) {
        if (GetRenderPart(a_object) != 0 && GetRenderPart(a_object)->GetType() == 2) {
            return static_cast<IRenderAnimModel*>(GetRenderPart(a_object));
        }
    }
    return 0;
}

// 0x80042FC0
// GetClumpResourceName(): the model's resource name
int gmfGetClumpResourceName(gmThread* a_thread) {
    IRenderAnimModel* part = GetModelPart((GameObject*)a_thread->ThisUser_NoChecks());
    if (part != 0) {
        const char* name = part->GetClumpResourceName();
        if (name != 0) {
            a_thread->PushNewString(name);
        } else {
            a_thread->PushNewString("");
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

gmFunctionEntry s_getClumpResourceNameLib[] = {
    {"GetClumpResourceName", gmfGetClumpResourceName},
};

// 0x800430EC
void BindGetClumpResourceNameLib(gmMachine* a_machine, int a_type) {
    a_machine->RegisterTypeLibrary(a_type, s_getClumpResourceNameLib, ARRAY_SIZE(s_getClumpResourceNameLib));
}
