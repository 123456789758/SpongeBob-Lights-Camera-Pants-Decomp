// The file name is made up (the original's isn't known).
// The world: loading and unloading a level (zones, resource packs, objects, boot script, sounds),
// making objects, finding things by name, the per-frame update and drawing, the fog and the zone
// groups. The hash table templates it uses (AddressTable.h, ObjectNameTable.h) are emitted last.
// The names are made up, some after the script functions that call them.
#include "engine/world/World.h"
#include "engine/text/StringTable.h"
#include "engine/world/Zone.h"
#include "engine/world/WaypointGraph.h"
#include "engine/cutscenes/CutScenePlayer.h"
#include "engine/objects/GameObject.h"
#include "engine/objects/parts/IRenderPart.h"
#include "engine/objects/Light.h"
#include "engine/sound/SoundManager.h"
#include "engine/camera/Camera.h"
#include "engine/objects/parts/Module.h"
#include "engine/objects/parts/IAware.h"
#include "engine/objects/parts/ICollide.h"
#include "engine/objects/parts/IMoveFrame.h"
#include "engine/rendering/RenderSystem.h"
#include "game/rendering/WorldRenderer.h"
#include "engine/math/FrustumSetup.h"
#include "engine/physics/CollisionMeshData.h"
#include "engine/memory/EngineHeap.h"
#include "engine/files/CodeModule.h"
#include "engine/files/Streams.h"
#include "game/rendering/RenderWareUtil.h"
#include "game/rendering/Viewport.h"
#include "engine/camera/RwCameraView.h"
#include "engine/world/RpLight.h"
#include "engine/world/ObjectWorld.h"
#if HALF_LENGTH_MINIGAMES
#include "game/system/SBGameGroup.h"  // HalveMedalScores
#endif
#include <math.h>
#include <string.h>

inline Vector3::Vector3() {}

inline ObjectDataChunk* WorldData::FindChunk(unsigned int a_type) {
    for (ObjectDataChunk* chunk = m_chunks; chunk != 0; chunk = chunk->m_next) {
        if (chunk->m_type == a_type) {
            return chunk;
        }
    }
    return 0;
}

extern "C" {
int stricmp(const char* a_first, const char* a_second);
void _rwFrameSyncDirty();
RwMatrixTag* RwFrameGetLTM(RwFrame* frame);
}

// Runs a script file (returns its thread)
int DoSyncFile(const char* a_name, bool a_now);
// Makes an object of the given type
GameObject* CreateGameObject(unsigned int a_type);

extern ViewportManager* g_viewportManager;
extern GameObject* g_cutSceneObject;

World* g_world;
bool g_bootScriptLoaded;
Frustum* g_viewFrustum;  // the frustum the zones are drawn through

// The world's list holds objects by their GameObjectBase
static inline ListLink* ListLinkOf(GameObject* a_object) {
    return static_cast<GameObjectBase*>(a_object);
}
static inline GameObject* ObjectOf(ListLink* a_link) {
    return static_cast<GameObject*>(static_cast<GameObjectBase*>(a_link));
}

// 0x8005D11C
void* FindPackDesc(void* a_data, const char* a_name) {
    WorldData* data = (WorldData*)a_data;
    int index = data->FindPackIndex(a_name);
    if (index != -1) {
        return &data->m_packs[index];
    }
    return 0;
}

// 0x8005D164
int WorldData::FindPackIndex(const char* a_name) const {
    for (unsigned int i = 0; i < m_packCount; i++) {
        if (m_packs[i].m_name != 0 && stricmp(m_packs[i].m_name, a_name) == 0) {
            return i;
        }
    }
    return -1;
}

// 0x8005D1EC
World::World() : m_objectsByName(0x100), m_frozenParts(0x40) {
    m_collisionWorld = 0;
    m_waypoints = 0;
    m_awareness = 0;
    m_sounds = 0;
    g_world = this;
    m_loaded = false;
    m_levelFile = 0;
    m_data = 0;
    m_zoneCount = 0;
    m_zones = 0;
    m_drawFrame = 0;
    m_updateFrame = 0;
    m_cameraZoneStamp = 0;
    m_cameraZone = 0;
    m_fogBlendTime = 0.0f;
    m_fogBlendDuration = 0.0f;
    m_fogFromZone = 0;
    m_fogZone = 0;
    m_groupStamp = 0;
    m_loadLocked = false;
    m_groupShown = 0;
    m_timeMs = 0;
    m_leftoverTime = 0.0f;
}

// 0x8005D398
World::~World() {
    if (m_waypoints != 0) {
        delete m_waypoints;
        m_waypoints = 0;
    }
    if (m_collisionWorld != 0) {
        delete m_collisionWorld;
        m_collisionWorld = 0;
    }
    if (m_awareness != 0) {
        delete m_awareness;
        m_awareness = 0;
    }
    if (m_sounds != 0) {
        delete m_sounds;
        m_sounds = 0;
    }
    if (m_groupShown != 0) {
        delete[] m_groupShown;
        m_groupShown = 0;
    }
    g_world = 0;
    g_bootScriptLoaded = false;
}

// 0x8005D5D4
void World::Destroy() {
    Unload();
    delete this;
}

bool LoadBootScript();

static inline ViewportManager* Viewports() {
    return g_viewportManager;
}

