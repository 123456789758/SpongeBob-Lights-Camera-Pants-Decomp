// The file name is made up (the original's isn't known).
// The resources: files loaded by name through the loader registered for their extension (the
// models and textures register theirs here), read on a thread of their own in pieces or whole,
// kept while something has them and freed, oldest first, when their type needs the memory. Then
// the sets of resources objects take (told when they've loaded), the scripts' handles on
// resources, and the resources' hash table by name. The names are made up.
// NON-MATCHING: the lower ones are fn_80065AD8 (the queueing's loop layout and register
// allocation, and the new resource's pointer being in r3), fn_80064AA8 (its first loop's guard), fn_80068A0C, fn_80063DF0, fn_800659F0 and
// fn_80067568 (the target calls fn_80066018, we inline it).
#include "engine/unk_80063AFC.h"
#include "engine/unk_80098F50.h"
#include "engine/unk_8002A6E8.h"
#include "engine/unk_8009C08C.h"
#include "engine/unk_80020014.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "dolphin/os.h"
#include "dolphin/vi.h"
#include <alloca.h>
#include <string.h>

// RenderWare (only the parts used)
struct RwStream;
struct RwTexture;
struct RwTexDictionary;
struct RtDictSchema;
struct RtDict;
struct RwChunkHeaderInfo {
    unsigned int type;
    unsigned int length;
    unsigned int version;
    unsigned int buildNum;
    int isComplex;
};
struct RwStreamCustom {
    bool (*sfnclose)(void* data);
    unsigned int (*sfnread)(void* data, void* buffer, unsigned int length);
    bool (*sfnwrite)(void* data, const void* buffer, unsigned int length);
    bool (*sfnskip)(void* data, unsigned int offset);
    void* data;
};

extern "C" {
RwStream* RwStreamOpen(int type, int accessType, const void* data);
bool RwStreamClose(RwStream* stream, void* data);
RwStream* fn_803082F8(RwStream* stream, unsigned int offset);
bool RwStreamReadChunkHeaderInfo(RwStream* stream, RwChunkHeaderInfo* info);
RpClump* RpClumpStreamRead(RwStream* stream);
bool RpClumpDestroy(RpClump* clump);
RtAnimAnimation* fn_8037CA78(RwStream* stream);
RtDict* fn_8037F608(RtDictSchema* schema, RwStream* stream);
void fn_8037F450(RtDictSchema* schema, RtDict* dict);
void fn_8037F4F8(RtDict* dict);
void fn_8030A9F0(int on);
RwTexture* RwTexDictionaryFindNamedTexture(RwTexDictionary* dict, const char* name);
RwTexDictionary* RwTexDictionaryCreate();
bool RwTexDictionaryDestroy(RwTexDictionary* dict);
RwTexDictionary* RwTexDictionaryGetCurrent(RwTexDictionary* dict);
RwTexture* RwTextureSetName(RwTexture* tex, const char* name);
bool RwTextureDestroy(RwTexture* tex);
void RwTextureSetReadCallBack(RwTexture* (*cb)(const char* name, const char* mask));
void fn_80313BD4(RwTexture* (*cb)(const char* name));
char* strlwr(char* s);
int stricmp(const char* a, const char* b);
}

// The UV animations' dictionary schema
extern RtDictSchema lbl_803AB2E8;

// The hierarchy of a model's clump (0 if none), and the scene the models are added to
RpHAnimHierarchy* fn_800AE670(RpClump* clump);
void fn_80176220(Struct_80176014* scene, RpClump* clump, int x);
// Reads a texture
RwTexture* fn_800B0F58(RwStream* stream, int* size);
// Ticks the sound on (while the loader waits)
void fn_800B0698(float dt);

// What loads the resources: their types, the resources by name, the queue of those to load, and
// the pieces of files read for the loader thread
struct Struct_800654BC {
    Struct_800654BC() : unk0(0), unk364(0x100) {
        memset(unk334, 0, sizeof(unk334));
        unk3A4 = 0;
        unk370 = 0;
        unk41C = 0;
        unk420 = 0;
        unk424 = 0;
        unk748 = 0;
        unk74C = false;
        unk750 = 0;
        unk754 = 0;
        unk384 = false;
        unk758 = 0;
    }
    ~Struct_800654BC();
    // Frees the unused resources of the types freed before type
    void fn_80068330(Struct_80065730* type);

    unsigned int unk0;
    Struct_80065730 unk4[12];
    Struct_80065730* unk334[12];
    Struct_8006907C unk364;
    // The resource being read
    Struct_8006784C* unk370;
    // The resources to load, and those to load first
    Struct_80068FE4 unk374;
    Struct_80068FE4 unk37C;
    // Whether new ones go first
    bool unk384;
    Struct_80099910 unk388;
    unsigned int unk3A4;
    Struct_800654BC_Slot unk3A8[4];
    unsigned int unk418;
    // The resource the loader thread is loading, and its loader
    Struct_8006784C* unk41C;
    Struct_80067424_Load unk420;
    OSThread* unk424;
    OSThread unk428;
    OSThreadQueue unk740;
    VIRetraceCallback unk748;
    // Whether there's anything to load
    bool unk74C;
    // The last resource queued before the ones going first
    Struct_8006784C* unk750;
    // Told when a resource has loaded
    void (*unk754)(Struct_8006784C* r);
    // Whether the read buffer's lent out
    int unk758;
};

// The textures' dictionary, and what gives a texture's other name
RwTexDictionary* lbl_804E67E0;
Struct_8009A2A8 (*lbl_804E67E4)(const char* name);
Struct_800654BC* lbl_804E67E8;
// The loader thread: whether it's ticked, waiting, the frame's over, and it's asked to stop
volatile bool lbl_804E67EC;
volatile bool lbl_804E67ED;
volatile bool lbl_804E67EE;
volatile bool lbl_804E67EF;
// The buffer files are read to
char* lbl_804E67F4;
// The scripts' type for resources
gmType lbl_804E67F8;

// The loader thread's stack and the buffer files are read to
unsigned char lbl_803ABD20[0x4000];
char lbl_803AFD20[0x100000];
// The stream the loaders read through
RwStreamCustom lbl_804AFD20;

extern gmMachine* lbl_804E6770;
extern int lbl_804E6774;

// The models and textures

// RenderWare reading a texture itself: never
static RwTexture* fn_80063DE8(const char* name, const char* mask) {
    return 0;
}

// The texture with the given name, from a loaded resource
static inline RwTexture* fn_findTexture(const char* name) {
    RwTexture* tex;
    Struct_8006784C* r = fn_800678BC(name);
    if (r == 0) {
        tex = 0;
    } else {
        tex = (RwTexture*)r->fn_80067BF0();
        fn_800679A8(r);
    }
    return tex;
}

Struct_8009A2A8 fn_800643BC(const char* name);
RwTexDictionary* fn_80064270();

// Finds a texture a model uses: in the dictionary, then loaded by its name or its other name, and
// if there's none of those the missing texture
static RwTexture* fn_80063DF0(const char* name) {
    // NON-MATCHING: register moves, branch layout; register allocation (1 more instruction than the original)
    int len = strlen(name) + 1;
    char* lower = (char*)alloca(len);
    memcpy(lower, name, len);
    strlwr(lower);
    RwTexture* tex = RwTexDictionaryFindNamedTexture(fn_80064270(), lower);
    if (tex == 0) {
        tex = fn_findTexture(lower);
        if (tex == 0) {
            Struct_8009A2A8 other(fn_800643BC(lower));
            if (other.fn_length() > 0) {
                tex = fn_findTexture(other.unk0);
            }
            if (tex == 0) {
                tex = fn_findTexture("tex_missing");
            }
        }
    }
    return tex;
}

