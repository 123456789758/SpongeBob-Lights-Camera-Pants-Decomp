// The file name is made up (the original's isn't known).
// A zone (a room of the level): its resources and collision, its objects and lights, and drawing it
// and the zones seen through its portals. The names are made up.
#include "engine/world/Zone.h"
#include "game/rendering/WorldRenderer.h"
#include "game/rendering/RenderWareUtil.h"
#include "engine/objects/GameObject.h"
#include "engine/physics/StaticCollisionMesh.h"
#include "engine/objects/parts/Module.h"
#include "engine/memory/EngineHeap.h"
#include "engine/files/Streams.h"
#include "engine/world/RpLight.h"
#include "engine/objects/RpClump.h"
#include "engine/world/World.h"
#include <string.h>

inline Vector3::Vector3() {}

// The frustum the zones are being drawn through
extern Frustum* g_viewFrustum;
// The offset of a clump's extension data
extern int g_clumpDataOffset;

extern "C" {
RwMatrixTag* RwMatrixOptimize(RwMatrixTag* matrix, void* tolerance);
void fn_80351788(void* clump);
}

// An object with a light
class ZoneLightObject : public GameObject {
public:
    /* 0x70 */ float m_radius;
    /* 0x74 */ RpLight* m_light;
};

// The clump's collision mesh (its extension data)
struct ClumpCollisionData {
    /* 0x00 */ RwSphere* m_cullSphere;
    /* 0x04 */ CollisionMeshData* m_collisionData;
};

// Marks the end of the load queue
void SetLoadBarrier();

// 0x8006E550
Zone::Zone(World* a_world, ZoneData* a_data) {
    m_flags = 0;
    m_world = a_world;
    m_data = a_data;
    m_collision = 0;
    m_clump = 0;
    m_fogOn = a_data->m_fogOn;
    m_fogColor = a_data->m_fogColor;
    m_fogFar = a_data->m_fogFar;
    m_visibleStamp = 0;
    m_groupStamp = 0;
    if (strcmp(a_data->m_name, "zpw") != 0) {
        ResourceSet* resources = a_world->GetPackResources(a_data->m_pack);
        TakeResources(resources);
    }
    a_world->m_collisionWorld->AddIndex((unsigned int)this, Vector3(a_data->m_boxMin),
                                        Vector3(a_data->m_boxMax));
}

// 0x8006E6DC
Zone::~Zone() {
    DropResources();
}

// 0x8006E7B8
void Zone::Destroy() {
    // Marked loaded so that Unload runs
    m_flags |= ZONE_LOADED;
    Unload();
    for (unsigned int i = 0; i < m_extraResources.m_size; i++) {
        ResourceUser* user = m_extraResources.m_data[i];
        user->~ResourceUser();
        MemFree(user);
    }
    m_extraResources.Resize(0);
    m_world->m_collisionWorld->RemoveIndex((unsigned int)this);
    delete this;
}

// Whether all of the given bits of m_flags are set
static inline bool HasFlags(const Zone* a_zone, unsigned int a_flags) {
    return (a_zone->m_flags & a_flags) == a_flags;
}

// 0x8006E8B0
bool Zone::Load() {
    if (!HasFlags(this, ZONE_LOADED)) {
        m_flags |= ZONE_LOADED;
        LoadResources();
        for (unsigned int i = 0; i < m_extraResources.m_size; i++) {
            m_extraResources.m_data[i]->LoadResources();
        }
        for (unsigned int i = 0; i < m_objects.m_size; i++) {
            m_objects.m_data[i]->Load();
        }
        SetLoadBarrier();
    }
    return true;
}

// 0x8006E974
bool Zone::Unload() {
    unsigned int i;
    if (HasFlags(this, ZONE_LOADED)) {
        ClearFlags(ZONE_LOADED);
        if (m_clump != 0) {
            m_clump = 0;
        }
        if (ResourceUser::m_isLoaded) {
            UnloadResources();
        }
        for (i = 0; i < m_objects.m_size; i++) {
            GameObject* object = m_objects.m_data[i];
            if (!object->IsInLoadedZone(false)) {
                object->Unload();
            }
        }
        if (m_collision != 0) {
            if (m_collision->m_world != 0) {
                m_collision->m_world->RemoveObject(m_collision);
            }
            delete m_collision;
            m_collision = 0;
        }
        for (i = 0; i < m_extraResources.m_size; i++) {
            m_extraResources.m_data[i]->UnloadResources();
        }
    }
    return true;
}

// 0x8006EAB8
// Optimises the matrices of a frame and its children
static RwFrame* OptimizeFrames(RwFrame* a_frame, void* a_data) {
    RwMatrixOptimize(&a_frame->modelling, 0);
    RwMatrixOptimize(RwFrameGetLTM(a_frame), 0);
    RwFrameForAllChildren(a_frame, OptimizeFrames, a_data);
    return a_frame;
}