// 0x8005D62C
bool World::Load(const char* a_name) {
    ArchiveFile file;
    unsigned int i;
    Unload();
    m_loaded = true;
    String levelName(a_name);
    levelName = levelName.GetFilename();
    levelName.SetExtension(0);
    levelName.ToLower();
    ViewportManager* viewports = Viewports();
    viewports->RemoveViewports();
    Viewport* viewport = viewports->AddViewport();
    m_collisionWorld = CreateCollisionWorld();
    m_collisionWorld->LoadMaterials();
    m_awareness = new IAwareManager;
    m_sounds = new SoundManager;
    String soundsName(a_name);
    soundsName.SetExtension("sounds");
    g_soundSystem->LoadBank(soundsName.GetFilename().m_chars);
    if (!file.Open(a_name, ARCHIVE_OPEN_READ)) {
        return false;
    }
    m_levelFile = LoadModule(&file, a_name);
    if (m_levelFile == 0) {
        return false;
    }
    file.Close();
    // The level's data is the symbol with the level's name
    WorldData* levelData = (WorldData*)FindSymbolAddress(levelName.m_chars);
    if (levelData == 0) {
        return false;
    }
    if (levelData->m_type != 0xA0001) {
        return false;
    }
    m_data = levelData;
    if (m_data->m_version != 0x32) {
        return false;
    }
    m_stringTableName = m_data->m_stringTableName;
    if (m_stringTableName.Length() > 0) {
        LoadStringTable(m_stringTableName.m_chars);
    }
    LoadBootScript();
    if (m_data->m_scriptName != 0) {
        DoSyncFile(m_data->m_scriptName, true);
    }
    m_packResources.Resize(m_data->m_packCount);
    for (i = 0; i < m_data->m_packCount; i++) {
        m_packResources.m_data[i] = 0;
    }
    m_levelResources.m_loadingList = &m_loadingResources;
    m_cameraZoneStamp = 0;
    m_loadLocked = false;
    m_groupShown = new int[m_data->m_groupCount];
    memset(m_groupShown, 0, m_data->m_groupCount * sizeof(int));
    m_groupStamp = 0;
    m_zoneCount = m_data->m_zoneCount;
    m_zones = new Zone*[m_zoneCount];
    for (i = 0; i < m_zoneCount; i++) {
        m_zones[i] = CreateZone(m_data->m_zoneData[i]);
        if (m_zones[i] == 0) {
            return false;
        }
    }
    WaypointData* waypoints = (WaypointData*)levelData->FindChunk(0xA0008);
    if (waypoints != 0) {
        m_waypoints = new WaypointGraph(this);
        m_waypoints->Init(waypoints);
    }
    for (i = 0; i < m_data->m_objectCount; i++) {
        ObjectData* objectData = m_data->m_objects[i];
        if (objectData->m_chunkType != 0xA0003) {
            return false;
        }
        if (objectData->m_flags & OBJECT_DATA_TEMPLATE) {
            AddObjectTemplate(objectData);
        } else {
            CreateObjectFromData(objectData, true, false);
        }
    }
    GameObject* camera = FindObject(m_data->m_cameraName);
    if (camera != 0 && (camera->m_typeFlags & TYPE_FLAG_CAMERA)) {
        viewport->PushCamera(static_cast<Camera*>(camera), true, 0.0f);
    } else {
        camera = viewport->GetCamera();
    }
    if (camera == 0) {
        return false;
    }
    CollectLights();
    FreeModuleSections(m_levelFile);
    m_drawFrame = 0;
    m_timeMs = 0;
    m_leftoverTime = 0.0f;
    return true;
}

// 0x8005DC18
bool World::Unload() {
    unsigned int i;
    m_waitingZones.Resize(0);
    m_cameraZone = 0;
    if (!m_loaded) {
        return true;
    }
    {
        _rwFrameSyncDirty();
        g_viewportManager->RemoveViewports();
        for (ListLink* link = m_objects.m_next; link != &m_objects; link = m_objects.m_next) {
            ObjectOf(link)->Destroy();
        }
        if (m_zones != 0) {
            for (i = 0; i < m_zoneCount; i++) {
                if (m_zones[i] != 0) {
                    m_zones[i]->Destroy();
                }
            }
            delete[] m_zones;
            m_zones = 0;
        }
        for (i = 0; i < m_templateResources.m_size; i++) {
            ResourceUser* user = m_templateResources.m_data[i];
            user->UnloadResources();
            user->~ResourceUser();
            MemFree(user);
        }
        m_templateResources.Resize(0);
        if (m_groupShown != 0) {
            delete[] m_groupShown;
            m_groupShown = 0;
        }
        m_loadLocked = false;
        m_cameraZoneStamp = 0;
        m_groupStamp = 0;
        m_globalObjects.Resize(0);
        if (m_collisionWorld != 0) {
            delete m_collisionWorld;
            m_collisionWorld = 0;
        }
        if (m_awareness != 0) {
            delete m_awareness;
            m_awareness = 0;
        }
        if (m_sounds != 0) {
            delete m_sounds;
            m_sounds = 0;
        }
        for (i = 0; i < m_packResources.m_size; i++) {
            if (m_packResources.m_data[i] != 0) {
                delete m_packResources.m_data[i];
                m_packResources.m_data[i] = 0;
            }
        }
        m_packResources.Resize(0);
        if (m_levelFile != 0) {
            UnloadModule(m_levelFile);
            m_levelFile = 0;
        }
        UnloadStringTable(m_stringTableName.m_chars);
        g_soundSystem->UnloadBank();
        m_loaded = false;
        g_bootScriptLoaded = false;
    }
    return true;
}

// 0x8005DF14
Zone* World::CreateZone(ObjectDataChunk* a_data) {
    if (a_data->m_type == 0xA0002) {
        return new Zone(this, static_cast<ZoneData*>(a_data));
    }
    return 0;
}

// 0x8005DF84
Zone* World::FindZone(const char* a_name) const {
    for (unsigned int i = 0; i < m_zoneCount; i++) {
        if (strcmp(m_zones[i]->m_data->m_name, a_name) == 0) {
            return m_zones[i];
        }
    }
    return 0;
}

// 0x8005E000
int World::GetFirstWaitingZoneIndex() {
    if (m_waitingZones.m_size != 0) {
        return m_waitingZones.m_data[0];
    }
    return -1;
}

// 0x8005E020
Zone* World::WaitOnZonePlayable(const char* a_name) {
    for (unsigned int i = 0; i < m_zoneCount; i++) {
        if (strcmp(m_zones[i]->m_data->m_name, a_name) == 0) {
            Zone* zone = m_zones[i];
            if ((zone->m_flags & ZONE_LOADED) == ZONE_LOADED) {
                bool added;
                if (m_waitingZones.Find(i) == -1) {
                    m_waitingZones.Add(i);
                    added = true;
                } else {
                    added = false;
                }
                if (added) {
                    zone->Send("notplayable");
                    zone->m_flags |= ZONE_WAITING;
                }
                return zone;
            }
        }
    }
    return 0;
}

static inline ZoneData* ZoneDataOf(const Zone* a_zone) {
    return a_zone->m_data;
}

// 0x8005E16C
Portal* World::FindPortal(const char* a_name) const {
    ZoneData* data;
    for (unsigned int i = 0; i < m_zoneCount; i++) {
        data = ZoneDataOf(m_zones[i]);
        for (unsigned int j = 0; j < data->m_portalCount; j++) {
            Portal* portal = data->m_portals[j];
            if (stricmp(portal->m_name, a_name) == 0) {
                return portal;
            }
        }
    }
    return 0;
}

