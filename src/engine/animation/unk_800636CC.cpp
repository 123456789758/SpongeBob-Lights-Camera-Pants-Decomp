// The file name is made up (the original's isn't known).
// The animations' loader: an animation file has the RenderWare animation, the UV animation that
// goes with it, and the game's own chunk (the animation's settings and its timed events). The
// animation is moved so that it starts where its first key frame is. Then freeing an animation,
// registering the loader for them, and the growable array the events are kept in. The names are
// made up.
#include "engine/files/unk_80063AFC.h"
#include "engine/animation/unk_8001BDBC.h"
#include "engine/util/unk_8009A140.h"
#include "engine/files/unk_80307E44.h"
#include <new>
#include <string.h>

// RenderWare (only the parts used)
struct RwStream;

// A standard key frame and a compressed one (only the translations are read)
struct Struct_800636CC_Key {
    /* 0x00 */ void* unk0;
    /* 0x04 */ float unk4;
    /* 0x08 */ float unk8[4];
    /* 0x18 */ float unk18;
    /* 0x1C */ float unk1C;
    /* 0x20 */ float unk20;
};

struct Struct_800636CC_CompressedKey {
    /* 0x00 */ void* unk0;
    /* 0x04 */ float unk4;
    /* 0x08 */ unsigned short unk8[4];
    /* 0x10 */ unsigned short unk10;
    /* 0x12 */ unsigned short unk12;
    /* 0x14 */ unsigned short unk14;
};

// A compressed animation's custom data: the translations' offset and scale
struct Struct_800636CC_Custom {
    /* 0x00 */ Struct_80007C74 offset;
    /* 0x0C */ Struct_80007C74 scale;
};

// The game's chunk in an animation file
struct Struct_800636CC_Header {
    /* 0x00 */ int unk0;
    /* 0x04 */ int unk4;
    /* 0x08 */ int unk8;
    /* 0x0C */ float unkC;
    // How many events follow it
    /* 0x10 */ int unk10;
    /* 0x14 */ int unk14[6];
    /* 0x2C */ RwV3d unk2C;
    /* 0x38 */ float unk38;
};

extern "C" {
RwStream* RwStreamOpen(int type, int accessType, const void* data);
bool RwStreamClose(RwStream* stream, void* data);
RwStream* RwStreamReadChunkHeaderInfo(RwStream* stream, RwChunkHeaderInfo* info);
RwStream* RwStreamReadInt32(RwStream* stream, void* ints, unsigned int size);
RwStream* RwStreamReadReal(RwStream* stream, float* reals, unsigned int size);
RwStream* RwStreamRead(RwStream* stream, void* bytes, unsigned int size);
RwStream* RwStreamSkip(RwStream* stream, unsigned int size);
RtAnimAnimation* fn_8037CA78(RwStream* stream);
void* RpDMorphAnimationStreamRead(RwStream* stream);
}

// The stream the resources are read through (unk_80065254.cpp)
extern RwStreamCustom lbl_804AFD20;

// A compressed key frame's number
static inline float fn_uncompress(unsigned short c) {
    union {
        /* 0x00 */ unsigned int i;
        /* 0x00 */ float f;
    } u;
    u.i = (c & 0x8000) << 16;
    if (c & 0x7FFF) {
        u.i |= ((c & 0x7800) << 12) + 0x38000000;
        u.i |= (c & 0x7FF) << 12;
    }
    return u.f;
}

