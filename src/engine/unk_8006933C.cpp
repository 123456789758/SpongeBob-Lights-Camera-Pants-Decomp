// The file name is made up (the original's isn't known).
// The script system: the stream the resource loaders read through, the script machine (made with
// every system's bindings, its printing and its garbage collection marking the objects' tables),
// running script files, the scripts' functions for the world and its objects, the game objects'
// type in the scripts, their OnLoaded/OnUnloaded, and the signals scripts wait on. The names are
// made up.
// NON-MATCHING: most of the functions are within a few percent; the lowest are fn_8006A058 (register
// allocation order), fn_80069368 (the (p + len) - n arithmetic) and the bindings with differing
// exit layouts (fn_8006C164, fn_8006BCEC, fn_8006BE34, fn_8006BFBC, fn_80069398).
#include "engine/unk_80063AFC.h"
#include "engine/unk_8002A6E8.h"
#include "engine/unk_800446B4.h"
#include "engine/unk_80020014.h"
#include "engine/unk_80096AA4.h"
#include "engine/unk_8006E550.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "gmArrayLib.h"
#include "dolphin/os.h"
#include <string.h>

extern "C" {
RwV3d* RwV3dTransformPoint(RwV3d* out, const RwV3d* p, const RwMatrix* m);
}

// In this file the vector's default constructor is known (and inlined)
inline Struct_80007C74::Struct_80007C74() {}

// m as the identity (with no flags)
static inline void fn_identity(RwMatrix* m) {
    m->unk0.x = 1.0f;
    m->unk10.x = 0.0f;
    m->unk20.x = 0.0f;
    m->unk30.x = 0.0f;
    m->unk0.y = 0.0f;
    m->unk10.y = 1.0f;
    m->unk20.y = 0.0f;
    m->unk30.y = 0.0f;
    m->unk0.z = 0.0f;
    m->unk10.z = 0.0f;
    m->unk20.z = 1.0f;
    m->unk30.z = 0.0f;
    m->unkC = 0;
    m->unk1C = 0;
    m->unk2C = 0;
    m->unk3C = 0;
}

// Matrix helpers
void fn_80094F10(const RwMatrix* m, Struct_80007C74* scale);
void fn_80094B58(RwMatrix* m, int x);
void fn_800945B8(RwMatrix* m, const RtQuat* q);
void fn_8004006C(float x, float y, float z, RtQuat* q);

// The UV animations' speeds, on an object's atomic and on every atomic
extern "C" {
void fn_800AC4BC(float speed, void* atomic, const char* name);
void fn_800AC560(float speed, void* scene, const char* name);
}

// The script bindings of the other systems
void fn_8001E264(gmMachine* a_machine, int a_type);
void fn_80026814(gmMachine* a_machine, int a_type);
void fn_8002EAFC(gmMachine* a_machine, int a_type);
void fn_8002FF44(gmMachine* a_machine, int a_type);
void fn_80031708(gmMachine* a_machine, int a_type);
void fn_80032EE0(gmMachine* a_machine, int a_type);
void fn_80039C38(gmMachine* a_machine, int a_type);
void fn_8003C9B8(gmMachine* a_machine, int a_type);
void fn_80040040(gmMachine* a_machine, int a_type);
void fn_80041E40(gmMachine* a_machine, int a_type);
void fn_80042664(gmMachine* a_machine, int a_type);
void fn_800430EC(gmMachine* a_machine, int a_type);
void fn_800448C8(gmMachine* a_machine, int a_type);
void fn_80046CBC(gmMachine* a_machine, int a_type);
void fn_8004C520(gmMachine* a_machine, int a_type);
void fn_8004CF50(gmMachine* a_machine, int a_type);
void fn_800DF148(gmMachine* a_machine, int a_type);
void fn_80111438(gmMachine* a_machine);
void gmBindMathLib(gmMachine* a_machine);
void gmBindStringLib(gmMachine* a_machine);
void gmBindArrayLib(gmMachine* a_machine);
void gmBindVector3Lib(gmMachine* a_machine);
void gmShutdownVector3Lib();
void gmVector3_Push(gmThread* a_thread, const float* v);
extern gmType GM_VECTOR3;

// The script files' loader and freer (unk_8006D004.cpp)
gmFunctionObject* fn_8006D004(void*, void*, unsigned int size, const char* name,
                              unsigned int* outSize);
bool fn_8006D11C(gmFunctionObject* f);



// The scripts' types for game objects and signals
gmType lbl_804E6800;
gmType lbl_804E6804;
// Told when the script machine's made, to add its bindings
void (*lbl_804E6808)(gmMachine* machine);

extern gmMachine* lbl_804E6770;

// Moves the file being loaded on to offset (resource system)
bool fn_80067E98(unsigned int offset);
// Registers the scripts' resource type (resource system)
void fn_80068F44(gmMachine* a_machine);

// The stream the loaders read through: the file being loaded

bool fn_8006933C(void* data, const void* buffer, unsigned int length) {
    return false;
}

unsigned int fn_80069344(void* data, void* buffer, unsigned int length) {
    return fn_8006801C(length, buffer);
}

