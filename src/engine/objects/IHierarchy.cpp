// The file name is made up (the original's isn't known).
// IHierarchy, each object's place in the tree of objects: attaching its frame to its parent's frame
// or to a bone of its parent's model, and the scripts' functions for it (GetParent, AddChild,
// RemoveChild, GetChildren and so on). The gmf functions are named after their script functions
// (real); the other names are made up, and unknown things keep their address names.
#include "engine/objects/GameObject.h"
#include "engine/macros.h"
#include "engine/math/MatrixUtil.h"
#include "engine/objects/RwObject.h"
#include "engine/objects/parts/Module.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/objects/parts/IRenderAnimModel.h"
#include "engine/world/World.h"
#include "engine/memory/EngineHeap.h"
#include "game/rendering/RenderWareUtil.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "gmTableObject.h"
#include "engine/math/MatrixHelpers.h"
#include <math.h>
#include <new>
#include <string.h>

extern "C" {
RwFrame* RwFrameAddChild(RwFrame* parent, RwFrame* child);
RwFrame* RwFrameRemoveChild(RwFrame* child);
int RpHAnimIDGetIndex(RpHAnimHierarchy* h, int id);
}

// In this file the vector's default constructor is known (and inlined)
inline Vector3::Vector3() {}

// The frame a frame is attached to (NULL if none)
static inline RwFrame* FrameParent(RwFrame* a_frame) {
    return a_frame->parent;
}

// 0x8002CED0
IHierarchy::~IHierarchy() {
    DestroyChildren();
    RemoveChild();
}

// 0x8002CF54
IHierarchy* CreateHierarchy(GameObject* a_object) {
    IHierarchy* node = (IHierarchy*)MemAlloc(sizeof(IHierarchy), 0);
    new (node) IHierarchy;
    node->SetOwner(a_object);
    return node;
}

// 0x8002D010
void IHierarchy::Release() {
    this->~IHierarchy();
    MemFree(this);
}

// 0x8002D054
bool IHierarchy::Activate() {
    IHierarchy* parent = GetParent();
    if (parent != 0) {
        GameObject* parentObject = parent->GetOwner();
        if (m_boneName.Length() != 0) {
            // On a bone: a frame of its own, which follows the bone (once the model has loaded)
            if ((m_attachPending & 1) && parentObject->m_isLoaded) {
                int bone = parent->FindBoneId(m_boneName.m_chars);
                if (bone >= 0) {
                    m_boneIndex = RpHAnimIDGetIndex(
                        static_cast<IRenderAnimModel*>(parentObject->m_render)->m_animHierarchy, bone);
                    m_boneFrame = RwFrameCreate();
                    RwFrameAddChild(m_boneFrame, GetOwner()->m_frame);
                    m_attachPending &= ~1;
                }
            }
        } else if (FrameParent(GetOwner()->m_frame) == 0) {
            RwFrameAddChild(parentObject->m_frame, GetOwner()->m_frame);
        }
    }
    for (IHierarchy* child = GetFirstChild(); child != 0; child = child->GetNextSibling()) {
        child->Activate();
    }
    return true;
}

// 0x8002D178
void IHierarchy::Deactivate() {
    if (GetParent() != 0) {
        if (FrameParent(GetOwner()->m_frame) != 0) {
            RwFrameRemoveChild(GetOwner()->m_frame);
        }
        if (m_boneFrame != 0) {
            m_attachPending |= 1;
            RwFrameDestroy(m_boneFrame);
            m_boneFrame = 0;
        }
    }
    for (IHierarchy* child = GetFirstChild(); child != 0; child = child->GetNextSibling()) {
        child->Deactivate();
    }
}