// 0x8005E204
GameObject* World::CreateObjectFromData(ObjectData* a_data, bool a_place, bool a_deferLoaded) {
    if (m_objectsByName.Find(a_data->m_name) != 0) {
        return 0;
    }
    GameObject* object = CreateGameObject(a_data->m_type);
    if (object == 0) {
        return 0;
    }
    if (!object->Init(this, a_data)) {
        object->Destroy();
        return 0;
    }
    if (a_deferLoaded) {
        object->m_deferOnLoaded = true;
    }
    ListLink* link = ListLinkOf(object);
    link->m_prev = &m_objects;
    link->m_next = m_objects.m_next;
    m_objects.m_next->m_prev = link;
    m_objects.m_next = link;
    m_objectsByName.Add(object);
    if (a_place) {
        // The data's parent is a zone, an object, or "zpw" for no zone
        Zone* zone = FindZone(a_data->m_parentName);
        if (zone != 0) {
            object->SetZones(&zone, 1);
        } else {
            GameObject* parent = FindObject(a_data->m_parentName);
            if (parent != 0) {
                parent->GetOrCreateHierarchy()->AddChild(object->GetOrCreateHierarchy(), "");
            } else if (strcmp(a_data->m_parentName, "zpw") == 0) {
                object->AddToGlobalList(true);
            } else {
                object->Destroy();
                return 0;
            }
        }
    }
    SetGroup(object, a_data->m_groupName);
    return object;
}

// 0x8005E3FC
void World::RemoveObject(GameObject* a_object) {
    ListLink* link = ListLinkOf(a_object);
    link->m_next->m_prev = link->m_prev;
    link->m_prev->m_next = link->m_next;
    unsigned int index = m_globalObjects.Find(a_object);
    if (index != -1) {
        m_globalObjects.EraseOrdered(index);
    }
    m_objectsByName.Remove(a_object);
}

// 0x8005E4E0
GameObject* World::FindObject(const char* a_name) {
    return m_objectsByName.Find(a_name);
}

// 0x8005E50C
void World::GetObjectsWithFlags(Array<GameObject*>* a_out, unsigned int a_mask) {
    for (ListLink* link = m_objects.m_next; link != &m_objects; link = link->m_next) {
        GameObject* object = ObjectOf(link);
        if (object->m_typeFlags & a_mask) {
            a_out->Add(object);
        }
    }
}

// 0x8005E5AC
GameObject* World::CreateObject(const char* a_from, const char* a_name, const char* a_parent,
                                bool a_children) {
    ObjectData* data = FindObjectTemplate(a_from);
    if (data != 0) {
        return CreateObjectCopy(data, a_name, a_parent, a_children);
    }
    return 0;
}

// The data of a model object made from a pack's resources
struct SimpleObjectData : public ObjectData {
    /* 0x60 */ void* m_renderData;
    /* 0x64 */ int m_moveData;
    /* 0x68 */ int m_collideData;
};

// The same for a particle effect object, which has more parts
struct SimpleEffectObjectData : public SimpleObjectData {
    /* 0x6C */ int m_scriptData;
    /* 0x70 */ int m_awareData;
    /* 0x74 */ int m_soundData;
};

// A particle effect's render data (laid out as IPfxData)
struct SimpleEffectRenderData {
    /* 0x00 */ int m_kind;
    /* 0x04 */ void* m_clumpName;
    /* 0x08 */ bool m_shown;
    /* 0x09 */ bool m_lit;
    /* 0x0A */ bool m_warmsUp;
    /* 0x0B */ bool m_isEmitting;
    /* 0x0C */ bool m_randomStart;
    /* 0x0D */ bool m_isOneShot;
    /* 0x10 */ int m_trailLength;
    /* 0x14 */ int m_srcBlend;
    /* 0x18 */ int m_destBlend;
};

// A model's render data
struct SimpleRenderData {
    /* 0x00 */ int m_kind;
    /* 0x04 */ void* m_clumpName;
    /* 0x08 */ bool m_shown;
    /* 0x09 */ bool m_lit;
};

// Filled in for a model object but never used
struct UnusedSimpleData {
    ~UnusedSimpleData() {}

    /* 0x00 */ const char* unk0;  // set, never read
    /* 0x04 */ bool unk4;         // set, never read
    /* 0x05 */ bool unk5;         // set, never read
    /* 0x06 */ bool unk6;         // set, never read
    /* 0x07 */ bool unk7;         // set, never read
    /* 0x08 */ float unk8;        // set, never read
};

// The data of the level being played
static inline WorldData* LevelData() {
    return g_world->m_data;
}

// 0x8005E620
GameObject* World::CreateGameObjectSimple(const char* a_pack, const char* a_name,
                                          const char* a_parent) {
    int packIndex = LevelData()->FindPackIndex(a_pack);
    if (packIndex < 0) {
        return 0;
    }
    SimpleObjectData data;
    RwMatrixTag matrix;
    UnusedSimpleData extra;
    SimpleRenderData model;
    data.m_chunkType = 0xA0003;
    data.m_chunks = 0;
    SetIdentity(&matrix);
    memcpy(&data.m_matrix, &matrix, sizeof(RwMatrixTag));
    data.m_name = "";
    data.m_parentName = "";
    data.m_groupName = 0;
    data.m_packIndex = packIndex;
    data.m_flags = OBJECT_DATA_TEMPLATE | OBJECT_DATA_NO_PRELOAD;
    data.m_type = 1;
    extra.unk0 = "";
    extra.unk4 = true;
    extra.unk5 = false;
    extra.unk6 = false;
    extra.unk7 = true;
    extra.unk8 = 1.0f;
    model.m_clumpName = (void*)GetPackResources(packIndex)->m_desc->m_name;
    model.m_shown = false;
    model.m_lit = false;
    model.m_kind = 1;
    data.m_renderData = &model;
    data.m_moveData = 0;
    data.m_collideData = 0;
    return CreateObjectCopy(&data, a_name, a_parent, false);
}

// 0x8005E7C0
GameObject* World::CreateEffectObjectSimple(const char* a_pack, const char* a_name,
                                            const char* a_parent) {
    int packIndex = LevelData()->FindPackIndex(a_pack);
    if (packIndex < 0) {
        return 0;
    }
    SimpleEffectObjectData data;
    RwMatrixTag matrix;
    SimpleEffectRenderData model;
    data.m_chunkType = 0xA0003;
    data.m_chunks = 0;
    SetIdentity(&matrix);
    memcpy(&data.m_matrix, &matrix, sizeof(RwMatrixTag));
    data.m_name = "";
    data.m_parentName = "";
    data.m_groupName = 0;
    data.m_packIndex = packIndex;
    data.m_flags = OBJECT_DATA_TEMPLATE | OBJECT_DATA_NO_PRELOAD;
    data.m_type = 7;
    data.m_scriptData = 0;
    data.m_awareData = 0;
    data.m_soundData = 0;
    model.m_warmsUp = true;
    model.m_isEmitting = true;
    model.m_randomStart = false;
    model.m_isOneShot = false;
    model.m_trailLength = 0;
    model.m_srcBlend = 5;
    model.m_destBlend = 2;
    model.m_clumpName = (void*)GetPackResources(packIndex)->m_desc->m_name;
    model.m_shown = true;
    model.m_lit = false;
    model.m_kind = 2;
    data.m_renderData = &model;
    data.m_moveData = 0;
    data.m_collideData = 0;
    return CreateObjectCopy(&data, a_name, a_parent, false);
}

