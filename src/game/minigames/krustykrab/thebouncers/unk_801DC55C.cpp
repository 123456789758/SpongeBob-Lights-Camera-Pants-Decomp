// The Bouncers: The food spawner's part: it keeps the falling food far enough apart and asks the
// script to drop more on each tray. Also the script functions that set it up, and the food's
// FadeOut state. The file name and the names in it are made up.
// NON-MATCHING: 1 function
#include "game/minigames/krustykrab/thebouncers/unk_801DC55C.h"
#include "game/minigames/krustykrab/thebouncers/unk_801D7BC4.h"
#include "game/minigames/krustykrab/thebouncers/unk_801DFF1C.h"
#include "engine/util/unk_8005CC4C.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/objects/parts/unk_80042014.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/memory/unk_8009597C.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <string.h>
#include <stdlib.h>

// The i'th handle of a list
static inline const Struct_80026CAC& fn_at(const Struct_8005CC4C<Struct_80026CAC>& list, unsigned int i)
{
    return list.unk0[i];
}
// How many points a path has
static inline int fn_count(const Struct_801E00A8* path)
{
    return path->unk3C.unk4;
}

// 0x801DC55C
// Orders spawn times by when they are
static int fn_801DC55C(const void* a, const void* b)
{
    if (((const Struct_801DC55C*)a)->unk4 < ((const Struct_801DC55C*)b)->unk4) {
        return -1;
    }
    return ((const Struct_801DC55C*)a)->unk4 > ((const Struct_801DC55C*)b)->unk4;
}

// 0x801DC580
Struct_801DC5E8::~Struct_801DC5E8()
{
}

// 0x801DC5E8
// Makes the spawner part of o and registers its script functions
Struct_801DC5E8* Struct_801DC5E8::fn_801DC5E8(Struct_80021F3C* o, Struct_80022270* data)
{
    Struct_801DC5E8* p = (Struct_801DC5E8*)fn_800959F4(sizeof(Struct_801DC5E8), 0);
    new (p) Struct_801DC5E8();
    p->fn_vt10(o);
    fn_801DDC80(lbl_804E6770);
    for (int i = 0; i < 2; i++) {
        p->unk44[i] = (Struct_801DC55C*)new char[250 * sizeof(Struct_801DC55C)];
    }
    return p;
}

// 0x801DC70C
// Releases it
void Struct_801DC5E8::fn_vt0C()
{
    for (int i = 0; i < 2; i++) {
        delete[] (char*)unk44[i];
    }
    this->~Struct_801DC5E8();
    fn_80095A24(this);
}

// 0x801DC784
// Steps the paths' cameras on, and spawns what's due
void Struct_801DC5E8::fn_vt2C(float dt)
{
    Struct_801D7BC4* o = static_cast<Struct_801D7BC4*>(Struct_80023F8C::unk4);
    unk38 += dt;
    if (!unk5C) {
        for (int i = 0; i < 3; i++) {
            fn_getObject(o->unk98[i])->unk34->fn_vt2C(dt);
            unk5C = true;
        }
    }
    for (int i = 0; i < (int)o->unk70.unk4; i++) {
        fn_getObject(fn_at(o->unk70, i))->unk34->fn_vt2C(dt);
    }
    o->unkA4[0] += dt;
    o->unkA4[1] += dt;
    o->unkA4[2] += dt;
    fn_801DD160();
    fn_801DD394(dt, unk58);
}

// 0x801DC8F8
// Finds the spawner object's objects
bool Struct_801DC5E8::fn_vt14()
{
    Struct_801D7BC4* o = static_cast<Struct_801D7BC4*>(Struct_80023F8C::unk4);
    unk2C = o->unk50->fn_8005E4E0(o->unk80.unk0);
    unk30 = o->unk50->fn_8005E4E0(o->unk84.unk0);
    unk34 = o->unk50->fn_8005E4E0(o->unk94.unk0);
    return true;
}

