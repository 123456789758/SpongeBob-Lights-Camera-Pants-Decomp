// The file name is made up (the original's isn't known).
// The game's collision world: the indexes are keyed by zone, and a query searches the zone it's in
// plus the one through a portal it reaches. Also the collision materials (loaded from
// CollisionMaterials.xml), and the hooks the collision code draws with (empty in this build). The
// names are made up; unknown things keep their address names. The weak destructors of the material
// array and the material, and the base's empty fn_8001B080, are extra copies (the original's linker
// stripped them).

#include "engine/physics/ZoneCollisionWorld.h"
#include "engine/objects/GameObject.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/util/SharedString.h"
#include "engine/files/Streams.h"
#include "engine/files/XmlDocument.h"
#include "engine/math/Frustum.h"
#include "engine/world/Zone.h"
#include "engine/physics/CollisionGeometry.h"
#include <stdlib.h>
#include <string.h>

// The geometry tests take the geometry's own vector type
#define VEC(vector) ((const Vector3Inline*)(vector))

// What the collision code draws with: a box, an oriented box, a sphere, a line and a polygon
extern void (*g_drawBox)(const Vector3* center, const Vector3* extent, const PackedColor* color);
extern void (*g_drawOrientedBox)(const Vector3* center, const Vector3* axes, const Vector3* extent,
                                 const PackedColor* color);
extern void (*g_drawSphere)(const Vector3* center, const PackedColor* color, float radius);
extern void (*g_drawLine)(const Vector3* start, const Vector3* end, const PackedColor* color);
extern void (*g_drawPolygon)(const Vector3* verts, int count, const PackedColor* color);

// The debug drawing (Platform.cpp, empty in this build)
void DebugSetColor(unsigned int a_color);
void DebugDrawSphere(const Vector3* a_center, int a_color, float a_radius);
void DebugDrawBox(const Vector3* a_center, const Vector3* a_extent);
void DebugDrawOrientedBox(const Vector3* a_center, const Vector3* a_axes, const Vector3* a_extent);
void DebugDrawLine(const Vector3* a_start, const Vector3* a_end);

// A name's hash
unsigned int Crc32String(const char* a_name);

// 0x8001EBCC
void DrawDebugBox(const Vector3* a_center, const Vector3* a_extent, const PackedColor* a_color) {
    DebugSetColor(a_color->m_word);
    DebugDrawBox(a_center, a_extent);
}

// 0x8001EC14
void DrawDebugOrientedBox(const Vector3* a_center, const Vector3* a_axes, const Vector3* a_extent,
                          const PackedColor* a_color) {
    DebugSetColor(a_color->m_word);
    DebugDrawOrientedBox(a_center, a_axes, a_extent);
}

// 0x8001EC6C
void DrawDebugSphere(const Vector3* a_center, const PackedColor* a_color, float a_radius) {
    DebugSetColor(a_color->m_word);
    DebugDrawSphere(a_center, 0, a_radius);
}

// 0x8001ECB8
void DrawDebugPolygon(const Vector3* a_verts, int a_count, const PackedColor* a_color) {
    DebugSetColor(a_color->m_word);
    if (a_count > 2) {
        for (int i = 0; i < a_count - 1; i++) {
            DebugDrawLine(&a_verts[i], &a_verts[i + 1]);
        }
        DebugDrawLine(&a_verts[a_count - 1], &a_verts[0]);
    }
}

// 0x8001ED50
void DrawDebugLine(const Vector3* a_start, const Vector3* a_end, const PackedColor* a_color) {
    DebugSetColor(a_color->m_word);
    DebugDrawLine(a_start, a_end);
}

// 0x8001ED98
ZoneCollisionWorld::ZoneCollisionWorld(WorldZones* a_world) {
    g_drawBox = DrawDebugBox;
    g_drawOrientedBox = DrawDebugOrientedBox;
    g_drawSphere = DrawDebugSphere;
    g_drawLine = DrawDebugLine;
    g_drawPolygon = DrawDebugPolygon;
    m_world = a_world;
}

// 0x8001EE34
ZoneCollisionWorld::~ZoneCollisionWorld() {}

// The zone's a_index'th portal
static inline Portal* GetPortal(const ZoneData* a_data, unsigned int a_index) {
    return a_data->m_portals[a_index];
}

