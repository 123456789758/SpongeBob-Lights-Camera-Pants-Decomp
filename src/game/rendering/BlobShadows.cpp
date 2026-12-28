// The file name is made up (the original's isn't known).
// The blob shadow manager: draws each caster's texture on the collision triangles below it. The
// names are made up; unknown things keep their address names.

#include "game/rendering/BlobShadows.h"
#include "game/camera/FramingCameraMode.h"
#include "engine/objects/parts/IRenderPart.h"
#include "engine/physics/CollisionObject.h"
#include "engine/physics/ZoneCollisionWorld.h"
#include "engine/camera/Camera.h"
#include "engine/world/World.h"
#include "game/rendering/Viewport.h"
#include "engine/math/Frustum.h"
#include "engine/math/MatrixUtil.h"
#include "game/rendering/WorldRenderer.h"
#include "game/rendering/PrimitivePasses.h"
#include "engine/math/RwVector2d.h"
#include "engine/rendering/RwTexture.h"
#include "game/system/SBLevel.h"
#include <new>
#include <stdint.h>

extern "C" {
RwCamera* RwCameraCreate();
bool RwCameraDestroy(RwCamera* camera);
void _rwObjectHasFrameSetFrame(void* object, RwFrame* frame);
RpWorld* RpWorldCreate(RwBBox* box);
bool RpWorldDestroy(RpWorld* world);
RpWorld* RpWorldAddCamera(RpWorld* world, RwCamera* camera);
RpWorld* RpWorldRemoveCamera(RpWorld* world, RwCamera* camera);
}

inline Vector3::Vector3() {}

// Its own, not Vector3Normalize.h's, which changes the code here
static inline void NormalizeVector(Vector3* a_vector) {
    float length = Length(*a_vector);
    if (length == 0.0f) {
        a_vector->x = a_vector->y = a_vector->z = 0.0f;
    } else {
        *a_vector *= 1.0f / length;
    }
}

static inline ZoneCollisionWorld* GetCollisionWorld() {
    return g_world != 0 ? g_world->m_collisionWorld : 0;
}

static inline WorldPrimitivePass* GetShadowPass() {
    return static_cast<WorldPrimitivePass*>(GetWorldRenderer()->m_passes.m_data[PASS_FX_DECAL]);
}

static inline void SetVector(RwV3d* a_vector, float a_newX, float a_newY, float a_newZ) {
    a_vector->x = a_newX;
    a_vector->y = a_newY;
    a_vector->z = a_newZ;
}

// a_boxPosition: x and z are the texture coordinates; a_level is the height in the box (0 bottom, 1
// at the caster), for the darkness: fades to nothing at the bottom
static inline void AddShadowVertex(Array<TextVertex3D>* a_vertices,
                                   const Vector3* a_point, const Vector3& a_boxPosition, float a_level,
                                   float a_alpha) {
    TextVertex3D& vertex = a_vertices->AddNew();
    Vector3 position = *a_point;
    SetVector(&vertex.m_position, position.x, position.y, position.z);
    vertex.m_u = a_boxPosition.x;
    vertex.m_v = a_boxPosition.z;
    float dark = sin(0.5f * (3.1415927f * a_level));
    vertex.m_color.red = 255;
    vertex.m_color.green = 255;
    vertex.m_color.blue = 255;
    vertex.m_color.alpha = (int)(a_alpha * dark);
}

// 0x801CFC2C
ShadowCaster::ShadowCaster() {
    m_width = 0;
    m_depth = 0;
    m_height = 0;
    m_shadow = 0;
    m_maxDistance = 25.0f;
    m_fadeDistance = 0.0f;
}

// 0x801CFC60
ShadowCaster::~ShadowCaster() {
    if (m_shadow != 0) {
        m_shadow->SetCaster(0);
    }
}

// 0x801CFCCC
void Shadow::SetCaster(ShadowCaster* a_caster) {
    m_caster = a_caster;
    if (a_caster != 0) {
        m_key = (uintptr_t)a_caster;
    }
}

inline Shadow::~Shadow() {
    if (m_triangles != 0) {
        MemFree(m_triangles);
    }
    if (m_caster != 0) {
        m_caster->m_shadow = 0;
    }
}