// 0x801DC978
void Struct_801DC5E8::fn_vt18()
{
}

// 0x801DC97C
// Runs the object's script function with the given name, with up to two objects
void Struct_801DC5E8::fn_801DC97C(const Struct_8009A2A8& name, Struct_80021F3C* a, Struct_80021F3C* b)
{
    Struct_8004729C* script = static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24);
    if (gmCallScript::BeginObject(name.unk0, &script->unk18, script->fn_8004724C())) {
        if (a != 0) {
            gmCallScript::AddParamUser(static_cast<Struct_8004729C*>(a->fn_80022D64())->fn_8004724C());
        }
        if (b != 0) {
            gmCallScript::AddParamUser(static_cast<Struct_8004729C*>(b->fn_80022D64())->fn_8004724C());
        }
        gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
        gmCallScript::End();
    }
}

// 0x801DCC60
// Runs the object's script function with the given name, with three flags
void Struct_801DC5E8::fn_801DCC60(const Struct_8009A2A8& name, bool a, bool b, bool c)
{
    Struct_8004729C* script = static_cast<Struct_8004729C*>(Struct_80023F8C::unk4->unk24);
    if (gmCallScript::BeginObject(name.unk0, &script->unk18, script->fn_8004724C())) {
        gmCallScript::AddParamInt(a);
        gmCallScript::AddParamInt(b);
        gmCallScript::AddParamInt(c);
        gmCallScript::Thread()->m_user = (int)Struct_80023F8C::unk4;
        gmCallScript::End();
    }
}

// 0x801DCF44
// The path's part (0 if it's gone)
Struct_801E00A8* Struct_801DC5E8::fn_801DCF44()
{
    Struct_80021F3C* camera = fn_getObject(unk28);
    if (!camera) {
        return 0;
    }
    return static_cast<Struct_801E00A8*>(camera->unk34);
}

// 0x801DCF90
void Struct_801DC5E8::fn_801DCF90(const Struct_80026CAC& h)
{
    unk28 = h;
}

// 0x801DCF9C
// Where the object at one end of the path is
Struct_80007C74 Struct_801DC5E8::fn_801DCF9C(bool front)
{
    const Struct_80026CAC& h = front ? unk2C : unk30;
    Struct_80007C74 p(RwFrameGetLTM(fn_getObject(h)->unk6C)->unk30);
    return p;
}

// 0x801DD02C
// Where the given point of the first path is, level with the last object
Struct_80007C74 Struct_801DC5E8::fn_801DD02C(int i)
{
    Struct_80007C74 end = RwFrameGetLTM(fn_getObject(unk34)->unk6C)->unk30;
    Struct_80007C74 p = fn_801DCF44()->fn_801E066C(i);
    return Struct_80007C74(p.x, end.y, end.z);
}

// 0x801DD134
int Struct_801DC5E8::fn_801DD134(int i)
{
    return unk4C[i];
}

// 0x801DD144
Struct_801DC55C* Struct_801DC5E8::fn_801DD144(int i)
{
    return unk44[i];
}

// 0x801DD154
// Makes it ready to spawn
void Struct_801DC5E8::fn_801DD154()
{
    unk3C = 1000.0f;
}

// 0x801DD160
// Lists the times the paths' objects will reach their slots
void Struct_801DC5E8::fn_801DD160()
{
    Struct_801D7BC4* o = static_cast<Struct_801D7BC4*>(Struct_80023F8C::unk4);
    fn_801DD380(0);
    for (int i = 0; i < (int)o->unk70.unk4; i++) {
        Struct_801D8004* food = static_cast<Struct_801D8004*>(fn_getObject(fn_at(o->unk70, i))->unk34);
        if (food->fn_801DA400()) {
            Struct_801DC55C s;
            s.unk0 = i;
            float start = food->fn_801DA6E8();
            for (int j = 0; j < fn_count(fn_801DCF44()) - food->unk208; j++) {
                s.unk4 = j * food->fn_801DA66C() + start;
                s.unk8 = j + food->unk208;
                fn_801DD308(0, s);
            }
        }
    }
    fn_801DD344(0);
    int n = unk4C[0];
    if (n != 0) {
        for (int k = n; k > 0; k--) {
        }
    }
}

