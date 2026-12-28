// The file name is made up (the original's isn't known).
// PlayerShadow, an object with a blob shadow: it renders a model into a texture, seen from above,
// for the shadow manager. The names are made up; unknown things keep their address names.
#include "game/minigames/goolagoon/inflatablepants/IThink_IP_Player.h"
#include "game/camera/FramingCameraMode.h"
#include "game/rendering/RenderWareUtil.h"
#include "game/rendering/RenderPass.h"
#include "game/system/SBLevel.h"
#include "engine/physics/Transform.h"
#include "engine/animation/AnimControllerEntry.h"
#include "engine/physics/ZoneCollisionWorld.h"
#include "engine/camera/CameraModeUtil.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/physics/CollisionObject.h"
#include "engine/world/Zone.h"
#include "engine/objects/parts/IPfx.h"
#include "engine/math/Frustum.h"
#include "engine/math/MatrixUtil.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "gmVector3Lib.h"
#include "engine/objects/parts/Module.h"
#include "engine/cutscenes/CutScenePlayer.h"
#include "engine/math/RwVector2d.h"
#include "engine/rendering/RwRaster.h"
#include "engine/rendering/RwTexture.h"
#include "engine/camera/RwCameraView.h"
#include "engine/objects/RpClump.h"

// A 2D immediate-mode vertex
struct QuadVertex {
    /* 0x00 */ float m_x;
    /* 0x04 */ float m_y;
    /* 0x08 */ float m_z;
    /* 0x0C */ RwRGBA m_color;
    /* 0x10 */ float m_u;
    /* 0x14 */ float m_v;
};

extern "C" {
void RwRasterDestroy(RwRaster* r);
void RwTextureSetRaster(RwTexture* t, RwRaster* r);
void RwTextureDestroy(RwTexture* t);
RwTexture* RwTextureCreate(RwRaster* r);
RwRaster* RwRasterCreate(int width, int height, int depth, int flags);
void RwRasterPushContext(RwRaster* r);
void RwRasterClear(int pixel);
void RwRasterPopContext();
bool RpClumpDestroy(RpClump* clump);
RpClump* fn_80351C54(RpClump* clump); // probably clones the clump
RpAtomic* AtomicDefaultRenderCallBack(RpAtomic* atomic);
RwCamera* RwCameraSetProjection(RwCamera* camera, int projection);
RwCamera* RwCameraSetViewWindow(RwCamera* camera, const RwV2d* window);
RwCamera* RwCameraSetNearClipPlane(RwCamera* camera, float d);
RwCamera* RwCameraSetFarClipPlane(RwCamera* camera, float d);
RwCamera* RwCameraClear(RwCamera* camera, RwRGBA* color, int mode);
RwCamera* RwCameraBeginUpdate(RwCamera* camera);
RwCamera* RwCameraEndUpdate(RwCamera* camera);
void RwGameCubeCameraTextureFlush(RwRaster* r, int x);
// Renders a clump
void fn_80351788(RpClump* clump);
}

inline Vector3::Vector3() {}

// 0x801CED34
PlayerShadow::PlayerShadow(const GameObjectHandle& a_handle)
    : ModelObject(a_handle, TYPE_FLAG_PLAYER_SHADOW), m_model(0), m_texture(0), m_blurRaster(0), m_isEnabled(false),
      m_offset(0.0f, 0.0f, 0.0f), m_boneName(0), m_hidesWhenAttached(false), m_ignoresCollision(false),
      m_followsOwnOffset(false), m_usesOwnMatrix(false), m_alwaysShown(false), m_boneId(-1) {
}

// 0x801CEDD4
PlayerShadow::~PlayerShadow() {
}

// A size in world units as the shadow box's 1/255 units
static inline float ToShadowUnits(float a_size) {
    a_size = 255.0f * a_size;
    return a_size;
}