// Destroys the animations of the hierarchies under a frame
static RwFrame* fn_80063F50(RwFrame* frame, void* data) {
    RpHAnimHierarchy* h = RpHAnimFrameGetHierarchy(frame);
    if (h != 0 && h->unk20->unk0 != 0) {
        fn_8037CA48(h->unk20->unk0);
    }
    RwFrameForAllChildren(frame, fn_80063F50, data);
    return frame;
}

// Reads a model: its clump, with its animation and UV animations
static void* fn_80063FBC(void* x, void* y, int fileSize, const char* name, int* size) {
    // NON-MATCHING: comparisons, integer arithmetic, branch layout; register allocation
    RpClump* clump = 0;
    RtDict* uv = 0;
    RtAnimAnimation* anim = 0;
    RwChunkHeaderInfo info;
    RwStream* stream = RwStreamOpen(4, 1, &lbl_804AFD20);
    if (stream != 0) {
        while (RwStreamReadChunkHeaderInfo(stream, &info)) {
            switch (info.type) {
            case 0x1B:
                anim = fn_8037CA78(stream);
                break;
            case 0x10:
                if (clump == 0) {
                    clump = RpClumpStreamRead(stream);
                    *size = info.length;
                } else {
                    RpClump* c = RpClumpStreamRead(stream);
                    if (c != 0) {
                        RpClumpDestroy(c);
                    }
                }
                break;
            case 0xB:
                break;
            case 0xCAFE10:
                fn_803082F8(stream, info.length);
                break;
            case 0x2B:
                uv = fn_8037F608(&lbl_803AB2E8, stream);
                fn_8037F450(&lbl_803AB2E8, uv);
                break;
            default:
                fn_803082F8(stream, info.length);
                break;
            }
        }
        RwStreamClose(stream, &lbl_804AFD20);
    }
    if (clump != 0) {
        fn_8030A9F0(1);
        RwFrameUpdateObjects(clump->unk4);
        fn_8030A9F0(0);
        if (anim != 0) {
            RpHAnimHierarchy* h = fn_800AE670(clump);
            if (h == 0) {
                fn_8037CA48(anim);
            } else {
                fn_8037CF68(h->unk20, anim);
            }
        }
        fn_80176220(fn_80176014(), clump, 0);
    }
    if (uv != 0) {
        fn_8037F450(&lbl_803AB2E8, 0);
        fn_8037F4F8(uv);
    }
    return clump;
}

// Frees a model
static bool fn_8006418C(void* data) {
    if (data != 0) {
        RpClump* clump = (RpClump*)data;
        RwFrameForAllChildren(clump->unk4, fn_80063F50, 0);
        RpClumpDestroy(clump);
    }
    return true;
}

// Registers the models' and zones' loaders
void fn_800641DC() {
    fn_80313BD4(fn_80063DF0);
    RwTextureSetReadCallBack(fn_80063DE8);
    fn_80067424("dff", "dff", 1, 8, fn_80063FBC, fn_8006418C, 0x300000);
    fn_80067424("zone", "zpw", 1, 5, fn_80063FBC, fn_8006418C, 0);
}

RwTexDictionary* fn_80064270() {
    return lbl_804E67E0;
}

// Reads a texture
static void* fn_80064278(void* x, void* y, int fileSize, const char* name, int* size) {
    RwTexture* tex = 0;
    RwStream* stream = RwStreamOpen(4, 1, &lbl_804AFD20);
    if (stream != 0) {
        tex = fn_800B0F58(stream, size);
        if (tex != 0) {
            RwTextureSetName(tex, name);
        }
        RwStreamClose(stream, 0);
    }
    return tex;
}

// Frees a texture
static bool fn_80064304(void* data) {
    if (data != 0) {
        RwTextureDestroy((RwTexture*)data);
    }
    return true;
}

// Makes the textures' dictionary and registers their loader, and frees the dictionary
void fn_80064330() {
    // NON-MATCHING: integer arithmetic; register allocation (1 more instruction than the original)
    lbl_804E67E0 = RwTexDictionaryCreate();
    fn_80067424("texture", "tex", 1, 3, fn_80064278, fn_80064304, 0x180000);
    RwTexDictionaryGetCurrent(lbl_804E67E0);
}

void fn_80064388() {
    if (lbl_804E67E0 != 0) {
        RwTexDictionaryDestroy(lbl_804E67E0);
        lbl_804E67E0 = 0;
    }
}

// A texture's other name (none if nothing gives them)
Struct_8009A2A8 fn_800643BC(const char* name) {
    // NON-MATCHING: offsets or constants
    if (lbl_804E67E4 != 0) {
        return lbl_804E67E4(name);
    }
    return Struct_8009A2A8("");
}

// The sets of resources

Struct_8006440C::Struct_8006440C() {
    unk10 = false;
    unk11 = false;
    unkC = 0;
    unk4 = 0;
    unk0 = 0;
}

Struct_8006440C::~Struct_8006440C() {
    fn_800644D4();
}

void Struct_8006440C::fn_80064490(Struct_8006477C* r) {
    fn_800644D4();
    r->fn_80064D00(this);
}

void Struct_8006440C::fn_800644D4() {
    if (unkC != 0) {
        unkC->fn_80064D30(this);
    }
}

bool Struct_8006440C::fn_80064504() {
    // NON-MATCHING: branch layout
    if (unkC == 0 || unk10) {
        return false;
    }
    unkC->fn_80064E40(this);
    return true;
}

bool Struct_8006440C::fn_8006454C() {
    // NON-MATCHING: branch layout
    if (unkC == 0 || !unk10) {
        return false;
    }
    unkC->fn_8006500C(this);
    return true;
}

void Struct_8006440C::fn_80064594() {
    if (unk10 && unk11) {
        fn_vt0C();
        fn_vt10();
    }
    unk11 = false;
}

int Struct_8006440C::fn_80064600(const char* name) {
    if (name != 0) {
        for (unsigned int i = 0; i < unkC->unk34->unk4; i++) {
            if (stricmp(unkC->unk34->unk8[i].unk0, name) == 0) {
                return i;
            }
        }
    }
    return -1;
}

const char* Struct_8006440C::fn_80064694(int i) {
    return unkC->unk34->unk8[i].unk0;
}

void* Struct_8006440C::fn_800646AC(int i) {
    return unkC->fn_80065128(i);
}

void* Struct_8006440C::fn_800646D0(const char* name) {
    // NON-MATCHING: branch layout
    int i = fn_80064600(name);
    if (i == -1) {
        return 0;
    }
    return unkC->fn_80065128(i);
}

Struct_8006477C::Struct_8006477C() {
    unk34 = 0;
    unk38 = false;
    unk39 = false;
    unk4 = 0;
    unk0 = 0;
    unk8 = 0;
}

Struct_8006477C::Struct_8006477C(Struct_8006477C_Desc* desc) {
    unk34 = desc;
    unk24.fn_resize(desc->unk4);
    for (unsigned int i = 0; i < desc->unk4; i++) {
        unk24.unk0[i].unk0 = 0;
        unk24.unk0[i].unk4 = false;
    }
    unk38 = false;
    unk39 = false;
    unk4 = 0;
    unk0 = 0;
    unk8 = 0;
}

Struct_8006477C::~Struct_8006477C() {
    if (unk38) {
        fn_80064C40();
    }
    if (unk0 != 0) {
        unk0->unk4 = unk4;
        unk4->unk0 = unk0;
        unk4 = 0;
        unk0 = 0;
    }
}

