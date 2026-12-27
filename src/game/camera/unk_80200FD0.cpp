// The file name is made up (the original's isn't known).
// The car race's camera tracks: their loader, and where the camera is at a time. The names are made
// up.

#include "game/camera/unk_80200FD0.h"
#include "engine/unk_types.h"
#include "engine/files/unk_80063AFC.h"
#include "engine/math/unk_80096AA4.h"
#include "game/players/unk_800BE874.h"

#include "engine/input/unk_80029550.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/rendering/unk_80062F18.h"
#include "engine/world/unk_8006E550.h"
#include "engine/input/unk_8006FB30.h"
#include "gmCallScript.h"

extern "C" {
RwStream* RwStreamOpen(int type, int accessType, const void* data);
bool RwStreamClose(RwStream* stream, void* data);
RwStream* RwStreamReadInt32(RwStream* stream, int* values, unsigned int size);
RwStream* RwStreamReadInt16(RwStream* stream, short* values, unsigned int size);
RwStream* RwStreamReadReal(RwStream* stream, float* values, unsigned int size);
}

// The custom stream the loaders read the file being loaded through (unk_8002096C.cpp)
struct RwStreamCustom;
extern RwStreamCustom lbl_804AFD20;

// Gives a key's place as it is
static inline void fn_copyKey(const Struct_80201490_Key& k, Struct_80007C74* pos, RtQuat* q,
                              float* fov)
{
    pos->x = k.unk8.x;
    pos->y = k.unk8.y;
    pos->z = k.unk8.z;
    q->imag.x = k.unk14.imag.x;
    q->imag.y = k.unk14.imag.y;
    q->imag.z = k.unk14.imag.z;
    q->real = k.unk14.real;
    *fov = k.unk24;
}

// 0x80200FD0
bool Struct_80201490::fn_80200FD0(float time, Struct_80007C74* pos, RtQuat* q, float* fov,
                                  bool loop)
{
    int last = unk8 - 1;
    float t;
    if (!loop) {
        if (time > unkC) {
            fn_copyKey(unk4[last], pos, q, fov);
            return true;
        }
        t = fn_clamp(time, 0.0f, unkC);
    } else {
        t = fmodf(time, unkC);
    }
    int lo = 0;
    int hi = last;
    if (t < unk4[0].unk4) {
        return false;
    }
    if (t > unk4[last].unk4) {
        return false;
    }
    int mid;
    while (hi >= lo) {
        mid = (lo + hi) >> 1;
        if (unk4[mid].unk4 <= t && t <= unk4[mid + 1].unk4) {
            break;
        }
        if (t < unk4[mid].unk4) {
            hi = mid - 1;
        } else {
            lo = mid + 1;
        }
    }
    Struct_80201490_Key* a = &unk4[mid];
    if (a[1].unk0 != 0) {
        fn_copyKey(*a, pos, q, fov);
    } else {
        float f = fn_clamp((t - a->unk4) / (a[1].unk4 - a->unk4), 0.0f, 1.0f);
        pos->x = f * (a[1].unk8.x - a->unk8.x) + a->unk8.x;
        pos->y = f * (a[1].unk8.y - a->unk8.y) + a->unk8.y;
        pos->z = f * (a[1].unk8.z - a->unk8.z) + a->unk8.z;
        fn_800973CC(q, &a->unk14, &a[1].unk14, f);
        *fov = f * (a[1].unk24 - a->unk24) + a->unk24;
    }
    return true;
}

// 0x80201244
// Loads a camera track
static void* fn_80201244(void* x, void* y, int fileSize, const char* name, int* size)
{
    Struct_80201490* track = 0;
    RwStream* stream = RwStreamOpen(4, 1, &lbl_804AFD20);
    if (stream != 0) {
        int magic = 0;
        RwStreamReadInt32(stream, &magic, 4);
        if (magic != 'CTX1') {
            return 0;
        }
        unsigned short count;
        unsigned short x2;
        float length;
        RwStreamReadInt16(stream, reinterpret_cast<short*>(&count), 2);
        RwStreamReadInt16(stream, reinterpret_cast<short*>(&x2), 2);
        RwStreamReadReal(stream, &length, 4);
        track = new Struct_80201490(count, x2, length);
        for (int i = 0; i < count; i++) {
            RwStreamReadInt32(stream, reinterpret_cast<int*>(&track->unk4[i].unk0), 4);
            RwStreamReadReal(stream, &track->unk4[i].unk4, 0x24);
        }
        RwStreamClose(stream, &lbl_804AFD20);
    }
    return track;
}

// 0x802013D0
Struct_80201490_Key::Struct_80201490_Key()
{
}

// 0x802013D4
static bool fn_802013D4(void* data)
{
    if (data != 0) {
        Struct_80201490* track = static_cast<Struct_80201490*>(data);
        if (track->unk4 != 0) {
            delete[] track->unk4;
        }
        track->unk4 = 0;
        delete track;
    }
    return true;
}

// 0x80201448
void fn_80201448()
{
    fn_80067424("camtrack", "ctx", 1, 11, fn_80201244, fn_802013D4, 0);
}

// 0x80201490
Struct_80201490::~Struct_80201490()
{
    if (unk4 != 0) {
        delete[] unk4;
    }
    unk4 = 0;
}
