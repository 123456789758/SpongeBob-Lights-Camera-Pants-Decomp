// The file name is made up (the original's isn't known).
// The model part of objects: draws a clump loaded from the object's resources, lit by the world's
// lights. The names are made up; the functions whose purpose is unknown keep their address names.
#include "game/rendering/ModelRender.h"
#include "game/rendering/RenderWareUtil.h"
#include "game/rendering/WorldRenderer.h"
#include "game/rendering/PluginData.h"
#include "engine/objects/parts/Module.h"
#include "engine/memory/EngineHeap.h"
#include "engine/rendering/RwGeometry.h"
#include "engine/objects/RpClump.h"
#include <new>

// RenderWare (only the parts used)
struct RpClump;
struct RpWorld;
struct RpAtomic;
extern "C" {
RwFrame* RwFrameAddChild(RwFrame* parent, RwFrame* child);
RpClump* fn_80351C54(void* data);
void fn_80351788(RpClump* clump);
}

// A frame's object header: a type word, then the parent
static inline RwFrame* GetFrameParent(const RwFrame* a_frame) {
    return a_frame->parent;
}

extern "C" {
RpWorld* fn_8035D024(RpClump* clump);
RpWorld* fn_8035CF28(RpWorld* world, RpClump* clump);
RwFrame* RwFrameRemoveChild(RwFrame* child);
RpClump* RpClumpDestroy(RpClump* clump);
}

// 0x8011B6DC
IRender* CreateRenderModel(GameObject* a_owner, PartData* a_data) {
    IRenderModel* part = (IRenderModel*)MemAlloc(sizeof(IRenderModel), 0);
    new (part) IRenderModel(0, 0x10);
    if (!part->SetupModel(a_owner, a_data)) {
        part->~IRenderModel();
        MemFree(part);
        part = 0;
    }
    return part;
}

// 0x8011B778
IRenderModel::IRenderModel(GameObject* a_owner, int a_type) : IRender(a_owner, a_type) {
    m_modelResource = -1;
    m_clump = 0;
    m_hasOwnFrame = false;
    m_isLitModel = false;
}

// 0x8011B7E4
IRenderModel::~IRenderModel() {
    Unload();
}

// 0x8011B87C
// The data: the model resource's name at 4, whether it starts enabled at 8 and lit at 9
bool IRenderModel::SetupModel(GameObject* a_owner, PartData* a_data) {
    SetOwner(a_owner);
    if (a_data != 0) {
        const unsigned char* bytes = reinterpret_cast<const unsigned char*>(a_data);
        m_modelResource = a_owner->FindResourceIndex(*(const char* const*)(bytes + 4));
        m_enabled = bytes[8] != 0;
        m_isLitModel = bytes[9] != 0;
    }
    return true;
}

// 0x8011B92C
void IRenderModel::Release() {
    this->~IRenderModel();
    MemFree(this);
}

// 0x8011B970
bool IRenderModel::Activate() {
    if (m_modelResource != -1) {
        void* data = IComponent::m_owner->GetResourceData(m_modelResource);
        return SetModel(data);
    }
    return false;
}

// 0x8011B9D4
void IRenderModel::Deactivate() {
    Unload();
}

// 0x8011BA00
// Draws the model with the object's lights added to the renderer's
bool IRenderModel::PrepareDraw() {
    if (!IRender::PrepareDraw()) {
        return false;
    }
    if (m_clump != 0) {
        WorldRenderer* renderer = GetWorldRenderer();
        if (renderer->m_lightSetLock == 0) {
            renderer->m_lightSets.Add(m_lights);
        }
        fn_80351788(m_clump);
        renderer = GetWorldRenderer();
        if (renderer->m_lightSetLock == 0) {
            if (renderer->m_lightSets.m_size > 1) {
                renderer->m_lightSets.m_size--;
            }
        }
        return true;
    }
    return false;
}

// 0x8011BAD8
bool IRenderModel::GetBoundingSphere(IRenderSphere* a_sphere) {
    if (m_clump != 0) {
        GetClumpBoundingSphere(m_clump, reinterpret_cast<RwSphere*>(a_sphere));
        return true;
    }
    return false;
}