bool Struct_8006477C::fn_80064964(void* x) {
    // NON-MATCHING: instruction order; register allocation
    int n = 0;
    Struct_80008A8C* p;
    for (p = unkC.unk0; p != &unkC; p = p->unk0) {
        n++;
    }
    if (n == 0) {
        n = 0;
        for (p = unk14.unk0; p != &unk14; p = p->unk0) {
            n++;
        }
        if (n == 0) {
            n = 0;
            for (p = unk1C.unk0; p != &unk1C; p = p->unk0) {
                n++;
            }
            if (n == 0) {
                if (unk38) {
                    fn_80064C40();
                }
                Struct_8006477C_Desc* desc = (Struct_8006477C_Desc*)x;
                unk34 = desc;
                unk24.fn_resize(desc->unk4);
                for (unsigned int i = 0; i < desc->unk4; i++) {
                    unk24.unk0[i].unk0 = 0;
                    unk24.unk0[i].unk4 = false;
                }
                unk38 = false;
                unk39 = false;
                return true;
            }
        }
    }
    return false;
}

int Struct_8006477C::fn_80064AA8() {
    // NON-MATCHING: comparisons, branch layout; register allocation (2 fewer instructions than the original)
    if (unk38 == true && !unk39) {
        bool loaded = true;
        for (int i = unk24.unk4 - 1; i >= 0; i--) {
            if (!unk24.unk0[i].unk4) {
                if (unk24.unk0[i].unk0->fn_80067BF8() == 1) {
                    loaded = false;
                    break;
                }
                unk24.unk0[i].unk4 = true;
            }
        }
        if (loaded) {
            unk39 = true;
            if (unk0 != 0) {
                unk0->unk4 = unk4;
                unk4->unk0 = unk0;
                unk4 = 0;
                unk0 = 0;
            }
            while (unk14.unk0 != &unk14) {
                Struct_8006440C* u = static_cast<Struct_8006440C*>(unk14.fn_popFront());
                unk1C.fn_pushFront(u);
                u->unk10 = true;
                if (!u->unk11) {
                    u->fn_vt0C();
                    u->fn_vt10();
                }
            }
            return 0;
        }
        return 1;
    }
    return 0;
}

bool Struct_8006477C::fn_80064C40() {
    // NON-MATCHING: comparisons, branch layout; register allocation (2 fewer instructions than the original)
    for (int i = unk24.unk4 - 1; i >= 0; i--) {
        if (unk24.unk0[i].unk0 != 0) {
            unk24.unk0[i].unk0->fn_80067BCC();
        }
        unk24.unk0[i].unk0 = 0;
    }
    unk38 = false;
    unk39 = false;
    if (unk0 != 0) {
        unk0->unk4 = unk4;
        unk4->unk0 = unk0;
        unk4 = 0;
        unk0 = 0;
    }
    return true;
}

bool Struct_8006477C::fn_80064D00(Struct_8006440C* u) {
    unkC.fn_pushBack(u);
    u->unkC = this;
    u->unk10 = false;
    return true;
}

void Struct_8006477C::fn_80064D30(Struct_8006440C* u) {
    // NON-MATCHING: comparisons, branch layout; register allocation (2 fewer instructions than the original)
    fn_80068FC8(u);
    u->unk4 = 0;
    u->unk0 = 0;
    u->unkC = 0;
    u->unk10 = false;
    if (unk1C.fn_80069018() && unk14.fn_80069018() && unk38) {
        fn_80064C40();
    }
}

void Struct_8006477C::fn_80064E40(Struct_8006440C* u) {
    // NON-MATCHING: register moves; register allocation
    fn_80068FC8(u);
    u->unk4 = 0;
    u->unk0 = 0;
    if (unk39) {
        unk1C.fn_pushFront(u);
        u->unk10 = true;
        if (!u->unk11) {
            u->fn_vt0C();
            u->fn_vt10();
        }
    } else {
        unk14.fn_pushFront(u);
        if (!unk38) {
            for (unsigned int i = 0; i < unk24.unk4; i++) {
                Struct_8006477C_Item* item = &unk34->unk8[i];
                Struct_80065730* type = fn_80067554(item->unk4);
                unk24.unk0[i].unk4 = false;
                if (type != 0) {
                    unk24.unk0[i].unk0 = fn_80067744(item->unk0, type, (int)item->unk0);
                } else {
                    unk24.unk0[i].unk0 = fn_80067588(item->unk0, (int)item->unk0);
                }
                if (unk24.unk0[i].unk0 == 0) {
                    unk24.unk0[i].unk4 = true;
                }
            }
            unk38 = true;
            unk39 = false;
            if (unk8 != 0 && unk0 == 0) {
                unk8->fn_pushBack(this);
            }
        }
    }
}

void Struct_8006477C::fn_8006500C(Struct_8006440C* u) {
    // NON-MATCHING: comparisons, branch layout; register allocation (2 fewer instructions than the original)
    fn_80068FC8(u);
    u->unk4 = 0;
    u->unk0 = 0;
    unkC.fn_pushFront(u);
    u->unk10 = false;
    if (unk1C.fn_80069018() && unk14.fn_80069018()) {
        fn_80064C40();
    }
}

void* Struct_8006477C::fn_80065128(int i) {
    // NON-MATCHING: branch layout
    if (i < 0 || i >= (int)unk24.unk4 || unk24.unk0[i].unk0 == 0) {
        return 0;
    }
    return unk24.unk0[i].unk0->fn_80067BF0();
}

void Struct_8006440C::fn_vt0C() {}

// The resource loader

inline void* Struct_8006784C::operator new(size_t size) {
    return fn_800959F4(size, 0);
}

int fn_800653E4();

// The loader thread: loads the resources whose files have been read, whenever it's ticked
static void* fn_80065254(void* param) {
    while (true) {
        while (!lbl_804E67ED) {
            OSWakeupThread(&lbl_804E67E8->unk740);
            OSSleepThread(&lbl_804E67E8->unk740);
        }
        if (lbl_804E67E8->unk420 != 0) {
            Struct_8006784C* r = lbl_804E67E8->unk41C;
            if (r->unkC->unk1C) {
                if (!r->unk50) {
                    lbl_804E67E8->unk41C->unk14 = lbl_804E67E8->unk420(
                        (void*)1, lbl_804E67E8->unk3A8[r->unk40].unk14, r->unk34, r->unk1C.unk0,
                        &r->unk18);
                } else {
                    r->unk14 = 0;
                    lbl_804E67E8->unk41C->unk18 = 0;
                }
            } else {
                lbl_804E67E8->unk41C->unk14 =
                    r->unkC->unk10(0, r->unk24, r->unk28, (const char*)r->unk2C, &r->unk18);
            }
            lbl_804E67E8->unk420 = 0;
        }
        lbl_804E67EC = true;
        OSWakeupThread(&lbl_804E67E8->unk740);
        OSSleepThread(&lbl_804E67E8->unk740);
    }
}

// Ticks the loader thread after every other retrace
static void fn_80065364(u32 retraceCount) {
    static bool lbl_804E67F0 = true;
    if (lbl_804E6774 == 2) {
        if (lbl_804E67F0) {
            lbl_804E67F0 = false;
            return;
        }
        lbl_804E67F0 = true;
    }
    if (lbl_804E67E8->unk748 != 0) {
        lbl_804E67E8->unk748(retraceCount);
    }
    lbl_804E67EE = true;
}

int fn_800668E0();

