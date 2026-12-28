#ifndef ENGINE_WORLD_H
#define ENGINE_WORLD_H

#include "engine/EngineTypes.h"
#include "engine/physics/ZoneCollisionWorld.h"
#include "engine/util/SharedString.h"
#include "engine/files/ResourceSystem.h"
#include "engine/util/ObjectNameTable.h"
#include "engine/util/AddressTable.h"
#include "engine/util/HeapList.h"

// The file name is made up (the original's isn't known).
// The world (World.cpp): a level's zones (rooms), its objects, the resources of each pack, the parts
// updated each frame, the zone groups shown together, and the fog between zones. The names are made
// up, some after the script functions that call them; unknown things keep their address names.

class GameObject;
class Zone;
class IThink;
class WaypointGraph;
class IAwareManager;
class SoundManager;
struct ObjectData;
struct ObjectDataChunk;
union GameObjectHandle;
struct RwMatrixTag;

// Zones shown together
struct ZoneGroup {
    /* 0x00 */ const char* m_name;
    /* 0x04 */ unsigned int m_zoneCount;
    /* 0x08 */ unsigned int* m_zoneIndices;
};

// The level's data (a chunk of type 0xA0001)
struct WorldData {
    ObjectDataChunk* FindChunk(unsigned int a_type);  // NULL if none
    int FindPackIndex(const char* a_name) const;        // the pack's index (-1 if none)

    /* 0x00 */ unsigned int m_type;
    /* 0x04 */ ObjectDataChunk* m_chunks;
    /* 0x08 */ unsigned int m_version;  // 0x32
    /* 0x0C */ char* m_levelName;
    /* 0x10 */ unsigned int m_packCount;
    /* 0x14 */ ResourceSetDesc* m_packs;
    /* 0x18 */ unsigned int m_zoneCount;
    /* 0x1C */ ObjectDataChunk** m_zoneData;
    /* 0x20 */ const char* m_startZone;
    /* 0x24 */ const char* m_cameraName;  // the camera to start with
    /* 0x28 */ const char* m_scriptName;
    /* 0x2C */ const char* m_stringTableName;
    /* 0x30 */ unsigned int m_objectCount;
    /* 0x34 */ ObjectData** m_objects;
    /* 0x38 */ unsigned int m_groupCount;
    /* 0x3C */ ZoneGroup* m_groups;
};

// The pack with the given name in the level's data (NULL if none)
void* FindPackDesc(void* a_data, const char* a_name);

// The world the objects are in
class World {
public:
    World();
    virtual ~World();
    // Unloads and deletes itself
    virtual void Destroy();
    // Loads the level with the given name, and unloads it
    virtual bool Load(const char* a_name);
    virtual bool Unload();
    // Picking the zone groups to have loaded (named after the script functions): begin, unmark
    // one, mark one, unmark all, and load the marked ones
    virtual bool LoadLockBegin();
    virtual bool LoadLockUnload(const char* a_name);
    virtual bool LoadLockLoad(const char* a_name);
    virtual bool LoadLockUnloadAll();
    virtual bool LoadLockEnd();
    // Load a group (at most 2 are), unload one, unload one the camera isn't in, and unload all but
    // one
    virtual bool LoadZoneGroup(const char* a_name);
    virtual bool UnloadZoneGroup(const char* a_name);
    virtual bool UnloadUnusedZoneGroup();
    virtual bool ReleaseAllBut(const char* a_name);
    // Makes a zone from its data
    virtual Zone* CreateZone(ObjectDataChunk* a_data);
    // Makes an object from its data. a_place puts it in its zone or on its parent; a_deferLoaded
    // leaves it to the caller to tell it that it has loaded
    virtual GameObject* CreateObjectFromData(ObjectData* a_data, bool a_place, bool a_deferLoaded);
    // Takes an object out of the world
    virtual void RemoveObject(GameObject* a_object);
    // Makes a copy of an object template (with its children if a_children)
    virtual GameObject* CreateObject(const char* a_from, const char* a_name, const char* a_parent,
                                     bool a_children);
    // Makes a model object, or a particle effect object, from a pack's first resource
    virtual GameObject* CreateGameObjectSimple(const char* a_pack, const char* a_name,
                                               const char* a_parent);
    virtual GameObject* CreateEffectObjectSimple(const char* a_pack, const char* a_name,
                                                 const char* a_parent);
    // Whether a cut scene can start now
    virtual bool PrepareCutScene();
    // For cut scenes: hides the objects with any of the flags and stops their parts, and undoes it
    virtual bool BeginCutScene(unsigned int a_mask);
    virtual bool EndCutScene();
    // Loads resources, and tells the scripts which zones have become playable
    virtual void UpdateLoading();
    // Update, by a_dt seconds
    virtual void Update(float a_dt);
    // Draw
    virtual void Draw();
    // Makes its collision world
    virtual ZoneCollisionWorld* CreateCollisionWorld();
    // 0x8005D0DC
    // Whether a button is pressed (a_allPads: on any pad)
    virtual bool IsButtonPressed(int a_button, bool a_allPads) { return false; }
    // 0x80061680
    virtual int HasPadError() { return 0; }
    // Update the parts on a list that are due (the second skips the frozen ones)
    virtual int UpdateParts(float a_dt, ListLink* a_list);
    virtual int UpdateUnfrozenParts(float a_dt, ListLink* a_list);

