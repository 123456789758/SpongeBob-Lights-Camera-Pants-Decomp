// The file name is made up (the original's isn't known).
// The script system: the script machine, running script files, the script functions for the world
// and its objects, the GameObject type, signals, and the stream the resource loaders read through.
// The script functions' and types' names are real (scripts); the gmf prefix and the other names
// are made up, and unknown things keep their address names.
#include "engine/files/ResourceSystem.h"
#include "engine/objects/parts/Module.h"
#include "engine/objects/parts/IPfx.h"
#include "game/rendering/WorldRenderer.h"
#include "engine/math/Quaternion.h"
#include "engine/world/Zone.h"
#include "engine/math/MatrixUtil.h"
#include "engine/world/World.h"
#include "engine/macros.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "gmArrayLib.h"
#include "dolphin/os.h"
#include "engine/world/ObjectWorld.h"
#if SCRIPT_MESSAGES_ON_SCREEN || ON_SCREEN_DEBUG_TEXT
#include "engine/system/GameLoop.h"
#endif
#include <string.h>

extern "C" {
RwV3d* RwV3dTransformPoint(RwV3d* out, const RwV3d* p, const RwMatrixTag* m);
}

// In this file the vector's default constructor is known (and inlined)
inline Vector3::Vector3() {}

// Turns a matrix by a rotation, and makes a rotation from angles
void MatrixRotate(RwMatrixTag* a_matrix, const RtQuat* a_rotation);
void QuatFromAngles(float a_rotateX, float a_rotateY, float a_rotateZ, RtQuat* a_rotation);

// The script bindings of the other systems
void BindAnimControllerLib(gmMachine* a_machine, int a_type);
void BindCameraLib(gmMachine* a_machine, int a_type);
void BindHierarchyLib(gmMachine* a_machine, int a_type);
void BindIAwareLib(gmMachine* a_machine, int a_type);
void BindICollideLib(gmMachine* a_machine, int a_type);
void BindIMoveLib(gmMachine* a_machine, int a_type);
void BindIMoveBiPedLib(gmMachine* a_machine, int a_type);
void BindIMoveFrameLib(gmMachine* a_machine, int a_type);
void BindIMovePhysicsLib(gmMachine* a_machine, int a_type);
void BindIMoveSplineLib(gmMachine* a_machine, int a_type);
void BindIRenderLib(gmMachine* a_machine, int a_type);
void BindGetClumpResourceNameLib(gmMachine* a_machine, int a_type);
void BindIFxLib(gmMachine* a_machine, int a_type);
void BindIPfxLib(gmMachine* a_machine, int a_type);
void BindSoundInstanceLib(gmMachine* a_machine, int a_type);
void BindIThinkMessageLib(gmMachine* a_machine, int a_type);
void BindIMoveFlyLib(gmMachine* a_machine, int a_type);
void BindCameraStackLib(gmMachine* a_machine);
void gmBindMathLib(gmMachine* a_machine);
void gmBindStringLib(gmMachine* a_machine);
void gmBindArrayLib(gmMachine* a_machine);
void gmBindVector3Lib(gmMachine* a_machine);
void gmShutdownVector3Lib();
void gmVector3_Push(gmThread* a_thread, const float* v);
extern gmType GM_VECTOR3;

// The script files' loader and freer (ScriptLoader.cpp)
gmFunctionObject* LoadScript(void*, void*, unsigned int a_size, const char* a_name,
                             unsigned int* a_outSize);
bool FreeScript(gmFunctionObject* a_function);

// The scripts' types for game objects and signals
gmType GM_GAMEOBJECT;
gmType GM_SIGNAL;
// Told when the script machine's made, to add its bindings
void (*g_bindGameLibs)(gmMachine* a_machine);

extern gmMachine* g_scriptMachine;

// Moves the file being loaded on to offset (resource system)
bool SkipLoadData(unsigned int a_offset);
// Registers the scripts' resource type (resource system)
void BindResourceLib(gmMachine* a_machine);

// The stream the resource loaders read through: the file being loaded

// 0x8006933C
int ResourceStreamWrite(void* a_data, const void* a_buffer, unsigned int a_length) {
    return false;
}

// 0x80069344
unsigned int ResourceStreamRead(void* a_data, void* a_buffer, unsigned int a_length) {
    return ReadLoadData(a_length, a_buffer);
}

// 0x80069368
int ResourceStreamSkip(void* a_data, unsigned int a_offset) {
    return SkipLoadData(a_offset);
}

// 0x80069390
int ResourceStreamClose(void* a_data) {
    return true;
}

// The script machine