bool fn_80069368(void* data, unsigned int offset) {
    // NON-MATCHING: integer arithmetic (1 fewer instruction than the original)
    return fn_80067E98(offset);
}

bool fn_80069390(void* data) {
    return true;
}

// The script machine

// Prints a line from the scripts (the printing's compiled out)
static inline void fn_print(const char* text) {
    Struct_8009A2A8 s(text);
    int len = s.fn_length();
    const char* end = s.unk0 + (len - strlen("\n"));
    bool newline = false;
    if (s.unk0 <= end && strcmp(end, "\n") == 0) {
        newline = true;
    }
    if (newline) {
        s.fn_8009B250(s.fn_length() - 1, 1);
    }
    if (s.fn_length() != 0 && strcmp(s.unk0, "\n") != 0 && *s.unk0 == '\n') {
        s.fn_8009B050('\n');
    }
}

static void fn_80069398(gmMachine* a_machine, const char* a_string) {
    // NON-MATCHING: loads and stores, branch layout; register allocation (2 fewer instructions than the original)
    fn_print(a_string);
}

// A walk over a list of links
struct Struct_80068FE4_Iter {
    Struct_80068FE4_Iter(Struct_80068FE4* l) {
        unk0 = l->unk0;
        unk4 = l;
    }
    ~Struct_80068FE4_Iter() {}
    bool fn_more() const { return unk4 != 0 && unk0 != unk4; }
    void fn_next() { unk0 = unk0->unk0; }

    Struct_80008A8C* unk0;
    Struct_80008A8C* unk4;
};

// Prints the scripts' errors, and marks the objects' tables when the garbage's collected
static bool fn_8006947C(gmMachine* a_machine, gmMachineCommand a_command, const void* a_context) {
    // NON-MATCHING: loads and stores, integer arithmetic, branch layout; register allocation (1 fewer instruction than the original)
    switch (a_command) {
    case MC_THREAD_EXCEPTION: {
        bool first = true;
        const char* entry;
        while ((entry = a_machine->GetLog().GetEntry(first)) != 0) {
            fn_print(entry);
        }
        a_machine->GetLog().Reset();
        break;
    }
    case MC_COLLECT_GARBAGE:
        if (lbl_804E67C8 != 0) {
            gmuint32 mark = *(const gmuint32*)a_context;
            for (Struct_80068FE4_Iter it(&lbl_804E67C8->unk78); it.fn_more(); it.fn_next()) {
                Struct_8004729C* script = static_cast<Struct_8004729C*>(
                    static_cast<Struct_80021F3C*>(static_cast<Struct_80021F3C_Base*>(it.unk0))->unk24);
                if (script != 0 && script->unk18.NeedsMark(mark)) {
                    script->unk18.Mark(a_machine, mark);
                }
            }
        }
        break;
    }
    return false;
}

// Runs a script file (returning its thread)
int fn_80069660(const char* name, bool now) {
    // NON-MATCHING: loads and stores; register allocation, stack layout (1 more instruction than the original)
    int threadId = 0;
    Struct_8006784C* r = fn_80067588(name, 0);
    if (r == 0) {
        threadId = 0;
    } else {
        r->fn_80067C00();
        gmFunctionObject* f = (gmFunctionObject*)r->fn_80067BF0();
        if (f != 0) {
            lbl_804E6770->ExecuteFunction(f, &threadId, now, name, 0);
        }
        r->fn_80067BCC();
    }
    return threadId;
}

// DoSyncFile(name, now = 1): runs a script file, returning its thread
static int fn_800696F4(gmThread* a_thread) {
    // NON-MATCHING: loads and stores; register allocation (1 more instruction than the original)
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    int now = a_thread->ParamInt(1, 1);
    a_thread->PushInt(fn_80069660(name, now != 0));
    return GM_OK;
}

// GetObject(name): the object with the given name
static int fn_80069834(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    Struct_80021F3C* o;
    if (lbl_804E67C8 != 0 && (o = lbl_804E67C8->fn_8005E4E0(name)) != 0 && o->unk10) {
        Struct_8004729C* script = static_cast<Struct_8004729C*>(o->fn_80022D64());
        a_thread->PushUser(script->fn_8004724C());
    }
    return GM_OK;
}

// ExistsObject(name)
static int fn_80069914(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    if (lbl_804E67C8 != 0 && lbl_804E67C8->fn_8005E4E0(name) != 0) {
        a_thread->PushInt(1);
    }
    return GM_OK;
}

// Queues o to be destroyed (once)
static inline unsigned int fn_findQueued(Struct_8005DF84* world, const Struct_80026CAC& h) {
    if (world->unk100.unk4 == 0) {
        return -1;
    }
    unsigned int i = world->unk100.unk4 - 1;
    do {
        if (world->unk100.unk0[i] == h) {
            return i;
        }
    } while (i-- != 0);
    return -1;
}

static inline void fn_destroy(Struct_8005DF84* world, Struct_80021F3C* o) {
    Struct_80026CAC h(o);
    if (fn_findQueued(world, h) == -1) {
        world->unk100.fn_80009A94(h);
    }
}