// 0x8002D240
void IHierarchy::AddChild(IHierarchy* a_child, const char* a_bone) {
    a_child->RemoveChild();
    AppendChild(a_child);
    GameObject* childObject = a_child->GetOwner();
    if (a_bone != 0 && *a_bone != '\0') {
        a_child->m_boneName = a_bone;
        a_child->m_attachPending |= 1;
    }
    a_child->Activate();
    // The child is in the same zones as its parent
    GameObject* object = GetOwner();
    if ((object->m_flags & OBJECT_GLOBAL) == OBJECT_GLOBAL) {
        childObject->AddToGlobalList(true);
        childObject->SetZones(0, 0);
    } else {
        childObject->SetZones(object->m_zones, object->m_zoneCount);
    }
}

// 0x8002D3D4
void IHierarchy::RemoveChild() {
    if (GetParent() == 0) {
        return;
    }
    // It stays where it is in the world
    RwFrame* frame = GetOwner()->m_frame;
    frame->modelling = *RwFrameGetLTM(frame);
    if (m_boneFrame != 0) {
        if (FrameParent(frame) != 0) {
            RwFrameRemoveChild(frame);
        }
        RwFrameDestroy(m_boneFrame);
        m_boneFrame = 0;
    } else if (m_boneName.Length() == 0 && FrameParent(frame) != 0) {
        RwFrameRemoveChild(frame);
    }
    m_boneName.Empty();
    m_attachPending = 0;
    // Out of its parent's list
    TreeChild<IHierarchy>::Detach();
}

// 0x8002D590
void IHierarchy::DestroyChildren() {
    IHierarchy* child = GetFirstChild();
    while (child != 0) {
        IHierarchy* next = child->GetNextSibling();
        child->DestroyChildren();
        child->GetOwner()->Destroy();
        child = next;
    }
}

// 0x8002D820
int IHierarchy::FindBoneId(const char* a_bone) {
    IRender* model = IComponent::m_owner->m_render;
    if (model != 0) {
        void* clump = model->GetClump();
        if (clump != 0) {
            void* boneFrame = FindClumpFrame(clump, a_bone);
            if (boneFrame != 0) {
                return GetBoneId(boneFrame);
            }
        }
    }
    return -1;
}

static inline IAnimate* AnimOf(GameObject* a_object) {
    return a_object->m_animate;
}

// 0x8002D88C
void IHierarchy::GetBoneMatrix(const char* a_bone, RwMatrixTag* a_matrix) {
    RwMatrixTag boneMatrix;
    boneMatrix.flags = 0;
    SetIdentity(&boneMatrix);
    a_matrix->pos.x = 0.0f;
    a_matrix->pos.y = 0.0f;
    a_matrix->pos.z = 0.0f;
    int bone = FindBoneId(a_bone);
    IAnimate* anim;
#if FIX_BUGS
    // From the bone's ID to its index, as Activate does
    IAnimate* animated = AnimOf(IComponent::m_owner);
    if (bone >= 0 && animated != 0 && animated->AnimBlender::m_hierarchy != 0) {
        bone = RpHAnimIDGetIndex(animated->AnimBlender::m_hierarchy, bone);
    }
#endif
    //! @bug: the test allows a bone equal to the node count, one past the end. The bone's ID is also
    //! used as its index (Activate converts it), which works because they're equal in the game's models.
    //! Nothing uses this: every bone the game asks for exists
#if AVOID_UB || FIX_BUGS
    if (bone >= 0 && (anim = AnimOf(IComponent::m_owner)) != 0 && anim->AnimBlender::m_hierarchy != 0 &&
        anim->AnimBlender::m_hierarchy->numNodes > bone && anim->m_bindPose != 0)
#else
    if (bone >= 0 && (anim = AnimOf(IComponent::m_owner)) != 0 && anim->AnimBlender::m_hierarchy != 0 &&
        anim->AnimBlender::m_hierarchy->numNodes >= bone && anim->m_bindPose != 0)
#endif
    {
        const Transform* bones = anim->m_bindPose;
        // The bone's axes (through a copy as RenderWare's matrix) and the words after them
        RwMatrixTag axes = *(const RwMatrixTag*)&bones[bone];
        boneMatrix.right = axes.right;
        boneMatrix.flags = bones[bone].m_flags;
        boneMatrix.up = axes.up;
        boneMatrix.pad1 = bones[bone].m_pad1;
        boneMatrix.at = axes.at;
        boneMatrix.pad2 = bones[bone].m_pad2;
        boneMatrix.pos = axes.pos;
        boneMatrix.pad3 = bones[bone].m_pad3;
        boneMatrix.pos.x = 0.0f;
        boneMatrix.pos.y = 0.0f;
        boneMatrix.pos.z = 0.0f;
        MatrixInvert(&boneMatrix);
    }
    MatrixAppend(a_matrix, &boneMatrix);
}