    // The zone and the object with the given name (NULL if none)
    Zone* FindZone(const char* a_name) const;
    GameObject* FindObject(const char* a_name);
    // The index of the first zone still waiting to be playable (-1 if none)
    int GetFirstWaitingZoneIndex();
    // Returns a loaded zone for a script to wait on; it counts as not playable until then
    Zone* WaitOnZonePlayable(const char* a_name);
    Portal* FindPortal(const char* a_name) const;
    // Adds the objects with any of the flags to a_out
    void GetObjectsWithFlags(Array<GameObject*>* a_out, unsigned int a_mask);
    // Makes an object from a_data under a new name and parent
    GameObject* CreateObjectCopy(ObjectData* a_data, const char* a_name, const char* a_parent,
                                 bool a_children);
    // The object template with the given name
    ObjectData* FindObjectTemplate(const char* a_name) const;
    // Hides the models of an object and its children (EndCutScene shows them again)
    void HideModels(GameObject* a_object);
    // The object group with the given name, and putting an object in one
    class ObjectGroup* FindGroup(const char* a_name);
    bool SetGroup(GameObject* a_object, const char* a_name);
    // A pack's resources (the level's own if there's no such pack)
    ResourceSet* GetPackResources(unsigned int a_pack);
    // Blends the fog towards the zone's
    void BlendFog(float a_dt, Zone* a_zone);
    // Moves an object to a matrix in a zone, pushing it clear of what it collides with
    bool MoveObject(GameObject* a_object, Zone* a_zone, RwMatrixTag* a_matrix);
    // The rest of the update: camera's zone, waypoints, cut scene, parts, collisions and sounds
    void UpdateScene(float a_dt);
    // Keeps the data of an object to be made later (false if its parent's unknown)
    bool AddObjectTemplate(ObjectData* a_data);
    // Collects the directional lights
    void CollectLights();
    void DrawModels(Array<GameObject*>* a_objects, bool a_unused);
    // The index of a zone group (-1 if none), and how many are loaded
    int FindZoneGroup(const char* a_name);
    int CountShownGroups();

    /* 0x04 */ bool m_loaded;                    // whether a level is loaded
    /* 0x08 */ unsigned int m_drawFrame;            // the number of the frame being drawn
    /* 0x0C */ int m_updateFrame;            // m_drawFrame at the last update
    /* 0x10 */ class CodeModule* m_levelFile;  // the level's file, linked in as a module
    /* 0x14 */ WorldData* m_data;             // the level's data
    /* 0x18 */ String m_stringTableName;
    /* 0x1C */ unsigned int m_zoneCount;           // zone count
    /* 0x20 */ Zone** m_zones;                 // the zones
    /* 0x24 */ Zone* m_cameraZone;
    /* 0x28 */ int m_cameraZoneStamp;        // counts the changes of m_cameraZone
    /* 0x2C */ bool m_loadLocked;            // between LoadLockBegin and LoadLockEnd
    /* 0x30 */ int* m_groupShown;            // one flag per zone group
    /* 0x34 */ int m_groupStamp;
    /* 0x38 */ Array<int> m_waitingZones;             // the zones waiting to be playable
    /* 0x48 */ Array<GameObject*> m_globalObjects;     // the objects in no zone
    /* 0x58 */ ZoneCollisionWorld* m_collisionWorld;       // the collision world
    /* 0x5C */ WaypointGraph* m_waypoints;       // the waypoints
    /* 0x60 */ IAwareManager* m_awareness;       // the awareness manager
    /* 0x64 */ SoundManager* m_sounds;       // the sounds
    /* 0x68 */ Array<GameObjectHandle> m_directionalLights;
    /* 0x78 */ LinkList m_objects;        // all the objects
    /* 0x80 */ ObjectNameTable<GameObject> m_objectsByName;
    /* 0x8C */ Array<ResourceSet*> m_packResources;
    /* 0x9C */ ResourceSet m_levelResources;
    /* 0xD8 */ LinkList m_loadingResources;
    /* 0xE0 */ HeapList<ObjectData*> m_objectTemplates;
    /* 0xE8 */ Array<ResourceUser*> m_templateResources;  // of the templates under "zpw"
    /* 0xF8 */ LinkList m_groups;     // object groups
    /* 0x100 */ Array<GameObjectHandle> m_destroyQueue;  // the objects to destroy
    /* 0x110 */ LinkList m_thinkParts;      // think parts
    /* 0x118 */ LinkList m_moveParts;      // move parts
    /* 0x120 */ LinkList m_animateParts;      // animation parts
    /* 0x128 */ LinkList m_renderParts;      // render parts
    /* 0x130 */ unsigned int m_timeMs;         // the time in milliseconds
    /* 0x134 */ float m_leftoverTime;        // the part of a millisecond left over (in seconds)
    /* 0x138 */ Array<GameObjectHandle> m_hiddenObjects;  // hidden for a cut scene
    /* 0x148 */ AddressTable<IThink*, const int*> m_frozenParts;
    /* 0x154 */ float m_fogBlendTime;
    /* 0x158 */ float m_fogBlendDuration;    // 0 when not blending
    /* 0x15C */ Zone* m_fogZone;             // the zone blended to
    /* 0x160 */ Zone* m_fogFromZone;
    /* 0x164 */ float m_fogFar;
    /* 0x168 */ int m_fogOn;
    /* 0x16C */ unsigned int m_fogColor;
};

extern World* g_world;  // the world (NULL if none)
extern bool g_bootScriptLoaded;

struct PartData;

#endif