// 0x801CEE54
// A second model name means the shadow is cast by a model of its own (m_model)
bool PlayerShadow::Init(World* a_world, ObjectData* a_data) {
    ModelObject::Init(a_world, a_data);
    PlayerShadowData* data = static_cast<PlayerShadowData*>(a_data);
    ShadowCaster::m_width = ToShadowUnits(data->m_width);
    ShadowCaster::m_depth = ToShadowUnits(data->m_depth);
    ShadowCaster::m_height = ToShadowUnits(data->m_height);
    m_modelResource = FindResourceIndex(data->m_modelName);
    ShadowCaster::m_maxDistance = data->m_maxDistance;
    ShadowCaster::m_fadeDistance = data->m_fadeDistance;
    m_boneName = data->m_boneName;       // bone the shadow follows
    m_hidesWhenAttached = data->m_hidesWhenAttached != 0;  // no shadow while the parent is attached to something
    m_ignoresCollision = data->m_ignoresCollision != 0;  // don't use the collision box
    m_followsOwnOffset = data->m_followsOwnOffset != 0;  // shift by the object's offset from its parent
    m_usesOwnMatrix = data->m_usesOwnMatrix != 0;  // face the way the object does, not its parent
    m_alwaysShown = data->m_alwaysShown != 0;  // shown even if the parent wasn't drawn lately
    m_offset = data->m_offset;       // offset
    m_model = 0;
    m_texture = 0;
    if (data->m_casterModelName != 0 && data->m_casterModelName[0] != '\0') {
        m_modelResource = 0xFF;
        m_casterResource = FindResourceIndex(data->m_casterModelName);
    } else {
        m_casterResource = 0xFF;
    }
    SetShadowEnabled(true);
    return true;
}

// 0x801CEFD4
void* PlayerShadow::GetShadowTexture() {
    if (m_texture != 0) {
        return m_texture;
    }
    return GetResourceData(m_modelResource);
}

// 0x801CF014
bool PlayerShadow::IsShadowShown() {
    if (m_render != 0 && !m_render->m_enabled) {
        return false;
    }
    GameObject* parent = GetParentObject();
    if (parent == 0) {
        return false;
    }
    if (m_hidesWhenAttached) {
        if (parent->GetOrCreateHierarchy()->GetParent() != 0) {
            return false;
        }
    }
    IRender* model = parent->m_render;
    if (model == 0) {
        return false;
    }
    if (m_isEnabled) {
        if (m_alwaysShown) {
            return true;
        }
        return m_world->m_drawFrame - model->m_drawnFrame < 0xF;
    }
    return false;
}

// 0x801CF114
// Cast from just above the bottom of the parent's collision box, or from its position
void PlayerShadow::GetShadowPosition(Vector3* a_position) {
    GameObject* parent = GetParentObject();
    ICollide* collide = parent->m_collide;
    CollisionObject* body;
    if (!m_ignoresCollision && collide != 0 && (body = collide->m_object) != 0) {
        a_position->x = body->m_center.x;
        a_position->y = body->m_center.y;
        a_position->z = body->m_center.z;
        a_position->y -= body->m_extent.y - 0.04f;
    } else {
        const RwV3d& parentPosition = RwFrameGetLTM(parent->m_frame)->pos;
        a_position->x = parentPosition.x;
        a_position->y = parentPosition.y;
        a_position->z = parentPosition.z;
    }
    if (m_boneName != 0 && strlen(m_boneName) != 0 && parent->m_animate != 0) {
        if (m_boneId < 0 && parent->GetOrCreateHierarchy() != 0) {
            m_boneId = parent->GetOrCreateHierarchy()->FindBoneId(m_boneName);
        }
        if (m_boneId >= 0) {
            Vector3 bone = parent->m_animate->GetBonePosition(m_boneId, false);
            // The bone's place, at the height found above
            bone.y = a_position->y;
            *a_position = bone;
        }
    }
    if (m_followsOwnOffset) {
        const RwMatrixTag* own = &m_frame->modelling;
        const RwMatrixTag* parentMatrix = &parent->m_frame->modelling;
        Vector3 origin(0.0f, 0.0f, 0.0f);
        PlacePoint(&origin, parentMatrix);
        Vector3 moved = own->pos;
        PlacePoint(&moved, parentMatrix);
        Vector3 offset = moved;
        offset -= origin;
        offset.y = 0.0f;
        *a_position += offset;
    }
    *a_position += m_offset;
}

// 0x801CF330
Zone* PlayerShadow::GetShadowZone() {
    if (m_zoneCount != 0) {
        return m_zones[0];
    }
    return 0;
}

// 0x801CF34C
void PlayerShadow::ScaleShadow(float* a_width, float* a_depth) {
    Vector3 scale;
    MatrixGetScale(&m_frame->modelling, &scale);
    *a_width *= scale.z;
    *a_depth *= scale.x;
}

// 0x801CF3B0
RwMatrixTag* PlayerShadow::GetShadowMatrix() {
    if (!m_usesOwnMatrix) {
        return RwFrameGetLTM(GetParentObject()->m_frame);
    }
    return RwFrameGetLTM(m_frame);
}

// 0x801CF3F0
void PlayerShadow::SetShadowEnabled(bool a_isOn) {
    if (a_isOn) {
        if (m_render == 0) {
            return;
        }
        if (ShadowCaster::m_width <= 1) {
            return;
        }
        m_render->m_preDraw = ShadowPreDraw;
        m_isEnabled = true;
    } else {
        m_isEnabled = false;
    }
}