struct TemplateIterator {
    TemplateIterator(const HeapList<ObjectData*>& a_list) : m_node(a_list.m_head) {}
    bool IsValid() const { return m_node != 0; }
    ObjectData* const& operator*() const { return m_node->value; }
    void operator++() {
        if (m_node != 0) {
            m_node = m_node->next;
        }
    }

    /* 0x00 */ HeapList<ObjectData*>::Node* m_node;
};

// 0x8005E97C
GameObject* World::CreateObjectCopy(ObjectData* a_data, const char* a_name, const char* a_parent,
                                    bool a_children) {
    if (a_data != 0) {
        String madeName;
        const char* oldName = a_data->m_name;
        const char* oldParent = a_data->m_parentName;
        if (a_name != 0) {
            a_data->m_name = a_name;
        } else {
            static int count = 0;
            madeName.Format("__object%d", count++);
            a_data->m_name = madeName.m_chars;
        }
        if (a_parent != 0) {
            a_data->m_parentName = a_parent;
        }
        GameObject* object = CreateObjectFromData(a_data, true, true);
        if (object != 0) {
            if (a_children) {
                for (TemplateIterator it(m_objectTemplates); it.IsValid(); ++it) {
                    ObjectData* child = *it;
                    if (strcmp(child->m_parentName, oldName) == 0) {
                        if (a_name != 0) {
                            CreateObjectCopy(child, child->m_name, a_data->m_name, true);
                        } else {
                            CreateObjectCopy(child, 0, a_data->m_name, true);
                        }
                    }
                }
            }
            object->RunDeferredOnLoaded();
        }
        a_data->m_name = oldName;
        a_data->m_parentName = oldParent;
        return object;
    }
    return 0;
}

// 0x8005EB00
ObjectData* World::FindObjectTemplate(const char* a_name) const {
    HeapList<ObjectData*>::Node* node = m_objectTemplates.m_head;
    while (node != 0) {
        ObjectData* data = node->value;
        if (strcmp(data->m_name, a_name) == 0) {
            return data;
        }
        if (node != 0) {
            node = node->next;
        }
    }
    return 0;
}

// 0x8005EB78
bool World::PrepareCutScene() {
    return true;
}

// 0x8005EB80
void World::HideModels(GameObject* a_object) {
    IRender* model = a_object->GetRender();
    if (model != 0 && m_hiddenObjects.AddUnique(a_object->GetHandle())) {
        model->SetEnabledSaveOld(false);
    }
    IHierarchy* tree = a_object->GetHierarchy();
    if (tree != 0) {
        for (IHierarchy* child = tree->GetFirstChild(); child != 0; child = child->GetNextSibling()) {
            if (child->GetOwner() != 0) {
                HideModels(child->GetOwner());
            }
        }
    }
}

// Stored with each frozen part (all NULL)
#pragma explicit_zero_data on
static const int* s_frozenThink = 0;
static const int* s_frozenMove = 0;
static const int* s_frozenAnimate = 0;
#pragma explicit_zero_data off

// 0x8005EF38
// Freezes and hides the objects with any of the flags, for a cut scene
bool World::BeginCutScene(unsigned int a_mask) {
    if (g_cutSceneObject == 0) {
        return false;
    }
    m_sounds->PushPauseAllSounds(true);
    m_hiddenObjects.Resize(0);
    m_frozenParts.Clear();
    for (ListLink* link = m_objects.m_next; link != &m_objects; link = link->m_next) {
        GameObject* object = ObjectOf(link);
        if (object->m_typeFlags & a_mask) {
            if (object->m_think != 0) {
                IThink* part = object->m_think;
                m_frozenParts.Add(part, s_frozenThink);
            }
            if (object->m_move != 0) {
                IThink* part = object->m_move;
                m_frozenParts.Add(part, s_frozenMove);
            }
            if (object->m_animate != 0) {
                IThink* part = object->m_animate;
                m_frozenParts.Add(part, s_frozenAnimate);
            }
            HideModels(object);
        }
    }
    return true;
}

// 0x8005F05C
bool World::EndCutScene() {
    m_sounds->PopPauseAllSounds();
    m_frozenParts.Clear();
    for (unsigned int i = 0; i < m_hiddenObjects.m_size; i++) {
        GameObject* object = GetObject(m_hiddenObjects.m_data[i]);
        if (object != 0 && object->m_render != 0) {
            IRender* render = object->m_render;
            render->m_enabled = render->m_wasEnabled;
        }
    }
    m_hiddenObjects.Clear();
    return true;
}

// 0x8005F140
ObjectGroup* World::FindGroup(const char* a_name) {
    if (a_name == 0 || *a_name == '\0') {
        return 0;
    }
    ListIterator<ObjectGroup> it;
    for (it.Begin(&m_groups); it.IsValid(); ++it) {
        if (strcmp((*it)->m_name.m_chars, a_name) == 0) {
            return *it;
        }
    }
    return 0;
}

// 0x8005F1F8
bool World::SetGroup(GameObject* a_object, const char* a_name) {
    if (a_name == 0 || *a_name == '\0') {
        if (a_object->m_group != 0) {
            a_object->m_group->Remove(a_object);
        }
        return true;
    }
    ObjectGroup* group = FindGroup(a_name);
    if (group != 0 && a_object->m_group == group) {
        return true;
    }
    if (a_object->m_group != 0) {
        a_object->m_group->Remove(a_object);
    }
    if (group == 0) {
        group = new ObjectGroup(String(a_name));
        group->m_prev = &m_groups;
        group->m_next = m_groups.m_next;
        m_groups.m_next->m_prev = group;
        m_groups.m_next = group;
    }
    group->Add(a_object);
    return true;
}

static inline Zone* ZoneAt(Zone** a_zones, int a_index) {
    return a_zones[a_index];
}

