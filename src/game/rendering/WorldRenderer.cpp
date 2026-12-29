// The file name is made up (the original's isn't known).
// The world renderer: each atomic's render callback culls it, turns billboards and queues it in its
// pass; then the passes are drawn. The names are made up; unknown things keep their address names.
#include "game/rendering/WorldRenderer.h"
#include "game/rendering/PrimitivePasses.h"
#include "game/rendering/RenderWareUtil.h"
#include "game/rendering/PluginData.h"
#include "engine/math/MatrixUtil.h"
#include "engine/math/RwVector2d.h"
#include "engine/rendering/RwRaster.h"
#include "engine/camera/RwCameraView.h"
#include "engine/objects/RwObject.h"
#include "engine/objects/RpClump.h"
#include "engine/rendering/ParticleEmitter.h"
#include "engine/rendering/RwPTank.h"
#include "engine/macros.h"

struct RpGeometry;

extern "C" {
RpWorld* RpWorldCreate(RwBBox* bbox);
bool RpWorldDestroy(RpWorld* world);
RpAtomic* AtomicDefaultRenderCallBack(RpAtomic* atomic);
RpClump* RpClumpForAllAtomics(RpClump* clump, RpAtomic* (*callback)(RpAtomic* atomic, void* data),
                              void* data);
const RwSphere* RpAtomicGetWorldBoundingSphere(RpAtomic* atomic);
int RwCameraFrustumTestSphere(const RwCamera* camera, const RwSphere* sphere);
RwCamera* RwCameraBeginUpdate(RwCamera* camera);
RwCamera* RwCameraEndUpdate(RwCamera* camera);
RwV3d* RwV3dNormalize(RwV3d* out, const RwV3d* in);
RwMatrixTag* RwMatrixRotate(RwMatrixTag* m, const RwV3d* axis, float angle, int combine);
RwMatrixTag* RwMatrixScale(RwMatrixTag* m, const RwV3d* scale, int combine);
ParticleEmitter* RpPrtStdAtomicGetEmitter(const RpAtomic* atomic);
RpAtomic* RpPrtStdAtomicUpdate(RpAtomic* atomic, void* dt);
extern int _rpPTankAtomicDataOffset;
int RpPrtStdPropTabGetPropOffset(void* props, int id);
void ClearEmitterParticles(ParticleEmitter* emitter);
}

// The frame time in milliseconds (engine/system/GameLoop.cpp)
extern unsigned int g_timeMs;

// For atomics culled by their data's radius
RwSphere s_cullSphere;
// The material the render states are set for (-1 for none)
RpMaterial* g_stateMaterial = (RpMaterial*)-1;
// Whether the last atomic tested for culling was seen
int g_wasAtomicSeen;
WorldRenderer* s_worldRenderer;
// Between BeginFrame and EndFrame: atomics are queued, not drawn
bool s_isInFrame;

inline Vector3::Vector3() {}