// Loads for a frame (true while there's more to load)
int fn_800653E4() {
    // NON-MATCHING: integer arithmetic
    if (lbl_804E67E8->unk758 != 0) {
        return lbl_804E67E8->unk374.fn_80069018();
    }
    int more = fn_800668E0();
    fn_8030A9F0(0);
    lbl_804E67EE = false;
    lbl_804E67EF = false;
    do {
        lbl_804E67EC = false;
        lbl_804E67ED = true;
        while (!lbl_804E67EF && !lbl_804E67EC) {
            OSWakeupThread(&lbl_804E67E8->unk740);
            OSSleepThread(&lbl_804E67E8->unk740);
        }
        lbl_804E67ED = false;
    } while (!lbl_804E67EE && fn_800668E0());
    fn_8030A9F0(1);
    return more;
}

// Starts the resource loader
void fn_800654BC() {
    // NON-MATCHING: integer arithmetic; register allocation (1 more instruction than the original)
    Struct_800654BC* m = new Struct_800654BC;
    lbl_804E67E8 = m;
    OSInitThreadQueue(&m->unk740);
    lbl_804E67E8->unk424 = OSGetCurrentThread();
    OSPriority priority = OSGetThreadPriority(lbl_804E67E8->unk424);
    if (!OSCreateThread(&lbl_804E67E8->unk428, fn_80065254, 0, lbl_803ABD20 + sizeof(lbl_803ABD20),
                        sizeof(lbl_803ABD20), priority, 1)) {
        OSPanic("ResourceSystem.cpp", 0x2B0, "Could not initialise async loader thread!\n");
    }
    OSResumeThread(&lbl_804E67E8->unk428);
    lbl_804E67E8->unk748 = VISetPostRetraceCallback(fn_80065364);
    lbl_804E67F4 = lbl_803AFD20;
    for (int i = 0; i < 4; i++) {
        lbl_804E67E8->unk3A8[i].unk14 = lbl_804E67F4 + i * 0x40000;
        lbl_804E67E8->unk3A8[i].unk0 = 0;
        lbl_804E67E8->unk3A8[i].unk18 = false;
        lbl_804E67E8->unk3A8[i].unk4 = 0;
    }
    lbl_804E67E8->unk418 = 0;
}

Struct_80065730::~Struct_80065730() {
    fn_80066018();
}

Struct_80065730::Struct_80065730() {
    unk8 = 0;
    unkC = 0;
    unk10 = 0;
    unk14 = 0;
    unk20 = 0;
    unk24 = 0;
    unk28 = 0;
}

void fn_80067568(Struct_80065730* type);

// Stops the resource loader, freeing everything
void fn_800657A8() {
    // NON-MATCHING: register moves, loads and stores, comparisons, integer arithmetic, branch layout; register allocation (6 fewer instructions than the original)
    Struct_80068FE4* list;
    while (list = &lbl_804E67E8->unk374, !list->fn_80069018()) {
        Struct_8006784C* r = static_cast<Struct_8006784C*>(list->unk0);
        r->unkC->fn_80066448(r);
        r->unk20 = 2;
        r->unkC->fn_80066498(r);
    }
    while (list = &lbl_804E67E8->unk37C, !list->fn_80069018()) {
        Struct_8006784C* r = static_cast<Struct_8006784C*>(list->unk0);
        r->unkC->fn_80066448(r);
        r->unk20 = 2;
        r->unkC->fn_80066498(r);
    }
    Struct_8009C0AC timer;
    while (fn_800653E4()) {
        timer.fn_restart();
        while (timer.fn_elapsed() < 0.033333335f) {
        }
        fn_800B0698(timer.fn_elapsed());
    }
    VISetPostRetraceCallback(lbl_804E67E8->unk748);
    lbl_804E67E8->unk748 = 0;
    OSCancelThread(&lbl_804E67E8->unk428);
    for (unsigned int i = 0; i < lbl_804E67E8->unk0; i++) {
        fn_80067568(&lbl_804E67E8->unk4[i]);
    }
    delete lbl_804E67E8;
    lbl_804E67E8 = 0;
}

// Lets go of r: once nobody has it, it's kept with the unused ones (or freed, if it failed)
static void fn_800659F0(Struct_8006784C* r) {
    // NON-MATCHING: register moves, loads and stores; register allocation
    if (--r->unk10 == 0) {
        if (r->unk20 != 1) {
            fn_80068FC8(r);
            if (r->unk20 == 2) {
                r->unkC->fn_80065ECC(r);
                return;
            }
            Struct_80065730* type = r->unkC;
            type->unk34.fn_pushFront(r);
            r->unkC->unk20 -= r->unk18;
        }
        Struct_80065730* type = r->unkC;
        if (type->unk24 > type->unk28) {
            lbl_804E67E8->fn_80068330(type);
            while (type->unk24 > type->unk28 && type->fn_800662A8()) {
            }
        }
    }
}

inline void Struct_80065730::fn_makeRoom() {
    if (unk24 > unk28) {
        lbl_804E67E8->fn_80068330(this);
        while (unk24 > unk28 && fn_800662A8()) {
        }
    }
}

// Makes the resource with the given name, and starts it loading
Struct_8006784C* fn_80065AD8(Struct_80065730* type, const char* name,
                                    Struct_80065730* loader, int x) {
    // NON-MATCHING: loads and stores, branch layout; register allocation (2 more instructions than the original)
    Struct_8006784C* r = new Struct_8006784C;
    r->unk4 = 0;
    r->unk0 = 0;
    r->unk14 = 0;
    r->unk18 = 0;
    r->unkC = type;
    r->unk1C = name;
    r->unk10 = 1;
    r->unk2C = 0;
    r->unk24 = 0;
    r->unk20 = 2;
    r->unk44 = 0;
    r->unk50 = false;
    r->unk51 = false;
    lbl_804E67E8->unk74C = true;
    type->fn_makeRoom();
    lbl_804E67E8->unk364.fn_80069140(r);
    if (type->unk8 != 0) {
        // Loaded at once
        r->unk14 = type->unk8(name, x, &r->unk18);
        if (r->unk14 == 0) {
            r->fn_8006902C();
            fn_80095A24(r);
            return 0;
        }
        r->unk20 = 0;
        type->unk20 += r->unk18;
        type->unk24 += r->unk18;
        type->unk2C.fn_pushFront(r);
        type->fn_makeRoom();
        return r;
    }
    // Queued, in the order the files are on the disc
    r->unk20 = 1;
    r->unk2C = x;
    r->unk48 = fn_800997A8(r->unk1C.unk0, &r->unk4C);
    if (!lbl_804E67E8->unk384) {
        Struct_80008A8C* it = lbl_804E67E8->unk374.unk0;
        if (it == &lbl_804E67E8->unk374) {
            lbl_804E67E8->unk374.fn_pushBack(r);
            return r;
        }
        if (lbl_804E67E8->unk750 != 0) {
            it = lbl_804E67E8->unk750->unk0;
        }
        // Before the first resource that is loaded later: those of the same type are in the order
        // of where they are on the disc
        for (; it != &lbl_804E67E8->unk374; it = it->unk0) {
            if (r->unkC->unk18 > static_cast<Struct_8006784C*>(it)->unkC->unk18) {
                continue;
            }
            break;
        }
        while (it != &lbl_804E67E8->unk374 && r->unk4C > static_cast<Struct_8006784C*>(it)->unk4C &&
               r->unkC->unk18 == static_cast<Struct_8006784C*>(it)->unkC->unk18) {
            it = it->unk0;
        }
        if (it != &lbl_804E67E8->unk374) {
            r->unk0 = it;
            r->unk4 = it->unk4;
            r->unk4->unk0 = r;
            r->unk0->unk4 = r;
        }
        if (it == &lbl_804E67E8->unk374) {
            lbl_804E67E8->unk374.fn_pushBack(r);
        }
    } else {
        Struct_80008A8C* it = lbl_804E67E8->unk37C.unk0;
        if (it == &lbl_804E67E8->unk37C) {
            lbl_804E67E8->unk37C.fn_pushBack(r);
            return r;
        }
        // Before the first resource that is loaded later: those of the same type are in the order
        // of where they are on the disc
        for (; it != &lbl_804E67E8->unk37C; it = it->unk0) {
            if (r->unkC->unk18 > static_cast<Struct_8006784C*>(it)->unkC->unk18) {
                continue;
            }
            break;
        }
        while (it != &lbl_804E67E8->unk37C && r->unk4C > static_cast<Struct_8006784C*>(it)->unk4C &&
               r->unkC->unk18 == static_cast<Struct_8006784C*>(it)->unkC->unk18) {
            it = it->unk0;
        }
        if (it != &lbl_804E67E8->unk37C) {
            r->unk0 = it;
            r->unk4 = it->unk4;
            r->unk4->unk0 = r;
            r->unk0->unk4 = r;
        }
        if (it == &lbl_804E67E8->unk37C) {
            lbl_804E67E8->unk37C.fn_pushBack(r);
        }
    }
    return r;
}