// 0x801DD308
// Adds a spawn time to a list
void Struct_801DC5E8::fn_801DD308(int list, Struct_801DC55C& s)
{
    Struct_801DC55C& d = unk44[list][unk4C[list]++];
    d.unk0 = s.unk0;
    d.unk4 = s.unk4;
    d.unk8 = s.unk8;
}

// 0x801DD344
// Sorts a list
void Struct_801DC5E8::fn_801DD344(int list)
{
    qsort(unk44[list], unk4C[list], sizeof(Struct_801DC55C), fn_801DC55C);
}

// 0x801DD380
// Empties a list
void Struct_801DC5E8::fn_801DD380(int list)
{
    unk4C[list] = 0;
}

// 0x801DD394
// Every wait, asks the script to spawn on each path that's ready and keeps at least gap between
// the objects already on it
void Struct_801DC5E8::fn_801DD394(float dt, float gap)
{
    Struct_801D7BC4* o = static_cast<Struct_801D7BC4*>(Struct_80023F8C::unk4);
    Struct_801D8004* first = static_cast<Struct_801D8004*>(fn_getObject(o->unk98[0])->unk34);
    if (first->unk214) {
        if (!unk40) {
            fn_801DC97C("OnSetupSpawning", 0, 0);
            unk40 = true;
        }
        unk3C += dt;
        if (unk3C < unk54) {
            return;
        }
        bool ready[3];
        memset(ready, 1, sizeof(ready));
        if (unk4C[0] != 0) {
            for (int i = 0; i < 3; i++) {
                if (o->unkA4[i] >= o->unkB0[i]) {
                    Struct_801D8004* food =
                        static_cast<Struct_801D8004*>(fn_getObject(o->unk98[i])->unk34);
                    unk4C[1] = 0;
                    int n = unk4C[0];
                    if (n != 0) {
                        unk4C[1] = 0;
                        memcpy(unk44[1], unk44[0], n * sizeof(Struct_801DC55C));
                        unk4C[1] = n;
                    }
                    for (int j = 0; j < fn_count(fn_801DCF44()); j++) {
                        float start = food->fn_801DA5F0();
                        float t = j * food->fn_801DA66C() + start;
                        Struct_801DC55C& s = unk44[1][unk4C[1]++];
                        s.unk0 = -(i + 1);
                        s.unk4 = t;
                        s.unk8 = j;
                    }
                    qsort(unk44[1], unk4C[1], sizeof(Struct_801DC55C), fn_801DC55C);
                    float even[50];
                    float odd[50];
                    int nEven = 0;
                    int nOdd = 0;
                    for (int k = 0; k < unk4C[1]; k++) {
                        if (unk44[1][k].unk8 % 2 == 0) {
                            even[nEven++] = unk44[1][k].unk4;
                        } else {
                            odd[nOdd++] = unk44[1][k].unk4;
                        }
                    }
                    for (int k = 1; k < nEven; k++) {
                        if (even[k] - even[k - 1] < gap) {
                            ready[i] = false;
                            break;
                        }
                    }
                    for (int k = 1; k < nOdd; k++) {
                        if (odd[k] - odd[k - 1] < gap) {
                            ready[i] = false;
                            break;
                        }
                    }
                }
            }
        }
        if (ready[0] || ready[1] || ready[2]) {
            fn_801DCC60("OnReadyToSpawnObject", ready[0], ready[1], ready[2]);
            unk3C = 0.0f;
        }
    }
}