// 0x800636CC
void* fn_800636CC(void* x, void* y, int fileSize, const char* name, int* size) {
    *size = 0;
    RtAnimAnimation* anim = 0;
    void* uv = 0;
    Struct_8001BDBC* result = 0;
    RwStream* stream = RwStreamOpen(4, 1, &lbl_804AFD20);
    Struct_800636CC_Header header;
    memset(&header, 0, sizeof(header));
    Struct_8001BECC events;
    if (stream != 0) {
        RwChunkHeaderInfo info;
        while (RwStreamReadChunkHeaderInfo(stream, &info) != 0) {
            switch (info.type) {
            case 0x1B:
                *size += info.length;
                anim = fn_8037CA78(stream);
                break;
            case 0x1E:
                *size += info.length;
                uv = RpDMorphAnimationStreamRead(stream);
                break;
            case 0xCAFE50:
                *size += info.length;
                RwStreamReadInt32(stream, &header, sizeof(header));
                for (int i = 0; i < header.unk10; i++) {
                    if (events.unk4 >= events.unk8) {
                        events.fn_80063B78(events.unk4 + 1, false);
                    }
                    Struct_8001BECC_Entry* e = new (&events.unk0[events.unk4++]) Struct_8001BECC_Entry;
                    RwStreamReadReal(stream, &e->unk0, sizeof(float));
                    int length;
                    RwStreamReadInt32(stream, &length, sizeof(int));
                    char* buf = e->unk4.fn_8009BB1C(length);
                    RwStreamRead(stream, buf, length);
                    e->unk4.fn_8009BC10(-1);
                }
                *size = info.length;
                break;
            default:
                RwStreamSkip(stream, info.length);
                break;
            }
        }
        RwStreamClose(stream, &lbl_804AFD20);

        if (anim != 0) {
            float ox;
            float oy;
            float oz;
            const void* frames = anim->pFrames;
            int type = anim->interpInfo->typeID;
            if (type == 1 || type == 0x101) {
                const Struct_800636CC_Key* key = (const Struct_800636CC_Key*)frames;
                ox = key->unk18;
                oy = key->unk1C;
                oz = key->unk20;
            } else if (type == 2) {
                const Struct_800636CC_CompressedKey* key = (const Struct_800636CC_CompressedKey*)frames;
                float cx = fn_uncompress(key->unk10);
                float cy = fn_uncompress(key->unk12);
                float cz = fn_uncompress(key->unk14);
                const Struct_800636CC_Custom* custom = (const Struct_800636CC_Custom*)anim->customData;
                Struct_80007C74 base = custom->offset;
                Struct_80007C74 offset = Struct_80007C74(cx * custom->scale.x, cy * custom->scale.y, cz * custom->scale.z) + base;
                ox = offset.x;
                oy = offset.y;
                oz = offset.z;
            } else {
                ox = oy = oz = 0.0f;
            }

            result = fn_8001BDBC(anim);
            result->unk0 = header.unk0;
            result->unk10 = header.unkC;
            result->unk4 = header.unk8;
            result->unk8 = anim->duration;
            result->unkC = 1.0f / result->unk8;
            result->unk18.x = header.unk2C.x;
            result->unk18.y = header.unk2C.y;
            result->unk18.z = header.unk2C.z;
            result->unk18.x -= ox;
            result->unk18.y -= oy;
            result->unk18.z -= oz;
            result->unk24 = header.unk38;
            if (result->unk8 > 0.0f) {
                result->unk14 = result->unk10 / result->unk8;
            }
            result->unk2C = events;
            result->unk28 = uv;
            events.fn_8001BECC();
        }
        return result;
    }
    return 0;
}

// The animations

// 0x80063AFC
// Frees an animation
static bool fn_80063AFC(void* data) {
    if (data != 0) {
        fn_8001BE4C((Struct_8001BDBC*)data);
        return true;
    }
    return false;
}

// 0x80063B30
// Registers the animations' loader
void fn_80063B30() {
    fn_80067424("animation", "anm", 1, 7, fn_800636CC, fn_80063AFC, 0);
}

unsigned int Struct_8001BECC::lbl_804E55F0 = 2;

// 0x80063B78
void Struct_8001BECC::fn_80063B78(unsigned int n, bool) {
    if (unk8 < n) {
        unsigned int cap;
        if (unkC != 0) {
            cap = unkC * (n / unkC + 1);
        } else {
            unsigned int v = n + 1;
            if (lbl_804E55F0 > v) {
                v = lbl_804E55F0;
            }
            v--;
            v |= v >> 16;
            v |= v >> 8;
            v |= v >> 4;
            v |= v >> 2;
            v |= v >> 1;
            cap = v + 1;
        }
        Struct_8001BECC_Entry* p = (Struct_8001BECC_Entry*)operator new[](cap * sizeof(Struct_8001BECC_Entry));
        if (unk0 != 0) {
            for (unsigned int i = 0; i < unk4; i++) {
                new (&p[i]) Struct_8001BECC_Entry(unk0[i]);
                unk0[i].~Struct_8001BECC_Entry();
            }
            operator delete[](unk0);
        }
        unk0 = p;
        unk8 = cap;
    }
}

// 0x80063C98
Struct_8001BECC& Struct_8001BECC::operator=(const Struct_8001BECC& a) {
    for (unsigned int i = 0; i < unk4; i++) {
        unk0[i].~Struct_8001BECC_Entry();
    }
    if (unk8 >= a.unk4) {
        unk4 = a.unk4;
        for (unsigned int i = 0; i < unk4; i++) {
            new (&unk0[i]) Struct_8001BECC_Entry(a.unk0[i]);
        }
        return *this;
    }
    if (unk0 != 0) {
        operator delete[](unk0);
        unk0 = 0;
    }
    unk4 = a.unk4;
    unk8 = a.unk4;
    if (unk8 != 0) {
        unk0 = (Struct_8001BECC_Entry*)operator new[](unk8 * sizeof(Struct_8001BECC_Entry));
        for (unsigned int i = 0; i < unk4; i++) {
            new (&unk0[i]) Struct_8001BECC_Entry(a.unk0[i]);
        }
    }
    return *this;
}