// Prints a line from the scripts (the printing itself is compiled out)
#if SCRIPT_MESSAGES_ON_SCREEN || SCRIPT_MESSAGES_TO_LOG
static inline void PrintScriptText(const char* a_text, bool a_isError = false)
#else
static inline void PrintScriptText(const char* a_text)
#endif
{
    String line(a_text);
    const char* end = line.m_chars + line.Length() - strlen("\n");
    bool newline = false;
    if (end >= line.m_chars && strcmp(end, "\n") == 0) {
        newline = true;
    }
    if (newline) {
        line.Delete(line.Length() - 1, 1);
    }
    if (line.Length() != 0 && strcmp(line.m_chars, "\n") != 0 && *line.m_chars == '\n') {
        line.TrimLeftChar('\n');
    }
#if SCRIPT_MESSAGES_TO_LOG
    OSReport(a_isError ? "SCRIPT ERROR: %s\n" : "%s\n", line.m_chars);
#endif
#if SCRIPT_MESSAGES_ON_SCREEN
    if (!a_isError) {
        AddScriptMessage(line.m_chars);
    }
#endif
}

// 0x80069398
static void PrintScriptLine(gmMachine* a_machine, const char* a_string) {
    PrintScriptText(a_string);
}

static inline void MarkScriptTable(gmMachine* a_machine, GameObject* a_object, gmuint32 a_mark) {
    IScript* script = a_object->m_script;
    if (script != 0 && script->m_table.NeedsMark(a_mark)) {
        script->m_table.Mark(a_machine, a_mark);
    }
}

// 0x8006947C
// Prints script errors, and marks the objects' tables during garbage collection
static bool OnScriptMachineCommand(gmMachine* a_machine, gmMachineCommand a_command, const void* a_context) {
    switch (a_command) {
    case MC_THREAD_EXCEPTION: {
        bool first = true;
        const char* entry;
        while ((entry = a_machine->GetLog().GetEntry(first)) != 0) {
#if SCRIPT_MESSAGES_ON_SCREEN || SCRIPT_MESSAGES_TO_LOG
            PrintScriptText(entry, true);
#else
            PrintScriptText(entry);
#endif
        }
        a_machine->GetLog().Reset();
        break;
    }
    case MC_COLLECT_GARBAGE:
        if (g_world != 0) {
            gmuint32 mark = *(const gmuint32*)a_context;
            for (ListIterator<ListLink> it(&g_world->m_objects); it.IsValid(); ++it) {
                MarkScriptTable(a_machine, static_cast<GameObject*>(static_cast<GameObjectBase*>(*it)), mark);
            }
        }
        break;
    }
    return false;
}

// Stand-in for stripped code that used this string
const char* UnusedSignalReason(Signal* a_signal) {
    return a_signal != 0 ? a_signal->Reason() : "unknown";
}

// 0x80069660
// Runs a script file on a new thread and returns the thread's id (0 if there's no such file)
int DoSyncFile(const char* a_name, bool a_now) {
    int threadId = 0;
    ResourceFile* file = LoadResource(a_name, 0);
    if (file == 0) {
        return 0;
    }
    file->WaitForLoad();
    gmFunctionObject* function = (gmFunctionObject*)file->GetData();
    if (function != 0) {
        g_scriptMachine->ExecuteFunction(function, &threadId, a_now, a_name, 0);
    }
    file->Release();
    return threadId;
}

// The script functions below are named after their script names (real); the gmf prefix is made up.

// 0x800696F4
// DoSyncFile(name, now = 1): runs a script file, returning its thread
static int gmfDoSyncFile(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    int now = a_thread->ParamInt(1, 1);
    a_thread->PushInt(DoSyncFile(name, now != 0));
    return GM_OK;
}

// 0x80069834
// GetObject(name): the object with the name, once loaded
static int gmfGetObject(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    GameObject* object;
    if (g_world != 0 && (object = g_world->FindObject(name)) != 0 && object->m_isLoaded) {
        IScript* script = object->GetOrCreateScript();
        a_thread->PushUser(script->GetUserObject());
    }
    return GM_OK;
}

// 0x80069914
// ExistsObject(name)
static int gmfExistsObject(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    if (g_world != 0 && g_world->FindObject(name) != 0) {
        a_thread->PushInt(1);
    }
    return GM_OK;
}

// 0x800699C8
// DestroyObject(name)
static int gmfDestroyObject(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    GameObject* object;
    if (g_world != 0 && (object = g_world->FindObject(name)) != 0) {
        QueueDestroy(g_world, object);
    }
    return GM_OK;
}

// 0x80069AE8
// CreateObject(from, name, parent, children = 0): returns the new object's name
static int gmfCreateObject(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(from, 0);
    const char* name = a_thread->ParamString(1, 0);
    const char* parent = a_thread->ParamString(2, 0);
    int children = a_thread->ParamInt(3, 0);
    GameObject* object;
    if (g_world != 0 &&
        (object = g_world->CreateObject(from, name, parent, children != 0)) != 0) {
        a_thread->PushNewString(object->m_name.m_chars);
    }
    return GM_OK;
}

// 0x80069C44
// CreateGameObjectSimple(pack, parent, name)
static int gmfCreateGameObjectSimple(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_STRING_PARAM(pack, 0);
    GM_CHECK_STRING_PARAM(parent, 1);
    const char* name = a_thread->ParamString(2, 0);
    GameObject* object;
    if (g_world != 0 && (object = g_world->CreateGameObjectSimple(pack, name, parent)) != 0) {
        a_thread->PushNewString(object->m_name.m_chars);
    }
    return GM_OK;
}