bool Struct_80065730::fn_80065ECC(Struct_8006784C* r) {
    if (r->unk10 != 0) {
        unk20 -= r->unk18;
    }
    unk24 -= r->unk18;
    // Forgets r, if a piece of it is being read
    for (int i = 0; i < 4; i++) {
        if (lbl_804E67E8->unk3A8[i].unk0 == r) {
            lbl_804E67E8->unk3A8[i].unk0 = 0;
        }
    }
    fn_80068FC8(r);
    lbl_804E67E8->unk364.fn_80069210(r);
    if (unkC != 0) {
        unkC(r->unk1C.fn_80069074(), r->unk14, r->unk18);
    } else if (unk14 != 0) {
        unk14(r->unk14, r->unk18);
    }
    r->fn_8006902C();
    fn_80095A24(r);
    return true;
}

void Struct_80065730::fn_80066018() {
    // NON-MATCHING: loads and stores (2 fewer instructions than the original)
    while (!unk34.fn_80069018()) {
        fn_80065ECC(static_cast<Struct_8006784C*>(unk34.unk0));
    }
    while (!unk2C.fn_80069018()) {
        fn_80065ECC(static_cast<Struct_8006784C*>(unk2C.unk0));
    }
}

bool Struct_80065730::fn_800662A8() {
    if (unk34.fn_80069018()) {
        return false;
    }
    fn_80065ECC(static_cast<Struct_8006784C*>(unk34.fn_80068FE4()));
    return !unk34.fn_80069018();
}

void Struct_80065730::fn_80066448(Struct_8006784C* r) {
    if (r == lbl_804E67E8->unk750) {
        lbl_804E67E8->unk750 = 0;
    }
    fn_80068FC8(r);
    unk3C.fn_pushBack(r);
}

void Struct_80065730::fn_80066498(Struct_8006784C* r) {
    fn_80068FC8(r);
    if (r->unk10 == 0) {
        if (r->unk20 == 2) {
            fn_80065ECC(r);
            return;
        }
        unk34.fn_pushFront(r);
        if (r->unk20 == 0) {
            unk24 += r->unk18;
        }
    } else {
        unk2C.fn_pushFront(r);
        if (r->unk20 == 0) {
            unk24 += r->unk18;
            unk20 += r->unk18;
        }
    }
    fn_makeRoom();
    if (lbl_804E67E8->unk754 != 0) {
        lbl_804E67E8->unk754(r);
    }
}

Struct_800654BC::~Struct_800654BC() {}

// Starts reading the next piece of r to a slot
static inline void fn_readNext(Struct_8006784C* r, Struct_800654BC_Slot* slot, int i) {
    unsigned int n = 0x40000;
    if (r->unk30 < 0x40000) {
        n = r->unk30;
    }
    slot->unk0 = r;
    slot->unk18 = false;
    slot->unk8 = r->unk34 - r->unk30;
    r->unk30 -= n;
    slot->unkC = r->unk34 - r->unk30;
    slot->unk4 = r->unk38;
    r->unk38++;
    lbl_804E67E8->unk3A4 = lbl_804E67E8->unk388.fn_vt20(lbl_804E67E8->unk3A8[i].unk14,
                                                        lbl_804E67E8->unk3A8[i].unk8, 0x40000);
}