// 0x801CFCE0
ShadowManager::ShadowManager() : m_table(32) {
    m_camera = RwCameraCreate();
    _rwObjectHasFrameSetFrame(m_camera, RwFrameCreate());
    static const RwBBox box = {{100000.0f, 100000.0f, 100000.0f},
                               {-100000.0f, -100000.0f, -100000.0f}};
    RwBBox bounds = box;
    m_world = RpWorldCreate(&bounds);
    RpWorldAddCamera(m_world, m_camera);
}

// 0x801CFDD0
ShadowManager::~ShadowManager() {
    if (m_camera != 0) {
        if (m_world != 0) {
            RpWorldRemoveCamera(m_world, m_camera);
            RpWorldDestroy(m_world);
        }
        RwFrame* frame = static_cast<RwFrame*>(m_camera->object.object.parent);
        if (frame != 0) {
            _rwObjectHasFrameSetFrame(m_camera, 0);
            RwFrameDestroy(frame);
        }
        m_camera->frameBuffer = 0;
        RwCameraDestroy(m_camera);
    }
    RemoveAll();
}

// Not in the game (stripped, so its name and body are a guess): a call to RenderShadowTexture here
// puts the two empty virtual functions in the order the game has them
void ShadowManager::RenderTextures() {
    ShadowTable::Iterator it;
    for (it = m_table.First(); it.IsValid(); it.Inc()) {
        ShadowCaster* caster = it->GetCaster();
        if (caster != 0) {
            caster->RenderShadowTexture(m_camera);
        }
    }
}

static float InverseSize(float a_low, float a_high) {
    return 1.0f / (a_high - a_low);
}

// The transform taking the box x0..x1, y0..y1, z0..z1 to 0..1 on each axis
static inline void MakeBoxTransform(Transform* a_transform, float a_minX, float a_minY, float a_minZ, float a_maxX,
                                    float a_maxY, float a_maxZ) {
    a_transform->m_flags = 0;
    a_transform->m_right.x = InverseSize(a_minX, a_maxX);
    a_transform->m_up.x = 0.0f;
    a_transform->m_at.x = 0.0f;
    a_transform->m_pos.x = 0.5f - (a_maxX + a_minX) / (2.0f * (a_maxX - a_minX));
    a_transform->m_right.y = 0.0f;
    a_transform->m_up.y = InverseSize(a_minY, a_maxY);
    a_transform->m_at.y = 0.0f;
    a_transform->m_pos.y = 0.5f - (a_maxY + a_minY) / (2.0f * (a_maxY - a_minY));
    a_transform->m_right.z = 0.0f;
    a_transform->m_up.z = 0.0f;
    a_transform->m_at.z = InverseSize(a_minZ, a_maxZ);
    a_transform->m_pos.z = 0.5f - (a_maxZ + a_minZ) / (2.0f * (a_maxZ - a_minZ));
}

static float Half(float a_size) {
    float half = 0.5f * a_size;
    return half;
}

