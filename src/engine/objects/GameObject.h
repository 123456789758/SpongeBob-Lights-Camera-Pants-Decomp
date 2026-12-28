#ifndef ENGINE_GAMEOBJECT_H
#define ENGINE_GAMEOBJECT_H

// The file name is made up (the original's isn't known).
// Game objects: GameObject, the base of every object, its place in the tree of objects, its groups,
// what it's made from, and helpers. GameObject is a real name (a script type); the other names are
// made up, and unknown things keep their address names.

#include "engine/EngineTypes.h"
#include "engine/physics/ZoneCollisionWorld.h"
#include "engine/util/SharedString.h"
#include "engine/files/ResourceSystem.h"
#include "engine/rendering/RwColor.h"
#include "engine/math/RwMatrix.h"
#include "engine/util/TreeNode.h"
#include "engine/objects/IComponent.h"
#include "engine/objects/parts/IScript.h"
#include "engine/objects/IThink.h"
#include "engine/objects/IRender.h"
#include "engine/objects/GameObjectHandle.h"
#include "game/system/GameObjectType.h"

class IAware;
class ISound;

// A matrix as plain data, so that it's copied in one piece
struct MatrixData {
    /* 0x00 */ RwMatrixTag m_matrix;
};

// RenderWare's matrix, 16-byte aligned (as the engine keeps it on the stack)
struct Matrix : public RwMatrixTag {
    Matrix() {}
    Matrix(const RwMatrixTag& a_matrix) : RwMatrixTag(a_matrix) {}
    // Takes the x of each axis, then the y, then the z
    Matrix(float a_rightX, float a_upX, float a_atX, float a_posX, float a_rightY, float a_upY,
           float a_atY, float a_posY, float a_rightZ, float a_upZ, float a_atZ, float a_posZ) {
        right.x = a_rightX;
        up.x = a_upX;
        at.x = a_atX;
        pos.x = a_posX;
        right.y = a_rightY;
        up.y = a_upY;
        at.y = a_atY;
        pos.y = a_posY;
        right.z = a_rightZ;
        up.z = a_upZ;
        at.z = a_atZ;
        pos.z = a_posZ;
        flags = 0;
        pad1 = 0;
        pad2 = 0;
        pad3 = 0;
    }
    Matrix& operator=(const RwMatrixTag& a_matrix) {
        *reinterpret_cast<MatrixData*>(this) =
            reinterpret_cast<const MatrixData&>(a_matrix);
        return *this;
    }
} __attribute__((aligned(16)));

// A Matrix that starts with its flags cleared
struct ClearedMatrix : public Matrix {
    ClearedMatrix() { flags = 0; }
    ClearedMatrix& operator=(const RwMatrixTag& a_matrix) {
        *reinterpret_cast<MatrixData*>(this) =
            reinterpret_cast<const MatrixData&>(a_matrix);
        return *this;
    }
};

struct RwFrame {
    /* 0x00 */ int unk0;  // part of RenderWare's struct, not used here
    /* 0x04 */ RwFrame* parent;
    /* 0x08 */ int unk8[2];  // part of RenderWare's struct, not used here
    /* 0x10 */ RwMatrixTag modelling;
};

struct RpLight;
extern "C" {
RwFrame* RwFrameCreate();
bool RwFrameDestroy(RwFrame* frame);
RwFrame* RwFrameTransform(RwFrame* frame, const RwMatrixTag* m, int combine);
RwFrame* RwFrameTranslate(RwFrame* frame, const RwV3d* v, int combine);
RwFrame* RwFrameOrthoNormalize(RwFrame* frame);
RwMatrixTag* RwFrameGetLTM(RwFrame* frame);
}

class GameObject;
class World;
class Zone;
class gmMachine;
typedef int gmType;  // as gmVariable.h has it

// The script machine (GameLoop.cpp), and the game objects' script type (ScriptSystem.cpp)
extern gmMachine* g_scriptMachine;
extern gmType GM_GAMEOBJECT;

class IRender;
class IMove;
class ICollide;
class IAnimate;

// An object's place in the tree of objects (IHierarchy.cpp): its parent, its children, and the
// bone of its parent's model it's attached to
class IHierarchy : public IComponent, public TreeNode<IHierarchy> {
public:
    IHierarchy() {
        m_attachPending = 0;
        m_boneIndex = -1;
        m_boneFrame = 0;
    }
    virtual void Release();
    virtual ~IHierarchy();
    // Attach it to its parent and its children to it, and detach them
    virtual bool Activate();
    virtual void Deactivate();