// Moves the loading on (true while there's more to do)
int fn_800668E0() {
    // NON-MATCHING: register moves, branch layout; register allocation (3 fewer instructions than the original)
    lbl_804E67E8->unk74C = true;
    if (lbl_804E67E8->unk420 == 0) {
        if (lbl_804E67E8->unk41C != 0) {
            Struct_8006784C* r = lbl_804E67E8->unk41C;
            if (r->unk14 == 0) {
                r->unk20 = 2;
                lbl_804E67E8->unk41C->unk18 = 0;
                if (lbl_804E67E8->unk370 == lbl_804E67E8->unk41C) {
                    lbl_804E67E8->unk370 = 0;
                }
            } else {
                r->unk20 = 0;
            }
            for (int i = 0; i < 4; i++) {
                if (lbl_804E67E8->unk3A8[i].unk0 == lbl_804E67E8->unk41C) {
                    lbl_804E67E8->unk3A8[i].unk0 = 0;
                }
            }
            lbl_804E67E8->unk41C->unkC->fn_80066498(lbl_804E67E8->unk41C);
            lbl_804E67E8->unk41C = 0;
        } else {
            // The piece read first goes to the loader thread next
            int best = -1;
            unsigned int order = lbl_804E67E8->unk418 + 1;
            for (int i = 0; i < 4; i++) {
                Struct_800654BC_Slot* slot = &lbl_804E67E8->unk3A8[i];
                if (slot->unk0 != 0 && slot->unk18 && slot->unk4 == 0 && slot->unk10 < order) {
                    best = i;
                    order = slot->unk10;
                }
            }
            if (best >= 0) {
                lbl_804E67E8->unk420 = lbl_804E67E8->unk3A8[best].unk0->unkC->unk10;
                lbl_804E67E8->unk41C = lbl_804E67E8->unk3A8[best].unk0;
                lbl_804E67E8->unk41C->unk40 = best;
            }
        }
    }
    bool reading = false;
    for (int i = 0; i < 4; i++) {
        if (lbl_804E67E8->unk3A8[i].unk0 != 0) {
            reading = true;
        }
    }
    Struct_8006784C* r = lbl_804E67E8->unk370;
    if (r == 0 && lbl_804E67E8->unk374.fn_80069018() && lbl_804E67E8->unk37C.fn_80069018()) {
        // Still busy if the loader thread is, or pieces are being read
        int more = 0;
        if (lbl_804E67E8->unk420 != 0) {
            more = 1;
        } else if (reading) {
            more = 1;
        }
        if (!more) {
            lbl_804E67E8->unk74C = false;
        }
        return more;
    }
    Struct_800654BC_Slot* slot;
    int i;
    if (lbl_804E67E8->unk3A4 != 0) {
        char status[16];
        int state = lbl_804E67E8->unk388.fn_vt24(lbl_804E67E8->unk3A4, status);
        if (state == 1) {
            return 1;
        }
        if (state == 2 || state == 3) {
            lbl_804E67E8->unk388.fn_80099B60();
            lbl_804E67E8->unk3A4 = 0;
            if (r != 0) {
                if (r->unkC->unk1C) {
                    // The piece's been read
                    if (lbl_804E67E8->unk3A8[0].unk0 == r && !lbl_804E67E8->unk3A8[0].unk18) {
                        lbl_804E67E8->unk3A8[0].unk18 = true;
                    } else if (lbl_804E67E8->unk3A8[1].unk0 == r && !lbl_804E67E8->unk3A8[1].unk18) {
                        lbl_804E67E8->unk3A8[1].unk18 = true;
                    } else if (lbl_804E67E8->unk3A8[2].unk0 == r && !lbl_804E67E8->unk3A8[2].unk18) {
                        lbl_804E67E8->unk3A8[2].unk18 = true;
                    } else if (lbl_804E67E8->unk3A8[3].unk0 == r && !lbl_804E67E8->unk3A8[3].unk18) {
                        lbl_804E67E8->unk3A8[3].unk18 = true;
                    }
                } else {
                    r->unk14 = r->unkC->unk10(0, r->unk24, r->unk28, (const char*)r->unk2C, &r->unk18);
                    r->unkC->fn_80066498(r);
                }
            }
        } else {
            lbl_804E67E8->unk388.fn_80099B60();
            lbl_804E67E8->unk3A4 = 0;
            if (lbl_804E67E8->unk370 != 0) {
                lbl_804E67E8->unk370->unk20 = 2;
                lbl_804E67E8->unk370->unk30 = 0;
                if (lbl_804E67E8->unk370->unk24 != 0) {
                    delete[] lbl_804E67E8->unk370->unk24;
                    lbl_804E67E8->unk370->unk24 = 0;
                }
                lbl_804E67E8->unk370->unkC->fn_80066498(lbl_804E67E8->unk370);
            }
        }
        if (lbl_804E67E8->unk370 != 0 && lbl_804E67E8->unk370->unk30 < 1) {
            // It's all been read
            reading = true;
            lbl_804E67E8->unk370 = 0;
        } else if (r != 0) {
            // A free slot to read the next piece to
        for (i = 0; i < 4; i++) {
            slot = &lbl_804E67E8->unk3A8[i];
            if (slot->unk0 == 0) {
                break;
            }
        }
            if (i == 4) {
                return 1;
            }
            if (lbl_804E67E8->unk388.fn_800999C8(r->unk1C.unk0, 2)) {
                fn_readNext(r, slot, i);
            }
            return 1;
        }
    }
    if (lbl_804E67E8->unk3A4 == 0) {
        // A free slot to read the next piece to
        for (i = 0; i < 4; i++) {
            slot = &lbl_804E67E8->unk3A8[i];
            if (slot->unk0 == 0) {
                break;
            }
        }
        if (i == 4) {
            return 1;
        }
        if (lbl_804E67E8->unk370 == 0) {
            if (!lbl_804E67E8->unk374.fn_80069018() || !lbl_804E67E8->unk37C.fn_80069018()) {
                Struct_80008A8C* n = lbl_804E67E8->unk37C.unk0;
                if (n == &lbl_804E67E8->unk37C) {
                    n = lbl_804E67E8->unk374.unk0;
                }
                r = static_cast<Struct_8006784C*>(n);
                if (r->unk10 < 1) {
                    r->unk20 = 2;
                    r->unkC->fn_80066448(r);
                    r->unkC->fn_80066498(r);
                } else if (lbl_804E67E8->unk388.fn_800999C8(r->unk1C.unk0, 2)) {
                    unsigned int size = lbl_804E67E8->unk388.fn_vt14();
                    if (size < 1) {
                        lbl_804E67E8->unk388.fn_80099B60();
                        r->unk20 = 2;
                        r->unkC->fn_80066448(r);
                        r->unkC->fn_80066498(r);
                    } else {
                        if (r->unkC->unk1C) {
                            r->unk34 = size;
                            r->unk30 = size;
                            r->unk38 = 1;
                            r->unk3C = 0;
                            r->unk51 = true;
                            unsigned int n = 0x40000;
    if (r->unk30 < 0x40000) {
        n = r->unk30;
    }
                            r->unk30 -= n;
                            slot->unk0 = r;
                            slot->unk18 = false;
                            slot->unk8 = 0;
                            slot->unkC = n;
                            slot->unk4 = 0;
                            slot->unk10 = lbl_804E67E8->unk418;
                            lbl_804E67E8->unk418++;
                            lbl_804E67E8->unk3A4 =
                                lbl_804E67E8->unk388.fn_vt20(lbl_804E67E8->unk3A8[i].unk14, 0, 0x40000);
                        } else {
                            r->unk24 = new char[size];
                            if (r->unk24 == 0) {
                                fn_800679DC(1);
                                r->unk24 = new char[size];
                            }
                            r->unk28 = size;
                            lbl_804E67E8->unk3A4 = lbl_804E67E8->unk388.fn_vt20(r->unk24, 0, size);
                        }
                        lbl_804E67E8->unk370 = r;
                        r->unkC->fn_80066448(r);
                    }
                } else {
                    r->unk20 = 2;
                    r->unkC->fn_80066448(r);
                    r->unkC->fn_80066498(r);
                }
            }
        } else {
            if (lbl_804E67E8->unk388.fn_800999C8(r->unk1C.unk0, 2)) {
                fn_readNext(r, slot, i);
            } else {
                r->unk20 = 2;
                r->unkC->fn_80066448(r);
                r->unkC->fn_80066498(r);
                lbl_804E67E8->unk370 = 0;
            }
            return 1;
        }
    }
    int more = !lbl_804E67E8->unk374.fn_80069018();
    if (!more) {
        if (!lbl_804E67E8->unk37C.fn_80069018()) {
            more = 1;
        } else if (lbl_804E67E8->unk370 != 0) {
            more = 1;
        } else if (lbl_804E67E8->unk420 != 0) {
            more = 1;
        } else if (reading) {
            more = 1;
        }
        if (!more) {
            lbl_804E67E8->unk74C = false;
        }
    }
    return more;
}

Struct_80065730* fn_80067424(const char* type, const char* ext, int x, int y,
                             Struct_80067424_Load load, Struct_80067424_Free free, int size) {
    // NON-MATCHING: integer arithmetic; register allocation (3 more instructions than the original)
    Struct_800654BC* m = lbl_804E67E8;
    unsigned int n = m->unk0;
    if (n >= 12) {
        return 0;
    }
    m->unk0 = n + 1;
    Struct_80065730* t = &m->unk4[n];
    m->unk334[y] = t;
    t->unk0 = type;
    t->unk4 = ext;
    t->unk10 = load;
    t->unk14 = (bool (*)(void*, int))free;
    t->unk1C = x;
    t->unk18 = y;
    t->unk28 = size;
    return t;
}

Struct_80065730* fn_800674C8(const char* type) {
    for (unsigned int i = 0; i < lbl_804E67E8->unk0; i++) {
        if (strcmp(lbl_804E67E8->unk4[i].unk0.unk0, type) == 0) {
            return &lbl_804E67E8->unk4[i];
        }
    }
    return 0;
}

Struct_80065730* fn_80067554(int id) {
    return lbl_804E67E8->unk334[id];
}

void fn_80067568(Struct_80065730* type) {
    // NON-MATCHING: register moves, loads and stores, comparisons, integer arithmetic, ours makes a call that the original inlines, branch layout; register allocation, stack layout (154 more instructions than the original)
    type->fn_80066018();
}

