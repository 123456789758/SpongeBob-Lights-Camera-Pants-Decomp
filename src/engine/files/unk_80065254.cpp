// The file name is made up (the original's isn't known).
// The resources: files loaded by name through the loader registered for their extension (see
// unk_80063DE8.cpp and unk_80064270.cpp), read on a thread of their own in pieces or whole,
// kept while something has them and freed, oldest first, when their type needs the memory. Then
// the scripts' handles on resources. The code of the resources' hash table by name (the template in
// unk_8006907C.h) comes last. The names are made up.
#include "engine/files/unk_80063AFC.h"
#include "engine/files/unk_80098F50.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/util/unk_8009C08C.h"
#include "game/system/unk_800B04CC.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "dolphin/os.h"
#include <new>
#include "dolphin/vi.h"
#include "engine/files/unk_80307E44.h"
#include <string.h>

extern "C" {
void fn_8030A9F0(int on);
}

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

    /* 0x00 */ unsigned int unk0;
    /* 0x04 */ Struct_80065730 unk4[12];
    /* 0x334 */ Struct_80065730* unk334[12];
    /* 0x364 */ Struct_8006907C<Struct_8006784C> unk364;
    // The resource being read
    /* 0x370 */ Struct_8006784C* unk370;
    // The resources to load, and those to load first
    /* 0x374 */ Struct_80068FE4 unk374;
    /* 0x37C */ Struct_80068FE4 unk37C;
    // Whether new ones go first
    /* 0x384 */ bool unk384;
    /* 0x388 */ Struct_80099910 unk388;
    /* 0x3A4 */ unsigned int unk3A4;
    /* 0x3A8 */ Struct_800654BC_Slot unk3A8[4];
    /* 0x418 */ unsigned int unk418;
    // The resource the loader thread is loading, and its loader
    /* 0x41C */ Struct_8006784C* unk41C;
    /* 0x420 */ Struct_80067424_Load unk420;
    /* 0x424 */ OSThread* unk424;
    /* 0x428 */ OSThread unk428;
    /* 0x740 */ OSThreadQueue unk740;
    /* 0x748 */ VIRetraceCallback unk748;
    // Whether there's anything to load
    /* 0x74C */ bool unk74C;
    // The last resource queued before the ones going first
    /* 0x750 */ Struct_8006784C* unk750;
    // Told when a resource has loaded
    /* 0x754 */ void (*unk754)(Struct_8006784C* r);
    // Whether the read buffer's lent out
    /* 0x758 */ int unk758;
};

// The loaders
Struct_800654BC* lbl_804E67E8;
// The loader thread: whether it's ticked, waiting, the frame's over, and it's asked to stop
volatile bool lbl_804E67EC;
volatile bool lbl_804E67ED;
volatile bool lbl_804E67EE;
volatile bool lbl_804E67EF;

// The loader thread's stack and the buffer files are read to (the disc reads to multiples of 32)
unsigned char lbl_803ABD20[0x4000] ATTRIBUTE_ALIGN(32);
char lbl_803AFD20[0x100000] ATTRIBUTE_ALIGN(32);
// The stream the loaders read through
RwStreamCustom lbl_804AFD20;

extern gmMachine* lbl_804E6770;
extern int lbl_804E6774;

// The resource loader

int fn_800653E4();

// 0x80065254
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

// 0x80065364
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

// The buffer files are read to
char* lbl_804E67F4;
// The scripts' type for resources
gmType lbl_804E67F8;

int fn_800668E0();