// 0x80069D5C
// ObjectForcePosition(name, to, keepScale = 1): moves an object to where another is
static int gmfObjectForcePosition(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_STRING_PARAM(name, 0);
    GM_CHECK_STRING_PARAM(toName, 1);
    int keepScale = a_thread->ParamInt(2, 1);
    Zone* zone;
    World* world = g_world;
    if (world != 0) {
        GameObject* object = world->FindObject(name);
        GameObject* target = world->FindObject(toName);
        if (object != 0 && target != 0 && target->m_zoneCount != 0) {
            zone = target->m_zones[0];
            Matrix matrix = *RwFrameGetLTM(target->m_frame);
            if (keepScale) {
                Matrix oldMatrix = *RwFrameGetLTM(object->m_frame);
                Vector3 scale;
                MatrixGetScale(&oldMatrix, &scale);
                TransformRemoveScale(reinterpret_cast<Transform*>(&matrix), 0);
                matrix.right.x *= scale.x;
                matrix.right.y *= scale.x;
                matrix.right.z *= scale.x;
                matrix.up.x *= scale.y;
                matrix.up.y *= scale.y;
                matrix.up.z *= scale.y;
                matrix.at.x *= scale.z;
                matrix.at.y *= scale.z;
                matrix.at.z *= scale.z;
            }
            if (world->MoveObject(object, zone, &matrix)) {
                a_thread->PushInt(1);
            }
        }
    }
    return GM_OK;
}

static inline Zone* ZoneAt(World* a_world, unsigned int a_index) {
    Zone* zone = a_world->m_zones[a_index];
    return zone;
}

// 0x8006A058
// ObjectForcePositionPRS(name, zone, position, rotation, scale): the zone can also be given as
// an object in it; rotation in degrees
static int gmfObjectForcePositionPRS(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_STRING_PARAM(name, 0);
    GM_CHECK_STRING_PARAM(zoneName, 1);
    const float* position = (const float*)a_thread->ParamUserCheckType(2, GM_VECTOR3);
    const float* rotation = (const float*)a_thread->ParamUserCheckType(3, GM_VECTOR3);
    const float* scale = (const float*)a_thread->ParamUserCheckType(4, GM_VECTOR3);
    GameObject* object;
    World* world = g_world;
    if (world != 0) {
        Matrix matrix;
        matrix.flags = 0;
        float rotateX, rotateY, rotateZ;
        rotateX = rotateY = rotateZ = 0.0f;
        if (rotation != 0) {
            rotateX = 0.017453292f * rotation[0];
            rotateY = 0.017453292f * rotation[1];
            rotateZ = 0.017453292f * rotation[2];
        }
        RtQuat quat;
        QuatFromAngles(rotateX, rotateY, rotateZ, &quat);
        float unitScale[3];
        const float* useScale;
        if (scale != 0) {
            useScale = scale;
        } else {
            unitScale[0] = unitScale[1] = unitScale[2] = 1.0f;
            useScale = unitScale;
        }
        SetIdentity(&matrix);
        matrix.right.x = useScale[0];
        matrix.up.y = useScale[1];
        matrix.at.z = useScale[2];
        MatrixRotate(&matrix, &quat);
        float origin[3];
        const float* offset;
        if (position != 0) {
            offset = position;
        } else {
            origin[0] = origin[1] = origin[2] = 0.0f;
            offset = origin;
        }
        matrix.pos.x += offset[0];
        matrix.pos.y += offset[1];
        matrix.pos.z += offset[2];
        object = world->FindObject(name);
        Zone* zone = 0;
        if (object != 0) {
            GameObject* other = world->FindObject(zoneName);
            if (other != 0 && other->m_zoneCount != 0) {
                zone = other->m_zones[0];
            } else {
                for (unsigned int i = 0; i < world->m_zoneCount; i++) {
                    Zone* candidate = ZoneAt(world, i);
                    if (strcmp(candidate->m_data->m_name, zoneName) == 0) {
                        zone = candidate;
                        break;
                    }
                }
            }
            if (zone != 0 && world->MoveObject(object, zone, &matrix)) {
                a_thread->PushInt(1);
            }
        }
    }
    return GM_OK;
}