inline void Struct_8006784C::fn_addRef() {
    if (unk10++ == 0 && unk20 != 1) {
        fn_80068FC8(this);
        unkC->unk2C.fn_pushFront(this);
        unkC->unk20 += unk18;
    }
}

Struct_8006784C* fn_80067588(const char* name, int x) {
    Struct_8006784C* r = lbl_804E67E8->unk364.fn_80069290(Struct_8009A2A8(name));
    if (r != 0) {
        r->fn_addRef();
        return r;
    }
    Struct_8009A2A8 s(name);
    Struct_8009A2A8 ext(s.fn_8009B880());
    for (unsigned int i = 0; i < lbl_804E67E8->unk0; i++) {
        if (lbl_804E67E8->unk4[i].unk4.fn_8009B408(ext.unk0) != -1) {
            return fn_80065AD8(&lbl_804E67E8->unk4[i], name, &lbl_804E67E8->unk4[i], x);
        }
    }
    return 0;
}

Struct_8006784C* fn_80067744(const char* name, Struct_80065730* type, int x) {
    // NON-MATCHING: register moves (1 more instruction than the original)
    Struct_8006784C* r = lbl_804E67E8->unk364.fn_80069290(Struct_8009A2A8(name));
    if (r != 0) {
        r->fn_addRef();
    } else {
        r = fn_80065AD8(type, name, type, x);
    }
    return r;
}

Struct_8006784C* fn_8006784C(const char* name) {
    // NON-MATCHING: branch layout
    Struct_8006784C* r = lbl_804E67E8->unk364.fn_80069290(Struct_8009A2A8(name));
    if (r != 0 && r->unk10 == 0) {
        r = 0;
    }
    return r;
}

Struct_8006784C* fn_800678BC(const char* name) {
    // NON-MATCHING: branch layout
    Struct_8006784C* r = lbl_804E67E8->unk364.fn_80069290(Struct_8009A2A8(name));
    if (r != 0) {
        if (r->unk10 == 0) {
            r = 0;
        } else {
            r->unk44++;
            r->fn_addRef();
        }
    }
    return r;
}

void fn_800679A8(Struct_8006784C* r) {
    // NON-MATCHING: comparisons
    if (r->unk44 != 0) {
        r->unk44--;
        fn_800659F0(r);
    }
}

void fn_800679DC(int x) {
    // NON-MATCHING: instruction order; register allocation
    for (unsigned int i = 0; i < lbl_804E67E8->unk0; i++) {
        lbl_804E67E8->fn_80068330(&lbl_804E67E8->unk4[i]);
        while (lbl_804E67E8->unk4[i].fn_800662A8()) {
        }
    }
}

bool Struct_8006784C::fn_80067BCC() {
    fn_800659F0(this);
    return true;
}

void* Struct_8006784C::fn_80067BF0() {
    return unk14;
}

int Struct_8006784C::fn_80067BF8() {
    return unk20;
}

void Struct_8006784C::fn_80067C00() {
    // NON-MATCHING: branch layout (1 fewer instruction than the original)
    Struct_8009C0AC timer;
    while (unk20 == 1) {
        if (lbl_804E67E8->unk758 == 0) {
            fn_800668E0();
            fn_8030A9F0(0);
            lbl_804E67EE = false;
            lbl_804E67EF = false;
            do {
                lbl_804E67EC = false;
                lbl_804E67ED = true;
                while (!lbl_804E67EF && !lbl_804E67EC) {
                    OSWakeupThread(&lbl_804E67E8->unk740);
                    OSSleepThread(&lbl_804E67E8->unk740);
                }
                lbl_804E67ED = false;
            } while (!lbl_804E67EE && fn_800668E0());
            fn_8030A9F0(1);
        }
        timer.fn_restart();
        while (timer.fn_elapsed() < 0.033333335f) {
        }
        fn_800B0698(timer.fn_elapsed());
    }
}

// Whether there's anything to load
bool fn_80067D4C() {
    return lbl_804E67E8->unk74C;
}

// Lends out the buffer files are read to (once nothing's loading, waiting for that if asked to)
char* fn_80067D58(int* size, bool wait) {
    // NON-MATCHING: branch layout
    if (lbl_804E67E8->unk758 != 0) {
        return 0;
    }
    if (lbl_804E67E8->unk74C) {
        if (!wait) {
            return 0;
        }
        while (lbl_804E67E8->unk74C) {
            if (lbl_804E67E8->unk758 == 0) {
                fn_800653E4();
            }
        }
    }
    lbl_804E67E8->unk758++;
    *size = 0x100000;
    return lbl_804E67E8->unk3A8[0].unk14;
}

// Gives it back
void fn_80067E7C() {
    if (lbl_804E67E8->unk758 != 0) {
        lbl_804E67E8->unk758--;
    }
}

// The pieces the loader's read past aren't needed any more
static inline void fn_releaseRead() {
    for (int i = 0; i < 4; i++) {
        Struct_800654BC_Slot* slot = &lbl_804E67E8->unk3A8[i];
        if (slot->unk0 == lbl_804E67E8->unk41C && slot->unkC <= lbl_804E67E8->unk41C->unk3C &&
            slot->unk18) {
            slot->unk0 = 0;
        }
    }
}

// Waits for the main thread to finish a frame
static inline void fn_waitFrame() {
    while (lbl_804E67EE) {
        lbl_804E67EF = true;
        OSWakeupThread(&lbl_804E67E8->unk740);
        OSSleepThread(&lbl_804E67E8->unk740);
    }
}

// Skips n bytes of the file being loaded (false at its end)
bool fn_80067E98(unsigned int n) {
    // NON-MATCHING: register allocation
    fn_waitFrame();
    lbl_804E67E8->unk41C->unk3C += n;
    Struct_8006784C* r = lbl_804E67E8->unk41C;
    if (r->unk3C > r->unk34) {
        r->unk3C = r->unk34;
    }
    fn_releaseRead();
    return lbl_804E67E8->unk41C->unk3C < lbl_804E67E8->unk41C->unk34;
}

unsigned int fn_8006801C(int size, void* dest) {
    // NON-MATCHING: register moves, comparisons, branch layout; register allocation (1 fewer instruction than the original)
    fn_waitFrame();
    unsigned int done = 0;
    int at = 0;
    unsigned int pos = lbl_804E67E8->unk41C->unk3C;
    unsigned int end = lbl_804E67E8->unk41C->unk34;
    if (pos + size >= end) {
        size = end - pos;
    }
    while (done < (unsigned int)size) {
        fn_releaseRead();
        Struct_800654BC_Slot* slot;
        unsigned int i;
        for (i = 0; i < 4; i++) {
            slot = &lbl_804E67E8->unk3A8[i];
            pos = lbl_804E67E8->unk41C->unk3C;
            if (slot->unk0 == lbl_804E67E8->unk41C && pos >= slot->unk8 && pos < slot->unkC &&
                slot->unk18) {
                break;
            }
        }
        if (i < 4) {
            unsigned int n = size - done;
            pos = lbl_804E67E8->unk41C->unk3C;
            if (pos + n >= slot->unkC) {
                n = slot->unkC - pos;
            }
            memcpy((char*)dest + at, slot->unk14 + (pos - slot->unk8), n);
            done += n;
            at += n;
            lbl_804E67E8->unk41C->unk3C += n;
            if (lbl_804E67E8->unk41C->unk3C >= slot->unkC) {
                slot->unk0 = 0;
            }
        } else {
            lbl_804E67EC = true;
            OSWakeupThread(&lbl_804E67E8->unk740);
            OSSleepThread(&lbl_804E67E8->unk740);
        }
    }
    return done;
}