// DestroyObject(name)
static int fn_800699C8(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    Struct_80021F3C* o;
    if (lbl_804E67C8 != 0 && (o = lbl_804E67C8->fn_8005E4E0(name)) != 0) {
        fn_destroy(lbl_804E67C8, o);
    }
    return GM_OK;
}

// CreateObject(from, name, parent, children = 0): returns the new object's name
static int fn_80069AE8(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(from, 0);
    const char* name = a_thread->ParamString(1, 0);
    const char* parent = a_thread->ParamString(2, 0);
    int children = a_thread->ParamInt(3, 0);
    Struct_80021F3C* o;
    if (lbl_804E67C8 != 0 &&
        (o = lbl_804E67C8->fn_vt48(from, name, parent, children != 0)) != 0) {
        a_thread->PushNewString(o->unk48.unk0);
    }
    return GM_OK;
}

// CreateGameObjectSimple(pack, parent, name)
static int fn_80069C44(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_STRING_PARAM(pack, 0);
    GM_CHECK_STRING_PARAM(parent, 1);
    const char* name = a_thread->ParamString(2, 0);
    Struct_80021F3C* o;
    if (lbl_804E67C8 != 0 && (o = lbl_804E67C8->fn_vt4C(pack, name, parent)) != 0) {
        a_thread->PushNewString(o->unk48.unk0);
    }
    return GM_OK;
}

// ObjectForcePosition(name, to, keepScale = 1): moves an object to another's place
static int fn_80069D5C(gmThread* a_thread) {
    // NON-MATCHING: register moves, loads and stores, integer arithmetic; register allocation, stack layout (4 fewer instructions than the original)
    Struct_8005DF84* world = lbl_804E67C8;
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_STRING_PARAM(name, 0);
    GM_CHECK_STRING_PARAM(toName, 1);
    int keepScale = a_thread->ParamInt(2, 1);
    if (lbl_804E67C8 != 0) {
        Struct_80021F3C* o = lbl_804E67C8->fn_8005E4E0(name);
        Struct_80021F3C* to = world->fn_8005E4E0(toName);
        if (o != 0 && to != 0 && to->unk5C != 0) {
            Struct_8006E550* room = to->unk60[0];
            RwMatrix m = *RwFrameGetLTM(to->unk6C);
            if (keepScale) {
                RwMatrix own = *RwFrameGetLTM(o->unk6C);
                Struct_80007C74 scale;
                fn_80094F10(&own, &scale);
                fn_80094B58(&m, 0);
                m.unk0.x *= scale.x;
                m.unk0.y *= scale.x;
                m.unk0.z *= scale.x;
                m.unk10.x *= scale.y;
                m.unk10.y *= scale.y;
                m.unk10.z *= scale.y;
                m.unk20.x *= scale.z;
                m.unk20.y *= scale.z;
                m.unk20.z *= scale.z;
            }
            if (world->fn_8005F8B8(o, room, &m)) {
                a_thread->PushInt(1);
            }
        }
    }
    return GM_OK;
}

// A vector parameter (0 if there isn't one)
static inline const float* fn_paramVector(gmThread* a_thread, int i) {
    if (i >= a_thread->GetNumParams()) {
        return 0;
    }
    if (a_thread->ParamType(i) != GM_VECTOR3) {
        return 0;
    }
    return (const float*)a_thread->ParamUser_NoCheckTypeOrParam(i);
}

// ObjectForcePositionPRS(name, room, position, rotation, scale)
static int fn_8006A058(gmThread* a_thread) {
    // NON-MATCHING: register moves, loads and stores, integer arithmetic, branch layout; register allocation (integer and float), stack layout (1 more instruction than the original)
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_STRING_PARAM(name, 0);
    GM_CHECK_STRING_PARAM(roomName, 1);
    const float* pos = fn_paramVector(a_thread, 2);
    const float* rot = fn_paramVector(a_thread, 3);
    const float* scale = fn_paramVector(a_thread, 4);
    Struct_8005DF84* world = lbl_804E67C8;
    if (world != 0) {
        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;
        if (rot != 0) {
            x = 0.017453292f * rot[0];
            y = 0.017453292f * rot[1];
            z = 0.017453292f * rot[2];
        }
        RtQuat r;
        fn_8004006C(x, y, z, &r);
        float one[3];
        const float* s;
        if (scale != 0) {
            s = scale;
        } else {
            one[0] = one[1] = one[2] = 1.0f;
            s = one;
        }
        Struct_80031DC8_Matrix m;
        m.unkC = 0;
        fn_identity(&m);
        m.unk0.x = s[0];
        m.unk10.y = s[1];
        m.unk20.z = s[2];
        fn_800945B8(&m, &r);
        float zero[3];
        const float* p;
        if (pos != 0) {
            p = pos;
        } else {
            zero[0] = zero[1] = zero[2] = 0.0f;
            p = zero;
        }
        m.unk30.x += p[0];
        m.unk30.y += p[1];
        m.unk30.z += p[2];
        Struct_80021F3C* o = world->fn_8005E4E0(name);
        if (o != 0) {
            Struct_8006E550* room;
            Struct_80021F3C* at = world->fn_8005E4E0(roomName);
            if (at != 0 && at->unk5C != 0) {
                room = at->unk60[0];
            } else {
                room = 0;
                for (unsigned int i = 0; i < world->unk1C; i++) {
                    Struct_8006E550* r = world->unk20[i];
                    if (strcmp(r->unk2C->unk8, roomName) == 0) {
                        room = r;
                        break;
                    }
                }
            }
            if (room != 0 && world->fn_8005F8B8(o, room, &m)) {
                a_thread->PushInt(1);
            }
        }
    }
    return GM_OK;
}