// 0x8005F390
// Carries on the loading, and tells the scripts of zones that have become playable
void World::UpdateLoading() {
    Zone* zone;
    ListIterator<ResourceSet> it;
    for (it.Begin(&m_loadingResources); it.IsValid();) {
        ResourceSet* resources = *it;
        ++it;
        resources->Update();
    }
    for (unsigned int i = 0; i < m_waitingZones.m_size;) {
        zone = ZoneAt(m_zones, m_waitingZones.m_data[i]);
        if (zone->IsPlayable()) {
            zone->Send("playable");
            zone->ClearFlags(ZONE_WAITING);
            m_waitingZones.RemoveAt(i);
        } else {
            i++;
        }
    }
}

// 0x8005F4CC
// The resources of a pack of the level, made the first time
ResourceSet* World::GetPackResources(unsigned int a_pack) {
    if (a_pack < m_packResources.m_size) {
        ResourceSet* resources = m_packResources.m_data[a_pack];
        if (resources == 0) {
            resources = new ResourceSet(&m_data->m_packs[a_pack]);
            m_packResources.m_data[a_pack] = resources;
            resources->m_loadingList = &m_loadingResources;
        }
        return resources;
    }
    return &m_levelResources;
}

// 0x8005F56C
// Sets the fog from the camera's zone, blending over 2 seconds when it changes
void World::BlendFog(float a_dt, Zone* a_zone) {
    if (a_zone != m_fogZone) {
        bool blending = false;
        if (m_cameraZone != 0) {
            // Going back to the zone being blended from: turn the blend around
            if (m_fogBlendDuration && m_fogFromZone == a_zone) {
                m_fogZone = a_zone;
                blending = true;
                m_fogBlendTime = m_fogBlendDuration - m_fogBlendTime;
            }
            m_fogFromZone = m_cameraZone;
        }
        if (!blending) {
            m_fogZone = a_zone;
            m_fogBlendTime = 0.0f;
            if (m_cameraZone != 0) {
                m_fogBlendDuration = 2.0f;
            } else {
                m_fogBlendDuration = 0.0f;
            }
        }
    }
    if (m_fogBlendDuration) {
        m_fogBlendTime += a_dt;
        if (m_fogBlendTime >= m_fogBlendDuration) {
            m_fogBlendDuration = 0.0f;
            m_fogBlendTime = 0.0f;
        }
    }
    Viewport* viewport = g_viewportManager->GetFirstViewport();
    Camera* camera = viewport != 0 ? viewport->GetCamera() : 0;
    if (camera == 0) {
        return;
    }
    if (m_fogBlendDuration) {
        float fraction = m_fogBlendTime / m_fogBlendDuration;
        Zone* to = m_fogZone;
        Zone* from = m_fogFromZone;
        unsigned int colors[2] = {0, 0};
        int toOn = to->m_fogOn;
        colors[0] = to->m_fogColor;
        colors[1] = from->m_fogColor;
        float fogFars[2] = {0.0f, 0.0f};
        fogFars[0] = to->m_fogFar;
        fogFars[1] = from->m_fogFar;
        int fromOn = from->m_fogOn;
        bool done = false;
        m_fogOn = toOn != 0 || fromOn != 0;
        // With fog on one side only, move its distance out to the far clip
        if (fromOn != 0 && toOn == 0) {
            done = true;
            m_fogFar = fogFars[1] * (1.0f - fraction) + camera->m_farPlane * fraction;
            m_fogColor = colors[1];
        } else if (fromOn == 0 && toOn != 0) {
            done = true;
            m_fogFar = fogFars[0] * fraction + camera->m_farPlane * (1.0f - fraction);
            m_fogColor = colors[0];
        }
        if (!done) {
            // Blend the colors two bytes at a time, in 256ths
            unsigned int redBlue = colors[1] & 0xFF00FF;
            unsigned int alphaGreen = (colors[1] >> 8) & 0xFF00FF;
            unsigned int weight = 256.0f * fraction;
            unsigned int redBlueStep = (weight * ((colors[0] & 0xFF00FF) - redBlue)) >> 8;
            unsigned int alphaGreenStep =
                (weight * (((colors[0] >> 8) & 0xFF00FF) - alphaGreen)) >> 8;
            m_fogColor = (redBlueStep + redBlue) & 0xFF00FF |
                          ((alphaGreenStep + alphaGreen) << 8) & 0xFF00FF00;
            m_fogFar = fogFars[0] * fraction + fogFars[1] * (1.0f - fraction);
        }
    } else {
        m_fogOn = m_fogZone->m_fogOn;
        m_fogColor = m_fogZone->m_fogColor;
        m_fogFar = m_fogZone->m_fogFar;
    }
}

// 0x8005F870
ZoneCollisionWorld* World::CreateCollisionWorld() {
    return new ZoneCollisionWorld((WorldZones*)this);
}

// 0x8005F8B8
// Puts an object at a matrix in a zone, moving its collision body there
bool World::MoveObject(GameObject* a_object, Zone* a_zone, RwMatrixTag* a_matrix) {
    a_object->RemoveFromGlobalList(false);
    TransformFrame(a_object->m_frame, a_matrix, 0);
    IMove* move = a_object->m_move;
    if (move != 0 && move->GetType() == 2) {
        static_cast<IMoveFrame*>(move)->MoveKeys(a_matrix);
    }
    ICollide* collide = a_object->m_collide;
    bool inCollisionWorld = false;
    if (collide != 0 && collide->m_object->m_world != 0) {
        m_collisionWorld->RemoveObject(collide->m_object);
        inCollisionWorld = true;
    }
    if (inCollisionWorld) {
        collide->Place(a_matrix);
        if (a_object->m_isLoaded) {
            int kind = collide->m_object->m_kind;
            if (kind == 1 || kind == 0) {
                Vector3 reach(0.5f, 2.0f, 0.5f);
                if (!m_collisionWorld->AddObjectAtFreeSpot(collide->m_object, &reach, (unsigned int)a_zone)) {
                    Vector3 bigReach(10.0f, 20.0f, 10.0f);
                    if (!m_collisionWorld->AddObjectAtFreeSpot(collide->m_object, &bigReach, (unsigned int)a_zone)) {
                        //! @bug: the game hangs here if no place is found. No case is known: the spots tried reach 10
                        //! units out
#if FIX_BUGS
                        // It goes where it was put, overlapping what's there
                        m_collisionWorld->AddObject(collide->m_object, (unsigned int)a_zone, false);
#else
                        for (;;) {
                        }
#endif
                    }
                }
            } else {
                m_collisionWorld->AddObject(collide->m_object, (unsigned int)a_zone, false);
            }
        }
    } else {
        a_object->SetZones(&a_zone, 1);
    }
    return true;
}