void Struct_800654BC::fn_80068330(Struct_80065730* type) {
    // NON-MATCHING: register moves, loads and stores, comparisons, ours makes a call that the original inlines, branch layout; register allocation (9 fewer instructions than the original)
    for (unsigned int i = 0; i < unk0; i++) {
        if (unk4[i].unk18 > type->unk18) {
            fn_80068330(&unk4[i]);
            while (lbl_804E67E8->unk4[i].fn_800662A8()) {
            }
        }
    }
}

// Marks the end of the queue, before what's queued next
void fn_80068798() {
    // NON-MATCHING: register allocation, offsets or constants
    if (lbl_804E67E8->unk374.fn_80069018()) {
        return;
    }
    lbl_804E67E8->unk750 = static_cast<Struct_8006784C*>(lbl_804E67E8->unk374.unk4);
}

// Cancels everything queued and being loaded
void fn_800687B8() {
    while (!lbl_804E67E8->unk374.fn_80069018()) {
        Struct_8006784C* r = static_cast<Struct_8006784C*>(lbl_804E67E8->unk374.unk0);
        r->unkC->fn_80066448(r);
        r->unk20 = 2;
        r->unkC->fn_80066498(r);
    }
    while (!lbl_804E67E8->unk37C.fn_80069018()) {
        Struct_8006784C* r = static_cast<Struct_8006784C*>(lbl_804E67E8->unk37C.unk0);
        r->unkC->fn_80066448(r);
        r->unk20 = 2;
        r->unkC->fn_80066498(r);
    }
    for (int i = 0; i < 4; i++) {
        if (lbl_804E67E8->unk3A8[i].unk0 != 0) {
            lbl_804E67E8->unk3A8[i].unk0->unk50 = true;
        }
    }
}

void fn_80068914(bool b) {
    lbl_804E67E8->unk384 = b;
}

// The scripts' resources

inline void* Struct_80068920::operator new(size_t size) {
    return fn_800959F4(size, 0);
}

inline void Struct_80068920::operator delete(void* p) {
    fn_80095A24(p);
}

void Struct_80068920::fn_vt08() {
    // NON-MATCHING: small differences
    delete this;
}

// A resource's user object is collected: it's let go of
static void fn_8006896C(gmMachine* a_machine, gmUserObject* a_object, gmuint32 a_mark) {
    // NON-MATCHING: branch layout
    Struct_80068920* h = (Struct_80068920*)a_object->m_user;
    if (h != 0) {
        Struct_8006784C* r = fn_8006784C(h->unk4.unk0);
        if (r != 0) {
            r->fn_80067BCC();
        }
        h->fn_vt08();
    }
}

// SysLoadResource(name, type): starts the resource loading, and returns it
static int fn_80068A0C(gmThread* a_thread) {
    // NON-MATCHING: branch layout; register allocation (1 fewer instruction than the original)
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_STRING_PARAM(name, 0);
    GM_CHECK_STRING_PARAM(typeName, 1);
    Struct_80068920* h = new Struct_80068920;
    h->unk4 = name;
    Struct_80065730* type = fn_800674C8(typeName);
    Struct_8006784C* r = 0;
    if (type != 0) {
        r = fn_80067744(name, type, 0);
    }
    if (r == 0) {
        h->fn_vt08();
        return GM_EXCEPTION;
    }
    if (h->unk8 == 0) {
        h->unk8 = lbl_804E6770->AllocUserObject(h, lbl_804E67F8);
    }
    a_thread->PushUser(h->unk8);
    return GM_OK;
}

// Release(): lets go of the resource
static int fn_80068CA4(gmThread* a_thread) {
    // NON-MATCHING: branch layout
    Struct_80068920* h = (Struct_80068920*)a_thread->ThisUser_NoChecks();
    if (h == 0) {
        return GM_EXCEPTION;
    }
    h->unk8->m_user = 0;
    Struct_8006784C* r = fn_8006784C(h->unk4.unk0);
    if (r != 0) {
        r->fn_80067BCC();
    }
    h->fn_vt08();
    return GM_OK;
}

// IsLoaded() and IsResourceValid()
static int fn_80068D74(gmThread* a_thread) {
    // NON-MATCHING: register moves, branch layout (2 fewer instructions than the original)
    Struct_80068920* h = (Struct_80068920*)a_thread->ThisUser_NoChecks();
    if (h != 0) {
        Struct_8006784C* r = fn_8006784C(h->unk4.unk0);
        if (r != 0 && r->unk20 != 1) {
            a_thread->PushInt(1);
        }
    }
    return GM_OK;
}

static int fn_80068E5C(gmThread* a_thread) {
    // NON-MATCHING: register moves, branch layout (2 fewer instructions than the original)
    Struct_80068920* h = (Struct_80068920*)a_thread->ThisUser_NoChecks();
    if (h != 0) {
        Struct_8006784C* r = fn_8006784C(h->unk4.unk0);
        if (r != 0 && r->unk20 == 0) {
            a_thread->PushInt(1);
        }
    }
    return GM_OK;
}

static gmFunctionEntry lbl_804E5600[] = {
    {"SysLoadResource", fn_80068A0C},
};

static gmFunctionEntry lbl_803944F8[] = {
    {"Release", fn_80068CA4},
    {"IsLoaded", fn_80068D74},
    {"IsResourceValid", fn_80068E5C},
};

// Registers the scripts' resource type
void fn_80068F44(gmMachine* a_machine) {
    // NON-MATCHING: offsets or constants
    lbl_804E67F8 = a_machine->CreateUserType("Resource");
    a_machine->RegisterUserCallbacks(lbl_804E67F8, 0, fn_8006896C, 0);
    a_machine->RegisterLibrary(lbl_804E5600, 1, 0);
    a_machine->RegisterTypeLibrary(lbl_804E67F8, lbl_803944F8, 3);
}

// The resources by name

Struct_8006907C::Struct_8006907C(int size) {
    unk8 = size;
    unk0 = new Struct_8006784C*[size];
    for (int i = unk8; i-- != 0;) {
        unk0[i] = 0;
    }
    unk4 = 0;
}

Struct_8006907C::~Struct_8006907C() {
    delete[] unk0;
}

Struct_8006784C* Struct_8006907C::fn_80069140(Struct_8006784C* r) {
    Struct_8006784C** p;
    for (p = &unk0[fn_hash(r->unk1C.unk0) & (unk8 - 1)]; *p != 0; p = &(*p)->unk8) {
        int c = strcmp(r->unk1C.unk0, (*p)->unk1C.unk0);
        if (c == 0) {
            return *p;
        }
        if (c < 0) {
            break;
        }
    }
    r->unk8 = *p;
    *p = r;
    unk4++;
    return 0;
}

Struct_8006784C* Struct_8006907C::fn_80069210(Struct_8006784C* r) {
    // NON-MATCHING: register allocation
    Struct_8006784C** p = &unk0[fn_hash(r->unk1C.unk0) & (unk8 - 1)];
    while (*p != 0) {
        if (*p == r) {
            *p = r->unk8;
            unk4--;
            return r;
        }
        p = &(*p)->unk8;
    }
    return 0;
}

Struct_8006784C* Struct_8006907C::fn_80069290(const Struct_8009A2A8& name) {
    for (Struct_8006784C* r = unk0[fn_hash(name.unk0) & (unk8 - 1)]; r != 0; r = r->unk8) {
        int c = strcmp(r->unk1C.unk0, name.unk0);
        if (c == 0) {
            return r;
        }
        if (c > 0) {
            return 0;
        }
    }
    return 0;
}
