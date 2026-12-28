// The file name is made up (the original's isn't known).
// The sky pass, and the two passes that draw queued immediate-mode primitives. The names are made
// up; unknown things keep their address names.
#include "game/rendering/PrimitivePasses.h"
#include "game/system/SBScriptLib.h"
#include "game/rendering/WorldRenderer.h"
#include "game/rendering/RenderWareUtil.h"
#include "game/system/SBLevelModule.h"
#include "game/menus/SBFSMDisplayModule.h"
#include "engine/input/Gamepad.h"
#include "engine/system/GameLoop.h"
#include "engine/rendering/RwGeometry.h"

extern "C" {
RwFrame* RwFrameUpdateObjects(RwFrame* frame);
void* RwIm3DTransform(void* vertices, int count, RwMatrixTag* ltm, int flags);
bool RwIm3DRenderPrimitive(int type);
bool RwIm3DRenderIndexedPrimitive(int type, unsigned short* indices, int count);
bool RwIm3DEnd();
}

// 0x801786C8
SkyPass::SkyPass(WorldRenderer* a_renderer, int a_type, int a_flags)
    : MaterialPass(a_renderer, a_type, a_flags) {
}

// 0x80178704
SkyPass::~SkyPass() {
}

// 0x80178764
// Each atomic is moved to the camera while it is drawn, with z writes off
int SkyPass::Draw() {
    if (m_atomicCount == 0) {
        return 0;
    }
    RwV3d* cameraPosition = &RwFrameGetLTM(static_cast<RwFrame*>(m_renderer->m_camera->object.object.parent))->pos;
    BeginDraw();
    RwFrame* frame;
    int count = 0;
    for (unsigned int i = 0; i < m_lists.m_size; i++) {
        if (m_lists.m_data[i] == 0) {
            continue;
        }
        PassNode* node = m_lists.m_data[i];
        m_lists.m_data[i] = 0;
        for (; node != 0; node = node->m_next) {
            RpAtomic* atomic = node->m_atomic;
            frame = static_cast<RwFrame*>(atomic->object.object.parent);
            float oldX = frame->modelling.pos.x;
            float oldY = frame->modelling.pos.y;
            float oldZ = frame->modelling.pos.z;
            SetFramePosition(frame, cameraPosition);
            SetMaterialStates(atomic->geometry->matList.materials[0], atomic);
            SetRenderState(8, 0);
            GetAtomicData(atomic)->m_renderCallBack(atomic);
            frame->modelling.pos.x = oldX;
            frame->modelling.pos.y = oldY;
            frame->modelling.pos.z = oldZ;
            RwFrameUpdateObjects(frame);
            count++;
        }
    }
    EndDraw();
    return count;
}

// 0x801788E0
WorldPrimitivePass::WorldPrimitivePass(WorldRenderer* a_renderer, int a_type, int a_flags)
    : RenderPass(a_renderer, a_type, a_flags) {
}

// 0x80178960
WorldPrimitivePass::~WorldPrimitivePass() {
}

// 0x80178A24
// Opaque and untextured, with z test but no z writes, until the queued states say otherwise
void WorldPrimitivePass::BeginDraw() {
    RenderPass::BeginDraw();
    SetRenderState(0xC, 0);
    SetRenderState(10, 2);
    SetRenderState(0xB, 1);
    SetRenderState(6, 1);
    SetRenderState(8, 0);
    SetRenderState(0x1D, 8);
    SetRenderState(1, 0);
}

// 0x80178AEC
int WorldPrimitivePass::BeginFrame() {
    m_primitiveCount = 0;
    m_states.Resize(0);
    m_vertices.Resize(0);
    m_indices.Resize(0);
    return 0;
}

// 0x80178B8C
int WorldPrimitivePass::Draw() {
    unsigned int primitiveCount = m_primitives.Size();
    if (primitiveCount != 0) {
        BeginDraw();
        unsigned int i;
        unsigned int stateCount = m_states.m_size;
        QueuedState3D* state = m_states.m_size != 0 ? m_states.m_data : 0;
        TextVertex3D* vertices = m_vertices.m_data;
        unsigned short* indices = m_indices.m_size != 0 ? m_indices.m_data : 0;
        for (i = 0; i < primitiveCount; i++) {
            for (; stateCount != 0 && state->m_primitiveCount == i; state++, stateCount--) {
                SetRenderState(state->m_state, state->m_value);
            }
            Primitive3D* primitive = &m_primitives[i];
            if (RwIm3DTransform(vertices, primitive->m_vertexCount, 0, primitive->m_transformFlags) != 0) {
                if (primitive->m_indexCount != 0) {
                    RwIm3DRenderIndexedPrimitive(primitive->m_type, indices, primitive->m_indexCount);
                } else {
                    RwIm3DRenderPrimitive(primitive->m_type);
                }
                RwIm3DEnd();
            }
            vertices += primitive->m_vertexCount;
            indices += primitive->m_indexCount;
        }
        m_primitives.Resize(0);
        EndDraw();
    }
    return 0;
}

// 0x80178CFC
void WorldPrimitivePass::QueueRenderState(int a_state, int a_value) {
    QueuedState3D& queued = m_states.AddNew();
    queued.m_primitiveCount = m_primitiveCount;
    queued.m_state = a_state;
    queued.m_value = a_value;
}