// 0x801CFEFC
// Each shadow is a box hanging below its caster. The collision triangles in it are collected (again
// when the caster moves too far), clipped to the box and drawn with the caster's texture.
void ShadowManager::Draw() {
    Camera* camera = g_drawingViewport != 0 ? g_drawingViewport->GetCamera() : 0;
    if (camera == 0) {
        return;
    }
    Vector3 eye;
    eye.x = eye.y = eye.z = 0.0f;
    eye = RwFrameGetLTM(camera->m_frame)->pos;

    ShadowTable::Iterator it;
    it = m_table.First();
    while (it.IsValid()) {
        Shadow* shadow = it.Resolve();
        bool remove = false; // its caster has gone or isn't casting
        ShadowCaster* caster = shadow->GetCaster();
        if (caster != 0) {
            float width = caster->GetWidth();
            float depth = caster->GetDepth();
            caster->ScaleShadow(&width, &depth);
            float radius = Greater(width, depth);
            float height = caster->GetHeight();
            float halfHeight = Half(height);
            RwTexture* texture = static_cast<RwTexture*>(caster->GetShadowTexture());
            Vector3 position;
            caster->GetShadowPosition(&position);
            Zone* room = caster->GetShadowZone();
            if (caster->IsShadowShown() && room != 0) {
                float distSq = (eye - position).LengthSquared();
                if (distSq < caster->m_maxDistance * caster->m_maxDistance) {
                    // Whether it has moved out of the box the triangles were collected in
                    Vector3 old(shadow->m_center.x, shadow->m_center.y, shadow->m_center.z);
                    Vector3 now(position.x, position.y, position.z);
                    Vector3 moved = old - now;
                    moved.y = 0.0f;
                    bool stale = radius + Length(moved) > shadow->m_size;
                    if (fabsf(old.y + height - now.y) >= 0.9f * halfHeight) {
                        stale = true;
                    }
                    if (shadow->m_size == 0.0f || stale) {
                        // Collect the triangles again, from a box four times as wide
                        Vector3 center;
                        float size = 4.0f * radius;
                        Vector3 extent(size, height, size);
                        center = position;
                        center.y -= height;
                        shadow->m_center = center;
                        shadow->m_size = size;
                        m_objects.Resize(0);
                        m_triangles.Resize(0);
                        ZoneCollisionWorld* world = GetCollisionWorld();
                        if (world != 0 &&
                            world->QueryBox(&center, &extent, &m_objects, GROUP_ALL, (uintptr_t)room,
                                            false, false)) {
                            // Shadows don't fall on objects of kind 5
                            unsigned int index = 0;
                            while (index < m_objects.m_size) {
                                if (m_objects.m_data[index]->m_kind == 5) {
                                    m_objects.RemoveAt(index);
                                } else {
                                    index++;
                                }
                            }
                            for (unsigned int i = 0; i < m_objects.m_size; i++) {
                                m_polygons.Resize(0);
                                if (m_objects.m_data[i]->TestBox(&center, &extent, &m_polygons)) {
                                    for (unsigned int j = 0; j < m_polygons.m_size; j++) {
                                        CollisionPolygon poly;
                                        if (m_objects.m_data[i]->GetPolygon(m_polygons.m_data[j], &poly) &&
                                            poly.m_normal.y > 0.087f) { // not nearly vertical
                                            ShadowTriangle& triangle = m_triangles.AddNew();
                                            triangle.m_corners[0] = poly.m_vertices[0];
                                            triangle.m_corners[1] = poly.m_vertices[1];
                                            triangle.m_corners[2] = poly.m_vertices[2];
                                            triangle.m_normal = poly.m_normal;
                                        }
                                    }
                                }
                            }
                        }
                        if (shadow->m_triangles != 0) {
                            MemFree(shadow->m_triangles);
                            shadow->m_triangles = 0;
                        }
                        if (m_triangles.m_size != 0) {
                            shadow->m_triangles = static_cast<ShadowTriangle*>(
                                MemAlloc(m_triangles.m_size * sizeof(ShadowTriangle), MEM_LARGE_POOLS));
                            memcpy(shadow->m_triangles, m_triangles.m_data,
                                   m_triangles.m_size * sizeof(ShadowTriangle));
                        }
                        shadow->m_triangleCount = m_triangles.m_size;
                    }

                    // The box is turned the way the caster faces, but kept level
                    Frustum box;
                    Vector3 forward = caster->GetShadowMatrix()->at;
                    Vector3 down(0.0f, -1.0f, 0.0f);
                    Vector3 at = forward;
                    Vector3 right;
                    at.y = 0.0f;
                    if (IsZero(at)) {
                        at = Vector3(0.0f, 0.0f, 1.0f);
                    } else {
                        NormalizeVector(&at);
                    }
                    right.x = at.z;
                    right.y = 0.0f;
                    right.z = -at.x;
                    width *= Length(at);
                    depth *= Length(right);
                    NormalizeVector(&at);
                    NormalizeVector(&right);

                    // From the world to the box
                    Transform view;
                    view.SetIdentity();
                    view.m_right.x = right.x;
                    view.m_right.y = right.y;
                    view.m_right.z = right.z;
                    Vector3 up = -down;
                    view.m_up.x = up.x;
                    view.m_up.y = up.y;
                    view.m_up.z = up.z;
                    view.m_at.x = at.x;
                    view.m_at.y = at.y;
                    view.m_at.z = at.z;
                    view.m_pos.x = position.x;
                    view.m_pos.y = position.y;
                    view.m_pos.z = position.z;

                    Transform toBox;
                    // The box on its own axes: the caster is in the middle of its top
                    float x0 = -depth;
                    float x1 = depth;
                    float y0 = -height;
                    float y1 = 0.0f;
                    float z0 = -width;
                    float z1 = width;
                    MakeBoxTransform(&toBox, x0, y0, z0, x1, y1, z1);
                    TransformInvertRigid(&view);
                    MatrixPrepend(reinterpret_cast<RwMatrixTag*>(&toBox),
                                  reinterpret_cast<RwMatrixTag*>(&view));
                    box.SetOrthographic(depth, width, 0.0f, height, &position, &down, &right, &at);

                    // Clip the triangles to it, as fans
                    Vector3 clipped[16];
                    m_vertices.Resize(0);
                    float far = caster->m_maxDistance;
                    float dist = sqrtf(distSq);
                    float alpha = 127.5f * Lesser(1.0f, (far - dist) / caster->m_fadeDistance);
                    for (unsigned int i = 0; i < shadow->m_triangleCount; i++) {
                        int count = box.ClipPolygon(shadow->m_triangles[i].m_corners, 3, clipped, ~0);
                        if (count != 0) {
                            for (int j = 0; j < count - 2; j++) {
                                Vector3 uv;
                                const Vector3* point = &clipped[0];
                                TransformPoint(&uv, point, &toBox);
                                AddShadowVertex(&m_vertices, point, uv, Clamp(uv.y, 0.0f, 1.0f), alpha);
                                point = &clipped[j + 1];
                                TransformPoint(&uv, point, &toBox);
                                AddShadowVertex(&m_vertices, point, uv, Clamp(uv.y, 0.0f, 1.0f), alpha);
                                point = &clipped[j + 2];
                                TransformPoint(&uv, point, &toBox);
                                AddShadowVertex(&m_vertices, point, uv, Clamp(uv.y, 0.0f, 1.0f), alpha);
                            }
                        }
                    }

                    if (m_vertices.m_size != 0 && texture != 0) {
                        WorldPrimitivePass* pass = GetShadowPass();
                        // Blended without z writes, with the texture's own filter, clamped
                        pass->QueueRenderState(1, reinterpret_cast<uintptr_t>(texture->raster));
                        pass->QueueRenderState(0xC, 1);
                        pass->QueueRenderState(8, 0);
                        pass->QueueRenderState(9, texture->filterAddressing & 0xFF);
                        pass->QueueRenderState(2, 3);
                        pass->QueueRenderState(0xA, 5);
                        pass->QueueRenderState(0xB, 6);
                        TextVertex3D* vertices = pass->AddPrimitive(3, m_vertices.m_size, 0x19);
                        memcpy(vertices, m_vertices.m_data,
                               m_vertices.m_size * sizeof(TextVertex3D));
                    }
                }
            } else {
                remove = true;
            }
        } else {
            remove = true;
        }
        if (remove) {
            Shadow* removed = m_table.Remove(it);
            removed->~Shadow();
            MemFree(removed);
        } else {
            it.Inc();
        }
    }
}