// 0x8005FA44
// Loads the boot script (once)
bool LoadBootScript() {
    if (g_bootScriptLoaded) {
        return g_bootScriptLoaded;
    }
    if (DoSyncFile("boot.gm", true)) {
        g_bootScriptLoaded = true;
#if HALF_LENGTH_MINIGAMES
        HalveMedalScores();
#endif
    }
    return g_bootScriptLoaded;
}

// 0x8005FA98
// Updates the world, in whole milliseconds
void World::Update(float a_dt) {
    if (m_loadLocked) {
        return;
    }
    float total = 1000.0f * (m_leftoverTime + a_dt);
    float ms = floor(total);
    m_leftoverTime = 0.001f * (total - ms);
    m_timeMs += (unsigned int)(0.01f + ms);
    UpdateLoading();
    UpdateScene(a_dt);
    for (unsigned int i = 0; i < m_zoneCount; i++) {
        m_zones[i]->ClearFlags(ZONE_DRAWN);
    }
    m_updateFrame = m_drawFrame;
}

// The stamp the zone got when it was last shown
static inline unsigned int VisibleStampOf(const Zone* a_zone) {
    return a_zone->m_visibleStamp;
}

// The stamp the zone got when it was last in a group being loaded
static inline unsigned int GroupStampOf(const Zone* a_zone) {
    return a_zone->m_groupStamp;
}

// 0x8005FB9C
void World::UpdateScene(float a_dt) {
    Viewport* viewport = g_viewportManager->GetFirstViewport();
    Camera* camera = viewport != 0 ? viewport->GetCamera() : 0;
    if (camera != 0 && camera->m_zoneCount != 0) {
        Zone* zone = GetZone(camera);
        BlendFog(a_dt, zone);
        if (m_cameraZone != zone) {
            // Show the zones seen from the camera's new zone, and hide the rest
            zone->MarkVisibleZones(++m_cameraZoneStamp);
            for (unsigned int i = 0; i < m_zoneCount; i++) {
                if (m_cameraZoneStamp == VisibleStampOf(m_zones[i])) {
                    m_zones[i]->ShowObjects();
                } else {
                    m_zones[i]->HideObjects();
                }
            }
            m_cameraZone = zone;
        }
    }
    m_awareness->Update();
    if (m_waypoints != 0) {
        m_waypoints->Update(a_dt);
    }
    if (g_cutSceneObject != 0) {
        CutScenePlayer* cutScene = static_cast<CutScenePlayer*>(g_cutSceneObject->m_think);
        if (cutScene != 0) {
            cutScene->Update(a_dt);
            m_fogOn = cutScene->m_fog;
            if (m_fogOn != 0) {
                m_fogColor = cutScene->m_fogColor;
                m_fogFar = cutScene->m_fogDistance;
            }
        }
        UpdateUnfrozenParts(a_dt, &m_thinkParts);
        UpdateUnfrozenParts(a_dt, &m_moveParts);
        UpdateUnfrozenParts(a_dt, &m_animateParts);
        UpdateUnfrozenParts(a_dt, &m_renderParts);
    } else {
        UpdateParts(a_dt, &m_thinkParts);
        UpdateParts(a_dt, &m_moveParts);
        UpdateParts(a_dt, &m_animateParts);
        UpdateParts(a_dt, &m_renderParts);
    }
    m_collisionWorld->Lock();
    m_collisionWorld->Update();
    m_collisionWorld->Unlock();
    if (m_sounds != 0) {
        m_sounds->Update(a_dt);
    }
    // Destroy the objects queued during the update
    for (unsigned int i = 0; i < m_destroyQueue.m_size; i++) {
        GameObject* object = GetObject(m_destroyQueue.m_data[i]);
        if (object != 0) {
            object->Destroy();
        }
    }
    m_destroyQueue.Resize(0);
}

// The shortest and the longest time step of a part
static const float s_minPartStep = 0.005f;
static const float s_maxPartStep = 0.33333f;

// 0x8005FEE0
// Updates the parts on a list that are due (not all every frame)
int World::UpdateParts(float a_dt, ListLink* a_list) {
    int count = 0;
    ListIterator<IThink> it;
    for (it.Begin(a_list); it.IsValid(); ++it) {
        IThink* part = *it;
        bool step = true;
        if ((part->m_updateFlags & UPDATE_IF_DRAWN) != 0) {
            IRender* render = part->IComponent::m_owner->GetRender();
            if (render != 0 && render->m_drawnFrame - m_updateFrame <= 0) {
                step = false;
            }
        }
        // Count down to the part's turn
        if (step && part->m_skipSteps != 0) {
            unsigned int interval = part->m_skipSteps;
            unsigned int wait = part->IThinkBase::m_waitSteps;
            bool due;
            if (wait == 0) {
                part->IThinkBase::m_waitSteps = interval;
                due = true;
            } else {
                part->IThinkBase::m_waitSteps = wait - 1;
                due = false;
            }
            step = due;
        }
        if (step) {
            unsigned int now = m_timeMs;
            float dt = 0.001f * (now - part->IThinkBase::m_lastUpdateTime);
            part->IThinkBase::m_lastUpdateTime = now;
            if (dt > s_maxPartStep) {
                dt = s_maxPartStep;
            }
            part->Update(Max<float>(s_minPartStep, dt));
            count++;
        }
    }
    return count;
}

// 0x80060070
// Like UpdateParts, leaving out the parts frozen for a cut scene
int World::UpdateUnfrozenParts(float a_dt, ListLink* a_list) {
    int count = 0;
    ListIterator<IThink> it;
    for (it.Begin(a_list); it.IsValid(); ++it) {
        IThink* part = *it;
        if (m_frozenParts.Find(part) != 0) {
            continue;
        }
        bool step = true;
        if ((part->m_updateFlags & UPDATE_IF_DRAWN) != 0) {
            IRender* render = part->IComponent::m_owner->GetRender();
            if (render != 0 && render->m_drawnFrame - m_updateFrame <= 0) {
                step = false;
            }
        }
        if (step && part->m_skipSteps != 0) {
            unsigned int interval = part->m_skipSteps;
            unsigned int wait = part->IThinkBase::m_waitSteps;
            bool due;
            if (wait == 0) {
                part->IThinkBase::m_waitSteps = interval;
                due = true;
            } else {
                part->IThinkBase::m_waitSteps = wait - 1;
                due = false;
            }
            step = due;
        }
        if (step) {
            unsigned int now = m_timeMs;
            float dt = 0.001f * (now - part->IThinkBase::m_lastUpdateTime);
            part->IThinkBase::m_lastUpdateTime = now;
            if (dt > s_maxPartStep) {
                dt = s_maxPartStep;
            }
            part->Update(Max<float>(s_minPartStep, dt));
            count++;
        }
    }
    return count;
}