// 0x8001EEA8
Zone* ZoneCollisionWorld::FindZoneAfterMove(Zone* a_zone,
                                            const Vector3& a_from,
                                            const Vector3& a_to) {
    Portal* portal;
    for (unsigned int i = 0; i < a_zone->m_data->m_portalCount; i++) {
        portal = GetPortal(a_zone->m_data, i);
        float toDistance = portal->m_plane.DistanceTo(a_to);
        float fromDistance = portal->m_plane.DistanceTo(a_from);
        if (fromDistance > 0.0f && toDistance < 0.0f) {
            // It goes through the portal's plane: is it inside the portal there?
            float fraction = fromDistance / (fromDistance - toDistance);
            Vector3Inline crossing;
            crossing.x = fraction * (a_to.x - a_from.x) + a_from.x;
            crossing.y = fraction * (a_to.y - a_from.y) + a_from.y;
            crossing.z = fraction * (a_to.z - a_from.z) + a_from.z;
            Vector3Inline normal = -portal->m_plane.m_normal;
            if (IsPointInPolygon(&crossing, portal->m_vertices, portal->m_vertexCount, &normal, 0)) {
                return m_world->m_zones[portal->m_zone];
            }
        }
    }
    return a_zone;
}

// The zones a segment from a_zone is in: that one, and the one through the first portal it goes
// through. Gives how many
inline int ZoneCollisionWorld::GetSegmentZones(CollisionKey a_zone, const Vector3* a_start,
                                               const Vector3* a_end, CollisionKey* a_zones) {
    Zone* zone = (Zone*)a_zone;
    Portal* portal;
    a_zones[0] = a_zone;
    int count = 1;
    for (unsigned int i = 0; i < zone->m_data->m_portalCount; i++) {
        portal = GetPortal(zone->m_data, i);
        float endDistance = portal->m_plane.DistanceTo(*a_end);
        float startDistance = portal->m_plane.DistanceTo(*a_start);
        if (startDistance > 0.0f && endDistance < 0.0f) {
            float fraction = startDistance / (startDistance - endDistance);
            Vector3Inline crossing;
            crossing.x = fraction * (a_end->x - a_start->x) + a_start->x;
            crossing.y = fraction * (a_end->y - a_start->y) + a_start->y;
            crossing.z = fraction * (a_end->z - a_start->z) + a_start->z;
            Vector3Inline normal = -portal->m_plane.m_normal;
            if (IsPointInPolygon(&crossing, portal->m_vertices, portal->m_vertexCount, &normal, 0)) {
                a_zones[count++] = (CollisionKey)m_world->m_zones[portal->m_zone];
                return count;
            }
        }
    }
    return count;
}

// The zones a box in a_zone is in: that one, and the one through the first portal it touches. Gives
// how many
inline int ZoneCollisionWorld::GetBoxZones(CollisionKey a_zone, const Vector3* a_center,
                                           const Vector3* a_extent, CollisionKey* a_zones) {
    Zone* zone = (Zone*)a_zone;
    Portal* portal;
    a_zones[0] = a_zone;
    int count = 1;
    float radiusSq = Dot(*a_extent, *a_extent);
    for (unsigned int i = 0; i < zone->m_data->m_portalCount; i++) {
        portal = GetPortal(zone->m_data, i);
        float distance = portal->m_plane.DistanceTo(*a_center);
        if (distance * distance <= radiusSq &&
            BoxTouchesPolygon(VEC(a_center), VEC(a_extent), &portal->m_plane.m_normal, portal->m_vertices,
                              portal->m_vertexCount)) {
            a_zones[count++] = (CollisionKey)m_world->m_zones[portal->m_zone];
            return count;
        }
    }
    return count;
}

// 0x8001F04C
bool ZoneCollisionWorld::GatherSegmentIndexes(CollisionKey a_key, const Vector3* a_start,
                                              const Vector3* a_end) {
    ClearSearchList();
    CollisionKey zones[2];
    int count = GetSegmentZones(a_key, a_start, a_end, zones);
    for (int i = 0; i < count; i++) {
        SearchIndex(zones[i]);
    }
    return count > 0;
}

// 0x8001F248
bool ZoneCollisionWorld::GatherBoxIndexes(CollisionKey a_key, const Vector3* a_center,
                                          const Vector3* a_extent) {
    ClearSearchList();
    CollisionKey zones[2];
    int count = GetBoxZones(a_key, a_center, a_extent, zones);
    for (int i = 0; i < count; i++) {
        SearchIndex(zones[i]);
    }
    return count > 0;
}

