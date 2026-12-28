#ifndef ENGINE_ZONE_H
#define ENGINE_ZONE_H

// The file name is made up (the original's isn't known).
// A zone (a room of the level). The names are made up; unknown things keep their address names.

#include "engine/objects/GameObject.h"
#include "engine/files/ResourceSystem.h"
#include "engine/math/Frustum.h"
#include "engine/physics/ZoneCollisionWorld.h"

struct RpClump;
class World;
class GameObject;
class StaticCollisionMesh;
union GameObjectHandle;

// Zone::m_flags
enum {
    ZONE_DRAWN = 1,               // drawn since the last world update
    ZONE_SHOWN = 2,               // its objects are shown
    ZONE_LOADED = 4,
    ZONE_WAITING = 8,             // a script waits for it to be playable
    ZONE_UPDATING = 0x10,         // its objects are on the update lists
    ZONE_RESOURCES_LOADED = 0x20
};

// The RpLight subtypes the game uses
enum { LIGHT_DIRECTIONAL = 1, LIGHT_POINT = 0x80 };

// A point light near a zone
struct ZonePointLight {
    /* 0x00 */ Vector3 m_position;
    /* 0x0C */ float m_radius;
    /* 0x10 */ GameObject* m_light;
};

// A zone's data, a chunk of the level
struct ZoneData : public ObjectDataChunk {
    /* 0x08 */ const char* m_name;  // name
    /* 0x0C */ unsigned int m_visibleCount;
    /* 0x10 */ int* m_visibleZones;  // indices of the zones shown with it (all if none)
    /* 0x14 */ int m_fogOn;
    /* 0x18 */ unsigned int m_fogColor;
    /* 0x1C */ float m_fogFar;
    /* 0x20 */ unsigned int m_pack;  // its resource pack
    /* 0x24 */ int m_clumpIndex;
    /* 0x28 */ Vector3 m_boxMin;
    /* 0x34 */ Vector3 m_boxMax;
    /* 0x40 */ unsigned int m_portalCount;  // number of portals
    /* 0x44 */ Portal** m_portals;
};

// A zone: its resources, objects, portals and collision mesh
class Zone : public ResourceUser, public Signal {
public:
    Zone(World* a_world, ZoneData* a_data);
    virtual ~Zone();
    // Its resources have loaded
    virtual void OnLoaded();
    // Unloads and deletes it
    virtual void Destroy();
    virtual bool Load();
    virtual bool Unload();
    // An object enters or leaves it
    virtual bool AddObject(GameObject* a_object);
    virtual bool RemoveObject(GameObject* a_object);
    // Draws it and what's seen through its portals; a_from is the zone it's seen from
    virtual void Draw(Frustum* a_frustum, Zone* a_from);
    // 0x800615E0
    // Whether it can be played in
    virtual bool IsPlayable() { return IsFullyLoaded(); }
    // Whether everything in it has loaded
    virtual bool IsFullyLoaded() const;
    virtual void AddObjectsToUpdateLists();

    // Clears bits of m_flags; clearing ZONE_WAITING puts the objects on the update lists
    void ClearFlags(unsigned int a_flags);
    void AddResources(ResourceSet* a_resources);
    // Gives the zones shown with this one the stamp
    void MarkVisibleZones(int a_stamp);
    void ShowObjects();
    void HideObjects();
    void CollectDirectionalLights();
    // Gets the point lights reaching within a_radius of a_position; returns their count
    int GetPointLightsNear(float a_radius, GameObject** a_lights, int a_max, const Vector3* a_position);
    // Updates all point lights' positions
    void UpdatePointLights();
    void AddPointLight(GameObject* a_light);
    void RemovePointLight(GameObject* a_light);
    void UpdatePointLight(ZonePointLight* a_entry);

    /* 0x24 */ unsigned int m_flags;  // ZONE_ flags
    /* 0x28 */ World* m_world;
    /* 0x2C */ ZoneData* m_data;
    /* 0x30 */ StaticCollisionMesh* m_collision;      // collision mesh
    /* 0x34 */ Array<GameObject*> m_objects;    // the objects in it
    /* 0x44 */ RpClump* m_clump;
    /* 0x48 */ RwSphere m_boundingSphere;
    /* 0x58 */ int m_fogOn;
    /* 0x5C */ unsigned int m_fogColor;
    /* 0x60 */ float m_fogFar;
    /* 0x64 */ unsigned int m_visibleStamp;     // when last seen from the camera's zone
    /* 0x68 */ unsigned int m_groupStamp;       // when last in a loaded zone group
    /* 0x6C */ Array<GameObjectHandle> m_directionalLights;   // directional lights
    /* 0x7C */ Array<ZonePointLight> m_pointLights;
    /* 0x8C */ Array<ResourceUser*> m_extraResources;
};

#endif