// 0x80060224
// Keeps an object's data so copies of it can be made, and adds its pack to its zone's resources
bool World::AddObjectTemplate(ObjectData* a_data) {
    m_objectTemplates.PushBack(a_data);
    if (a_data->m_flags & OBJECT_DATA_NO_PRELOAD) {
        return true;
    }
    ResourceSet* resources = GetPackResources(a_data->m_packIndex);
    // Up the parents until one is a zone, or "zpw" (no zone)
    const char* parent = a_data->m_parentName;
    while (parent != 0) {
        Zone* zone = FindZone(parent);
        if (zone != 0) {
            zone->AddResources(resources);
            return true;
        }
        if (strcmp(parent, "zpw") == 0) {
            ResourceUser* user = (ResourceUser*)MemAlloc(sizeof(ResourceUser), 0);
            new (user) ResourceUser;
            user->TakeResources(resources);
            SetPriorityLoading(true);
            user->LoadResources();
            SetPriorityLoading(false);
            m_templateResources.Add(user);
            return true;
        }
        ObjectData* parentData = FindObjectTemplate(parent);
        parent = parentData != 0 ? parentData->m_parentName : 0;
    }
    m_objectTemplates.PopBack();
    return false;
}

extern Viewport* g_drawingViewport;
extern RwCamera* g_rwCamera;
// Whether a model was drawn
extern int g_wasAtomicSeen;

// Starts drawing to the camera, and stops
void SetTextCamera(RwCamera* a_camera);
void DrawText(bool a_update);

// The renderer's state (only the parts used): the frustum the world is drawn in, and the fog
class WorldRenderState {
public:
    /* 0x00 */ int unk0[0x54 / 4];  // not used through this view
    /* 0x54 */ Frustum m_frustum;
    /* 0xF0 */ int m_frustumOn;
    /* 0xF4 */ int m_frameStamp;
    /* 0xF8 */ int m_fogOn;
    /* 0xFC */ float m_fogFar;
    /* 0x100 */ unsigned int m_fogColor;
};

static inline WorldRenderState* RenderState() {
    return (WorldRenderState*)GetWorldRenderer();
}

// 0x800604C0
// Gathers the (up to 2) directional lights of the objects in no zone, and of each zone
void World::CollectLights() {
    Light* light;
    unsigned int i;
    m_directionalLights.Resize(0);
    for (i = 0; i < m_globalObjects.m_size; i++) {
        light = static_cast<Light*>(m_globalObjects.m_data[i]);
        if ((light->m_typeFlags & TYPE_FLAG_LIGHT) != 0 && light->m_light != 0 &&
            RpLightGetType(light->m_light) == LIGHT_DIRECTIONAL && m_directionalLights.m_size < 2) {
            m_directionalLights.Add(light->m_handle);
        }
    }
    for (i = 0; i < m_zoneCount; i++) {
        m_zones[i]->CollectDirectionalLights();
    }
}

// RenderWare's camera
static inline RwCamera* MainCamera() {
    return g_rwCamera;
}

// A frustum plane in the game's plane type
static inline const Plane& PlaneOf(const RwFrustumPlane& a_plane) {
    return reinterpret_cast<const Plane&>(a_plane.plane);
}

static inline void SetFog(unsigned int a_color, float a_far) {
    WorldRenderState* state = RenderState();
    state->m_fogColor = a_color;
    state->m_fogFar = a_far;
}

static inline void SetFogOn(int a_on) {
    RenderState()->m_fogOn = a_on;
}

// 0x800605DC
// Draws the world for the current viewport's camera
void World::Draw() {
    m_drawFrame++;
    Camera* camera = g_drawingViewport != 0 ? g_drawingViewport->GetCamera() : 0;
    if (camera != 0) {
        SetFogOn(m_fogOn);
        if (m_fogOn != 0) {
            SetFog(m_fogColor, m_fogFar);
        }
    }
    Viewport* viewport = g_drawingViewport;
    camera = viewport->GetCamera();
    CutScenePlayer* cutScene = 0;
    if (g_cutSceneObject != 0) {
        cutScene = static_cast<CutScenePlayer*>(g_cutSceneObject->m_think);
    }
    if (camera != 0) {
        g_viewFrustum = 0;
        if (camera->m_zoneCount == 1 || cutScene != 0) {
            DrawModels(&m_globalObjects, true);
        }
        if (camera->m_zoneCount == 1 &&
            (cutScene == 0 || cutScene->m_state != 9 || cutScene->m_set == 0)) {
            RwCamera* rwCamera = MainCamera();
            Zone* zone = GetZone(camera);
            RwMatrixTag* matrix =
                RwFrameGetLTM(static_cast<RwFrame*>(rwCamera->object.object.parent));
            Vector3 pos;
            Vector3 at;
            Vector3 right;
            Vector3 up;
            pos = matrix->pos;
            right = matrix->right;
            up = matrix->up;
            at = matrix->at;
            right.x = -right.x;
            right.y = -right.y;
            right.z = -right.z;
            Plane planes[6];
            planes[0] = PlaneOf(rwCamera->frustumPlanes[1]);
            planes[1] = PlaneOf(rwCamera->frustumPlanes[0]);
            planes[2] = PlaneOf(rwCamera->frustumPlanes[4]);
            planes[3] = PlaneOf(rwCamera->frustumPlanes[2]);
            planes[4] = PlaneOf(rwCamera->frustumPlanes[3]);
            planes[5] = PlaneOf(rwCamera->frustumPlanes[5]);
            Frustum frustum;
            frustum.SetFromPlanes(&pos, &at, &right, &up, planes, true);
            WorldRenderState* state = RenderState();
            state->m_frustum = frustum;
            state->m_frustumOn = 1;
            // The camera's zone draws the zones seen through its portals
            zone->Draw(&frustum, 0);
            RenderState()->m_frustumOn = 0;
        }
    }
    if (cutScene != 0 && cutScene->m_state == 9 && viewport->m_index == 0) {
        cutScene->DrawScene();
    }
    if (m_fogOn != 0) {
        RenderState()->m_fogOn = 0;
    }
}

static inline bool NeedsDraw(const IRender* a_render, unsigned int a_frame) {
    return a_render->m_enabled && a_render->m_drawnFrame != a_frame;
}

// Draws one model, if it's due this frame
static inline void DrawModel(World* a_world, IRender* a_render) {
    if (a_render != 0 && NeedsDraw(a_render, a_world->m_drawFrame)) {
        g_wasAtomicSeen = 0;
        a_render->PrepareDraw();
        if (g_wasAtomicSeen != 0) {
            a_render->m_drawnFrame = a_world->m_drawFrame;
        }
    }
}