// Adds a_count entries to a list and returns the first new index
template <class T>
static inline unsigned int GrowArray(Array<T>& a_list, unsigned int a_count) {
    unsigned int first = a_list.m_size;
    a_list.Resize(first + a_count);
    return first;
}

// 0x80178D84
TextVertex3D* WorldPrimitivePass::AddPrimitive(int a_type, int a_vertexCount, int a_transformFlags) {
    Primitive3D& primitive = m_primitives.AddNew();
    unsigned int first = GrowArray(m_vertices, a_vertexCount);
    primitive.m_type = a_type;
    primitive.m_vertexCount = a_vertexCount;
    primitive.m_indexCount = 0;
    primitive.m_transformFlags = a_transformFlags;
    m_primitiveCount++;
    return &m_vertices.m_data[first];
}

// 0x80178E44
TextVertex3D* WorldPrimitivePass::AddIndexedPrimitive(int a_type, int a_vertexCount, int a_indexCount,
                                                      int a_transformFlags, unsigned short** a_indices) {
    Primitive3D& primitive = m_primitives.AddNew();
    unsigned int first = GrowArray(m_vertices, a_vertexCount);
    unsigned int firstIndex = GrowArray(m_indices, a_indexCount);
    primitive.m_type = a_type;
    primitive.m_vertexCount = a_vertexCount;
    primitive.m_indexCount = a_indexCount;
    primitive.m_transformFlags = a_transformFlags;
    m_primitiveCount++;
    *a_indices = &m_indices.m_data[firstIndex];
    return &m_vertices.m_data[first];
}

// 0x80178F40
void WorldPrimitivePass::TrimPrimitive(unsigned int a_vertexCount, unsigned int a_indexCount) {
    Primitive3D* primitive = &m_primitives.m_data[m_primitives.m_size - 1];
    int oldCount = primitive->m_vertexCount;
    primitive->m_vertexCount = a_vertexCount;
    m_vertices.Resize(m_vertices.m_size - (oldCount - a_vertexCount));
    oldCount = primitive->m_indexCount;
    primitive->m_indexCount = a_indexCount;
    m_indices.Resize(m_indices.m_size - (oldCount - a_indexCount));
    if (a_vertexCount == 0 || a_indexCount == 0) {
        m_primitives.Resize(m_primitives.m_size - 1);
        m_primitiveCount--;
    }
}

// 0x80179030
ScreenPrimitivePass::ScreenPrimitivePass(WorldRenderer* a_renderer, int a_type, int a_flags)
    : RenderPass(a_renderer, a_type, a_flags) {
}

// 0x801790B0
ScreenPrimitivePass::~ScreenPrimitivePass() {
}

// 0x80179174
// Opaque, untextured and unfogged, with z test and z writes
void ScreenPrimitivePass::BeginDraw() {
    RenderPass::BeginDraw();
    SetRenderState(0xC, 0);
    SetRenderState(10, 2);
    SetRenderState(0xB, 1);
    SetRenderState(6, 1);
    SetRenderState(8, 1);
    SetRenderState(0x1D, 8);
    SetRenderState(1, 0);
    SetRenderState(0xE, 0);
}

// 0x80179254
int ScreenPrimitivePass::BeginFrame() {
    m_primitiveCount = 0;
    m_states.Resize(0);
    m_vertices.Resize(0);
    m_indices.Resize(0);
    return 0;
}

// 0x801792F4
int ScreenPrimitivePass::Draw() {
    unsigned int primitiveCount = m_primitives.Size();
    if (primitiveCount != 0) {
        BeginDraw();
        unsigned int i;
        unsigned int stateCount = m_states.m_size;
        QueuedState2D* state = m_states.m_size != 0 ? m_states.m_data : 0;
        TextVertex2D* vertices = m_vertices.m_data;
        unsigned short* indices = m_indices.m_size != 0 ? m_indices.m_data : 0;
        for (i = 0; i < primitiveCount; i++) {
            for (; stateCount != 0 && state->m_primitiveCount == i; state++, stateCount--) {
                SetRenderState(state->m_state, state->m_value);
            }
            Primitive2D* primitive = &m_primitives[i];
            if (primitive->m_indexCount != 0) {
                RwEngineInstance->m_renderIndexedPrimitive(primitive->m_type, vertices, primitive->m_vertexCount,
                                                           indices, primitive->m_indexCount);
            } else {
                RwEngineInstance->m_renderPrimitive(primitive->m_type, vertices, primitive->m_vertexCount);
            }
            vertices += primitive->m_vertexCount;
            indices += primitive->m_indexCount;
        }
        m_primitives.Resize(0);
        EndDraw();
    }
    return 0;
}

// 0x8017946C
void ScreenPrimitivePass::QueueRenderState(int a_state, int a_value) {
    QueuedState2D& queued = m_states.AddNew();
    queued.m_primitiveCount = m_primitiveCount;
    queued.m_state = a_state;
    queued.m_value = a_value;
}

// 0x801794F4
TextVertex2D* ScreenPrimitivePass::AddPrimitive(int a_type, int a_vertexCount) {
    Primitive2D& primitive = m_primitives.AddNew();
    unsigned int first = GrowArray(m_vertices, a_vertexCount);
    primitive.m_type = a_type;
    primitive.m_vertexCount = a_vertexCount;
    primitive.m_indexCount = 0;
    m_primitiveCount++;
    return &m_vertices.m_data[first];
}