// 0x8006EB20
void Zone::OnLoaded() {
    m_clump = static_cast<RpClump*>(GetResourceData(m_data->m_clumpIndex));
    if (m_clump != 0) {
        OptimizeFrames(static_cast<RwFrame*>(m_clump->object.parent), 0);
        GetClumpBoundingSphere(m_clump, &m_boundingSphere);
        ClumpCollisionData* ext = (ClumpCollisionData*)((char*)m_clump + g_clumpDataOffset);
        if (ext->m_collisionData != 0) {
            m_collision = new StaticCollisionMesh;
            m_collision->SetData(ext->m_collisionData);
            m_collision->m_group = GROUP_LEVEL;
            m_collision->m_blockMask = GROUP_OBJECT | GROUP_PLAYER | GROUP_LEVEL_ONLY;
            m_world->m_collisionWorld->AddObject(m_collision, (unsigned int)this, true);
        }
    }
    if ((m_flags & ZONE_WAITING) != ZONE_WAITING) {
        AddObjectsToUpdateLists();
    }
    m_flags |= ZONE_RESOURCES_LOADED;
}

// 0x8006EC4C
void Zone::ClearFlags(unsigned int a_flags) {
    if ((m_flags & ZONE_RESOURCES_LOADED) == ZONE_RESOURCES_LOADED &&
        (m_flags & ZONE_WAITING) == ZONE_WAITING && (a_flags & ZONE_WAITING) != 0) {
        AddObjectsToUpdateLists();
    }
    m_flags &= ~a_flags;
}

// 0x8006ECC0
bool Zone::AddObject(GameObject* a_object) {
    m_objects.Add(a_object);
    RpLight* light;
    if ((a_object->m_typeFlags & TYPE_FLAG_LIGHT) && (light = ((ZoneLightObject*)a_object)->m_light) != 0 &&
        (int)light->object.object.subType == LIGHT_POINT) {
        AddPointLight(a_object);
    }
    return true;
}

// 0x8006ED60
bool Zone::RemoveObject(GameObject* a_object) {
    unsigned int index = m_objects.Find(a_object);
    if (index != -1) {
        m_objects.RemoveAt(index);
        RpLight* light;
        if ((a_object->m_typeFlags & TYPE_FLAG_LIGHT) && (light = ((ZoneLightObject*)a_object)->m_light) != 0 &&
            (int)light->object.object.subType == LIGHT_POINT) {
            RemovePointLight(a_object);
        }
        return true;
    }
    return false;
}

// 0x8006EE38
void Zone::AddResources(ResourceSet* a_resources) {
    ResourceUser* user = (ResourceUser*)MemAlloc(sizeof(ResourceUser), 0);
    new (user) ResourceUser;
    user->TakeResources(a_resources);
    m_extraResources.Add(user);
}

// A portal (Portal) with its polygon and plane in this file's vector types. The
// collision code declares them with Vector3Inline, which has different inline copies.
struct ZonePortalData {
    /* 0x00 */ int m_type;
    /* 0x04 */ int unk4;  // never read, 0 in all the game's levels
    /* 0x08 */ int m_vertexCount;
    /* 0x0C */ Vector3* m_vertices;
    /* 0x10 */ Plane m_plane;
    /* 0x20 */ unsigned int m_zoneIndex;
    /* 0x24 */ const char* m_name;
    /* 0x28 */ unsigned int m_flags;  // PORTAL_ flags
};

static inline unsigned int PortalCount(const ZoneData* a_data) {
    return a_data->m_portalCount;
}

// 0x8006EED0
void Zone::Draw(Frustum* a_frustum, Zone* a_from) {
    g_viewFrustum = a_frustum;
    if (!ResourceUser::m_isLoaded) {
        return;
    }
    m_flags |= ZONE_DRAWN;
    if (m_clump != 0) {
        fn_80351788(m_clump);
    }
    Frustum view;
    m_world->DrawModels(&m_objects, false);
    unsigned int count = PortalCount(m_data);
    for (unsigned int i = 0; i < count; i++) {
        ZonePortalData* portal = (ZonePortalData*)m_data->m_portals[i];
        if (portal->m_zoneIndex == -1 || (portal->m_flags & PORTAL_CLOSED) != 0) {
            continue;
        }
        Zone* zone = m_world->m_zones[portal->m_zoneIndex];
        if (zone == a_from || zone == 0) {
            continue;
        }
        if (a_frustum->GetPortalFrustum(portal->m_vertices, portal->m_vertexCount, &portal->m_plane,
                                        &view)) {
            // Draw the next zone with the frustum narrowed to the portal
            WorldRenderer* renderState = GetWorldRenderer();
            renderState->m_frustum = view;
            renderState->m_useFrustum = 1;
            zone->Draw(&view, this);
        }
    }
}