// 0x800609CC
void World::DrawModels(Array<GameObject*>* a_objects, bool a_unused) {
    for (unsigned int i = 0; i < a_objects->m_size; i++) {
        DrawModel(this, a_objects->m_data[i]->m_render);
    }
}

// The index of the group with the given name (-1 if none)
inline int World::FindZoneGroup(const char* a_name) {
    for (unsigned int i = 0; i < m_data->m_groupCount; i++) {
        if (stricmp(a_name, m_data->m_groups[i].m_name) == 0) {
            return i;
        }
    }
    return -1;
}

// How many groups are loaded
inline int World::CountShownGroups() {
    int count = 0;
    for (unsigned int i = 0; i < m_data->m_groupCount; i++) {
        if (m_groupShown[i] != 0) {
            count++;
        }
    }
    return count;
}

// 0x80060A90
bool World::LoadLockBegin() {
    if (m_loadLocked) {
        return false;
    }
    m_loadLocked = true;
    return true;
}

// 0x80060AB4
bool World::LoadLockUnload(const char* a_name) {
    if (!m_loadLocked) {
        return false;
    }
    int index = FindZoneGroup(a_name);
    if (index == -1) {
        return false;
    }
    m_groupShown[index] = 0;
    return true;
}

// 0x80060B74
bool World::LoadLockLoad(const char* a_name) {
    if (!m_loadLocked) {
        return false;
    }
    int index = FindZoneGroup(a_name);
    if (index == -1) {
        return false;
    }
    m_groupShown[index] = 1;
    return true;
}

// 0x80060C34
bool World::LoadLockUnloadAll() {
    if (!m_loadLocked) {
        return false;
    }
    for (unsigned int i = 0; i < m_data->m_groupCount; i++) {
        m_groupShown[i] = 0;
    }
    return true;
}

// 0x80060C80
// Loads the zones of the marked groups, and unloads all others
bool World::LoadLockEnd() {
    if (!m_loadLocked) {
        return false;
    }
    m_loadLocked = false;
    m_groupStamp++;
    unsigned int i;
    unsigned int j;
    for (i = 0; i < m_data->m_groupCount; i++) {
        if (m_groupShown[i] != 0) {
            ZoneGroup* group = &m_data->m_groups[i];
            for (j = 0; j < group->m_zoneCount; j++) {
                m_zones[group->m_zoneIndices[j]]->m_groupStamp = m_groupStamp;
                m_zones[group->m_zoneIndices[j]]->Load();
            }
        }
    }
    for (i = 0; i < m_zoneCount; i++) {
        if (m_groupStamp != GroupStampOf(m_zones[i])) {
            m_zones[i]->Unload();
        }
    }
    m_cameraZone = 0;
    return true;
}

// 0x80060DC4
// At most 2 groups are loaded at a time
bool World::LoadZoneGroup(const char* a_name) {
    if (m_loadLocked) {
        return false;
    }
    int index = FindZoneGroup(a_name);
    if (index == -1) {
        return false;
    }
    if (m_groupShown[index] != 0) {
        return true;
    }
    if (CountShownGroups() >= 2 && !UnloadUnusedZoneGroup()) {
        return false;
    }
    if (CountShownGroups() >= 2) {
        return false;
    }
    ZoneGroup* group = &m_data->m_groups[index];
    if (group != 0) {
        for (unsigned int i = 0; i < group->m_zoneCount; i++) {
            Zone* zone = m_zones[group->m_zoneIndices[i]];
            if (zone != 0) {
                zone->Load();
            }
        }
    }
    m_groupShown[index] = 1;
    m_cameraZone = 0;
    return true;
}

// 0x80060F8C
bool World::UnloadZoneGroup(const char* a_name) {
    if (m_loadLocked) {
        return false;
    }
    int index = FindZoneGroup(a_name);
    if (index == -1) {
        return false;
    }
    if (m_groupShown[index] == 0) {
        return false;
    }
    m_groupShown[index] = 0;
    // Stamp the zones of the groups left, and unload the zones without the stamp
    m_groupStamp++;
    for (unsigned int i = 0; i < m_data->m_groupCount; i++) {
        if (m_groupShown[i] != 0) {
            ZoneGroup* group = &m_data->m_groups[i];
            for (unsigned int j = 0; j < group->m_zoneCount; j++) {
                Zone* zone = m_zones[group->m_zoneIndices[j]];
                if (zone != 0) {
                    zone->m_groupStamp = m_groupStamp;
                }
            }
        }
    }
    for (unsigned int i = 0; i < m_zoneCount; i++) {
        if (m_groupStamp != GroupStampOf(m_zones[i])) {
            m_zones[i]->Unload();
        }
    }
    m_cameraZone = 0;
    return true;
}

// 0x80061140
// With 2 groups loaded, unloads one that doesn't have the camera's zone
bool World::UnloadUnusedZoneGroup() {
    if (m_loadLocked) {
        return false;
    }
    if (CountShownGroups() < 2) {
        return false;
    }
    Viewport* viewport = g_viewportManager->GetFirstViewport();
    Camera* camera = viewport != 0 ? viewport->GetCamera() : 0;
    if (camera != 0) {
        Zone* zone = GetZone(camera);
        if (zone != 0) {
            unsigned int zoneIndex;
            for (zoneIndex = 0; zoneIndex < m_zoneCount; zoneIndex++) {
                if (m_zones[zoneIndex] == zone) {
                    break;
                }
            }
            if (zoneIndex < m_zoneCount) {
                for (unsigned int i = 0; i < m_data->m_groupCount; i++) {
                    if (m_groupShown[i] != 0) {
                        bool inGroup = false;
                        ZoneGroup* group = &m_data->m_groups[i];
                        for (unsigned int j = 0; j < group->m_zoneCount; j++) {
                            if (zoneIndex == group->m_zoneIndices[j]) {
                                inGroup = true;
                                break;
                            }
                        }
                        if (!inGroup) {
                            return UnloadZoneGroup(m_data->m_groups[i].m_name);
                        }
                    }
                }
            }
        }
    }
    return false;
}

// 0x800612F4
bool World::ReleaseAllBut(const char* a_name) {
    if (m_loadLocked) {
        return false;
    }
    int index = FindZoneGroup(a_name);
    if (index == -1) {
        return false;
    }
    for (unsigned int i = 0; i < m_data->m_groupCount; i++) {
        if (i != index && m_groupShown[i] != 0) {
            UnloadZoneGroup(m_data->m_groups[i].m_name);
        }
    }
    return true;
}