// 0x80175B84
WorldRenderer* CreateWorldRenderer() {
    if (s_worldRenderer != 0) {
        return 0;
    }
    s_worldRenderer = new WorldRenderer;
    // The order is that of the PASS_ values
    s_worldRenderer->AddPass(PASS_TYPE_SKY, PASS_FLAG_UNK1 | PASS_FLAG_UNK4)->m_name = "SkyBox";
    s_worldRenderer->AddPass(PASS_TYPE_MATERIAL, PASS_FLAG_UNK1 | PASS_FLAG_UNK4 | PASS_FLAG_UNK8)->m_name = "Diffuse0";
    s_worldRenderer->AddPass(PASS_TYPE_MATERIAL, PASS_FLAG_UNK1)->m_name = "Diffuse1";
    s_worldRenderer->AddPass(PASS_TYPE_MATERIAL, PASS_FLAG_UNK1)->m_name = "Diffuse2";
    s_worldRenderer->AddPass(PASS_TYPE_MATERIAL, PASS_FLAG_UNK1)->m_name = "DiffuseSkin";
    s_worldRenderer->AddPass(PASS_TYPE_DECAL, PASS_FLAG_NUDGED | PASS_FLAG_UNK1)->m_name = "Decal";
    s_worldRenderer->AddPass(PASS_TYPE_WORLD_PRIMITIVES, PASS_FLAG_UNK1)->m_name = "Fx";
    s_worldRenderer->AddPass(PASS_TYPE_SORTED, PASS_FLAG_UNK1 | PASS_FLAG_UNK4)->m_name = "DiffuseX";
    s_worldRenderer->AddPass(PASS_TYPE_WORLD_PRIMITIVES, PASS_FLAG_UNK1)->m_name = "Fx2";
    s_worldRenderer->AddPass(PASS_TYPE_WORLD_PRIMITIVES, PASS_FLAG_NUDGED | PASS_FLAG_UNK1)->m_name = "FxDecal";
    s_worldRenderer->AddPass(PASS_TYPE_SCREEN_PRIMITIVES, PASS_FLAG_UNK1)->m_name = "2D";
    s_worldRenderer->AddPass(PASS_TYPE_SCREEN_PRIMITIVES, PASS_FLAG_UNK1)->m_name = "Flash";
    s_worldRenderer->m_lightSets.Resize(1);
    s_worldRenderer->m_lightSets.m_data[0].m_all = -1;
    RwBBox bbox;
    bbox.sup.x = bbox.sup.y = bbox.sup.z = 3.4028235e38f;
    bbox.inf.x = bbox.inf.y = bbox.inf.z = -3.4028235e38f;
    s_worldRenderer->m_world = RpWorldCreate(&bbox);
    return s_worldRenderer;
}

inline WorldRenderer::~WorldRenderer() {
    for (unsigned int i = 0; i < m_passes.m_size; i++) {
        delete m_passes.m_data[i];
    }
    m_materials.Clear();
    if (m_world != 0) {
        RpWorldDestroy(m_world);
    }
}

// 0x80175E68
bool DestroyWorldRenderer() {
    if (s_worldRenderer == 0) {
        return false;
    }
    delete s_worldRenderer;
    s_worldRenderer = 0;
    return true;
}

// 0x80175F98
bool WorldRenderer::ResetPasses() {
    m_materials.Clear();
    for (unsigned int i = 0; i < m_passes.m_size; i++) {
        m_passes.m_data[i]->Reset();
    }
    return true;
}

// 0x80176014
WorldRenderer* GetWorldRenderer() {
    return s_worldRenderer;
}

// 0x8017601C
// An emitter atomic is also run through once, to find its culling radius, and its point tank is
// set to blend
extern "C" RpAtomic* SetUpAtomic(RpAtomic* a_atomic, void* a_data) {
    AtomicData* atomicData = GetAtomicData(a_atomic);
    if (atomicData->m_renderCallBack == 0) {
        atomicData->m_renderCallBack = a_atomic->renderCallBack;
        a_atomic->renderCallBack = RenderAtomicInPass;
        if (a_atomic->renderCallBack == 0) {
            a_atomic->renderCallBack = AtomicDefaultRenderCallBack;
        }
    }
    ParticleEmitter* emitter = RpPrtStdAtomicGetEmitter(a_atomic);
    if (emitter != 0) {
        atomicData->m_flags |= ATOMIC_EMITTER;
        ParticleEmitterStandard* standard = reinterpret_cast<ParticleEmitterStandard*>(
            (char*)emitter + RpPrtStdPropTabGetPropOffset(emitter->m_class->m_properties, 1));
        float dt = 0.0f;
        float life = standard->m_life + standard->m_lifeVariation;
        emitter->m_flags &= ~0x18;
        RpPrtStdAtomicUpdate(a_atomic, &dt);
        emitter->m_flags |= 0x18;
        if (atomicData->m_cullRadius == 0.0f) {
            float time;
            float radius = 0.0f;
            dt = 1.0f / 60.0f;
            for (time = 0.0f; time <= life; time += dt) {
                RpPrtStdAtomicUpdate(a_atomic, &dt);
                if (emitter->m_radius > radius) {
                    radius = emitter->m_radius;
                }
            }
            GetAtomicData(a_atomic)->m_cullRadius = radius;
            ClearEmitterParticles(emitter);
            standard->m_time = 0.0f;
            standard->m_lastEmitTime = 0.0f;
            standard->m_nextEmitTime = 0.0f;
        }
#if AVOID_UB
        // without a PTank the offset is -1: there is no tank to set up
        if (RpPrtStdPropTabGetPropOffset(emitter->m_class->m_properties, 6) == -1) {
            return a_atomic;
        }
#endif
        ParticleEmitterPTank* tank = reinterpret_cast<ParticleEmitterPTank*>(
            (char*)emitter + RpPrtStdPropTabGetPropOffset(emitter->m_class->m_properties, 6));
        (*(RpPTankAtomicExtPrv**)((char*)tank->m_atomic + _rpPTankAtomicDataOffset))->publicData.srcBlend = 5;
        (*(RpPTankAtomicExtPrv**)((char*)tank->m_atomic + _rpPTankAtomicDataOffset))->publicData.dstBlend = 6;
        // RenderWare's flag for changed blend modes
        (*(RpPTankAtomicExtPrv**)((char*)tank->m_atomic + _rpPTankAtomicDataOffset))->instFlags |= 0x10000000;
        (*(RpPTankAtomicExtPrv**)((char*)tank->m_atomic + _rpPTankAtomicDataOffset))->publicData.vertexAlphaBlend = 1;
        tank->unk4 = 0;
    }
    return a_atomic;
}