    // The parent (NULL if none)
    IHierarchy* GetParent() { return static_cast<IHierarchy*>(TreeChild<IHierarchy>::m_parent); }

    // Adds a child, attached to the bone with the given name (if it isn't empty)
    void AddChild(IHierarchy* a_child, const char* a_bone);
    // Takes it out of its parent's children
    void RemoveChild();
    // Frees all its children's objects
    void DestroyChildren();
    // The ID of the bone with the given name in its object's model (-1 if none)
    int FindBoneId(const char* a_bone);
    // The matrix of the bone with the given name (identity if none)
    void GetBoneMatrix(const char* a_bone, RwMatrixTag* a_matrix);

    /* 0x1C */ unsigned short m_attachPending;  // 1 while it still has to be attached to its bone
    /* 0x1E */ short m_boneIndex;                     // the bone's index in the parent's model
    /* 0x20 */ String m_boneName;
    /* 0x24 */ RwFrame* m_boneFrame;                  // the frame that follows the bone
};

IHierarchy* CreateHierarchy(GameObject* a_object);
struct PartData;
struct ObjectDataChunk;
IScript* CreateIScript(GameObject* a_object, PartData* a_data, ObjectDataChunk* a_chunk);
IComponent* CreateISound(void* a_manager, GameObject* a_object, void* a_data);

// A chunk of an object's data (they're kept in a list)
struct ObjectDataChunk {
    /* 0x00 */ unsigned int m_type;      // its type
    /* 0x04 */ ObjectDataChunk* m_next;  // the next one
};

// ObjectData::m_flags
enum {
    OBJECT_DATA_TEMPLATE = 1,   // not made with the level: kept, and copied when asked for
    OBJECT_DATA_NO_PRELOAD = 2  // its pack isn't added to the resources of its zone
};

// What an object is made from
struct ObjectData {
    // The chunk of the given type (NULL if there isn't one)
    ObjectDataChunk* FindChunk(unsigned int a_type) {
        for (ObjectDataChunk* chunk = m_chunks; chunk != 0; chunk = chunk->m_next) {
            if (chunk->m_type == a_type) {
                return chunk;
            }
        }
        return 0;
    }

    /* 0x00 */ int m_chunkType;                // 0xA0003
    /* 0x04 */ ObjectDataChunk* m_chunks;   // its chunks
    /* 0x08 */ RwMatrixTag m_matrix;        // where it starts
    /* 0x48 */ const char* m_name;       // its name
    /* 0x4C */ const char* m_parentName;       // the zone or parent object it starts in
    /* 0x50 */ const char* m_groupName;       // its group
    /* 0x54 */ unsigned int m_packIndex;      // the pack of resources it's made from
    /* 0x58 */ int m_flags;             // OBJECT_DATA_ flags
    /* 0x5C */ int m_type;              // the object's type
    // The data of its type follows
};

class ObjectGroup;

// A game object's first base: its link in the world's list of objects, and the next object in the
// same bucket of the world's table of names
class GameObjectBase : public ListLink {
public:
    /* 0x08 */ GameObject* m_nameNext;
};

// GameObject::m_flags
enum {
    OBJECT_LOADED = 1,
    OBJECT_SHOWN = 2,
    OBJECT_GLOBAL = 4  // on the world's list of objects active in every zone
};

// GameObject::m_typeFlags: a bit for each class the object is
enum {
    TYPE_FLAG_GAME_OBJECT = 1,
    TYPE_FLAG_MODEL_OBJECT = 2,
    TYPE_FLAG_SCRIPTED_OBJECT = 4,
    TYPE_FLAG_CAMERA = 8,
    TYPE_FLAG_TRIGGER = 0x10,
    TYPE_FLAG_LIGHT = 0x20,
    TYPE_FLAG_SPLINE = 0x40,
    TYPE_FLAG_EFFECT_OBJECT = 0x80,
    TYPE_FLAG_CUT_SCENE_OBJECT = 0x100,
    TYPE_FLAG_GENERIC_PLAYER = 0x400,
    TYPE_FLAG_GOALIE = 0x800,
    TYPE_FLAG_PLAYER_OBJECT = 0x1000,
    TYPE_FLAG_WIND_FOLLOWER = 0x4000,
    TYPE_FLAG_PLAYER_SHADOW = 0x8000
};