// LoadLockBegin()
static int fn_8006A394(gmThread* a_thread) {
    if (lbl_804E67C8 != 0 && lbl_804E67C8->fn_vt18()) {
        a_thread->PushInt(1);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// LoadLockUnload(zones...) and LoadLockLoad(zones...)
static int fn_8006A420(gmThread* a_thread) {
    // NON-MATCHING: offsets or constants
    Struct_8005DF84* world = lbl_804E67C8;
    if (lbl_804E67C8 != 0) {
        for (int i = 0; i < a_thread->GetNumParams(); i++) {
            const char* zone = a_thread->ParamString(i, "");
            if (*zone != '\0' && !world->fn_vt1C(zone)) {
                return GM_EXCEPTION;
            }
        }
    }
    return GM_OK;
}

static int fn_8006A514(gmThread* a_thread) {
    // NON-MATCHING: offsets or constants
    Struct_8005DF84* world = lbl_804E67C8;
    if (lbl_804E67C8 != 0) {
        for (int i = 0; i < a_thread->GetNumParams(); i++) {
            const char* zone = a_thread->ParamString(i, "");
            if (*zone != '\0' && !world->fn_vt20(zone)) {
                return GM_EXCEPTION;
            }
        }
    }
    return GM_OK;
}

// LoadLockUnloadAll()
static int fn_8006A608(gmThread* a_thread) {
    // NON-MATCHING: branch layout
    if (lbl_804E67C8 == 0 || lbl_804E67C8->fn_vt24()) {
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// LoadLockEnd()
static int fn_8006A654(gmThread* a_thread) {
    if (lbl_804E67C8 != 0 && lbl_804E67C8->fn_vt28()) {
        a_thread->PushInt(1);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// LoadZoneGroup(group = "")
static int fn_8006A6E0(gmThread* a_thread) {
    // NON-MATCHING: offsets or constants
    const char* group = a_thread->ParamString(0, "");
    if (lbl_804E67C8 != 0 && lbl_804E67C8->fn_vt2C(group)) {
        a_thread->PushInt(1);
    }
    return GM_OK;
}

// UnloadZoneGroup(group): every group if none's given
static int fn_8006A7B0(gmThread* a_thread) {
    // NON-MATCHING: branch layout
    const char* group = a_thread->ParamString(0, 0);
    if (lbl_804E67C8 == 0) {
        return GM_EXCEPTION;
    }
    if (group == 0 || *group == '\0') {
        if (lbl_804E67C8->fn_vt34()) {
            a_thread->PushInt(1);
        }
    } else {
        if (lbl_804E67C8->fn_vt30(group)) {
            a_thread->PushInt(1);
        }
    }
    return GM_OK;
}

// ReleaseAllBut(zone)
static int fn_8006A8D8(gmThread* a_thread) {
    GM_CHECK_STRING_PARAM(zone, 0);
    if (lbl_804E67C8 != 0) {
        if (lbl_804E67C8->fn_vt38(zone)) {
            a_thread->PushInt(1);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// WaitOnZonePlayable(zone): the signal the zone sends once it's playable
static int fn_8006A98C(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    Struct_8006E550* zone;
    if (lbl_804E67C8 != 0 && (zone = lbl_804E67C8->fn_8005E020(name)) != 0) {
        a_thread->PushUser(zone->fn_8006CA14());
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// IsZonePlayable(zone)
static int fn_8006AA68(gmThread* a_thread) {
    // NON-MATCHING: register allocation
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    Struct_8006E550* room;
    if (lbl_804E67C8 != 0 && (room = lbl_804E67C8->fn_8005DF84(name)) != 0) {
        a_thread->PushInt(room->fn_vt38() != 0);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// PortalEnable(name, on)
static int fn_8006AB44(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_STRING_PARAM(name, 0);
    GM_CHECK_INT_PARAM(on, 1);
    Struct_8001EBCC_Portal* portal;
    if (lbl_804E67C8 != 0 && (portal = lbl_804E67C8->fn_8005E16C(name)) != 0) {
        if (on != 0) {
            portal->unk28 &= ~1;
        } else {
            portal->unk28 |= 1;
        }
        a_thread->PushInt(1);
    }
    return GM_OK;
}

// SetGroup(name, group)
static int fn_8006AC3C(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    const char* group = a_thread->ParamString(1, 0);
    Struct_80021F3C* o;
    if (lbl_804E67C8 != 0 && (o = lbl_804E67C8->fn_8005E4E0(name)) != 0) {
        lbl_804E67C8->fn_8005F1F8(o, group);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// GetGroup(name)
static int fn_8006ACFC(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    Struct_80021F3C* o;
    if (lbl_804E67C8 != 0 && (o = lbl_804E67C8->fn_8005E4E0(name)) != 0) {
        if (o->unk68 != 0) {
            a_thread->PushNewString(o->unk68->unk18.unk0);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// GetGroupObjects(group): an array of the names of the group's objects
static int fn_8006ADD4(gmThread* a_thread) {
    // NON-MATCHING: register moves, loads and stores; register allocation (1 more instruction than the original)
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    if (lbl_804E67C8 != 0 && name != 0 && *name != '\0') {
        gmMachine* machine = a_thread->GetMachine();
        gmUserArray* array = gmUserArray_Create(machine, 0);
        a_thread->PushNewUser(array, GM_ARRAY);
        Struct_80021D14* group = lbl_804E67C8->fn_8005F140(name);
        if (group != 0) {
            array->Resize(machine, group->unk8.unk4);
            for (unsigned int i = 0; i < group->unk8.unk4; i++) {
                gmVariable v;
                v.SetString(machine->AllocStringObject(group->unk8.unk0[i]->unk48.unk0));
                array->SetAt(i, v);
            }
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// DebugText(): nothing
static int fn_8006AF48(gmThread* a_thread) {
    return GM_OK;
}

// SetUVAnimSpeed(object, anim, speed): on an object's model, or on every one if no object's given
static int fn_8006AF50(gmThread* a_thread) {
    GM_CHECK_STRING_PARAM(name, 0);
    GM_CHECK_STRING_PARAM(anim, 1);
    GM_CHECK_FLOAT_PARAM(speed, 2);
    Struct_80021F3C* o = 0;
    if (name != 0 && *name != '\0') {
        o = lbl_804E67C8->fn_8005E4E0(name);
    }
    if (anim != 0 && *anim == '\0') {
        anim = 0;
    }
    if (o != 0) {
        if (o->unk38 != 0 && o->unk38->fn_vt58() != 0) {
            fn_800AC4BC(speed, o->unk38->fn_vt58(), anim);
            return GM_OK;
        }
    } else if (anim != 0) {
        fn_800AC560(speed, &fn_80176014()->unk10, anim);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// GetConsoleType() and GetVideoMode()
static int fn_8006B0DC(gmThread* a_thread) {
    // NON-MATCHING: offsets or constants
    a_thread->PushNewString("GC");
    return GM_OK;
}

static int fn_8006B150(gmThread* a_thread) {
    // NON-MATCHING: offsets or constants
    a_thread->PushNewString("NTSC");
    return GM_OK;
}

// Kills every other running thread
static bool fn_8006B1C4(gmThread* a_thread, void* a_context) {
    // NON-MATCHING: offsets or constants
    if (a_thread != 0 && a_thread != a_context &&
        (a_thread->GetState() == gmThread::RUNNING || a_thread->GetState() == gmThread::SLEEPING)) {
        gmCallScript::GetMachine()->Sys_SwitchState(a_thread, gmThread::KILLED);
    }
    return true;
}

// BlockAllOtherThreads()
static int fn_8006B218(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    lbl_804E6770->ForEachThread(fn_8006B1C4, a_thread);
    return GM_OK;
}

static gmFunctionEntry lbl_80394520[] = {
    {"DoSyncFile", fn_800696F4},
    {"GetObject", fn_80069834},
    {"ExistsObject", fn_80069914},
    {"DestroyObject", fn_800699C8},
    {"CreateObject", fn_80069AE8},
    {"CreateGameObjectSimple", fn_80069C44},
    {"ObjectForcePosition", fn_80069D5C},
    {"ObjectForcePositionPRS", fn_8006A058},
    {"DebugText", fn_8006AF48},
    {"SetUVAnimSpeed", fn_8006AF50},
    {"LoadZoneGroup", fn_8006A6E0},
    {"UnloadZoneGroup", fn_8006A7B0},
    {"ReleaseAllBut", fn_8006A8D8},
    {"LoadLockBegin", fn_8006A394},
    {"LoadLockUnload", fn_8006A420},
    {"LoadLockLoad", fn_8006A514},
    {"LoadLockUnloadAll", fn_8006A608},
    {"LoadLockEnd", fn_8006A654},
    {"WaitOnZonePlayable", fn_8006A98C},
    {"IsZonePlayable", fn_8006AA68},
    {"PortalEnable", fn_8006AB44},
    {"SetGroup", fn_8006AC3C},
    {"GetGroup", fn_8006ACFC},
    {"GetGroupObjects", fn_8006ADD4},
    {"GetConsoleType", fn_8006B0DC},
    {"GetVideoMode", fn_8006B150},
    {"BlockAllOtherThreads", fn_8006B218},
};

// The script part of the object a game object user object is
static inline Struct_8004729C* fn_script(gmUserObject* a_object) {
    return static_cast<Struct_8004729C*>(((Struct_80021F3C*)a_object->m_user)->unk24);
}

// The game objects' user objects: their tables are marked, they're forgotten when collected, and
// their tables are read and written through them
static void fn_8006B260(gmMachine* a_machine, gmUserObject* a_object, gmuint32 a_mark) {
    if (a_object->m_user != 0) {
        Struct_8004729C* script = fn_script(a_object);
        if (script->unk18.NeedsMark(a_mark)) {
            script->unk18.Mark(a_machine, a_mark);
        }
    }
}

static void fn_8006B2C4(gmMachine* a_machine, gmUserObject* a_object, gmuint32 a_mark) {
    if (a_object->m_user == 0) {
        return;
    }
    fn_script(a_object)->unk34 = 0;
}

static void fn_8006B2E0(gmThread* a_thread, gmVariable* a_operands) {
    gmUserObject* user = (gmUserObject*)GM_OBJECT(a_operands[0].m_value.m_ref);
    if (user->m_user == 0) {
        a_operands[0].Nullify();
    } else {
        a_operands[0] = fn_script(user)->unk18.Get(a_operands[1]);
    }
}

static void fn_8006B34C(gmThread* a_thread, gmVariable* a_operands) {
    gmUserObject* user = (gmUserObject*)GM_OBJECT(a_operands[0].m_value.m_ref);
    if (user->m_user != 0) {
        fn_script(user)->unk18.Set(a_thread->GetMachine(), a_operands[2], a_operands[1]);
    }
}

static void fn_8006B394(gmThread* a_thread, gmVariable* a_operands) {
    gmUserObject* user = (gmUserObject*)GM_OBJECT(a_operands[0].m_value.m_ref);
    if (user->m_user == 0) {
        a_operands[0].Nullify();
    } else {
        a_operands[0] = fn_script(user)->unk18.Get(a_operands[1]);
    }
}

static void fn_8006B400(gmThread* a_thread, gmVariable* a_operands) {
    gmUserObject* user = (gmUserObject*)GM_OBJECT(a_operands[0].m_value.m_ref);
    if (user->m_user != 0) {
        fn_script(user)->unk18.Set(a_thread->GetMachine(), a_operands[1], a_operands[2]);
    }
}

// Thread(function, params...): runs a function on a thread of its own, with the object as this
static int fn_8006B448(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_FUNCTION_PARAM(function, 0);
    int user = (int)((gmUserObject*)GM_OBJECT(a_thread->GetThis()->m_value.m_ref))->m_user;
    int id;
    gmThread* thread = a_thread->GetMachine()->CreateThread(&id);
    if (thread != 0) {
        thread->Push(*a_thread->GetThis());
        thread->PushFunction(function);
        int n = a_thread->GetNumParams() - 1;
        for (int i = 0; i < n; i++) {
            thread->Push(a_thread->Param(i + 1));
        }
        thread->PushStackFrame(n, 0, 0);
        thread->m_user = user;
    }
    a_thread->PushInt(id);
    return GM_OK;
}

// GetName()
static int fn_8006B858(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0) {
        a_thread->PushNewString(o->unk48.unk0);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// Destroy()
static int fn_8006B8EC(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    Struct_8005DF84* world;
    if (o != 0 && (world = o->unk50) != 0) {
        fn_destroy(world, o);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// GetZone(): the name of the room the object's in
static int fn_8006B9E4(gmThread* a_thread) {
    // NON-MATCHING: offsets or constants
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0) {
        Struct_8006E550* room = o->unk60[0];
        if (room != 0) {
            a_thread->PushNewString(room->unk2C->unk8);
        } else {
            a_thread->PushNewString("zpw");
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// DistanceTo(object)
static int fn_8006BAD0(gmThread* a_thread) {
    // NON-MATCHING: multiply-adds fused differently, float loads and stores, float arithmetic; float register allocation (5 fewer instructions than the original)
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0) {
        if (a_thread->ParamType(0) != lbl_804E6800) {
            return GM_EXCEPTION;
        }
        Struct_80021F3C* to = (Struct_80021F3C*)a_thread->ParamUser_NoCheckTypeOrParam(0);
        if (to != 0) {
            RwMatrix* a = RwFrameGetLTM(o->unk6C);
            float ax = a->unk30.x;
            float ay = a->unk30.y;
            float az = a->unk30.z;
            RwMatrix* b = RwFrameGetLTM(to->unk6C);
            float dy = ay - b->unk30.y;
            float dx = ax - b->unk30.x;
            float dz = az - b->unk30.z;
            a_thread->PushFloat(sqrtf(dz * dz + dx * dx + dy * dy));
            return GM_OK;
        }
    }
    return GM_EXCEPTION;
}

// Pushes v (into the vector given as the parameter i, if there is one)
static inline int fn_pushVector(gmThread* a_thread, int i, const RwV3d* v) {
    if (a_thread->GetNumParams() == i + 1) {
        if (a_thread->ParamType(i) != GM_VECTOR3) {
            return GM_EXCEPTION;
        }
        float* out = (float*)a_thread->ParamUser_NoCheckTypeOrParam(i);
        out[0] = v->x;
        out[1] = v->y;
        out[2] = v->z;
        a_thread->Push(a_thread->Param(i));
    } else {
        gmVector3_Push(a_thread, &v->x);
    }
    return GM_OK;
}

// GetPosition(local = 0, out)
static int fn_8006BCEC(gmThread* a_thread) {
    // NON-MATCHING: branch layout
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    int local = a_thread->ParamInt(0, 0);
    const RwV3d* pos;
    if (local == 0) {
        pos = &RwFrameGetLTM(o->unk6C)->unk30;
    } else {
        pos = &o->unk6C->unk10.unk30;
    }
    return fn_pushVector(a_thread, 1, pos);
}

// GetRotate(local = 0, out): in degrees
static int fn_8006BE34(gmThread* a_thread) {
    // NON-MATCHING: branch layout; stack layout
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    int local = a_thread->ParamInt(0, 0);
    const RwMatrix* m;
    if (local == 0) {
        m = RwFrameGetLTM(o->unk6C);
    } else {
        m = &o->unk6C->unk10;
    }
    RtQuat q;
    RwV3d angles;
    fn_80096AAC(&q, m, 1);
    fn_800972DC(&q, &angles);
    RwV3d v;
    v.x = 57.29578f * angles.x;
    v.y = 57.29578f * angles.y;
    v.z = 57.29578f * angles.z;
    return fn_pushVector(a_thread, 1, &v);
}

// GetAxis(axis, local = 0, out)
static int fn_8006BFBC(gmThread* a_thread) {
    // NON-MATCHING: branch layout
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(axis, 0);
    int local = a_thread->ParamInt(1, 0);
    const RwMatrix* m;
    if (local == 0) {
        m = RwFrameGetLTM(o->unk6C);
    } else {
        m = &o->unk6C->unk10;
    }
    const RwV3d* v;
    switch (axis) {
    case 0:
        v = &m->unk0;
        break;
    case 1:
        v = &m->unk10;
        break;
    case 2:
        v = &m->unk20;
        break;
    default:
        return GM_EXCEPTION;
    }
    return fn_pushVector(a_thread, 2, v);
}

// GetScale(local = 0, out)
static int fn_8006C164(gmThread* a_thread) {
    // NON-MATCHING: branch layout; register allocation
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    int local = a_thread->ParamInt(0, 0);
    const RwMatrix* m;
    if (local == 0) {
        m = RwFrameGetLTM(o->unk6C);
    } else {
        m = &o->unk6C->unk10;
    }
    Struct_80007C74 scale;
    fn_80094F10(m, &scale);
    return fn_pushVector(a_thread, 1, (RwV3d*)&scale);
}

// LocalToGlobal(point, out) and GlobalToLocal(point, out)
static int fn_8006C2B4(gmThread* a_thread) {
    // NON-MATCHING: branch layout
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    if (a_thread->ParamType(0) != GM_VECTOR3) {
        return GM_EXCEPTION;
    }
    const RwV3d* p = (const RwV3d*)a_thread->ParamUser_NoCheckTypeOrParam(0);
    RwV3d v;
    RwV3dTransformPoint(&v, p, RwFrameGetLTM(o->unk6C));
    return fn_pushVector(a_thread, 1, &v);
}

static int fn_8006C3F4(gmThread* a_thread) {
    // NON-MATCHING: register moves, branch layout (2 fewer instructions than the original)
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0) {
        if (a_thread->ParamType(0) == GM_VECTOR3) {
            const RwV3d* p = (const RwV3d*)a_thread->ParamUser_NoCheckTypeOrParam(0);
            RwV3d v;
            RwMatrix inv;
            RwMatrixInvert((Struct_80007BC8*)&inv, (const Struct_80007BC8*)RwFrameGetLTM(o->unk6C));
            RwV3dTransformPoint(&v, p, &inv);
            return fn_pushVector(a_thread, 1, &v);
        }
    }
    return GM_EXCEPTION;
}

static gmFunctionEntry lbl_803945F8[] = {
    {"Thread", fn_8006B448},
    {"GetName", fn_8006B858},
    {"Destroy", fn_8006B8EC},
    {"GetZone", fn_8006B9E4},
    {"DistanceTo", fn_8006BAD0},
    {"GetPosition", fn_8006BCEC},
    {"GetRotate", fn_8006BE34},
    {"GetAxis", fn_8006BFBC},
    {"GetScale", fn_8006C164},
    {"LocalToGlobal", fn_8006C2B4},
    {"GlobalToLocal", fn_8006C3F4},
};

// Runs a game object's OnLoaded and OnUnloaded
void fn_8006C540(Struct_80021F3C* o) {
    // NON-MATCHING: register moves; register allocation (1 fewer instruction than the original)
    Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
    if (script != 0) {
        if (gmCallScript::BeginObject("OnLoaded", &script->unk18, script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)o;
            gmCallScript::End();
        }
    }
}

void fn_8006C770(Struct_80021F3C* o) {
    // NON-MATCHING: register moves; register allocation (1 fewer instruction than the original)
    Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
    if (script != 0) {
        if (gmCallScript::BeginObject("OnUnloaded", &script->unk18, script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)o;
            gmCallScript::End();
        }
    }
}

// The signals

Struct_8006C9A0::~Struct_8006C9A0() {
    fn_8006CA64(0);
    fn_8006CB34();
}

gmUserObject* Struct_8006C9A0::fn_8006CA14() {
    if (unk4 != 0) {
        return unk4;
    }
    unk4 = lbl_804E6770->AllocUserObject(this, lbl_804E6804);
    return unk4;
}

void Struct_8006C9A0::fn_8006CA64(const char* signal) {
    // NON-MATCHING: register moves; register allocation (1 more instruction than the original)
    gmMachine* machine = lbl_804E6770;
    if (machine != 0) {
        gmVariable v(lbl_804E6804, (gmptr)fn_8006CA14());
        machine->Signal(v, 0, 0);
    }
    if (signal != 0) {
        unkC = signal;
    }
}

// A signal's user object is collected
static void fn_8006CB08(gmMachine* a_machine, gmUserObject* a_object, gmuint32 a_mark) {
    if (a_object->m_user != 0) {
        ((Struct_8006C9A0*)a_object->m_user)->fn_8006CB34();
    }
}

void Struct_8006C9A0::fn_8006CB34() {
    if (unk4 != 0) {
        unk4->m_user = 0;
    }
    unk4 = 0;
}

// Reason(): why the signal was sent ("dead" once its object's gone)
static int fn_8006CB54(gmThread* a_thread) {
    // NON-MATCHING: offsets or constants
    Struct_8006C9A0* s = (Struct_8006C9A0*)a_thread->ThisUser_NoChecks();
    if (s == 0) {
        a_thread->PushNewString("dead", 4);
    } else {
        const char* reason = s->fn_8001E374();
        if (*reason == '\0') {
            a_thread->PushNewString("unknown", 7);
        } else {
            a_thread->PushNewString(reason, strlen(reason));
        }
    }
    return GM_OK;
}

static gmFunctionEntry lbl_804E5608[] = {
    {"Reason", fn_8006CB54},
};

gmMachine* fn_8006CCA4(int x, int size) {
    gmMachine* machine = new gmMachine;
    gmMachine::s_printCallback = fn_80069398;
    gmMachine::s_machineCallback = fn_8006947C;
    machine->SetDebugMode(x != 0);
    machine->SetDesiredByteMemoryUsage(size);
    machine->SetAutoMemoryUsage();
    gmBindMathLib(machine);
    gmBindStringLib(machine);
    gmBindArrayLib(machine);
    gmBindVector3Lib(machine);
    machine->RegisterLibrary(lbl_80394520, 27, 0);
    lbl_804E6804 = machine->CreateUserType("Signal");
    machine->RegisterUserCallbacks(lbl_804E6804, 0, fn_8006CB08, 0);
    machine->RegisterTypeLibrary(lbl_804E6804, lbl_804E5608, 1);
    lbl_804E6800 = machine->CreateUserType("GameObject");
    machine->RegisterUserCallbacks(lbl_804E6800, fn_8006B260, fn_8006B2C4, 0);
    machine->RegisterTypeOperator(lbl_804E6800, O_GETDOT, 0, fn_8006B2E0);
    machine->RegisterTypeOperator(lbl_804E6800, O_SETDOT, 0, fn_8006B34C);
    machine->RegisterTypeOperator(lbl_804E6800, O_GETIND, 0, fn_8006B394);
    machine->RegisterTypeOperator(lbl_804E6800, O_SETIND, 0, fn_8006B400);
    machine->RegisterTypeLibrary(lbl_804E6800, lbl_803945F8, 11);
    fn_80026814(machine, lbl_804E6800);
    fn_80111438(machine);
    fn_80032EE0(machine, lbl_804E6800);
    fn_8003C9B8(machine, lbl_804E6800);
    fn_80039C38(machine, lbl_804E6800);
    fn_800DF148(machine, lbl_804E6800);
    fn_80040040(machine, lbl_804E6800);
    fn_80041E40(machine, lbl_804E6800);
    fn_8004CF50(machine, lbl_804E6800);
    fn_80042664(machine, lbl_804E6800);
    fn_80046CBC(machine, lbl_804E6800);
    fn_800430EC(machine, lbl_804E6800);
    fn_800448C8(machine, lbl_804E6800);
    fn_8002EAFC(machine, lbl_804E6800);
    fn_8002FF44(machine, lbl_804E6800);
    fn_8004C520(machine, lbl_804E6800);
    fn_80031708(machine, lbl_804E6800);
    fn_8002CE00(machine, lbl_804E6800);
    fn_8001E264(machine, lbl_804E6800);
    gmCallScript::SetMachine(machine);
    if (lbl_804E6808 != 0) {
        lbl_804E6808(machine);
    }
    fn_80068F44(machine);
    return machine;
}

void fn_8006CF7C(gmMachine* machine) {
    delete machine;
    gmShutdownVector3Lib();
}

void fn_8006CFB8() {
    fn_80067424("script", "gm", 1, 1, (Struct_80067424_Load)fn_8006D004,
                (Struct_80067424_Free)fn_8006D11C, 0);
}