// 0x8006A394
// LoadLockBegin()
static int gmfLoadLockBegin(gmThread* a_thread) {
    if (g_world != 0 && g_world->LoadLockBegin()) {
        a_thread->PushInt(1);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8006A420
// LoadLockUnload(groups...) and LoadLockLoad(groups...)
static int gmfLoadLockUnload(gmThread* a_thread) {
    World* world = g_world;
    if (g_world != 0) {
        for (int i = 0; i < a_thread->GetNumParams(); i++) {
            const char* group = a_thread->ParamString(i, "");
            if (*group != '\0' && !world->LoadLockUnload(group)) {
                return GM_EXCEPTION;
            }
        }
    }
    return GM_OK;
}

// 0x8006A514
static int gmfLoadLockLoad(gmThread* a_thread) {
    World* world = g_world;
    if (g_world != 0) {
        for (int i = 0; i < a_thread->GetNumParams(); i++) {
            const char* group = a_thread->ParamString(i, "");
            if (*group != '\0' && !world->LoadLockLoad(group)) {
                return GM_EXCEPTION;
            }
        }
    }
    return GM_OK;
}

// 0x8006A608
// LoadLockUnloadAll()
static int gmfLoadLockUnloadAll(gmThread* a_thread) {
    if (g_world != 0 && !g_world->LoadLockUnloadAll()) {
        return GM_EXCEPTION;
    }
    return GM_OK;
}

// 0x8006A654
// LoadLockEnd()
static int gmfLoadLockEnd(gmThread* a_thread) {
    if (g_world != 0 && g_world->LoadLockEnd()) {
        a_thread->PushInt(1);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8006A6E0
// LoadZoneGroup(group = "")
static int gmfLoadZoneGroup(gmThread* a_thread) {
    const char* group = a_thread->ParamString(0, "");
    if (g_world != 0 && g_world->LoadZoneGroup(group)) {
        a_thread->PushInt(1);
    }
    return GM_OK;
}

// 0x8006A7B0
// UnloadZoneGroup(group): with no group, one without the camera in it
static int gmfUnloadZoneGroup(gmThread* a_thread) {
    const char* group = a_thread->ParamString(0, 0);
    if (g_world != 0) {
        if (group == 0 || *group == '\0') {
            if (g_world->UnloadUnusedZoneGroup()) {
                a_thread->PushInt(1);
            }
        } else {
            if (g_world->UnloadZoneGroup(group)) {
                a_thread->PushInt(1);
            }
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8006A8D8
// ReleaseAllBut(group)
static int gmfReleaseAllBut(gmThread* a_thread) {
    GM_CHECK_STRING_PARAM(group, 0);
    if (g_world != 0) {
        if (g_world->ReleaseAllBut(group)) {
            a_thread->PushInt(1);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8006A98C
// WaitOnZonePlayable(zone): the signal the zone sends once it's playable
static int gmfWaitOnZonePlayable(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    Zone* zone;
    if (g_world != 0 && (zone = g_world->WaitOnZonePlayable(name)) != 0) {
        a_thread->PushUser(zone->GetUserObject());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8006AA68
// IsZonePlayable(zone)
static int gmfIsZonePlayable(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    Zone* zone;
    if (g_world != 0 && (zone = g_world->FindZone(name)) != 0) {
        bool playable = zone->IsPlayable();
        a_thread->PushInt(playable != 0);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8006AB44
// PortalEnable(name, on)
static int gmfPortalEnable(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_STRING_PARAM(name, 0);
    GM_CHECK_INT_PARAM(on, 1);
    Portal* portal;
    if (g_world != 0 && (portal = g_world->FindPortal(name)) != 0) {
        if (on != 0) {
            portal->m_flags &= ~PORTAL_CLOSED;
        } else {
            portal->m_flags |= PORTAL_CLOSED;
        }
        a_thread->PushInt(1);
    }
    return GM_OK;
}

// 0x8006AC3C
// SetGroup(name, group)
static int gmfSetGroup(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    const char* group = a_thread->ParamString(1, 0);
    GameObject* object;
    if (g_world != 0 && (object = g_world->FindObject(name)) != 0) {
        g_world->SetGroup(object, group);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8006ACFC
// GetGroup(name)
static int gmfGetGroup(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    GameObject* object;
    if (g_world != 0 && (object = g_world->FindObject(name)) != 0) {
        if (object->m_group != 0) {
            a_thread->PushNewString(object->m_group->m_name.m_chars);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8006ADD4
// GetGroupObjects(group): an array of the names of the group's objects
static int gmfGetGroupObjects(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    if (g_world != 0 && name != 0 && *name != '\0') {
        gmUserArray* array = gmUserArray_Create(a_thread->GetMachine(), 0);
        a_thread->PushNewUser(array, GM_ARRAY);
        ObjectGroup* group = g_world->FindGroup(name);
        if (group != 0) {
            array->Resize(a_thread->GetMachine(), group->m_objects.m_size);
            for (unsigned int i = 0; i < group->m_objects.m_size; i++) {
                gmVariable variable;
                variable.SetString(
                    a_thread->GetMachine()->AllocStringObject(group->m_objects.m_data[i]->m_name.m_chars));
                array->SetAt(i, variable);
            }
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8006AF48
// DebugText(): nothing without ON_SCREEN_DEBUG_TEXT
static int gmfDebugText(gmThread* a_thread) {
#if ON_SCREEN_DEBUG_TEXT
    // DebugText(x, y, text): the scripts' calls remain
    const char* text = a_thread->ParamString(2, "");
    if (*text != '\0') {
        AddDebugText(a_thread->ParamFloat(0), a_thread->ParamFloat(1), text);
    }
#endif
    return GM_OK;
}

// 0x8006AF50
// SetUVAnimSpeed(object, anim, speed): on the object's model, or on all models if object is ""
static int gmfSetUVAnimSpeed(gmThread* a_thread) {
    GM_CHECK_STRING_PARAM(name, 0);
    GM_CHECK_STRING_PARAM(anim, 1);
    GM_CHECK_FLOAT_PARAM(speed, 2);
    GameObject* object = 0;
    if (name != 0 && *name != '\0') {
        //! @bug: unlike the other functions, doesn't check that there is a world. Nothing uses this: it's
        //! only called while a level runs
#if FIX_BUGS
        object = g_world != 0 ? g_world->FindObject(name) : 0;
#else
        object = g_world->FindObject(name);
#endif
    }
    if (anim != 0 && *anim == '\0') {
        anim = 0;
    }
    if (object != 0) {
        if (object->m_render != 0 && object->m_render->GetClump() != 0) {
            SetUVAnimSpeed(speed, object->m_render->GetClump(), anim);
            return GM_OK;
        }
    } else if (anim != 0) {
        GetWorldRenderer()->m_materials.SetAnimSpeed(anim, speed);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8006B0DC
// GetConsoleType() and GetVideoMode()
static int gmfGetConsoleType(gmThread* a_thread) {
    a_thread->PushNewString("GC");
    return GM_OK;
}

// 0x8006B150
static int gmfGetVideoMode(gmThread* a_thread) {
    a_thread->PushNewString("NTSC");
    return GM_OK;
}

// 0x8006B1C4
// Blocks every other running or sleeping thread
static bool BlockOtherThread(gmThread* a_thread, void* a_context) {
    if (a_thread != 0 && a_thread != a_context &&
        (a_thread->GetState() == gmThread::SLEEPING || a_thread->GetState() == gmThread::RUNNING)) {
        gmCallScript::GetMachine()->Sys_SwitchState(a_thread, gmThread::BLOCKED);
    }
    return true;
}

// 0x8006B218
// BlockAllOtherThreads()
static int gmfBlockAllOtherThreads(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    g_scriptMachine->ForEachThread(BlockOtherThread, a_thread);
    return GM_OK;
}

static gmFunctionEntry s_engineLib[] = {
    {"DoSyncFile", gmfDoSyncFile},
    {"GetObject", gmfGetObject},
    {"ExistsObject", gmfExistsObject},
    {"DestroyObject", gmfDestroyObject},
    {"CreateObject", gmfCreateObject},
    {"CreateGameObjectSimple", gmfCreateGameObjectSimple},
    {"ObjectForcePosition", gmfObjectForcePosition},
    {"ObjectForcePositionPRS", gmfObjectForcePositionPRS},
    {"DebugText", gmfDebugText},
    {"SetUVAnimSpeed", gmfSetUVAnimSpeed},
    {"LoadZoneGroup", gmfLoadZoneGroup},
    {"UnloadZoneGroup", gmfUnloadZoneGroup},
    {"ReleaseAllBut", gmfReleaseAllBut},
    {"LoadLockBegin", gmfLoadLockBegin},
    {"LoadLockUnload", gmfLoadLockUnload},
    {"LoadLockLoad", gmfLoadLockLoad},
    {"LoadLockUnloadAll", gmfLoadLockUnloadAll},
    {"LoadLockEnd", gmfLoadLockEnd},
    {"WaitOnZonePlayable", gmfWaitOnZonePlayable},
    {"IsZonePlayable", gmfIsZonePlayable},
    {"PortalEnable", gmfPortalEnable},
    {"SetGroup", gmfSetGroup},
    {"GetGroup", gmfGetGroup},
    {"GetGroupObjects", gmfGetGroupObjects},
    {"GetConsoleType", gmfGetConsoleType},
    {"GetVideoMode", gmfGetVideoMode},
    {"BlockAllOtherThreads", gmfBlockAllOtherThreads},
};

// The script part of the game object behind a user object
static inline IScript* ScriptOf(gmUserObject* a_object) {
    return ((GameObject*)a_object->m_user)->m_script;
}

// 0x8006B260
// The GameObject type: scripts read and write an object's table through its user object
static void GameObjectGCTrace(gmMachine* a_machine, gmUserObject* a_object, gmuint32 a_mark) {
    if (a_object->m_user != 0) {
        IScript* script = ScriptOf(a_object);
        if (script->m_table.NeedsMark(a_mark)) {
            script->m_table.Mark(a_machine, a_mark);
        }
    }
}

// 0x8006B2C4
static void GameObjectGCDestruct(gmMachine* a_machine, gmUserObject* a_object, gmuint32 a_mark) {
    if (a_object->m_user == 0) {
        return;
    }
    ScriptOf(a_object)->m_userObject = 0;
}

// 0x8006B2E0
static void GameObjectGetDot(gmThread* a_thread, gmVariable* a_operands) {
    gmUserObject* user = (gmUserObject*)GM_OBJECT(a_operands[0].m_value.m_ref);
    if (user->m_user == 0) {
        a_operands[0].Nullify();
    } else {
        a_operands[0] = ScriptOf(user)->m_table.Get(a_operands[1]);
    }
}

// 0x8006B34C
static void GameObjectSetDot(gmThread* a_thread, gmVariable* a_operands) {
    gmUserObject* user = (gmUserObject*)GM_OBJECT(a_operands[0].m_value.m_ref);
    if (user->m_user != 0) {
        ScriptOf(user)->m_table.Set(a_thread->GetMachine(), a_operands[2], a_operands[1]);
    }
}

// 0x8006B394
static void GameObjectGetInd(gmThread* a_thread, gmVariable* a_operands) {
    gmUserObject* user = (gmUserObject*)GM_OBJECT(a_operands[0].m_value.m_ref);
    if (user->m_user == 0) {
        a_operands[0].Nullify();
    } else {
        a_operands[0] = ScriptOf(user)->m_table.Get(a_operands[1]);
    }
}

// 0x8006B400
static void GameObjectSetInd(gmThread* a_thread, gmVariable* a_operands) {
    gmUserObject* user = (gmUserObject*)GM_OBJECT(a_operands[0].m_value.m_ref);
    if (user->m_user != 0) {
        ScriptOf(user)->m_table.Set(a_thread->GetMachine(), a_operands[1], a_operands[2]);
    }
}

// The GameObject methods, named after their script names (real); the gmf prefix is made up.

// 0x8006B448
// Thread(function, params...): runs a function on a new thread, with the object as this
static int gmfGameObjectThread(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_FUNCTION_PARAM(function, 0);
    int user = (int)((gmUserObject*)GM_OBJECT(a_thread->GetThis()->m_value.m_ref))->m_user;
    int id;
    gmThread* thread = a_thread->GetMachine()->CreateThread(&id);
    if (thread != 0) {
        thread->Push(*a_thread->GetThis());
        thread->PushFunction(function);
        int count = a_thread->GetNumParams() - 1;
        for (int i = 0; i < count; i++) {
            thread->Push(a_thread->Param(i + 1));
        }
        thread->PushStackFrame(count, 0, 0);
        thread->m_user = user;
    }
    a_thread->PushInt(id);
    return GM_OK;
}

// 0x8006B858
// GetName()
static int gmfGameObjectGetName(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0) {
        a_thread->PushNewString(object->m_name.m_chars);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8006B8EC
// Destroy()
static int gmfGameObjectDestroy(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    World* world;
    if (object != 0 && (world = object->m_world) != 0) {
        QueueDestroy(world, object);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8006B9E4
// GetZone(): the name of the object's zone ("zpw" if none)
static int gmfGameObjectGetZone(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0) {
        Zone* zone = object->m_zones[0];
        if (zone != 0) {
            a_thread->PushNewString(zone->m_data->m_name);
        } else {
            a_thread->PushNewString("zpw");
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8006BAD0
// DistanceTo(object)
static int gmfGameObjectDistanceTo(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0) {
        if (a_thread->ParamType(0) != GM_GAMEOBJECT) {
            return GM_EXCEPTION;
        }
        GameObject* target = (GameObject*)a_thread->ParamUser_NoCheckTypeOrParam(0);
        if (target != 0) {
            Vector3 from(RwFrameGetLTM(object->m_frame)->pos);
            a_thread->PushFloat(Distance(from, RwFrameGetLTM(target->m_frame)->pos));
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// Returns a vector to the script, in the vector passed as parameter a_outIndex if there is one
static inline int PushVector(gmThread* a_thread, int a_outIndex, const RwV3d* a_vector) {
    if (a_thread->GetNumParams() == a_outIndex + 1) {
        if (a_thread->ParamType(a_outIndex) != GM_VECTOR3) {
            return GM_EXCEPTION;
        }
        float* out = (float*)a_thread->ParamUser_NoCheckTypeOrParam(a_outIndex);
        out[0] = a_vector->x;
        out[1] = a_vector->y;
        out[2] = a_vector->z;
        a_thread->Push(a_thread->Param(a_outIndex));
    } else {
        gmVector3_Push(a_thread, &a_vector->x);
    }
    return GM_OK;
}

// 0x8006BCEC
// GetPosition(local = 0, out)
static int gmfGameObjectGetPosition(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0) {
        int local = a_thread->ParamInt(0, 0);
        const RwV3d* pos;
        if (local != 0) {
            pos = &object->m_frame->modelling.pos;
        } else {
            pos = &RwFrameGetLTM(object->m_frame)->pos;
        }
        return PushVector(a_thread, 1, pos);
    }
    return GM_EXCEPTION;
}

// 0x8006BE34
// GetRotate(local = 0, out): in degrees
static int gmfGameObjectGetRotate(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0) {
        int local = a_thread->ParamInt(0, 0);
        const RwMatrixTag* matrix;
        if (local != 0) {
            matrix = &object->m_frame->modelling;
        } else {
            matrix = RwFrameGetLTM(object->m_frame);
        }
        RtQuat rotation;
        RwV3d angles;
        QuatFromMatrix(&rotation, matrix, 1);
        QuatToAngles(&rotation, &angles);
        angles.x = 57.295776f * angles.x;
        angles.y = 57.295776f * angles.y;
        angles.z = 57.295776f * angles.z;
        return PushVector(a_thread, 1, &angles);
    }
    return GM_EXCEPTION;
}

// 0x8006BFBC
// GetAxis(axis, local = 0, out)
static int gmfGameObjectGetAxis(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0) {
        GM_CHECK_INT_PARAM(axis, 0);
        int local = a_thread->ParamInt(1, 0);
        const RwMatrixTag* matrix;
        if (local != 0) {
            matrix = &object->m_frame->modelling;
        } else {
            matrix = RwFrameGetLTM(object->m_frame);
        }
        const RwV3d* direction;
        switch (axis) {
        case 0:
            direction = &matrix->right;
            break;
        case 1:
            direction = &matrix->up;
            break;
        case 2:
            direction = &matrix->at;
            break;
        default:
            return GM_EXCEPTION;
        }
        return PushVector(a_thread, 2, direction);
    }
    return GM_EXCEPTION;
}

// 0x8006C164
// GetScale(local = 0, out)
static int gmfGameObjectGetScale(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0) {
        int local = a_thread->ParamInt(0, 0);
        const RwMatrixTag* matrix;
        if (local != 0) {
            matrix = &object->m_frame->modelling;
        } else {
            matrix = RwFrameGetLTM(object->m_frame);
        }
        Vector3 scale;
        MatrixGetScale(matrix, &scale);
        return PushVector(a_thread, 1, (RwV3d*)&scale);
    }
    return GM_EXCEPTION;
}

// 0x8006C2B4
// LocalToGlobal(point, out) and GlobalToLocal(point, out)
static int gmfGameObjectLocalToGlobal(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0) {
        if (a_thread->ParamType(0) != GM_VECTOR3) {
            return GM_EXCEPTION;
        }
        const RwV3d* point = (const RwV3d*)a_thread->ParamUser_NoCheckTypeOrParam(0);
        RwV3d result;
        RwV3dTransformPoint(&result, point, RwFrameGetLTM(object->m_frame));
        return PushVector(a_thread, 1, &result);
    }
    return GM_EXCEPTION;
}

// 0x8006C3F4
static int gmfGameObjectGlobalToLocal(gmThread* a_thread) {
    GameObject* object = (GameObject*)a_thread->ThisUser_NoChecks();
    if (object != 0) {
        if (a_thread->ParamType(0) != GM_VECTOR3) {
            return GM_EXCEPTION;
        }
        const RwV3d* point = (const RwV3d*)a_thread->ParamUser_NoCheckTypeOrParam(0);
        RwV3d result;
        RwMatrixTag inverse;
        RwMatrixInvert((Transform*)&inverse, (const Transform*)RwFrameGetLTM(object->m_frame));
        RwV3dTransformPoint(&result, point, &inverse);
        return PushVector(a_thread, 1, &result);
    }
    return GM_EXCEPTION;
}

// 0x8006C540
// Run a game object's OnLoaded and OnUnloaded
void CallOnLoaded(GameObject* a_object) {
    IScript* script = a_object->m_script;
    if (script != 0) {
        if (gmCallScript::BeginObject("OnLoaded", &script->m_table, script->GetUserObject())) {
            gmCallScript::Thread()->m_user = (int)a_object;
            gmCallScript::End();
        }
    }
}

// 0x8006C770
void CallOnUnloaded(GameObject* a_object) {
    IScript* script = a_object->m_script;
    if (script != 0) {
        if (gmCallScript::BeginObject("OnUnloaded", &script->m_table, script->GetUserObject())) {
            gmCallScript::Thread()->m_user = (int)a_object;
            gmCallScript::End();
        }
    }
}

static gmFunctionEntry s_gameObjectLib[] = {
    {"Thread", gmfGameObjectThread},
    {"GetName", gmfGameObjectGetName},
    {"Destroy", gmfGameObjectDestroy},
    {"GetZone", gmfGameObjectGetZone},
    {"DistanceTo", gmfGameObjectDistanceTo},
    {"GetPosition", gmfGameObjectGetPosition},
    {"GetRotate", gmfGameObjectGetRotate},
    {"GetAxis", gmfGameObjectGetAxis},
    {"GetScale", gmfGameObjectGetScale},
    {"LocalToGlobal", gmfGameObjectLocalToGlobal},
    {"GlobalToLocal", gmfGameObjectGlobalToLocal},
};

// The signals

// 0x8006C9A0
Signal::~Signal() {
    Send(0);
    ClearUserObject();
}

// 0x8006CA14
gmUserObject* Signal::GetUserObject() {
    if (m_userObject != 0) {
        return m_userObject;
    }
    m_userObject = g_scriptMachine->AllocUserObject(this, GM_SIGNAL);
    return m_userObject;
}

// Wakes the script threads waiting on a signal
static inline void SignalThreads(gmMachine* a_machine, Signal* a_signal) {
    if (a_machine != 0) {
        gmVariable variable(GM_SIGNAL, (gmptr)a_signal->GetUserObject());
        a_machine->Signal(variable, 0, 0);
    }
}

// 0x8006CA64
void Signal::Send(const char* a_reason) {
    SignalThreads(g_scriptMachine, this);
    if (a_reason != 0) {
        m_reason = a_reason;
    }
}

// 0x8006CB08
// A signal's user object is collected
static void SignalGCDestruct(gmMachine* a_machine, gmUserObject* a_object, gmuint32 a_mark) {
    if (a_object->m_user != 0) {
        ((Signal*)a_object->m_user)->ClearUserObject();
    }
}

// 0x8006CB34
void Signal::ClearUserObject() {
    if (m_userObject != 0) {
        m_userObject->m_user = 0;
    }
    m_userObject = 0;
}

// 0x8006CB54
// Signal.Reason() (real; gmf is made up): why it was sent ("dead" once its object is gone)
static int gmfSignalReason(gmThread* a_thread) {
    Signal* signal = (Signal*)a_thread->ThisUser_NoChecks();
    if (signal == 0) {
        a_thread->PushNewString("dead", 4);
    } else {
        const char* reason = signal->Reason();
        if (*reason == '\0') {
            a_thread->PushNewString("unknown", 7);
        } else {
            a_thread->PushNewString(reason, strlen(reason));
        }
    }
    return GM_OK;
}

static gmFunctionEntry s_signalLib[] = {
    {"Reason", gmfSignalReason},
};

// 0x8006CCA4
// Makes the script machine, with every system's script functions
gmMachine* BindEngineLib(int a_debugMode, int a_memoryUsage) {
    gmMachine* machine = new gmMachine;
    gmMachine::s_printCallback = PrintScriptLine;
    gmMachine::s_machineCallback = OnScriptMachineCommand;
    machine->SetDebugMode(a_debugMode != 0);
    machine->SetDesiredByteMemoryUsage(a_memoryUsage);
    machine->SetAutoMemoryUsage();
    gmBindMathLib(machine);
    gmBindStringLib(machine);
    gmBindArrayLib(machine);
    gmBindVector3Lib(machine);
    machine->RegisterLibrary(s_engineLib, ARRAY_SIZE(s_engineLib), 0);
    GM_SIGNAL = machine->CreateUserType("Signal");
    machine->RegisterUserCallbacks(GM_SIGNAL, 0, SignalGCDestruct, 0);
    machine->RegisterTypeLibrary(GM_SIGNAL, s_signalLib, ARRAY_SIZE(s_signalLib));
    GM_GAMEOBJECT = machine->CreateUserType("GameObject");
    machine->RegisterUserCallbacks(GM_GAMEOBJECT, GameObjectGCTrace, GameObjectGCDestruct, 0);
    machine->RegisterTypeOperator(GM_GAMEOBJECT, O_GETDOT, 0, GameObjectGetDot);
    machine->RegisterTypeOperator(GM_GAMEOBJECT, O_SETDOT, 0, GameObjectSetDot);
    machine->RegisterTypeOperator(GM_GAMEOBJECT, O_GETIND, 0, GameObjectGetInd);
    machine->RegisterTypeOperator(GM_GAMEOBJECT, O_SETIND, 0, GameObjectSetInd);
    machine->RegisterTypeLibrary(GM_GAMEOBJECT, s_gameObjectLib, ARRAY_SIZE(s_gameObjectLib));
    BindCameraLib(machine, GM_GAMEOBJECT);
    BindCameraStackLib(machine);
    BindIMoveLib(machine, GM_GAMEOBJECT);
    BindIMoveFrameLib(machine, GM_GAMEOBJECT);
    BindIMoveBiPedLib(machine, GM_GAMEOBJECT);
    BindIMoveFlyLib(machine, GM_GAMEOBJECT);
    BindIMovePhysicsLib(machine, GM_GAMEOBJECT);
    BindIMoveSplineLib(machine, GM_GAMEOBJECT);
    BindIThinkMessageLib(machine, GM_GAMEOBJECT);
    BindIRenderLib(machine, GM_GAMEOBJECT);
    BindIPfxLib(machine, GM_GAMEOBJECT);
    BindGetClumpResourceNameLib(machine, GM_GAMEOBJECT);
    BindIFxLib(machine, GM_GAMEOBJECT);
    BindHierarchyLib(machine, GM_GAMEOBJECT);
    BindIAwareLib(machine, GM_GAMEOBJECT);
    BindSoundInstanceLib(machine, GM_GAMEOBJECT);
    BindICollideLib(machine, GM_GAMEOBJECT);
    BindAnimInstanceLib(machine, GM_GAMEOBJECT);
    BindAnimControllerLib(machine, GM_GAMEOBJECT);
    gmCallScript::SetMachine(machine);
    if (g_bindGameLibs != 0) {
        g_bindGameLibs(machine);
    }
    BindResourceLib(machine);
    return machine;
}

// 0x8006CF7C
// Deletes the script machine
void FreeScriptMachine(gmMachine* a_machine) {
    delete a_machine;
    gmShutdownVector3Lib();
}

// 0x8006CFB8
// Registers script files as a resource type
void RegisterScriptLoader() {
    RegisterResourceType("script", "gm", 1, 1, (ResourceLoadFunc)LoadScript,
                         (ResourceFreeFunc)FreeScript, 0);
}