// 0x8006F0F0
void Zone::MarkVisibleZones(int a_stamp) {
    if (m_data->m_visibleCount != 0) {
        for (unsigned int i = 0; i < m_data->m_visibleCount; i++) {
            m_world->m_zones[m_data->m_visibleZones[i]]->m_visibleStamp = a_stamp;
        }
        return;
    }
    for (unsigned int i = 0; i < m_world->m_zoneCount; i++) {
        m_world->m_zones[i]->m_visibleStamp = a_stamp;
    }
}

// 0x8006F178
void Zone::ShowObjects() {
    if (!HasFlags(this, ZONE_SHOWN)) {
        m_flags |= ZONE_SHOWN;
        for (unsigned int i = 0; i < m_objects.m_size; i++) {
            m_objects.m_data[i]->SetVisible(true);
        }
    }
}

// 0x8006F208
void Zone::HideObjects() {
    if (HasFlags(this, ZONE_SHOWN)) {
        m_flags &= ~ZONE_SHOWN;
        for (unsigned int i = 0; i < m_objects.m_size; i++) {
            if (!m_objects.m_data[i]->IsInShownZone(false)) {
                m_objects.m_data[i]->SetVisible(false);
            }
        }
    }
}

// 0x8006F2B0
bool Zone::IsFullyLoaded() const {
    if (!ResourceUser::m_isLoaded) {
        return false;
    }
    unsigned int count;
    GameObject** cursor = m_objects.m_data;
    count = m_objects.m_size;
    for (unsigned int i = 0; i < count; cursor++, i++) {
        if (!(*cursor)->m_isLoaded) {
            return false;
        }
        IAnimate* anim = (*cursor)->m_animate;
        if (anim != 0 && !anim->IsDone()) {
            return false;
        }
    }
    return true;
}

// 0x8006F360
void Zone::CollectDirectionalLights() {
    unsigned int i;
    m_directionalLights.Resize(0);
    for (i = 0; i < m_objects.m_size; i++) {
        GameObject* object = m_objects.m_data[i];
        RpLight* light;
        if ((object->m_typeFlags & TYPE_FLAG_LIGHT) && (light = ((ZoneLightObject*)object)->m_light) != 0 &&
            (int)light->object.object.subType == LIGHT_DIRECTIONAL && m_directionalLights.m_size < 2) {
            m_directionalLights.Add(object->m_handle);
        }
    }
    // Without its own, it gets the world's
    if (m_directionalLights.m_size == 0) {
        for (i = 0; i < m_world->m_directionalLights.m_size; i++) {
            m_directionalLights.Add(m_world->m_directionalLights.m_data[i]);
        }
    }
}

// 0x8006F4C0
int Zone::GetPointLightsNear(float a_radius, GameObject** a_lights, int a_max,
                             const Vector3* a_position) {
    ZonePointLight* entry;
    unsigned int i;
    unsigned int count = 0;
    for (i = 0; i < m_pointLights.m_size; i++) {
        entry = &m_pointLights.m_data[i];
        float reach = a_radius + entry->m_radius;
        if ((*a_position - entry->m_position).LengthSquared() < reach * reach) {
            a_lights[count++] = entry->m_light;
            if (count == a_max) {
                break;
            }
        }
    }
    return count;
}

// 0x8006F570
void Zone::UpdatePointLights() {
    for (unsigned int i = 0; i < m_pointLights.m_size; i++) {
        UpdatePointLight(&m_pointLights.m_data[i]);
    }
}

// 0x8006F5D8
void Zone::AddPointLight(GameObject* a_light) {
    ZonePointLight& entry = m_pointLights.AddNew();
    entry.m_light = a_light;
    RwMatrixTag* matrix = RwFrameGetLTM(a_light->m_frame);
    entry.m_position.x = matrix->pos.x;
    entry.m_position.y = matrix->pos.y;
    entry.m_position.z = matrix->pos.z;
    entry.m_radius = ((ZoneLightObject*)a_light)->m_light->radius;
}

// 0x8006F674
void Zone::RemovePointLight(GameObject* a_light) {
    for (unsigned int i = 0; i < m_pointLights.m_size; i++) {
        if (m_pointLights.m_data[i].m_light == a_light) {
            m_pointLights.RemoveAt(i);
            return;
        }
    }
}

// 0x8006F710
void Zone::AddObjectsToUpdateLists() {
    m_flags |= ZONE_UPDATING;
    for (unsigned int i = 0; i < m_objects.m_size; i++) {
        m_objects.m_data[i]->AddToUpdateLists();
    }
}

// 0x8006F78C
void Zone::UpdatePointLight(ZonePointLight* a_entry) {
    RwMatrixTag* matrix = RwFrameGetLTM(a_entry->m_light->m_frame);
    a_entry->m_position.x = matrix->pos.x;
    a_entry->m_position.y = matrix->pos.y;
    a_entry->m_position.z = matrix->pos.z;
    a_entry->m_radius = ((ZoneLightObject*)a_entry->m_light)->m_light->radius;
}