// 0x80176220
bool WorldRenderer::AddClump(RpClump* a_clump, int a_unused) {
    m_materials.AddClump(a_clump);
    RpClumpForAllAtomics(a_clump, SetUpAtomic, this);
    return true;
}

// 0x80176274
RenderPass* WorldRenderer::AddPass(int a_type, int a_flags) {
    RenderPass* pass = 0;
    switch (a_type) {
    case PASS_TYPE_SKY:
        pass = new SkyPass(this, a_type, a_flags);
        break;
    case PASS_TYPE_MATERIAL:
        pass = new MaterialPass(this, a_type, a_flags);
        break;
    case PASS_TYPE_SORTED:
        pass = new SortedPass(this, a_type, a_flags);
        break;
    case PASS_TYPE_WORLD_PRIMITIVES:
        pass = new WorldPrimitivePass(this, a_type, a_flags);
        break;
    case PASS_TYPE_SCREEN_PRIMITIVES:
        pass = new ScreenPrimitivePass(this, a_type, a_flags);
        break;
    case PASS_TYPE_DECAL:
        pass = new MaterialPass(this, a_type, a_flags);
        break;
    }
    m_passes.Add(pass);
    return pass;
}

// 0x80176448
bool WorldRenderer::BeginFrame(RwCamera* a_camera, int a_stamp) {
    if (s_isInFrame) {
        return false;
    }
    m_frameStamp = a_stamp;
    unsigned int count = m_passes.Size();
    m_camera = a_camera;
    for (unsigned int i = 0; i < count; i++) {
        m_passes[i]->BeginFrame();
    }
    s_isInFrame = true;
    g_stateMaterial = (RpMaterial*)-1;
    return true;
}

// 0x801764F0
bool WorldRenderer::EndFrame() {
    s_isInFrame = false;
    unsigned int count = m_passes.Size();
    RwCameraBeginUpdate(m_camera);
    SetRenderState(8, 1);
    SetRenderState(6, 1); // z test
    SetRenderState(0x10, 1);
    SetRenderState(0xF, m_fogColor); // fog color
    m_camera->fogPlane = m_fogDistance;
    if (m_isFogOn != 0) {
        SetRenderState(0xE, 1); // fog
    } else {
        SetRenderState(0xE, 1);
        SetRenderState(0xE, 0);
    }
    m_currentFogColor = m_fogColor;
    for (unsigned int i = 0; i < count; i++) {
        m_passes[i]->Draw();
    }
    SetRenderState(0xE, 0);
    RwCameraEndUpdate(m_camera);
    m_camera = 0;
    return true;
}

static inline bool HasCullSphere(const ClumpData* a_data) {
    return a_data != 0 && a_data->m_cullSphere != 0;
}