// 0x801CF434
// Gives an atomic of the cloned model its own render callback again, not the renderer's
static RpAtomic* SetPluginRenderCallBack(RpAtomic* a_atomic, void* a_data) {
    a_atomic->renderCallBack = GetAtomicData(a_atomic)->m_renderCallBack;
    if (a_atomic->renderCallBack == 0) {
        a_atomic->renderCallBack = AtomicDefaultRenderCallBack;
    }
    return a_atomic;
}

// 0x801CF460
bool PlayerShadow::Unload() {
    if (m_blurRaster != 0) {
        RwRasterDestroy(m_blurRaster);
        m_blurRaster = 0;
    }
    if (m_texture != 0) {
        RwRaster* raster = m_texture->raster;
        RwTextureSetRaster(m_texture, 0);
        RwRasterDestroy(raster);
        RwTextureDestroy(m_texture);
        m_texture = 0;
    }
    if (m_model != 0) {
        RpClumpDestroy(m_model);
        m_model = 0;
    }
    if (m_world != 0) {
        static_cast<SBLevel*>(m_world)->m_shadows.RemoveShadow(this);
    }
    return GameObject::Unload();
}

// 0x801CF51C
// Clones the shadow's model and creates the 32x32 textures
void PlayerShadow::OnLoaded() {
    GameObject::OnLoaded();
    if (m_casterResource != 0xFF && m_model == 0) {
        m_model = (RpClump*)GetResourceData(m_casterResource);
        if (m_model != 0) {
            m_model = fn_80351C54(m_model);
            IRender* model = GetParentRender();
            void* clump = model != 0 ? model->GetClump() : 0;
            RpHAnimHierarchy* hierarchy;
            if (clump != 0 && (hierarchy = GetClumpHierarchy((RpClump*)clump)) != 0) {
                SetClumpHierarchy(m_model, hierarchy);
            }
            RpClumpForAllAtomics(m_model, SetPluginRenderCallBack, 0);
            // RenderWare's raster flags: textures a camera draws into (5), 32 bits a pixel (0x500)
            RwRaster* work = RwRasterCreate(32, 32, 32, 0x505);
            RwRasterPushContext(work);
            RwRasterClear(0);
            RwRasterPopContext();
            m_blurRaster = work;
            RwRaster* shadow = RwRasterCreate(32, 32, 32, 0x505);
            RwRasterPushContext(shadow);
            RwRasterClear(0);
            RwRasterPopContext();
            if (shadow != 0) {
                m_texture = RwTextureCreate(shadow);
                if (m_texture != 0) {
                    RwTexture* texture = m_texture;
                    texture->filterAddressing = (texture->filterAddressing & ~0xFF) | 2; // filter mode
                }
            }
        }
    } else {
        m_model = 0;
        m_texture = 0;
        m_blurRaster = 0;
    }
}

// 0x801CF678
// A black quad, its texture coordinates offset by a_uv (a_recipZ is unused)
static bool DrawBlackQuad(float a_left, float a_top, float a_right, float a_bottom, float a_depth, float a_recipZ,
                          float a_uv) {
    QuadVertex vertices[4];
    float uvEnd = 1.0f + a_uv;
    vertices[0].m_x = a_left;
    vertices[0].m_y = a_top;
    vertices[0].m_z = a_depth;
    vertices[0].m_color.red = 0;
    vertices[0].m_color.green = 0;
    vertices[0].m_color.blue = 0;
    vertices[0].m_color.alpha = 255;
    vertices[0].m_u = a_uv;
    vertices[0].m_v = a_uv;
    vertices[1].m_x = a_left;
    vertices[1].m_y = a_bottom;
    vertices[1].m_z = a_depth;
    vertices[1].m_color.red = 0;
    vertices[1].m_color.green = 0;
    vertices[1].m_color.blue = 0;
    vertices[1].m_color.alpha = 255;
    vertices[1].m_u = a_uv;
    vertices[1].m_v = uvEnd;
    vertices[2].m_x = a_right;
    vertices[2].m_y = a_top;
    vertices[2].m_z = a_depth;
    vertices[2].m_color.red = 0;
    vertices[2].m_color.green = 0;
    vertices[2].m_color.blue = 0;
    vertices[2].m_color.alpha = 255;
    vertices[2].m_u = uvEnd;
    vertices[2].m_v = a_uv;
    vertices[3].m_x = a_right;
    vertices[3].m_y = a_bottom;
    vertices[3].m_z = a_depth;
    vertices[3].m_color.red = 0;
    vertices[3].m_color.green = 0;
    vertices[3].m_color.blue = 0;
    vertices[3].m_color.alpha = 255;
    vertices[3].m_u = uvEnd;
    vertices[3].m_v = uvEnd;
    RwEngineInstance->m_renderPrimitive(4, vertices, 4);
    return true;
}