// 0x8001F3D0
bool ZoneCollisionWorld::GetNewKeys(CollisionKey a_key, const Vector3* a_oldCenter,
                                    const Vector3* a_center, const Vector3* a_extent,
                                    CollisionKey* a_keys, int* a_count) {
    CollisionKey zones[2];
    Zone* from = (Zone*)a_key;
    Zone* to = FindZoneAfterMove(from, *a_oldCenter, *a_center);
    int zoneCount = GetBoxZones((CollisionKey)to, a_center, a_extent, zones);
    for (int i = 0; i < zoneCount; i++) {
        a_keys[i] = zones[i];
    }
    *a_count = zoneCount;
    return true;
}

// 0x8001F720
bool ZoneCollisionWorld::OnObjectPlaced(CollisionObject* a_object, bool a_added) {
    if (a_object->m_collide == 0) {
        return true;
    }
    GameObject* owner = a_object->m_collide->m_owner;
    if (!a_added) {
        a_object->m_collide->UpdateFrame();
    }
    // The zones are the keys of the indexes it's in
    Zone* zones[2];
    for (int i = 0; i < a_object->m_indexCount; i++) {
        zones[i] = (Zone*)a_object->m_indexes[i]->m_key;
    }
    owner->SetZones(zones, a_object->m_indexCount);
    return true;
}

// 0x8001F7B8
CollisionMaterial* ZoneCollisionWorld::FindMaterial(unsigned int a_nameHash) const {
    int middle;
    int low = 0;
    int high = m_materials.m_size - 1;
    while (high >= low) {
        middle = (low + high) >> 1;
        CollisionMaterial* material = &m_materials.m_data[middle];
        if (a_nameHash == material->m_nameHash) {
            return material;
        }
        if (a_nameHash < material->m_nameHash) {
            high = middle - 1;
        } else {
            low = middle + 1;
        }
    }
    return 0;
}

// 0x8001F808
bool ZoneCollisionWorld::AddMaterial(CollisionMaterial* a_material) {
    a_material->m_nameHash = Crc32String(a_material->m_name.m_chars);
    for (unsigned int i = 0; i < m_materials.m_size; i++) {
        if (a_material->m_nameHash == m_materials.m_data[i].m_nameHash) {
            return false;
        }
        if (m_materials.m_data[i].m_nameHash > a_material->m_nameHash) {
            m_materials.Insert(i, *a_material);
            return true;
        }
    }
    m_materials.Add(*a_material);
    return true;
}

// 0x8001F934
void ZoneCollisionWorld::LoadMaterials() {
    ArchiveFile file;
    XmlDocument doc;
    CollisionMaterial material;
    material.unk10 = 1.0f;
#if AVOID_UB
    // not set until a material gives them
    material.m_friction = 1.0f;
    material.unk1C = 0;
#endif
    if (file.Open("CollisionMaterials.xml", ARCHIVE_OPEN_READ) && doc.Load(&file)) {
        XmlElement* root = doc.m_root;
        if (strcmp(root->m_name.m_chars, "CollisionMaterials") == 0) {
            for (XmlElement* element = root->FirstChild(); element != 0; element = element->NextSibling()) {
                if (strcmp(element->m_name.m_chars, "Material") != 0) {
                    continue;
                }
                String value;
                value = element->m_attributes.Get("Name");
                material.m_name = value;
                value = element->m_attributes.Get("Climb");
                if (strcmp(value.m_chars, "1") == 0) {
                    material.m_climb = true;
                } else {
                    material.m_climb = false;
                }
                value = element->m_attributes.Get("Hang");
                if (strcmp(value.m_chars, "1") == 0) {
                    material.m_hang = true;
                } else {
                    material.m_hang = false;
                }
                value = element->m_attributes.Get("Reflect");
                if (strcmp(value.m_chars, "1") == 0) {
                    material.m_reflect = true;
                } else {
                    material.m_reflect = false;
                }
                value = element->m_attributes.Get("Friction");
#if FIX_BUGS
                material.m_friction = 1.0f;  // unless the material gives one
#endif
                //! @bug: a material without "Friction" gets the one before's (the first one, garbage). No effect in
                //! the game: "shrinkmirror" gets ice's, but no surface is made of it
                if (value.Length() != 0) {
                    material.m_friction = atof(value.m_chars);
                }
                AddMaterial(&material);
            }
        }
    }
}