// 0 outside the frustum, 1 inside, 2 across its edge
static inline int TestFrustumSphere(const Frustum& a_frustum, const RwSphere* a_sphere) {
    float radius = a_sphere->radius;
    int side = ARRAY_SIZE(a_frustum.m_planes);
    bool crossing = false;
    while (side--) {
        const Plane& plane = a_frustum.m_planes[side];
        float distance = plane.m_normal.x * a_sphere->center.x + plane.m_normal.y * a_sphere->center.y
                         + plane.m_normal.z * a_sphere->center.z - plane.m_distance;
        if (distance < -radius) {
            return 0;
        }
        if (distance < radius) {
            crossing = true;
        }
    }
    if (crossing) {
        return 2;
    }
    return 1;
}

// 0x80176670
extern "C" RpAtomic* RenderAtomicInPass(RpAtomic* a_atomic) {
    if ((a_atomic->object.object.flags & 4) == 0) { // not to be rendered
        return a_atomic;
    }
    AtomicData* data = GetAtomicData(a_atomic);
    if (!s_isInFrame) {
        return data->m_renderCallBack(a_atomic);
    }
    if (s_worldRenderer->m_frameStamp != -1 && data->m_drawStamp == s_worldRenderer->m_frameStamp) {
        return a_atomic;
    }
    ClumpData* clumpData = a_atomic->clump != 0 ? (ClumpData*)((char*)a_atomic->clump + g_clumpDataOffset) : 0;
    RenderPass* pass = s_worldRenderer->m_passes[data->m_pass];
    if (pass->m_type == PASS_TYPE_SKY) {
        data->m_flags |= ATOMIC_CROSSES_FRUSTUM;
        data->m_flags &= ~ATOMIC_FOGGED;
    } else {
        const RwSphere* sphere;
        if (HasCullSphere(clumpData)) {
            sphere = clumpData->m_cullSphere;
        } else {
            sphere = RpAtomicGetWorldBoundingSphere(a_atomic);
        }
        // Cull by the bounding sphere, or one with the data's radius at its center
        const RwSphere* cull;
        if (RpPrtStdAtomicGetEmitter(a_atomic) != 0) {
            cull = sphere;
        } else if (data->m_cullRadius) {
            RwSphere* sized = &s_cullSphere;
            sized->center = sphere->center;
            sized->radius = data->m_cullRadius;
            cull = sized;
        } else {
            cull = sphere;
        }
        if (s_worldRenderer->m_useFrustum != 0) {
            int seen = TestFrustumSphere(s_worldRenderer->m_frustum, cull);
            if (seen == 0) {
                g_wasAtomicSeen = 0;
                return a_atomic;
            }
            if (seen == 2) {
                data->m_flags |= ATOMIC_CROSSES_FRUSTUM;
            } else {
                data->m_flags &= ~ATOMIC_CROSSES_FRUSTUM;
            }
        } else {
            int seen = RwCameraFrustumTestSphere(s_worldRenderer->m_camera, cull);
            if (seen == 0) {
                return a_atomic;
            }
            if (seen == 1) {
                data->m_flags |= ATOMIC_CROSSES_FRUSTUM;
            } else {
                data->m_flags &= ~ATOMIC_CROSSES_FRUSTUM;
            }
        }
        g_wasAtomicSeen = 1;
        if (s_worldRenderer->m_isFogOn != 0) {
            data->m_flags |= ATOMIC_FOGGED;
        } else {
            data->m_flags &= ~ATOMIC_FOGGED;
        }
        // Turn a billboard's frame to the camera, keeping its place (and up, if upright)
        if (data->m_flags & ATOMIC_BILLBOARD) {
            RwMatrixTag* cameraMatrix =
                RwFrameGetLTM(static_cast<RwFrame*>(s_worldRenderer->m_camera->object.object.parent));
            RwFrame* frame = static_cast<RwFrame*>(a_atomic->object.object.parent);
            RwMatrixTag* ltm = RwFrameGetLTM(frame);
            if (data->m_flags & ATOMIC_BILLBOARD_UPRIGHT) {
                RwMatrixTag matrix;
                matrix.pos = ltm->pos;
                RwV3dNormalize(&matrix.up, &ltm->up);
                matrix.at.x = cameraMatrix->pos.x - matrix.pos.x;
                matrix.at.y = cameraMatrix->pos.y - matrix.pos.y;
                matrix.at.z = cameraMatrix->pos.z - matrix.pos.z;
                RwV3dNormalize(&matrix.at, &matrix.at);
                matrix.right.x = matrix.up.y * matrix.at.z - matrix.up.z * matrix.at.y;
                matrix.right.y = matrix.up.z * matrix.at.x - matrix.up.x * matrix.at.z;
                matrix.right.z = matrix.up.x * matrix.at.y - matrix.up.y * matrix.at.x;
                RwV3dNormalize(&matrix.right, &matrix.right);
                matrix.at.x = matrix.right.y * matrix.up.z - matrix.right.z * matrix.up.y;
                matrix.at.y = matrix.right.z * matrix.up.x - matrix.right.x * matrix.up.z;
                matrix.at.z = matrix.right.x * matrix.up.y - matrix.right.y * matrix.up.x;
                RwV3dNormalize(&matrix.at, &matrix.at);
                RwV3d at = ltm->at;
                RwV3dNormalize(&at, &at);
                if (matrix.at.x * at.x + matrix.at.y * at.y + matrix.at.z * at.z < 0.9999f) {
                    if (data->m_flags & ATOMIC_BILLBOARD_KEEPS_SCALE) {
                        Vector3 scale;
                        MatrixGetScale(ltm, &scale);
                        RwMatrixScale(&matrix, (RwV3d*)&scale, 1);
                    }
                    RwV3d up = frame->modelling.up;
                    RwV3d pos = frame->modelling.pos;
                    TransformFrame(frame, &matrix, 0);
                    frame->modelling.pos = pos;
                    frame->modelling.up = up;
                    frame->modelling.flags &= ~MATRIX_IDENTITY;
                }
            } else {
                const RwV3d* eye = &cameraMatrix->pos;
                const RwV3d* centre = &ltm->pos;
                RwV3d dir;
                dir.x = eye->x - centre->x;
                dir.y = eye->y - centre->y;
                dir.z = eye->z - centre->z;
                RwV3dNormalize(&dir, &dir);
                RwV3d at = ltm->at;
                RwV3dNormalize(&at, &at);
                if (dir.x * at.x + dir.y * at.y + dir.z * at.z <= 0.9999f) {
                    RwMatrixTag matrix;
                    AimMatrix(&matrix, centre, eye, &cameraMatrix->up);
                    if (data->m_spinSpeed) {
                        RwV3d axis = {0.0f, 0.0f, 1.0f};
                        RwMatrixRotate(&matrix, &axis, 0.001f * (data->m_spinSpeed * g_timeMs), 1);
                    }
                    if (data->m_flags & ATOMIC_BILLBOARD_KEEPS_SCALE) {
                        Vector3 scale;
                        MatrixGetScale(ltm, &scale);
                        RwMatrixScale(&matrix, (RwV3d*)&scale, 1);
                    }
                    RwV3d pos = frame->modelling.pos;
                    TransformFrame(frame, &matrix, 0);
                    frame->modelling.pos.x = pos.x;
                    frame->modelling.pos.y = pos.y;
                    frame->modelling.pos.z = pos.z;
                    frame->modelling.flags &= ~MATRIX_IDENTITY;
                }
            }
        }
    }
    data->m_allLights = s_worldRenderer->m_lightSets[s_worldRenderer->m_lightSets.m_size - 1].m_all;
#if AVOID_UB
    // the pass need not be a MaterialPass
    pass->AddAtomic(a_atomic);
#else
    static_cast<MaterialPass*>(pass)->AddAtomic(a_atomic);
#endif
    data->m_drawStamp = s_worldRenderer->m_frameStamp;
    return a_atomic;
}