// 0x801DD77C
// Spawns the object at a slot, and gives the script its user object
int fn_801DD77C(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(slot, 0);
    Struct_801D7BC4* o = (Struct_801D7BC4*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    if (o->unk34 == 0) {
        return GM_EXCEPTION;
    }
    Struct_80021F3C* spawned = o->fn_801D7ED8(slot);
    if (spawned == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushUser(static_cast<Struct_8004729C*>(spawned->unk24)->fn_8004724C());
    return GM_OK;
}

// 0x801DD880
// TB_ObjectManager_SetSpawnWorkingTime: sets the gap kept between objects
int fn_801DD880(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_FLOAT_PARAM(gap, 0);
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    Struct_801DC5E8* spawner = static_cast<Struct_801DC5E8*>(o->unk34);
    if (spawner == 0) {
        return GM_EXCEPTION;
    }
    spawner->unk58 = gap;
    return GM_OK;
}

// 0x801DD940
// TB_ObjectManager_SetSpawnTimeDelay: sets the wait between spawns
int fn_801DD940(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_FLOAT_PARAM(wait, 0);
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    Struct_801DC5E8* spawner = static_cast<Struct_801DC5E8*>(o->unk34);
    if (spawner == 0) {
        return GM_EXCEPTION;
    }
    spawner->unk54 = wait;
    return GM_OK;
}

// 0x801DDA00
// TB_ObjectManager_SetObjectSpawnTimeDelay: sets one path's wait
int fn_801DDA00(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_INT_PARAM(path, 0);
    GM_CHECK_FLOAT_PARAM(wait, 1);
    Struct_801D7BC4* o = (Struct_801D7BC4*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    if (o->unk34 == 0) {
        return GM_EXCEPTION;
    }
    if (path < 0 || path >= 3) {
        return GM_EXCEPTION;
    }
    o->unkB0[path] = wait;
    return GM_OK;
}

// The part of a piece of falling food
static inline Struct_801D8004* fn_foodPart(const Struct_80026CAC& h)
{
    return static_cast<Struct_801D8004*>(fn_getObject(h)->unk34);
}

// 0x801DDAF8
// TB_ObjectManager_FreezeAllObjects: freezes the falling food or lets it go
int fn_801DDAF8(gmThread* a_thread)
{
    // NON-MATCHING: first draft
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(freeze, 0);
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    Struct_801DC5E8* spawner = static_cast<Struct_801DC5E8*>(o->unk34);
    if (spawner == 0) {
        return GM_EXCEPTION;
    }
    Struct_801D7BC4* owner = static_cast<Struct_801D7BC4*>(spawner->Struct_80023F8C::unk4);
    for (int i = 0; i < (int)owner->unk70.unk4; i++) {
        fn_foodPart(fn_at(owner->unk70, i))->fn_801DA7E8(freeze == 1);
    }
    return GM_OK;
}

// 0x801DDC08
// TB_ObjectManager_GetSpawnedObjectCount: how much food is falling
int fn_801DDC08(gmThread* a_thread)
{
    Struct_801D7BC4* o = (Struct_801D7BC4*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    if (o->unk34 == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(o->unk70.unk4);
    return GM_OK;
}

gmFunctionEntry lbl_8039E760[] = {
    {"TB_ObjectManager_SpawnObject", fn_801DD77C},
    {"TB_ObjectManager_SetSpawnWorkingTime", fn_801DD880},
    {"TB_ObjectManager_SetSpawnTimeDelay", fn_801DD940},
    {"TB_ObjectManager_SetObjectSpawnTimeDelay", fn_801DDA00},
    {"TB_ObjectManager_FreezeAllObjects", fn_801DDAF8},
    {"TB_ObjectManager_GetSpawnedObjectCount", fn_801DDC08},
};

// 0x801DDC80
// Registers the spawner's script functions
void fn_801DDC80(gmMachine* a_machine)
{
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_8039E760, 6);
}