// The base of every object in the world. Its parts (script, movement, collision and so on) do the
// work.
class GameObject : public GameObjectBase, public ResourceUser {  // real (script)
public:
    GameObject(const GameObjectHandle& a_handle, int a_typeFlags);
    virtual ~GameObject();
    // Frees it at once (the scripts' Destroy only queues it for this)
    virtual void Destroy();
    // Sets it up in the world from its data
    virtual bool Init(World* a_world, ObjectData* a_data);
    // Put its parts on the world's update lists and take them off
    virtual void AddToUpdateLists();
    virtual void RemoveFromUpdateLists();
    // Load and unload it
    virtual bool Load();
    virtual bool Unload();
    // Its resources have loaded: switch its parts on
    virtual void OnLoaded();
    virtual void OnPostLoaded();
    // Shows or hides it
    virtual void SetVisible(bool a_show);
    // 0x80023FF0
    virtual unsigned int GetType() { return GOT_GAME_OBJECT; }
    // Has it and its children look for their lights again
    virtual void RefreshLights();

    // Release each part
    void ReleaseScript();
    void ReleaseMove();
    void ReleaseCollide();
    void ReleaseAnimate();
    void ReleaseThink();
    void ReleaseRender();
    void ReleaseHierarchy();
    void DestroyAware();  // releases the awareness part
    void ReleaseSound();
    // Set a part (releasing the old one)
    void SetMove(IMove* a_move);
    void SetAnimate(IAnimate* a_animate);
    void SetThink(IThink* a_think);
    // 0x80061590
    const GameObjectHandle& GetHandle() const { return m_handle; }
    // 0x80061598
    IRender* GetRender() const { return m_render; }
    // 0x80061588
    IHierarchy* GetHierarchy() const { return m_hierarchy; }
    // Its frame's matrix
    const RwMatrixTag& GetMatrix() const { return m_frame->modelling; }
    void SetScript(IScript* a_script) {
        ReleaseScript();
        m_script = a_script;
        if (m_script != 0) {
            if (m_isLoaded) {
                m_script->Activate();
            }
            if ((m_flags & OBJECT_SHOWN) == OBJECT_SHOWN) {
                m_script->SetVisible(true);
            }
        }
    }
    void SetHierarchy(IHierarchy* a_hierarchy) {
        ReleaseHierarchy();
        m_hierarchy = a_hierarchy;
        if (m_hierarchy != 0) {
            if (m_isLoaded) {
                m_hierarchy->Activate();
            }
            if ((m_flags & OBJECT_SHOWN) == OBJECT_SHOWN) {
                m_hierarchy->SetVisible(true);
            }
        }
    }
    void SetSound(IComponent* a_sound) {
        ReleaseSound();
        m_sound = a_sound;
        if (m_sound != 0) {
            if (m_isLoaded) {
                m_sound->Activate();
            }
            if ((m_flags & OBJECT_SHOWN) == OBJECT_SHOWN) {
                m_sound->SetVisible(true);
            }
        }
    }
    // Get a part, making it if there isn't one
    IScript* GetOrCreateScript();
    IHierarchy* GetOrCreateHierarchy();
    ISound* GetOrCreateSound();  // gets the sound part (named after the script's ISoundSetPrefix)
    // Take it off the world's list of objects that are active in every zone, and put it on. With
    // a_update, it's also unloaded and hidden (or loaded and shown) to match.
    bool RemoveFromGlobalList(bool a_update);
    bool AddToGlobalList(bool a_update);
    // Sets the zones it and its children are in
    bool SetZones(Zone* const* a_zones, int a_count);
    // Puts a part on an update list, if its flags let it be updated where the object is
    bool AddPartToList(IThink* a_part, ListLink* a_list);
    void PushPart(IThink* a_part, ListLink* a_list);
    // Takes a part off its list, unless its flags keep it updated where the object is
    bool RemovePartFromList(IThink* a_part);
    // Whether it's in a loaded zone, and in a shown zone (with a_ready, one whose resources have
    // loaded). Objects on the world's list always are.
    bool IsInLoadedZone(bool a_ready);
    bool IsInShownZone(bool a_ready);
    // Turn on or off the drawing, and the tint, of it and its children
    void SetRenderEnabled(bool a_enabled);
    void SetTint(bool a_on, unsigned char* a_rgba);