// 0x800653E4
// Loads for a frame (true while there's more to load)
int fn_800653E4() {
    if (lbl_804E67E8->unk758 != 0) {
        if (lbl_804E67E8->unk374.fn_80069018()) {
            return 1;
        }
        return 0;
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

// 0x800654BC
// Starts the resource loader
void fn_800654BC() {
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

// 0x800656C8
Struct_80065730::~Struct_80065730() {
    fn_80066018();
}

// 0x80065730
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

// The first resource waiting in a list
static inline Struct_8006784C* fn_first(const Struct_80068FE4& list) {
    return static_cast<Struct_8006784C*>(list.unk0);
}

// 0x800657A8
// Stops the resource loader, freeing everything
void fn_800657A8() {
    while (!lbl_804E67E8->unk374.fn_80069018()) {
        Struct_8006784C* r = fn_first(lbl_804E67E8->unk374);
        r->unkC->fn_80066448(r);
        r->unk20 = 2;
        r->unkC->fn_80066498(r);
    }
    while (!lbl_804E67E8->unk37C.fn_80069018()) {
        Struct_8006784C* r = fn_first(lbl_804E67E8->unk37C);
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
    if (lbl_804E67E8 != 0) {
        delete lbl_804E67E8;
        lbl_804E67E8 = 0;
    }
}

// 0x800659F0
// Lets go of r: once nobody has it, it's kept with the unused ones (or freed, if it failed)
static void fn_800659F0(Struct_8006784C* r) {
    if (--r->unk10 == 0) {
        if (r->unk20 != 1) {
            fn_80068FC8(r);
            if (r->unk20 == 2) {
                r->unkC->fn_80065ECC(r);
                return;
            }
            r->unkC->unk34.fn_pushFront(r);
            r->unkC->unk20 -= r->unk18;
        }
        if (r->unkC->unk24 > r->unkC->unk28) {
            lbl_804E67E8->fn_80068330(r->unkC);
            while (r->unkC->unk24 > r->unkC->unk28 && r->unkC->fn_800662A8()) {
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

// 0x80065AD8
// Makes the resource with the given name, and starts it loading
Struct_8006784C* fn_80065AD8(Struct_80065730* type, const char* name,
                                    Struct_80065730* loader, int x) {
    Struct_8006784C* r = (Struct_8006784C*)fn_800959F4(sizeof(Struct_8006784C), 0);
    new (r) Struct_8006784C;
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
        if (lbl_804E67E8->unk374.unk0 == &lbl_804E67E8->unk374) {
            lbl_804E67E8->unk374.fn_pushBack(r);
        } else {
            if (lbl_804E67E8->unk750 != 0) {
                it = lbl_804E67E8->unk750->unk0;
            }
            // Before the first resource that is loaded later: those of the same type are in the order
            // of where they are on the disc
            for (; it != &lbl_804E67E8->unk374; it = it->unk0) {
                if (r->unkC->unk18 > static_cast<Struct_8006784C*>(it)->unkC->unk18) {
                    continue;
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
                break;
            }
            if (it == &lbl_804E67E8->unk374) {
                lbl_804E67E8->unk374.fn_pushBack(r);
            }
        }
    } else {
        Struct_80008A8C* it = lbl_804E67E8->unk37C.unk0;
        if (lbl_804E67E8->unk37C.unk0 == &lbl_804E67E8->unk37C) {
            lbl_804E67E8->unk37C.fn_pushBack(r);
        } else {
            // Before the first resource that is loaded later: those of the same type are in the order
            // of where they are on the disc
            for (; it != &lbl_804E67E8->unk37C; it = it->unk0) {
                if (r->unkC->unk18 > static_cast<Struct_8006784C*>(it)->unkC->unk18) {
                    continue;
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
                break;
            }
            if (it == &lbl_804E67E8->unk37C) {
                lbl_804E67E8->unk37C.fn_pushBack(r);
            }
        }
    }
    return r;
}

// 0x80065ECC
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

// 0x80066018
void Struct_80065730::fn_80066018() {
    for (Struct_80008A8C* n = unk34.unk0; n != &unk34; n = unk34.unk0) {
        fn_80065ECC(static_cast<Struct_8006784C*>(n));
    }
    for (Struct_80008A8C* n = unk2C.unk0; n != &unk2C; n = unk2C.unk0) {
        fn_80065ECC(static_cast<Struct_8006784C*>(n));
    }
}

// 0x800662A8
bool Struct_80065730::fn_800662A8() {
    if (unk34.fn_80069018()) {
        return false;
    }
    Struct_80008A8C* r = unk34.fn_80068FE4();
    fn_80065ECC(static_cast<Struct_8006784C*>(r));
    return unk34.fn_80069018() == false;
}

// 0x80066448
void Struct_80065730::fn_80066448(Struct_8006784C* r) {
    if (r == lbl_804E67E8->unk750) {
        lbl_804E67E8->unk750 = 0;
    }
    fn_80068FC8(r);
    unk3C.fn_pushBack(r);
}

// 0x80066498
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

// 0x80066864
Struct_800654BC::~Struct_800654BC() {}

// 0x800668E0
// Moves the loading on (true while there's more to do)
int fn_800668E0() {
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
                    for (int i = 0; i < 4; i++) {
                        Struct_800654BC_Slot* slot = &lbl_804E67E8->unk3A8[i];
                        if (slot->unk0 == r && !slot->unk18) {
                            slot->unk18 = true;
                            break;
                        }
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
            int i;
            Struct_800654BC_Slot* slot;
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
            return 1;
        }
    }
    if (lbl_804E67E8->unk3A4 == 0) {
        // A free slot to read the next piece to
        int i;
        Struct_800654BC_Slot* slot;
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

// 0x80067424
Struct_80065730* fn_80067424(const char* type, const char* ext, int x, int y,
                             Struct_80067424_Load load, Struct_80067424_Free free, int size) {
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

// 0x800674C8
Struct_80065730* fn_800674C8(const char* type) {
    for (unsigned int i = 0; i < lbl_804E67E8->unk0; i++) {
        if (strcmp(lbl_804E67E8->unk4[i].unk0.unk0, type) == 0) {
            return &lbl_804E67E8->unk4[i];
        }
    }
    return 0;
}

// 0x80067554
Struct_80065730* fn_80067554(int id) {
    return lbl_804E67E8->unk334[id];
}

// 0x80067568
void fn_80067568(Struct_80065730* type) {
    type->fn_80066018();
}

inline void Struct_8006784C::fn_addRef() {
    if (unk10++ == 0 && unk20 != 1) {
        fn_80068FC8(this);
        unkC->unk2C.fn_pushFront(this);
        unkC->unk20 += unk18;
    }
}

// 0x80067588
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

// 0x80067744
Struct_8006784C* fn_80067744(const char* name, Struct_80065730* type, int x) {
    Struct_8006784C* r = lbl_804E67E8->unk364.fn_80069290(Struct_8009A2A8(name));
    if (r != 0) {
        r->fn_addRef();
        return r;
    }
    return fn_80065AD8(type, name, type, x);
}

// 0x8006784C
Struct_8006784C* fn_8006784C(const char* name) {
    Struct_8006784C* r = lbl_804E67E8->unk364.fn_80069290(Struct_8009A2A8(name));
    if (r != 0 && r->unk10 < 1) {
        r = 0;
    }
    return r;
}

// 0x800678BC
Struct_8006784C* fn_800678BC(const char* name) {
    Struct_8006784C* r = lbl_804E67E8->unk364.fn_80069290(Struct_8009A2A8(name));
    if (r != 0) {
        if (r->unk10 != 0) {
            r->unk44++;
            r->fn_addRef();
        } else {
            r = 0;
        }
    }
    return r;
}

// 0x800679A8
void fn_800679A8(Struct_8006784C* r) {
    if (r->unk44 != 0) {
        r->unk44--;
        fn_800659F0(r);
    }
}

// 0x800679DC
void fn_800679DC(int x) {
    for (unsigned int i = 0; i < lbl_804E67E8->unk0; i++) {
        lbl_804E67E8->fn_80068330(&lbl_804E67E8->unk4[i]);
        while (lbl_804E67E8->unk4[i].fn_800662A8()) {
        }
    }
}

// 0x80067BCC
bool Struct_8006784C::fn_80067BCC() {
    fn_800659F0(this);
    return true;
}

// 0x80067BF0
void* Struct_8006784C::fn_80067BF0() {
    return unk14;
}

// 0x80067BF8
int Struct_8006784C::fn_80067BF8() {
    return unk20;
}

// 0x80067C00
void Struct_8006784C::fn_80067C00() {
    Struct_8009C0AC timer;
    while (unk20 == 1) {
        fn_800653E4();
        timer.fn_restart();
        while (timer.fn_elapsed() < 0.033333335f) {
        }
        fn_800B0698(timer.fn_elapsed());
    }
}

// 0x80067D4C
// Whether there's anything to load
bool fn_80067D4C() {
    return lbl_804E67E8->unk74C;
}

// 0x80067D58
// Lends out the buffer files are read to (once nothing's loading, waiting for that if asked to)
char* fn_80067D58(int* size, bool wait) {
    if (lbl_804E67E8->unk758 != 0) {
        return 0;
    }
    if (lbl_804E67E8->unk74C) {
        if (!wait) {
            return 0;
        }
        while (lbl_804E67E8->unk74C) {
            fn_800653E4();
        }
    }
    lbl_804E67E8->unk758++;
    *size = 0x100000;
    return lbl_804E67E8->unk3A8[0].unk14;
}

// 0x80067E7C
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

// 0x80067E98
// Skips n bytes of the file being loaded (false at its end)
bool fn_80067E98(unsigned int n) {
    fn_waitFrame();
    lbl_804E67E8->unk41C->unk3C += n;
    if (lbl_804E67E8->unk41C->unk3C > lbl_804E67E8->unk41C->unk34) {
        lbl_804E67E8->unk41C->unk3C = lbl_804E67E8->unk41C->unk34;
    }
    fn_releaseRead();
    return lbl_804E67E8->unk41C->unk3C < lbl_804E67E8->unk41C->unk34;
}

// 0x8006801C
unsigned int fn_8006801C(int size, void* dest) {
    fn_waitFrame();
    unsigned int done = 0;
    unsigned int left = size;
    int at = 0;
    if (lbl_804E67E8->unk41C->unk3C + size >= lbl_804E67E8->unk41C->unk34) {
        left = lbl_804E67E8->unk41C->unk34 - lbl_804E67E8->unk41C->unk3C;
    }
    while (done < left) {
        fn_releaseRead();
        Struct_800654BC_Slot* slot;
        int i;
        for (i = 0; i < 4; i++) {
            slot = &lbl_804E67E8->unk3A8[i];
            if (slot->unk0 == lbl_804E67E8->unk41C && slot->unk8 <= lbl_804E67E8->unk41C->unk3C && slot->unkC > lbl_804E67E8->unk41C->unk3C &&
                slot->unk18) {
                break;
            }
        }
        if (i < 4) {
            unsigned int n = left - done;
            unsigned int pos = lbl_804E67E8->unk41C->unk3C;
            if (pos + n >= slot->unkC) {
                n = slot->unkC - pos;
            }
            memcpy((char*)dest + at, slot->unk14 + (pos - slot->unk8), n);
            done += n;
            at += n;
            lbl_804E67E8->unk41C->unk3C += n;
            if (slot->unkC <= lbl_804E67E8->unk41C->unk3C) {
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

// 0x80068330
void Struct_800654BC::fn_80068330(Struct_80065730* type) {
    for (unsigned int i = 0; i < unk0; i++) {
        if (unk4[i].unk18 > type->unk18) {
            fn_80068330(&unk4[i]);
            while (lbl_804E67E8->unk4[i].fn_800662A8()) {
            }
        }
    }
}

// 0x80068798
// Marks the end of the queue, before what's queued next
void fn_80068798() {
    if (lbl_804E67E8->unk374.fn_80069018()) {
        return;
    }
    lbl_804E67E8->unk750 = static_cast<Struct_8006784C*>(lbl_804E67E8->unk374.fn_back());
}

// 0x800687B8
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

// 0x80068914
void fn_80068914(bool b) {
    lbl_804E67E8->unk384 = b;
}

// The scripts' resources

inline void Struct_80068920::operator delete(void* p) {
    fn_80095A24(p);
}

// 0x80068920
void Struct_80068920::fn_vt08() {
    this->~Struct_80068920();
    operator delete(this);
}

// 0x8006896C
// A resource's user object is collected: it's let go of
static void fn_8006896C(gmMachine* a_machine, gmUserObject* a_object, gmuint32 a_mark) {
    Struct_80068920* h = (Struct_80068920*)a_object->m_user;
    if (h != 0) {
        Struct_8006784C* r = fn_8006784C(h->unk4.unk0);
        if (r != 0) {
            r->fn_80067BCC();
        }
        h->fn_vt08();
    }
}

// The handle's user object (made the first time)
static inline gmUserObject* fn_userObject(Struct_80068920* h) {
    if (h->unk8 != 0) {
        return h->unk8;
    }
    h->unk8 = lbl_804E6770->AllocUserObject(h, lbl_804E67F8);
    return h->unk8;
}

// SysLoadResource(name, type): starts the resource loading, and returns it
// A new resource the scripts loaded
static inline Struct_80068920* fn_newResource() {
    Struct_80068920* h = (Struct_80068920*)fn_800959F4(sizeof(Struct_80068920), 0);
    new (h) Struct_80068920;
    return h;
}

// 0x80068A0C
static int fn_80068A0C(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    GM_CHECK_STRING_PARAM(name, 0);
    GM_CHECK_STRING_PARAM(typeName, 1);
    Struct_80068920* h = fn_newResource();
    h->unk4 = name;
    Struct_80065730* type = fn_800674C8(typeName);
    Struct_8006784C* r = 0;
    if (type != 0) {
        r = fn_80067744(name, type, 0);
    }
    if (r != 0) {
        a_thread->PushUser(fn_userObject(h));
        return GM_OK;
    }
    h->fn_vt08();
    return GM_EXCEPTION;
}

// 0x80068CA4
// Release(): lets go of the resource
static int fn_80068CA4(gmThread* a_thread) {
    Struct_80068920* h = (Struct_80068920*)a_thread->ThisUser_NoChecks();
    if (h != 0) {
        h->unk8->m_user = 0;
        Struct_8006784C* r = fn_8006784C(h->unk4.unk0);
        if (r != 0) {
            r->fn_80067BCC();
        }
        h->fn_vt08();
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x80068D74
// IsLoaded() and IsResourceValid()
static int fn_80068D74(gmThread* a_thread) {
    Struct_80068920* h = (Struct_80068920*)a_thread->ThisUser_NoChecks();
    if (h != 0) {
        Struct_8006784C* r = fn_8006784C(h->unk4.unk0);
        if (r != 0 && r->unk20 != 1) {
            a_thread->PushInt(1);
        }
        return GM_OK;
    }
    return GM_OK;
}

// 0x80068E5C
static int fn_80068E5C(gmThread* a_thread) {
    Struct_80068920* h = (Struct_80068920*)a_thread->ThisUser_NoChecks();
    if (h != 0) {
        Struct_8006784C* r = fn_8006784C(h->unk4.unk0);
        if (r != 0 && r->unk20 == 0) {
            a_thread->PushInt(1);
        }
        return GM_OK;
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

// 0x80068F44
// Registers the scripts' resource type
void fn_80068F44(gmMachine* a_machine) {
    lbl_804E67F8 = a_machine->CreateUserType("Resource");
    a_machine->RegisterUserCallbacks(lbl_804E67F8, 0, fn_8006896C, 0);
    a_machine->RegisterLibrary(lbl_804E5600, 1, 0);
    a_machine->RegisterTypeLibrary(lbl_804E67F8, lbl_803944F8, 3);
}

// The resources by name