static inline void SetVertex(TextVertex2D* a_vertex, float a_screenX, float a_screenY, float a_screenZ,
                             unsigned char a_red, unsigned char a_green, unsigned char a_blue,
                             unsigned char a_alpha) {
    a_vertex->x = a_screenX;
    a_vertex->y = a_screenY;
    a_vertex->z = a_screenZ;
    a_vertex->m_color.red = a_red;
    a_vertex->m_color.green = a_green;
    a_vertex->m_color.blue = a_blue;
    a_vertex->m_color.alpha = a_alpha;
}

// With texture coordinates
static inline void SetVertex(TextVertex2D* a_vertex, float a_screenX, float a_screenY, float a_screenZ,
                             float a_u, float a_v, const RwRGBA& a_color) {
    a_vertex->x = a_screenX;
    a_vertex->y = a_screenY;
    a_vertex->z = a_screenZ;
    a_vertex->m_u = a_u;
    a_vertex->m_v = a_v;
    a_vertex->m_color = a_color;
}

// 0x80176D10
void WorldRenderer::FillScreen(const float* a_color) {
    RwRGBA color;
    color.red = 255.0f * a_color[0];
    color.green = 255.0f * a_color[1];
    color.blue = 255.0f * a_color[2];
    color.alpha = 255.0f * a_color[3];
    float screenZ = RwEngineInstance->m_screenZ;
    float width = m_camera->frameBuffer->width;
    //! @bug: the height is taken from the width, so a viewport that is higher than it is wide (as in
    //! the side-by-side split screen) is only covered down to as far as it is wide. Nothing uses
    //! this: the minigames with such views don't fade them.
#if FIX_BUGS
    float height = m_camera->frameBuffer->height;
#else
    float height = m_camera->frameBuffer->width;
#endif
    ScreenPrimitivePass* pass = static_cast<ScreenPrimitivePass*>(m_passes.m_data[PASS_FLASH]);
    pass->QueueRenderState(1, 0);    // no texture
    pass->QueueRenderState(10, 5);   // source blend
    pass->QueueRenderState(0xB, 6);  // destination blend
    pass->QueueRenderState(0xC, 1);
    pass->QueueRenderState(8, 0);
    pass->QueueRenderState(6, 0);    // no z test
    TextVertex2D* vertices = pass->AddPrimitive(4, 4);
    SetVertex(&vertices[0], 0.0f, 0.0f, screenZ, 0.0f, 0.0f, color);
    SetVertex(&vertices[1], width, 0.0f, screenZ, 0.0f, 0.0f, color);
    SetVertex(&vertices[2], 0.0f, height, screenZ, 0.0f, 0.0f, color);
    SetVertex(&vertices[3], width, height, screenZ, 0.0f, 0.0f, color);
}