    /* 0x24 */ IScript* m_script;
    /* 0x28 */ IMove* m_move;
    /* 0x2C */ ICollide* m_collide;
    /* 0x30 */ IAnimate* m_animate;
    /* 0x34 */ IThink* m_think;  // its behaviour (a camera's mode, a cut scene's player)
    /* 0x38 */ IRender* m_render;
    /* 0x3C */ IHierarchy* m_hierarchy;
    /* 0x40 */ IAware* m_aware;
    /* 0x44 */ IComponent* m_sound;
    /* 0x48 */ String m_name;
    /* 0x4C */ volatile unsigned int m_flags;  // OBJECT_ flags
    /* 0x50 */ World* m_world;
    /* 0x54 */ unsigned int m_typeFlags;  // TYPE_FLAG_ flags
    /* 0x58 */ GameObjectHandle m_handle;
    /* 0x5C */ int m_zoneCount;  // how many zones it's in
    /* 0x60 */ Zone* m_zones[2];
    /* 0x68 */ ObjectGroup* m_group;  // its group (NULL if none)
    /* 0x6C */ RwFrame* m_frame;
};

// A named group of objects (the scripts' SetGroup), freed when the last one leaves it
class ObjectGroup : public ListLink {
public:
    ObjectGroup(const String& a_name);
    ~ObjectGroup() {
        if (m_next != 0) {
            m_next->m_prev = m_prev;
            m_prev->m_next = m_next;
        }
    }
    // Add an object, and take it out
    bool Add(GameObject* a_object);
    bool Remove(GameObject* a_object);

    /* 0x08 */ Array<GameObject*> m_objects;  // its objects
    /* 0x18 */ String m_name;             // its name
};

// Frees the object's handle
void FreeGameObjectHandle(GameObject* a_object);

// Makes the game objects of one type
class GameObjectMaker {
public:
    // 0x80021628
    virtual GameObject* Make(const GameObjectHandle& a_handle) { return 0; }
#if AVOID_UB
    // ShutdownGameObjectSlots deletes the derived makers through this class
    virtual ~GameObjectMaker() {}
#endif
};

// Set up and free the handles' slots and the makers
void InitGameObjectSlots();
void ShutdownGameObjectSlots();
// Sets what makes the objects of a type (false if the type already has a maker)
bool RegisterGameObjectType(int a_type, GameObjectMaker* a_maker);

// The data of a part of an object (a camera's mode, but also movement, model and script parts)
struct PartData {
    /* 0x00 */ int m_kind;  // which kind of part (for a camera, which mode)
    /* 0x04 */ int unk4[3];           // differs by kind of part, read through their own structs
    /* 0x10 */ PartData* m_moveData;  // a look-at camera's movement part (mode 0 only)
};

// Make an object's parts from their data (each kind has its own unit)
IMove* CreateIMovePhysics(GameObject* a_object, PartData* a_data);
IMove* CreateIMoveFrame(GameObject* a_object, PartData* a_data, ObjectData* a_objectData);
IMove* CreateIMoveBiPed(GameObject* a_object, PartData* a_data);
IMove* CreateIMoveSpline(GameObject* a_object, PartData* a_data);
IMove* CreateIMoveFly(GameObject* a_object, PartData* a_data);
IRender* CreateRenderModel(GameObject* a_object, PartData* a_data);
IRender* CreateIRenderAnimModel(GameObject* a_object, PartData* a_data);
IRender* CreateIPfx(GameObject* a_object, PartData* a_data);
IRender* CreateIFx(GameObject* a_object, PartData* a_data);
ICollide* CreateICollide(GameObject* a_object, void* a_data, const RwMatrixTag* a_matrix);
IAware* CreateIAware(GameObject* a_object, void* a_data);
void SetIAwareManager(void* a_manager, IComponent* a_part);

// An object's position, as RenderWare's vector and as the engine's
inline const RwV3d& RwPositionOf(const GameObject* a_object) {
    return a_object->m_frame->modelling.pos;
}
inline const Vector3& PositionOf(const GameObject* a_object) {
    return reinterpret_cast<const Vector3&>(a_object->m_frame->modelling.pos);
}
// The way an object faces (its frame's "at" axis)
inline const Vector3& FacingOf(const GameObject* a_object) {
    return reinterpret_cast<const Vector3&>(a_object->m_frame->modelling.at);
}

inline void SetIdentity(RwMatrixTag* a_matrix) {
    a_matrix->right.x = 1.0f;
    a_matrix->up.x = 0.0f;
    a_matrix->at.x = 0.0f;
    a_matrix->pos.x = 0.0f;
    a_matrix->right.y = 0.0f;
    a_matrix->up.y = 1.0f;
    a_matrix->at.y = 0.0f;
    a_matrix->pos.y = 0.0f;
    a_matrix->right.z = 0.0f;
    a_matrix->up.z = 0.0f;
    a_matrix->at.z = 1.0f;
    a_matrix->pos.z = 0.0f;
    a_matrix->flags = 0;
    a_matrix->pad1 = 0;
    a_matrix->pad2 = 0;
    a_matrix->pad3 = 0;
}

#endif