// 0x8011BB10
void IRenderModel::SetTint(bool a_isOn, unsigned char* a_rgba) {
    IRender::SetTint(a_isOn, a_rgba);
    if (m_clump != 0) {
        RpClumpForAllAtomics(m_clump, SetAtomicTint, a_isOn ? a_rgba : 0);
    }
}

// 0x8011BB80
static RpAtomic* SetAtomicLit(RpAtomic* a_atomic, void* a_data) {
    GetAtomicData(a_atomic)->m_flags |= ATOMIC_LIT;
    return a_atomic;
}

// 0x8011BB98
// Stops at the first atomic whose geometry is lit (flag 0x20), noting it in a_data
static RpAtomic* FindLitAtomic(RpAtomic* a_atomic, void* a_data) {
    if (a_atomic->geometry->flags & 0x20) {
        *(int*)a_data = 1;
        return 0;
    }
    return a_atomic;
}

// 0x8011BBB8
bool IRenderModel::SetModel(void* a_clumpData) {
    Unload();
    if (a_clumpData != 0) {
        m_clump = fn_80351C54(a_clumpData);
        if (m_isLitModel) {
            RpClumpForAllAtomics(m_clump, SetAtomicLit, 0);
        }
        RwFrameDestroy(SetClumpFrame(m_clump, IComponent::m_owner->m_frame));
        GetWorldRenderer()->AddClump(m_clump, 0);
        int lit = 0;
        RpClumpForAllAtomics(m_clump, FindLitAtomic, &lit);
        bool isLit = lit != 0;
        m_useLights = isLit;
        if (isLit) {
            m_findLights = true;
        } else {
            m_lights.m_all = -1;
        }
        return true;
    }
    return false;
}

// 0x8011BCC4
// Places the model at an offset from the object
void IRenderModel::MoveModel(const Vector3* a_offset) {
    GiveOwnFrame(this);
    RwFrame* frame = static_cast<RwFrame*>(m_clump->object.parent);
    RwMatrixTag matrix;
    matrix.flags = 0;
    matrix.right.x = 1.0f;
    matrix.up.x = 0.0f;
    matrix.at.x = 0.0f;
    matrix.pos.x = 0.0f;
    matrix.right.y = 0.0f;
    matrix.up.y = 1.0f;
    matrix.at.y = 0.0f;
    matrix.pos.y = 0.0f;
    matrix.right.z = 0.0f;
    matrix.up.z = 0.0f;
    matrix.at.z = 1.0f;
    matrix.pos.z = 0.0f;
    matrix.flags = 0;
    matrix.pad1 = 0;
    matrix.pad2 = 0;
    matrix.pad3 = 0;
    matrix.pos.x = a_offset->x;
    matrix.pos.y = a_offset->y;
    matrix.pos.z = a_offset->z;
    RwFrameTransform(frame, &matrix, 0);
}

// 0x8011BD78
const char* IRenderModel::GetClumpResourceName() const {
    return IComponent::m_owner->GetResourceName(m_modelResource);
}

// 0x8011BDA4
void IRenderModel::Unload() {
    if (m_clump != 0) {
        RpWorld* world = fn_8035D024(m_clump);
        if (world != 0) {
            fn_8035CF28(world, m_clump);
        }
        GiveOwnFrame(this);
        RpClump* clump = m_clump;
        if (GetFrameParent(static_cast<RwFrame*>(clump->object.parent)) != 0) {
            RwFrameRemoveChild(static_cast<RwFrame*>(clump->object.parent));
        }
        RpClumpDestroy(m_clump);
        m_clump = 0;
        m_hasOwnFrame = false;
        m_useLights = false;
        m_lights.m_all = -1;
    }
}

// 0x8011BE3C
void GiveOwnFrame(IRenderModel* a_part) {
    if (a_part->m_clump == 0 || a_part->m_hasOwnFrame) {
        return;
    }
    a_part->m_hasOwnFrame = true;
    RwFrame* frame = RwFrameCreate();
    RwFrame* old = SetClumpFrame(a_part->m_clump, frame);
    RwFrameAddChild(old, frame);
}