// 0x801D154C
void ShadowPreDraw(IRender* a_part) {
    PlayerShadow* object = static_cast<PlayerShadow*>(a_part->IComponent::m_owner);
    if (object->m_isEnabled) {
        World* world = object->m_world;
        IRender* model = object->GetParentRender();
        if (model != 0 && world != 0 &&
            (world->m_drawFrame - model->m_drawnFrame < 2 || object->m_alwaysShown)) {
            static_cast<SBLevel*>(world)->m_shadows.AddShadow(object);
        }
    }
}

// 0x801D15DC
void ShadowManager::AddShadow(ShadowCaster* a_caster) {
    unsigned int key = (uintptr_t)a_caster;
    if (m_table.Find(key) == 0) {
        Shadow* shadow = (Shadow*)MemAlloc(sizeof(Shadow), 0);
        new (shadow) Shadow;
        shadow->SetCaster(a_caster);
        a_caster->m_shadow = shadow;
        shadow->m_triangles = 0;
        shadow->m_triangleCount = 0;
        shadow->m_size = 0.0f;
        m_table.Insert(shadow);
    }
}

// 0x801D1688
void ShadowManager::RemoveShadow(ShadowCaster* a_caster) {
    unsigned int key = (uintptr_t)a_caster;
    Shadow* shadow = m_table.Find(key);
    if (shadow != 0) {
        m_table.Remove(shadow);
        shadow->~Shadow();
        MemFree(shadow);
    }
}

// 0x801D1710
void ShadowManager::RemoveAll() {
    ShadowTable::Iterator it;
    it = m_table.First();
    while (it.IsValid()) {
        Shadow* shadow = m_table.Remove(it);
        shadow->~Shadow();
        MemFree(shadow);
    }
}