// The scripts' functions. Named after their script functions (real); the gmf prefix is made up.

// 0x8002DAC4
// GetParent()
int gmfGameObjectGetParent(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0) {
        IHierarchy* node = object->m_hierarchy;
        if (node != 0 && node->GetParent() != 0) {
            a_thread->PushUser(node->GetParent()->GetOwner()->GetOrCreateScript()->GetUserObject());
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8002DBA4
// AddChild(name, bone = "", position, rotation): makes the named object one of its children (on the
// bone, if given), where it is now relative to it, or at the given position and rotation
int gmfGameObjectAddChild(gmThread* a_thread) {
    const char* name = a_thread->ParamString(0, "");
    const char* bone = a_thread->ParamString(1, "");
    GameObject* child;
    if (g_world != 0 && (child = g_world->FindObject(name)) != 0) {
        GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
        object->GetOrCreateHierarchy()->AddChild(child->GetOrCreateHierarchy(), bone);
        // The child relative to the object
        RwMatrixTag matrix = object->m_frame->modelling;
        RwMatrixTag childMatrix = child->m_frame->modelling;
        MatrixInvert(&matrix);
        MatrixPrepend(&matrix, &childMatrix);
        if (*bone != '\0') {
            SetIdentity(&matrix);
        }
        if (a_thread->GetNumParams() > 2) {
            matrix.pos = *(RwV3d*)a_thread->ParamUser_NoCheckTypeOrParam(2);
        }
        if (a_thread->GetNumParams() > 3) {
            // The given rotation instead, keeping the position and the scale
            Vector3 position(matrix.pos);
            const float* rotation = (const float*)a_thread->ParamUser_NoCheckTypeOrParam(3);
            Vector3 scale;
            MatrixGetScale(&matrix, &scale);
            SetIdentity(&matrix);
            TurnDegreesAboutX(matrix, rotation[0]);
            TurnDegreesAboutY(matrix, rotation[1]);
            TurnDegreesAboutZ(matrix, rotation[2]);
            matrix.pos.x = position.x;
            matrix.pos.y = position.y;
            matrix.pos.z = position.z;
            matrix.right.x *= scale.x;
            matrix.right.y *= scale.x;
            matrix.right.z *= scale.x;
            matrix.up.x *= scale.y;
            matrix.up.y *= scale.y;
            matrix.up.z *= scale.y;
            matrix.at.x *= scale.z;
            matrix.at.y *= scale.z;
            matrix.at.z *= scale.z;
        }
        matrix.flags &= ~MATRIX_IDENTITY;
        RwFrameTransform(child->m_frame, &matrix, 0);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8002E160
// AddChildKeepRelativeRot(name, bone = "", position): makes the named object one of its children,
// keeping its rotation relative to it (or to the bone)
int gmfGameObjectAddChildKeepRelativeRot(gmThread* a_thread) {
    const char* name = a_thread->ParamString(0, "");
    const char* bone = a_thread->ParamString(1, "");
    GameObject* child;
    if (g_world != 0 && (child = g_world->FindObject(name)) != 0) {
        GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
        object->GetOrCreateHierarchy()->AddChild(child->GetOrCreateHierarchy(), bone);
        // The child relative to the object
        RwMatrixTag matrix = object->m_frame->modelling;
        RwMatrixTag childMatrix = child->m_frame->modelling;
        MatrixInvert(&matrix);
        MatrixPrepend(&matrix, &childMatrix);
        if (*bone != '\0') {
            object->GetOrCreateHierarchy()->GetBoneMatrix(bone, &childMatrix);
            matrix = childMatrix;
        }
        if (a_thread->GetNumParams() > 2) {
            matrix.pos = *(RwV3d*)a_thread->ParamUser_NoCheckTypeOrParam(2);
        }
        matrix.flags &= ~MATRIX_IDENTITY;
        RwFrameTransform(child->m_frame, &matrix, 0);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8002E488
// RemoveChild(name)
int gmfGameObjectRemoveChild(gmThread* a_thread) {
    const char* name = a_thread->ParamString(0, "");
    if (g_world != 0) {
        GameObject* child = g_world->FindObject(name);
        GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
        if (child != 0) {
            IHierarchy* node = child->m_hierarchy;
            if (node != 0) {
                if (node->GetParent() == object->m_hierarchy) {
                    child->m_hierarchy->RemoveChild();
                    return GM_OK;
                }
            }
        }
    }
    return GM_EXCEPTION;
}

// 0x8002E6F4
// GetChildren(): a table of the children, by name
int gmfGameObjectGetChildren(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0) {
        gmTableObject* table = a_thread->PushNewTable();
        if (object->m_hierarchy != 0) {
            for (IHierarchy* child = object->m_hierarchy->GetFirstChild(); child != 0;
                 child = child->GetNextSibling()) {
                gmVariable value;
                value.SetUser(child->GetOwner()->GetOrCreateScript()->GetUserObject());
                table->Set(a_thread->GetMachine(), child->GetOwner()->m_name.m_chars, value);
            }
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// The children attached to a bone: how many, and one by its index (NULL if there are fewer)
static inline int CountChildrenAt(IHierarchy* a_node, const char* a_bone) {
    int count = 0;
    for (IHierarchy* child = a_node->GetFirstChild(); child != 0; child = child->GetNextSibling()) {
        if (strcmp(child->m_boneName.m_chars, a_bone) == 0) {
            count++;
        }
    }
    return count;
}

static inline IHierarchy* ChildAt(IHierarchy* a_node, const char* a_bone, int a_index) {
    for (IHierarchy* child = a_node->GetFirstChild(); child != 0; child = child->GetNextSibling()) {
        if (strcmp(child->m_boneName.m_chars, a_bone) == 0) {
            if (a_index == 0) {
                return child;
            }
            a_index--;
        }
    }
    return 0;
}

// 0x8002E804
// CountChildrenAt(bone)
int gmfGameObjectCountChildrenAt(gmThread* a_thread) {
    const char* bone = a_thread->ParamString(0, "");
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object->m_hierarchy != 0) {
        a_thread->PushInt(CountChildrenAt(object->m_hierarchy, bone));
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x8002E964
// GetChildAt(bone, i = 0)
int gmfGameObjectGetChildAt(gmThread* a_thread) {
    const char* bone = a_thread->ParamString(0, "");
    int index = a_thread->ParamInt(1, 0);
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object->m_hierarchy != 0) {
        IHierarchy* child = ChildAt(object->m_hierarchy, bone, index);
        if (child != 0) {
            a_thread->PushUser(child->GetOwner()->GetOrCreateScript()->GetUserObject());
        }
    }
    return GM_OK;
}

gmFunctionEntry s_hierarchyLib[] = {
    {"GetParent", gmfGameObjectGetParent},
    {"AddChild", gmfGameObjectAddChild},
    {"AddChildKeepRelativeRot", gmfGameObjectAddChildKeepRelativeRot},
    {"RemoveChild", gmfGameObjectRemoveChild},
    {"GetChildren", gmfGameObjectGetChildren},
    {"CountChildrenAt", gmfGameObjectCountChildrenAt},
    {"GetChildAt", gmfGameObjectGetChildAt},
};

// 0x8002EAFC
void BindHierarchyLib(gmMachine* a_machine, int a_type) {
    a_machine->RegisterTypeLibrary(a_type, s_hierarchyLib, ARRAY_SIZE(s_hierarchyLib));
}