// 0x80176F04
void WorldRenderer::DrawBars(float a_aspect) {
    float width = m_camera->frameBuffer->width;
    float height = width / a_aspect;
    float barHeight = 0.5f * (height - width / (16.0f / 9.0f));
    float screenZ = RwEngineInstance->m_screenZ;
    ScreenPrimitivePass* pass = static_cast<ScreenPrimitivePass*>(m_passes.m_data[PASS_FLASH]);
    pass->QueueRenderState(0x14, 1); // cull mode
    pass->QueueRenderState(1, 0);    // no texture
    pass->QueueRenderState(0x1D, 8); // alpha function

    TextVertex2D* vertices = pass->AddPrimitive(5, 4);
    SetVertex(&vertices[0], 0.0f, 0.0f, screenZ, 0, 0, 0, 255);
    SetVertex(&vertices[1], 0.0f, barHeight, screenZ, 0, 0, 0, 255);
    SetVertex(&vertices[2], width, barHeight, screenZ, 0, 0, 0, 255);
    SetVertex(&vertices[3], width, 0.0f, screenZ, 0, 0, 0, 255);
    vertices = pass->AddPrimitive(5, 4);
    SetVertex(&vertices[0], 0.0f, height - barHeight, screenZ, 0, 0, 0, 255);
    SetVertex(&vertices[1], 0.0f, height, screenZ, 0, 0, 0, 255);
    SetVertex(&vertices[2], width, height, screenZ, 0, 0, 0, 255);
    SetVertex(&vertices[3], width, height - barHeight, screenZ, 0, 0, 0, 255);
}