// 0x801CF754
IRender* PlayerShadow::GetParentRender() {
    GameObject* parent = GetParentObject();
    return parent != 0 ? parent->m_render : 0;
}

// 0x801CF788
GameObject* PlayerShadow::GetParentObject() {
    IHierarchy* parent = GetOrCreateHierarchy()->GetParent();
    return parent != 0 ? parent->GetOwner() : 0;
}

// Blurs the shadow by drawing it into a second raster a texel off and back, twice
static void BlurShadow(RwCamera* a_camera, RwRaster* a_shadow, RwRaster* a_work) {
    float width = a_shadow->width;
    float uv = 1.0f / width;
    float recipZ = 1.0f / a_camera->farPlane;
    for (unsigned int i = 0; i < 2; i++) {
        a_camera->frameBuffer = a_work;
        if (RwCameraBeginUpdate(a_camera) != 0) {
            RwEngineInstance->m_setRenderState(10, (void*)2);
            RwEngineInstance->m_setRenderState(11, (void*)1);
            RwEngineInstance->m_setRenderState(6, 0);
            RwEngineInstance->m_setRenderState(8, 0);
            RwEngineInstance->m_setRenderState(9, (void*)2);
            RwEngineInstance->m_setRenderState(1, a_shadow);
            DrawBlackQuad(0.0f, 0.0f, width, width, RwEngineInstance->m_farScreenZ, recipZ, uv);
            RwCameraEndUpdate(a_camera);
            RwGameCubeCameraTextureFlush(a_camera->frameBuffer, 0);
        }
        a_camera->frameBuffer = a_shadow;
        if (RwCameraBeginUpdate(a_camera) != 0) {
            RwEngineInstance->m_setRenderState(1, a_work);
            DrawBlackQuad(0.0f, 0.0f, width, width, RwEngineInstance->m_farScreenZ, recipZ, 0.0f);
            RwEngineInstance->m_setRenderState(10, (void*)5);
            RwEngineInstance->m_setRenderState(11, (void*)6);
            RwCameraEndUpdate(a_camera);
            RwGameCubeCameraTextureFlush(a_camera->frameBuffer, 0);
        }
    }
}

// Always true; the unused height is left to match
static inline bool IsShadowAllowed(GameObject* a_object) {
    float height = fabsf(a_object->m_frame->modelling.pos.y);
    return true;
}

// 0x801CF7CC
void PlayerShadow::RenderShadowTexture(RwCamera* a_camera) {
    if (m_texture == 0 || GetParentRender() == 0 || !IsShadowAllowed(GetParentObject())) {
        return;
    }
    if (m_model != 0) {
        // Seen from above, without perspective
        RwSphere sphere;
        GetClumpBoundingSphere(m_model, &sphere);
        RwV2d window;
        window.x = 0.70710677f * sphere.radius;
        window.y = window.x;
        RwCameraSetProjection(a_camera, 2);
        RwCameraSetViewWindow(a_camera, &window);
        RwV3d pos = {0.0f, 0.0f, 0.0f};
        pos.y = 1.5f * sphere.radius;
        RwV3d target = {0.0f, 0.0f, 0.0f};
        RwV3d up = {0.0f, 0.0f, -1.0f};
        AimFrame(static_cast<RwFrame*>(a_camera->object.object.parent), &pos, &target, &up);
        RwRaster* shadow = m_texture->raster;
        a_camera->frameBuffer = shadow;
        RwCameraSetNearClipPlane(a_camera, 0.1f);
        RwCameraSetFarClipPlane(a_camera, 5.0f * sphere.radius);
        RwRGBA clear = {255, 255, 255, 0};
        // RenderWare's clear flags: the picture
        RwCameraClear(a_camera, &clear, 1);
        RwCameraBeginUpdate(a_camera);
        RwEngineInstance->m_setRenderState(10, (void*)5);
        RwEngineInstance->m_setRenderState(11, (void*)6);
        fn_80351788(m_model);
        RwCameraEndUpdate(a_camera);
        RwGameCubeCameraTextureFlush(shadow, 0);

        BlurShadow(a_camera, shadow, m_blurRaster);
        a_camera->frameBuffer = 0;
        a_camera->frameBuffer = shadow;
        // RenderWare's clear flags: the depth buffer
        RwCameraClear(a_camera, &clear, 2);
    }
}
