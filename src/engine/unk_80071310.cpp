// The file name is made up (the original's isn't known).
// Starting RenderWare up (its memory functions, its plugins, the video mode) and shutting it down,
// then the sound system: loading a bank of sounds into sound memory (the long ones are streamed
// from disc through two buffers each), playing them on the DSP's voices (pairs of voices for
// stereo sounds), fading them, placing them around the listener (volume by distance, pan by angle,
// pitch by speed), pausing and resuming them, and moving the voices and streams on from the DSP's
// callback. The names are made up.
// NON-MATCHING: register numbering and scheduling in fn_vt7C, fn_800739E8, fn_800744F8 and the
// constructor; fn_80074964's loop and the order of fn_vt18's clamp.
#include "engine/unk_80071310.h"
#include "engine/unk_8009597C.h"
#include "engine/unk_80098F50.h"
#include "dolphin/os.h"
#include "dolphin/ai.h"
#include "dolphin/mix.h"
#include "dolphin/vi.h"
#include "dolphin/gx.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

inline Struct_80007C74::Struct_80007C74() {}

// RenderWare (only the parts used)
struct RwMemoryFunctions {
    void* (*rwmalloc)(unsigned int size);
    void (*rwfree)(void* p);
    void* (*rwrealloc)(void* p, unsigned int size);
    void* (*rwcalloc)(unsigned int n, unsigned int size);
};
struct RwVideoMode {
    int width;
    int height;
    int depth;
    int flags;
    int refRate;
    int format;
};
struct RwGameCubeDisplay {
    GXRenderModeObj* unk0;
    int unk4;
    int unk8;
};
struct RwEngineOpenParams {
    void* displayID;
};

extern "C" {
int fn_8030D38C(const RwMemoryFunctions* memory, int x, int arena);
void fn_8030D33C();
int RwResourcesSetArenaSize(int size);
void RxGameCubePreInstanceSetOptimize(int on);
int RwEngineOpen(RwEngineOpenParams* params);
RwVideoMode* RwEngineGetVideoModeInfo(RwVideoMode* mode, int i);
int RwEngineStart();
int RwEngineStop();
int RwEngineClose();
void fn_80307150();
int RpWorldPluginAttach();
int fn_803294C8();
int RpHAnimPluginAttach();
int RpSkinPluginAttach();
int RpMatFXPluginAttach();
int fn_8034E974();
int fn_80336708();
int fn_8037C724();
int fn_8034F710();
int fn_8037F318();
int RpPTankPluginAttach();
int fn_80342C1C();
int fn_80336EB0();
}

// Registers the game's RenderWare plugins
void fn_800AFA74(int a, int b, int c, int d);
// The heap: allocates, frees and resizes
void* fn_800B50C0(void* heap, unsigned long size, int flags);
void fn_800B5974(void* heap, void* p);
void* fn_800B576C(void* heap, void* p, unsigned int size, int flags);
// Whether the disc is busy
bool fn_800B0690();
// The disc's entry number of a file
int fn_800A0358(const char* name);

extern void* lbl_804E68D8;

// The flags the heap gives RenderWare its memory with
int lbl_804E6818;
// The sound system
static Struct_80071684* lbl_804E6820;
// A block of silence (copied to sound memory at the end of a stream)
static void* lbl_804E6824;
// Waiting for a copy to sound memory
static OSThreadQueue lbl_804E6828;
static volatile bool lbl_804E6830;

// The screen's size
int lbl_804E5628 = 640;
int lbl_804E562C = 480;
RwVideoMode lbl_804AFDC8;

// The limits of a sound's values
float lbl_804E5630 = 0.0f;
float lbl_804E5634 = 1.0f;
float lbl_804E5638 = 0.0f;
float lbl_804E563C = 1.0f;
float lbl_804E5640 = 0.0f;
float lbl_804E5644 = 1.0f;
float lbl_804E5648 = 0.0f;
float lbl_804E564C = 1.0f;

void* fn_80071568(unsigned int size) {
    return fn_800B50C0(lbl_804E68D8, size, lbl_804E6818);
}

void fn_80071594(void* p) {
    fn_800B5974(lbl_804E68D8, p);
}

void* fn_800715BC(void* p, unsigned int size) {
    return fn_800B576C(lbl_804E68D8, p, size, 0);
}

void* fn_800715F0(unsigned int n, unsigned int size) {
    void* p = fn_800B50C0(lbl_804E68D8, n * size, 0);
    if (p != 0) {
        memset(p, 0, n * size);
    }
    return p;
}

RwMemoryFunctions lbl_803947A8 = {fn_80071568, fn_80071594, fn_800715BC, fn_800715F0};

// Attaches the plugins
static bool fn_800713FC();

bool fn_80071310() {
    // NON-MATCHING: register allocation, stack layout
    if (!fn_8030D38C(&lbl_803947A8, 0, 0x40000)) {
        return false;
    }
    RwResourcesSetArenaSize(0x40000);
    RxGameCubePreInstanceSetOptimize(0);
    if (!fn_800713FC()) {
        return false;
    }
    RwGameCubeDisplay display;
    RwEngineOpenParams params;
    params.displayID = &display;
    display.unk0 = &GXNtsc480IntDf;
    display.unk4 = 0;
    display.unk8 = 0x40000;
    if (!RwEngineOpen(&params)) {
        fn_8030D33C();
        return false;
    }
    RwEngineGetVideoModeInfo(&lbl_804AFDC8, 0);
    lbl_804E5628 = lbl_804AFDC8.width;
    lbl_804E562C = lbl_804AFDC8.height;
    if (!RwEngineStart()) {
        RwEngineClose();
        fn_8030D33C();
        return false;
    }
    return true;
}

// Attaches the plugins
static bool fn_800713FC() {
    // NON-MATCHING: branch layout (1 fewer instruction than the original)
    if (!RpWorldPluginAttach()) {
        return false;
    }
    if (!fn_803294C8()) {
        return false;
    }
    if (!RpHAnimPluginAttach()) {
        return false;
    }
    if (!RpSkinPluginAttach()) {
        return false;
    }
    if (!RpMatFXPluginAttach()) {
        return false;
    }
    if (!fn_8034E974()) {
        return false;
    }
    if (!fn_80336708()) {
        return false;
    }
    if (!fn_8037C724()) {
        return false;
    }
    if (!fn_8034F710()) {
        return false;
    }
    if (!fn_8037F318()) {
        return false;
    }
    if (!RpPTankPluginAttach()) {
        return false;
    }
    if (!fn_80342C1C()) {
        return false;
    }
    if (!fn_80336EB0()) {
        return false;
    }
    fn_800AFA74(0xCAFE30, 0xCAFE40, 0xCAFE45, 0);
    return true;
}

void fn_8007153C() {
    fn_80307150();
    RwEngineStop();
    RwEngineClose();
    fn_8030D33C();
}

// The DSP's callback: moves the voices and the streams on
static void fn_8007164C() {
    if (lbl_804E6820 != 0) {
        lbl_804E6820->fn_800744F8();
        lbl_804E6820->fn_80073530();
    }
    MIXUpdateSettings();
}

// Hashes and compares the sounds' names
static unsigned int fn_80074964(const void* key);
static int fn_80074944(const void* a, const void* b);
static void fn_800743E4(void* p);

Struct_80071684::Struct_80071684() : unk3A8(0x80, fn_80074964, fn_80074944) {
    // NON-MATCHING: register moves; register allocation (1 fewer instruction than the original)
    unk380 = 0;
    lbl_804E6820 = this;
    for (int i = 0; i < 64; i++) {
        unk20[i].unk0 = 0;
        unk20[i].unk4 = 0;
        unk20[i].unk8 = 0;
    }
    unk4 = 1.0f;
    unk8 = 1.0f;
    unkC = 1.0f;
    unk10 = 6.0f;
    unk14 = 1.0f;
    unk18 = true;
    unk3C8 = -1;
    unk394 = 0;
    unk39C = 0;
    unk3A4 = 0;
    unk398 = 0;
    unk3A0 = 0;
    unk1C = 0;
    lbl_804E6824 = fn_800959F4(0x4000, 0);
    memset(lbl_804E6824, 0, 0x4000);
    fn_80073454();
    fn_vt78();
    AIInit(0);
    ARInit(0, 0);
    ARQInit();
    fn_800719A0();
    AXInit();
    MIXInit();
    AXRegisterCallback(fn_8007164C);
}

Struct_80071684::~Struct_80071684() {
    // NON-MATCHING: integer arithmetic, branch layout (2 fewer instructions than the original)
    fn_vt10();
    free(unk3CC);
    fn_80095A24(lbl_804E6824);
    lbl_804E6824 = 0;
    AXRegisterCallback(0);
    MIXQuit();
    AXQuit();
    ARQReset();
    ARReset();
    AIReset();
    if (lbl_804E6820 == this) {
        lbl_804E6820 = 0;
    }
}

// A copy to sound memory finished
static void fn_80071974(u32 request) {
    lbl_804E6830 = true;
    OSWakeupThread(&lbl_804E6828);
}

// Copies size bytes to sound memory at dest, and waits for it
static inline void fn_copyToSoundMemory(ARQRequest* r, u32 source, u32 dest, u32 size) {
    BOOL level = OSDisableInterrupts();
    lbl_804E6830 = false;
    ARQPostRequest(r, 0, 0, 1, source, dest, size, fn_80071974);
    while (!lbl_804E6830) {
        OSSleepThread(&lbl_804E6828);
    }
    OSRestoreInterrupts(level);
}

void Struct_80071684::fn_800719A0() {
    // NON-MATCHING: instruction order; register allocation
    ARQRequest r;
    unsigned char buf[0x1000 + 0x1F];
    unsigned char* zero = (unsigned char*)(((u32)buf + 0x1F) & ~0x1F);
    unk3C4 = 0x1800002;
    memset(zero, 0, 0x1000);
    DCStoreRange(zero, 0x1000);
    fn_copyToSoundMemory(&r, (u32)zero, 0xC00000, 0x1000);
}

// The header of a bank of sounds
struct Struct_80071A4C_Header {
    unsigned int unk0;
    unsigned int unk4;
    unsigned int unk8;
    unsigned int unkC;
    unsigned int unk10;
    unsigned int unk14;
    unsigned int unk18;
};

bool Struct_80071684::fn_vt0C(const char* name) {
    // NON-MATCHING: register allocation
    fn_vt10();
    Struct_80099910 file;
    if (!file.fn_800999C8(name, true)) {
        return false;
    }
    unsigned int start = file.unk14;
    Struct_8009A2A8 archive(fn_800996DC(name));
    unk3C8 = fn_800A0358(archive.unk0);
    Struct_80071A4C_Header h;
    if (file.fn_vt18(&h, sizeof(h)) != sizeof(h)) {
        return false;
    }
    if (h.unk0 != 'gcsp') {
        return false;
    }
    unk394 = fn_800959F4(h.unk4, 0);
    if (file.fn_vt18(unk394, h.unk4 - sizeof(h)) != h.unk4 - sizeof(h)) {
        fn_vt10();
        return false;
    }
    unk39C = (Struct_80071684_Sound*)unk394;
    unk3A4 = (Struct_80071684_Name*)(unk39C + h.unk14);
    char* strings = (char*)(unk3A4 + h.unk18);
    unsigned int size = h.unk10 - h.unkC;
    if (size > 0x3CF000) {
        fn_vt10();
        return false;
    }
    if (size != 0) {
        file.fn_vtC(h.unkC, 0);
        void* buf = malloc(size + 0x20);
        if (buf != 0) {
            u32 aligned = ((u32)buf + 0x1F) & ~0x1F;
            if (file.fn_vt18((void*)aligned, size) == size) {
                ARQRequest r;
                fn_copyToSoundMemory(&r, aligned, 0xC31000, size);
            } else {
                free(buf);
                fn_vt10();
                return false;
            }
            free(buf);
        } else {
            fn_vt10();
            return false;
        }
    }
    for (unsigned int i = 0; i < h.unk14; i++) {
        Struct_80071684_Sound* s = &unk39C[i];
        if (s->unk8 & 1) {
            s->unk0 += start;
        } else {
            s->unk0 = ((s->unk0 + 0xC31000) - h.unkC) * 2 + 2;
        }
    }
    for (int i = 0; i < 6; i++) {
        for (int j = 0; j < 2; j++) {
            Struct_80071684_Buffer* b = &unk3D0[i].unk44[j];
            DVDFastOpen(unk3C8, &b->unk4);
            b->unk4.cb.userData = &b->unk0;
            b->unk40 = true;
        }
    }
    for (unsigned int i = 0; i < h.unk18; i++) {
        Struct_80071684_Name* n = &unk3A4[i];
        n->unk0 = strings + (unsigned int)n->unk0;
        unk3A8.fn_800939BC((void*)n->unk0, n, false);
    }
    unk398 = h.unk14;
    unk3A0 = h.unk18;
    return true;
}

void Struct_80071684::fn_vt10() {
    fn_vtA0(true);
    for (int i = 0; i < 6; i++) {
        if (unk3D0[i].unk0 == 1) {
            unk3D0[i].fn_800738EC();
        }
    }
    for (int i = 0; i < 0x78 && fn_8007397C() != 0; i++) {
        VIWaitForRetrace();
    }
    for (int i = 0; i < 6; i++) {
        for (int j = 0; j < 2; j++) {
            Struct_80071684_Buffer* b = &unk3D0[i].unk44[j];
            if (b->unk40) {
                DVDClose(&b->unk4);
                b->unk40 = false;
            }
        }
    }
    unk3A8.fn_80093910();
    if (unk394 != 0) {
        fn_80095A24(unk394);
        unk394 = 0;
        unk39C = 0;
        unk3A4 = 0;
        unk398 = 0;
        unk3A0 = 0;
    }
    unk14 = 1.0f;
}

bool Struct_80071684::fn_vt14(const char* name, unsigned int* flags, float* min, float* max,
                              float* length, float* volume, float* pitch) {
    Struct_8009A2A8 key(name);
    key.fn_8009AE88();
    Struct_80071684_Name* n = (Struct_80071684_Name*)unk3A8.fn_80093B94(key.unk0);
    if (n == 0) {
        return false;
    }
    Struct_80071684_Sound* s = &unk39C[n->unk4];
    if (s == 0) {
        return false;
    }
    if (flags != 0) {
        *flags = s->unk8 | n->unk8;
    }
    if (min != 0) {
        *min = (n->unk8 & 0x10) ? n->unk14 : 0.0f;
    }
    if (max != 0) {
        *max = (n->unk8 & 0x10) ? n->unk18 : 0.0f;
    }
    if (length != 0) {
        *length = s->unkC / 22050.0f;
    }
    if (volume != 0) {
        *volume = n->unkC;
    }
    if (pitch != 0) {
        *pitch = n->unk10;
    }
    return true;
}

Struct_80071684_Playing* Struct_80071684::fn_vt18(const char* name, Struct_80071684_Callback cb,
                                                  void* data, float fade) {
    // NON-MATCHING: register moves; register allocation (integer and float) (2 more instructions than the original)
    Struct_8009A2A8 key(name);
    key.fn_8009AE88();
    Struct_80071684_Name* n = (Struct_80071684_Name*)unk3A8.fn_80093B94(key.unk0);
    if (n == 0) {
        return 0;
    }
    if (&unk39C[n->unk4] == 0) {
        return 0;
    }
    float pan;
    if ((n->unk8 >> 4) & 1) {
        pan = 0.5f;
    } else {
        pan = fn_clamp(n->unk14, lbl_804E5630, lbl_804E5634);
    }
    Struct_80071684_Handle* h = fn_800739E8(pan, &unk39C[n->unk4], false);
    if (h == 0) {
        return 0;
    }
    Struct_80071684_Playing* s =
        (Struct_80071684_Playing*)fn_800959F4(sizeof(Struct_80071684_Playing), 0);
    s->unk4 = h;
    s->unk10.x = 0.0f;
    s->unk10.y = 0.0f;
    s->unk10.z = 0.0f;
    s->unk1C = 0;
    s->unk20.x = 0.0f;
    s->unk20.y = 0.0f;
    s->unk20.z = 0.0f;
    s->unk2C = 0;
    s->unk30 = 0.0f;
    s->unk34 = 1.0f;
    s->unk38 = unk14;
    s->unk40 = pan;
    s->unk3C = 1.0f;
    s->unk44 = 0.0f;
    s->unk61 = (h->unk0->unk8 >> 2) & 1;
    if (n->unk8 & 0x10) {
        s->unk48 = n->unk14;
        s->unk4C = n->unk18;
    } else {
        s->unk48 = 0.0f;
        s->unk4C = 0.0f;
    }
    s->unk5B = (n->unk8 >> 4) & 1;
    s->unk5A = (n->unk8 >> 5) & 1;
    if (h->unk4 != 0) {
        h->unk4->unk40 = s;
        s->unk63 = true;
        s->unk62 = true;
        s->unk64 = false;
    } else {
        s->unk63 = true;
        s->unk62 = false;
        s->unk64 = true;
    }
    s->unk5C = true;
    s->unk5F = false;
    s->unk60 = false;
    s->unk5E = false;
    if (fade >= 0.1f) {
        s->unk50 = 0.0f;
        s->unk5D = true;
        s->unk54 = 1.0f / fade;
    } else {
        s->unk5D = false;
        s->unk50 = 1.0f;
        s->unk54 = 0.0f;
    }
    s->unk8 = cb;
    s->unkC = data;
    s->unk58 = 0xFFFF;
    s->unk0 = unk1C;
    unk1C = s;
    return s;
}

void Struct_80071684::fn_vt1C(Struct_80071684_Playing* s, float fade) {
    if (s->unk4 == 0) {
        return;
    }
    if (fade >= 0.1f) {
        s->unk5D = false;
        s->unk5E = true;
        s->unk54 = 1.0f / fade;
    } else {
        s->unk4->fn_80073F38();
        s->unk4 = 0;
    }
}

void Struct_80071684::fn_vt20(Struct_80071684_Playing* s) {
    // NON-MATCHING: branch layout (1 fewer instruction than the original)
    if (s->unk4 != 0 && !s->unk5F) {
        s->unk5F = true;
        if (!s->unk63) {
            s->unk4->fn_80074020();
        }
        if (s->unk8 != 0) {
            s->unk8(s, s->unkC, 1);
        }
    }
}

void Struct_80071684::fn_vt24(Struct_80071684_Playing* s) {
    // NON-MATCHING: branch layout (1 fewer instruction than the original)
    if (s->unk4 != 0 && s->unk5F) {
        s->unk5F = false;
        if (!s->unk63) {
            s->unk4->fn_80074074();
        }
        if (s->unk8 != 0) {
            s->unk8(s, s->unkC, 2);
        }
    }
}

void Struct_80071684::fn_vt28(Struct_80071684_Playing* s) {
    s->unk8 = 0;
}

void Struct_80071684::fn_vt2C(Struct_80071684_Playing* s, float v) {
    s->unk30 = v;
    s->unk58 |= 1;
}

void Struct_80071684::fn_vt30(Struct_80071684_Playing* s, float v) {
    s->unk34 = fn_clamp(v, lbl_804E5638, lbl_804E563C);
    s->unk58 |= 2;
}

void Struct_80071684::fn_vt34(Struct_80071684_Playing* s, float v) {
    s->unk38 = fn_clamp(v, lbl_804E5640, lbl_804E5644);
    s->unk58 |= 2;
}

void Struct_80071684::fn_vt38(Struct_80071684_Playing* s, const Struct_80007C74* p) {
    s->unk5B = true;
    s->unk10 = *p;
}

void Struct_80071684::fn_vt3C(Struct_80071684_Playing* s, const Struct_80007C74* p) {
    s->unk1C = p;
    if (p == 0) {
        s->unk5B = false;
        return;
    }
    s->unk5B = true;
}

void Struct_80071684::fn_vt40(Struct_80071684_Playing* s) {
    s->unk5B = false;
    s->unk1C = 0;
}

bool Struct_80071684::fn_vt44(Struct_80071684_Playing* s) {
    return s->unk5B;
}

void Struct_80071684::fn_vt48(Struct_80071684_Playing* s, const Struct_80007C74* v) {
    s->unk5A = true;
    s->unk20 = *v;
}

void Struct_80071684::fn_vt4C(Struct_80071684_Playing* s, const Struct_80007C74* v) {
    s->unk2C = v;
    if (v == 0) {
        s->unk5A = false;
        return;
    }
    s->unk5A = true;
}

void Struct_80071684::fn_vt50(Struct_80071684_Playing* s) {
    s->unk5A = false;
    s->unk2C = 0;
}

bool Struct_80071684::fn_vt54(Struct_80071684_Playing* s) {
    return s->unk5A;
}

// (Reverb isn't done: only the test of the sound's flag is left)
void Struct_80071684::fn_vt58(Struct_80071684_Playing* s, int x, float a, float b, float c) {
    if (s->unk62) {
        return;
    }
}

bool Struct_80071684::fn_vt5C(Struct_80071684_Playing* s) {
    return s->unk5C;
}

void Struct_80071684::fn_vt78() {
    unk340.unk0.x = 1.0f;
    unk340.unk10.x = 0.0f;
    unk340.unk20.x = 0.0f;
    unk340.unk30.x = 0.0f;
    unk340.unk0.y = 0.0f;
    unk340.unk10.y = 1.0f;
    unk340.unk20.y = 0.0f;
    unk340.unk30.y = 0.0f;
    unk340.unk0.z = 0.0f;
    unk340.unk10.z = 0.0f;
    unk340.unk20.z = 1.0f;
    unk340.unk30.z = 0.0f;
    unk340.unkC = 0;
    unk340.unk1C = 0;
    unk340.unk2C = 0;
    unk340.unk3C = 0;
    unk320.x = 0.0f;
    unk320.y = 0.0f;
    unk320.z = 0.0f;
    unk330.x = 0.0f;
    unk330.y = 0.0f;
    unk330.z = 0.0f;
    unk380 = 0;
    unk32C = 0;
    unk33C = 0;
}

void Struct_80071684::fn_vt60(const RwV3d* p) {
    unk320 = *p;
}

void Struct_80071684::fn_vt64(const RwV3d* p) {
    unk32C = p;
}

void Struct_80071684::fn_vt68(const RwV3d* v) {
    unk330 = *v;
}

void Struct_80071684::fn_vt6C(const RwV3d* v) {
    unk33C = v;
}

void Struct_80071684::fn_vt70(const Struct_80007BC8* m) {
    unk340 = *m;
    fn_80094788(&unk340);
}

void Struct_80071684::fn_vt74(const Struct_80007BC8* m) {
    unk380 = m;
}

// The distance between two points
static inline float fn_distance(const Struct_80007C74& a, const Struct_80007C74& b) {
    float dy = a.y - b.y;
    float dx = a.x - b.x;
    float dz = a.z - b.z;
    return sqrtf(dz * dz + dx * dx + dy * dy);
}

void Struct_80071684::fn_vt7C(float dt) {
    // NON-MATCHING: float loads and stores, register moves, branch layout; register allocation (integer and float), stack layout (2 fewer instructions than the original)
    // (Through a reference, as Struct_80007C74's operator= does)
    if (unk32C != 0) {
        const RwV3d& p = *unk32C;
        unk320.x = p.x;
        unk320.y = p.y;
        unk320.z = p.z;
    }
    if (unk33C != 0) {
        const RwV3d& v = *unk33C;
        unk330.x = v.x;
        unk330.y = v.y;
        unk330.z = v.z;
    }
    const Struct_80007BC8* m = unk380;
    if (m != 0) {
        unk340.unk0.x = m->unk0.x;
        unk340.unk10.x = m->unk10.x;
        unk340.unk20.x = m->unk20.x;
        unk340.unk30.x = m->unk30.x;
        unk340.unk0.y = m->unk0.y;
        unk340.unk10.y = m->unk10.y;
        unk340.unk20.y = m->unk20.y;
        unk340.unk30.y = m->unk30.y;
        unk340.unk0.z = m->unk0.z;
        unk340.unk10.z = m->unk10.z;
        unk340.unk20.z = m->unk20.z;
        unk340.unk30.z = m->unk30.z;
        fn_80094788(&unk340);
    }
    for (Struct_80071684_Playing* s = unk1C; s != 0; s = s->unk0) {
        Struct_80071684_Handle* h = s->unk4;
        if (h == 0) {
            continue;
        }
        if (h->unk8 == 0) {
            if (s->unk62 && (h->unk0->unk8 & 8)) {
                Struct_80071684_Sound* sound = h->unk0;
                h->fn_80073F38();
                s->unk4 = fn_800739E8(s->unk40, sound, s->unk5B);
                s->unk63 = true;
                s->unk58 = 0xFFFF;
            } else {
                h->fn_80073F38();
                s->unk4 = 0;
            }
        } else if (s->unk63 && h->fn_80074370()) {
            if (!s->unk5F) {
                s->unk63 = false;
                s->unk4->fn_80074074();
            }
            if (!s->unk64 && s->unk8 != 0) {
                s->unk8(s, s->unkC, 3);
            }
            s->unk64 = true;
        }
        if (s->unk4 == 0) {
            continue;
        }
        if (s->unk5B) {
            s->unk58 |= 2;
            if (s->unk1C != 0) {
                s->unk10 = *s->unk1C;
            }
        }
        if (s->unk5A) {
            s->unk58 |= 1;
            if (s->unk2C != 0) {
                s->unk20 = *s->unk2C;
            }
        }
        if (s->unk5D) {
            s->unk50 = dt * s->unk54 + s->unk50;
            if (s->unk50 >= 1.0f) {
                s->unk5D = false;
                s->unk50 = 1.0f;
            }
            s->unk58 |= 2;
        } else if (s->unk5E) {
            s->unk50 = -(dt * s->unk54 - s->unk50);
            if (s->unk50 <= 0.0f) {
                s->unk5E = false;
                s->unk50 = 0.0f;
                s->unk4->fn_80073F38();
                s->unk4 = 0;
                continue;
            }
            s->unk58 |= 2;
        }
        if (s->unk58 & 2) {
            s->unk3C = s->unk34 * s->unk38 * s->unk50;
            if (s->unk5B) {
                s->unk40 = 0.5f;
                float dx = s->unk10.x - unk320.x;
                float dy = s->unk10.y - unk320.y;
                float dz = s->unk10.z - unk320.z;
                float d = sqrtf(dx * dx + dy * dy + dz * dz);
                if (d > s->unk4C) {
                    s->unk5C = false;
                    s->unk3C = 0.0f;
                } else {
                    s->unk5C = true;
                    if (d > s->unk48) {
                        s->unk3C *= 1.0f - (d - s->unk48) / (s->unk4C - s->unk48);
                    }
                    if (unk18) {
                        float side = dz * unk340.unk20.x + (dx * unk340.unk0.x + dy * unk340.unk10.x);
                        float front = dz * unk340.unk20.z + (dx * unk340.unk0.z + dy * unk340.unk10.z);
                        if (fabsf(side) > 0.01f) {
                            float a = atan2(side, fabsf(front));
                            float pan = -sin(a);
                            if (d < unk10) {
                                pan *= d / unk10;
                            }
                            s->unk40 = 0.5f * pan + 0.5f;
                        }
                        s->unk4->fn_800740C8(s->unk40);
                    }
                }
            }
            if (s->unk61) {
                s->unk3C *= unk4;
            } else {
                s->unk3C *= unk8;
            }
            s->unk4->fn_800741F4(s->unk3C);
        }
        if (s->unk58 & 1) {
            s->unk44 = s->unk30;
            if (s->unk5A) {
                float speed;
                if (s->unk5B) {
                    float dx = s->unk10.x - unk320.x;
                    float dy = s->unk10.y - unk320.y;
                    float dz = s->unk10.z - unk320.z;
                    speed = 0.0f;
                    if (fabsf(dx) > 0.001f || fabsf(dz) > 0.001f) {
                        float d = sqrtf(dy * dy + dx * dx + dz * dz);
                        float nx = 0.0f;
                        float ny = 0.0f;
                        float nz = 0.0f;
                        if (0.0f != d) {
                            float inv = 1.0f / d;
                            nx = dx * inv;
                            ny = dy * inv;
                            nz = dz * inv;
                        }
                        speed = -1.0f * ((s->unk20.z - unk330.z) * nz +
                                         ((s->unk20.x - unk330.x) * nx + (s->unk20.y - unk330.y) * ny));
                    }
                } else {
                    Struct_80007C74 v = s->unk20 - unk330;
                    speed = sqrtf(v.fn_lengthSq());
                }
                s->unk44 = 0.033f * (speed * unkC) + s->unk44;
            }
            s->unk4->fn_800742C8(s->unk44);
        }
        s->unk58 = 0;
    }
    // Takes the sounds that stopped off the list (telling their callbacks)
    Struct_80071684_Playing* s = unk1C;
    unk1C = 0;
    Struct_80071684_Playing* done = 0;
    while (s != 0) {
        Struct_80071684_Playing* next = s->unk0;
        if (s->unk4 == 0) {
            s->unk0 = done;
            done = s;
        } else {
            s->unk0 = unk1C;
            unk1C = s;
        }
        s = next;
    }
    while (done != 0) {
        Struct_80071684_Playing* next = done->unk0;
        if (done->unk8 != 0) {
            done->unk8(done, done->unkC, 0);
        }
        fn_80095A24(done);
        done = next;
    }
}

// A volume kept between 0 and 1
static inline float fn_unit(float x) {
    if (x > 1.0f) {
        x = 1.0f;
    } else if (x < 0.0f) {
        x = 0.0f;
    }
    return x;
}

void Struct_80071684::fn_vt80(float v) {
    unk8 = fn_unit(v);
    for (Struct_80071684_Playing* s = unk1C; s != 0; s = s->unk0) {
        if (!s->unk61) {
            s->unk58 |= 2;
        }
    }
}

void Struct_80071684::fn_vt84(float v) {
    unk4 = fn_unit(v);
    for (Struct_80071684_Playing* s = unk1C; s != 0; s = s->unk0) {
        if (s->unk61) {
            s->unk58 |= 2;
        }
    }
}

float Struct_80071684::fn_vt88() {
    return unk8;
}

float Struct_80071684::fn_vt8C() {
    return unk4;
}

void Struct_80071684::fn_vt90(float v) {
    unkC = v;
}

void Struct_80071684::fn_vt94(float v) {
    unk10 = v;
}

void Struct_80071684::fn_vtA0(bool wait) {
    for (Struct_80071684_Playing* s = unk1C; s != 0; s = s->unk0) {
        fn_vt1C(s, 0.0f);
    }
    if (wait) {
        while (unk1C != 0) {
            fn_vt7C(0.0f);
        }
    }
}

void Struct_80071684::fn_vt98() {
    for (Struct_80071684_Playing* s = unk1C; s != 0; s = s->unk0) {
        if (s->unk5F) {
            s->unk60 = true;
        } else {
            s->unk60 = false;
            fn_vt20(s);
        }
    }
}

void Struct_80071684::fn_vt9C() {
    for (Struct_80071684_Playing* s = unk1C; s != 0; s = s->unk0) {
        if (!s->unk60) {
            fn_vt24(s);
        }
    }
}

void Struct_80071684::fn_vtA4(float v) {
    float pitch = fn_clamp(v, lbl_804E5648, lbl_804E564C);
    unk14 = pitch;
    for (Struct_80071684_Playing* s = unk1C; s != 0; s = s->unk0) {
        s->unk38 = pitch;
        s->unk58 |= 2;
    }
}

bool Struct_80071684::fn_vtA8() {
    return unk18;
}

void Struct_80071684::fn_vtAC(bool stereo) {
    if (unk18 == stereo) {
        return;
    }
    unk18 = stereo;
    for (Struct_80071684_Playing* s = unk1C; s != 0; s = s->unk0) {
        s->unk58 |= 2;
        if (s->unk5B) {
            s->unk4->fn_800740C8(0.5f);
        } else {
            if (unk18) {
                if (s->unk4->unk0->unk8 & 2) {
                    s->unk4->fn_80074168();
                } else {
                    s->unk4->fn_800740C8(s->unk40);
                }
            } else {
                s->unk4->fn_800740C8(0.5f);
            }
        }
    }
}

void Struct_80071684::fn_80073454() {
    // NON-MATCHING: register moves, integer arithmetic; register allocation
    unk3CC = malloc(0x30020);
    u32 buf = ((u32)unk3CC + 0x1F) & ~0x1F;
    u32 aram = 0xC01000;
    Struct_80071684_Stream* st = unk3D0;
    for (int i = 0; i < 6; i++, st++) {
        st->unk40 = 0;
        st->unk0 = 0;
        st->unk30 = buf;
        st->unk34 = aram;
        st->unk44[0].unk40 = false;
        st->unk44[1].unk40 = false;
        buf += 0x8000;
        aram += 0x8000;
    }
}

void Struct_80071684::fn_80073530() {
    for (int i = 0; i < 6; i++) {
        if (unk3D0[i].unk0 != 0) {
            unk3D0[i].fn_80073704();
        }
    }
}

// A read from disc finished (or failed)
static void fn_80073588(s32 result, DVDFileInfo* info) {
    // NON-MATCHING: comparisons
    BOOL level = OSDisableInterrupts();
    int* state = (int*)info->cb.userData;
    if (*state == 2) {
        if (result >= 0) {
            *state = 1;
        } else if (result == -1) {
            *state = 0;
        } else if (result == -3) {
            *state = 0;
        }
    }
    OSRestoreInterrupts(level);
}

// A copy of a stream's buffer to sound memory finished
static void fn_8007360C(u32 request) {
    // NON-MATCHING: loads and stores, integer arithmetic; register allocation (1 fewer instruction than the original)
    BOOL level = OSDisableInterrupts();
    Struct_80071684_Stream* st = (Struct_80071684_Stream*)((ARQRequest*)request)->owner;
    int i = st->unk4 % 2;
    if (st->unk44[i].unk0 != 3) {
        OSRestoreInterrupts(level);
        return;
    }
    if (i == 0 && st->unk3C != 0 && st->unk3C->unk8 != 0) {
        AXPBADPCMLOOP loop;
        loop.loop_pred_scale = *(unsigned char*)st->unk30;
        loop.loop_yn1 = 0;
        loop.loop_yn2 = 0;
        AXSetVoiceAdpcmLoop(st->unk3C->unk8->unk4, &loop);
    }
    st->unkCC[st->unk4 % 2] = st->unk4;
    st->unk44[i].unk0 = 0;
    st->unk4++;
    OSRestoreInterrupts(level);
}

void Struct_80071684_Stream::fn_80073704() {
    if (unk0 == 2) {
        if ((unsigned int)unk44[0].unk0 <= 1 && (unsigned int)unk44[1].unk0 <= 1) {
            unk0 = 0;
        }
        return;
    }
    for (int j = 0; j < 2; j++) {
        int n = j + unk4;
        int i = n % 2;
        Struct_80071684_Buffer* b = &unk44[i];
        switch (b->unk0) {
        case 0:
            if (n * 0x4000 >= unk38->unk4) {
                if (j != 0) {
                    return;
                }
                if (unk4 >= unk8 + 2) {
                    return;
                }
                ARQPostRequest(&unk10, (u32)this, 0, 1, (u32)lbl_804E6824,
                               unk34 + (unk4 % 2) * 0x4000, 0x4000, fn_8007360C);
                b->unk0 = 3;
                return;
            }
            if (!DVDReadAsyncPrio(&b->unk4, (void*)(unk30 + i * 0x4000), 0x4000,
                                  unk38->unk0 + n * 0x4000, fn_80073588, 1)) {
                return;
            }
            b->unk0 = 2;
            return;
        case 1:
            if (j > 0) {
                break;
            }
            if (unk4 >= unk8 + 2) {
                break;
            }
            ARQPostRequest(&unk10, (u32)this, 0, 1, unk30 + i * 0x4000, unk34 + (unk4 % 2) * 0x4000,
                           0x4000, fn_8007360C);
            b->unk0 = 3;
            break;
        case 2:
            break;
        }
    }
}

void Struct_80071684_Stream::fn_800738EC() {
    if (unk0 != 1) {
        return;
    }
    BOOL level = OSDisableInterrupts();
    bool busy = fn_800B0690();
    unk3C = 0;
    unk0 = 2;
    unk40 = 0;
    for (int i = 0; i < 2; i++) {
        if (unk44[i].unk0 == 2 && !busy) {
            DVDCancel(&unk44[i].unk4.cb);
        }
        unk44[i].unk0 = 0;
    }
    OSRestoreInterrupts(level);
}

int Struct_80071684::fn_8007397C() {
    int n = 0;
    for (int i = 0; i < 6; i++) {
        if (unk3D0[i].unk0 != 0) {
            n++;
        }
    }
    return n;
}

Struct_80071684_Handle* Struct_80071684::fn_800739E8(float v, Struct_80071684_Sound* sound, bool pair) {
    // NON-MATCHING: register moves, loads and stores, integer arithmetic, branch layout; register allocation (integer and float) (3 fewer instructions than the original)
    unsigned int flags = sound->unk8;
    Struct_80071684_Handle* with = 0;
    Struct_80071684_Stream* st = 0;
    AXVPB* voice;
    if (flags & 1) {
        if (flags & 2) {
            Struct_80071684_Sound* next = sound + 1;
            if (next >= &unk39C[unk398] || (~next->unk8 & 0x400) != 0 || sound->unk4 != next->unk4 ||
                (flags | 0x400) != (next->unk8 | 2)) {
                sound->unk8 &= ~2;
            } else {
                with = fn_800739E8(0.5f, next, false);
                if (with == 0) {
                    return 0;
                }
            }
        }
        for (int i = 0; i < 6; i++) {
            if (unk3D0[i].unk0 == 0) {
                st = &unk3D0[i];
                BOOL level = OSDisableInterrupts();
                st->unk40 = 0;
                st->unk0 = 1;
                st->unk38 = sound;
                st->unk4 = 0;
                st->unk8 = 0;
                st->unkC = ((sound->unk4 + 0x3FFF) >> 14) - 1;
                st->unk44[0].unk0 = 0;
                st->unk44[1].unk0 = 0;
                st->unkCC[0] = -1;
                st->unkCC[1] = -1;
                OSRestoreInterrupts(level);
                break;
            }
        }
        if (st == 0) {
            if (with != 0) {
                with->fn_80073F38();
            }
            return 0;
        }
        voice = AXAcquireVoice(0x1F, fn_800743E4, 0);
        if (voice == 0) {
            st->fn_800738EC();
            if (with != 0) {
                with->fn_80073F38();
            }
            return 0;
        }
        BOOL level = OSDisableInterrupts();
        unk20[voice->index].unk4 = voice;
        unk20[voice->index].unk0 = 4;
        int size = sound->unk4;
        unsigned int looped = (size << __cntlzw(size ^ 0x8000)) >> 31;
        unsigned int start = st->unk34 * 2 + 2;
        unsigned int loopStart = start;
        if (looped == 0) {
            loopStart = unk3C4;
        }
        unsigned int end = start + size * 2 - 8;
        if (looped != 0) {
            end = start + 0x10000 - 8;
        }
        voice->pb.addr.loopFlag = looped != 0;
        voice->pb.addr.format = 0;
        voice->pb.addr.loopAddressHi = loopStart >> 16;
        voice->pb.addr.loopAddressLo = loopStart;
        voice->pb.addr.endAddressHi = end >> 16;
        voice->pb.addr.endAddressLo = end;
        voice->pb.addr.currentAddressHi = start >> 16;
        voice->pb.addr.currentAddressLo = start;
        memcpy(&voice->pb.adpcm, &sound->unk14, sizeof(AXPBADPCM));
        voice->pb.src.ratioHi = 0;
        voice->pb.src.ratioLo = 0xB066;
        memset(&voice->pb.src.currentAddressFrac, 0, 10);
        voice->pb.type = 1;
        voice->sync |= 0x61008;
        OSRestoreInterrupts(level);
        if (sound->unk8 & 2) {
            v = 0.0f;
        } else if (sound->unk8 & 0x400) {
            v = 1.0f;
        }
        MIXInitChannel(voice, 0, -960, -960, -960, (int)(127.0f * v), 127, 0);
    } else {
        voice = AXAcquireVoice(0x1F, fn_800743E4, 0);
        if (voice == 0) {
            return 0;
        }
        BOOL level = OSDisableInterrupts();
        unk20[voice->index].unk4 = voice;
        unk20[voice->index].unk0 = 4;
        unsigned int start = sound->unk0;
        unsigned int loop = (sound->unk8 >> 3) & 1;
        unsigned int loopStart = start;
        if (loop == 0) {
            loopStart = unk3C4;
        }
        unsigned int size = sound->unk10;
        voice->pb.addr.loopFlag = loop != 0;
        voice->pb.addr.format = 0;
        voice->pb.addr.loopAddressHi = loopStart >> 16;
        voice->pb.addr.loopAddressLo = loopStart;
        *(u32*)&voice->pb.addr.endAddressHi = start + size - 2;
        voice->pb.addr.currentAddressHi = start >> 16;
        voice->pb.addr.currentAddressLo = start;
        memcpy(&voice->pb.adpcm, &sound->unk14, sizeof(AXPBADPCM));
        voice->pb.src.ratioHi = 0;
        voice->pb.src.ratioLo = 0xB066;
        memset(&voice->pb.src.currentAddressFrac, 0, 10);
        voice->pb.type = 0;
        voice->sync |= 0x61008;
        if (sound->unk8 & 8) {
            memcpy(&voice->pb.adpcmLoop, &sound->unk3C, sizeof(AXPBADPCMLOOP));
            voice->sync |= 0x100000;
        }
        OSRestoreInterrupts(level);
        MIXInitChannel(voice, 0, -960, -960, -960, (int)(127.0f * v), 127, 0);
    }
    Struct_80071684_Voice* slot = &unk20[voice->index];
    Struct_80071684_Handle* h = new (fn_800959F4(sizeof(Struct_80071684_Handle), 0))
        Struct_80071684_Handle(sound, st, slot, with);
    slot->unk8 = h;
    if (st != 0) {
        st->unk3C = h;
    }
    return h;
}

Struct_80071684_Handle::Struct_80071684_Handle(Struct_80071684_Sound* sound,
                                               Struct_80071684_Stream* stream,
                                               Struct_80071684_Voice* voice,
                                               Struct_80071684_Handle* with) {
    unk0 = sound;
    unk4 = stream;
    unk8 = voice;
    if (with != 0) {
        unkC = with->unkC;
        with->unkC = this;
        return;
    }
    unkC = this;
}

void Struct_80071684_Handle::fn_80073F38() {
    BOOL level = OSDisableInterrupts();
    Struct_80071684_Handle* h = this;
    Struct_80071684_Handle* next;
    do {
        next = h->unkC;
        if (h->unk8 != 0) {
            h->unk8->unk0 = 5;
            h->unk8->unk8 = 0;
        }
        if (h->unk4 != 0) {
            h->unk4->fn_800738EC();
        }
        fn_80095A24(h);
        h = next;
    } while (next != this);
    OSRestoreInterrupts(level);
}

void Struct_80071684_Handle::fn_80074020() {
    BOOL level = OSDisableInterrupts();
    Struct_80071684_Handle* h = this;
    do {
        if (h->unk8 != 0) {
            h->unk8->unk0 = 6;
        }
        h = h->unkC;
    } while (h != this);
    OSRestoreInterrupts(level);
}

void Struct_80071684_Handle::fn_80074074() {
    BOOL level = OSDisableInterrupts();
    Struct_80071684_Handle* h = this;
    do {
        if (h->unk8 != 0) {
            h->unk8->unk0 = 8;
        }
        h = h->unkC;
    } while (h != this);
    OSRestoreInterrupts(level);
}

void Struct_80071684_Handle::fn_800740C8(float pan) {
    // NON-MATCHING: register allocation
    BOOL level = OSDisableInterrupts();
    Struct_80071684_Handle* h = this;
    do {
        if (h->unk8 != 0) {
            MIXSetPan(h->unk8->unk4, (int)(127.0f * pan));
        }
        h = h->unkC;
    } while (h != this);
    OSRestoreInterrupts(level);
}

void Struct_80071684_Handle::fn_80074168() {
    BOOL level = OSDisableInterrupts();
    Struct_80071684_Handle* h = this;
    do {
        if (h->unk8 != 0) {
            MIXSetPan(h->unk8->unk4, (h->unk0->unk8 & 0x400) ? 0x7F : 0);
        }
        h = h->unkC;
    } while (h != this);
    OSRestoreInterrupts(level);
}

void Struct_80071684_Handle::fn_800741F4(float v) {
    // NON-MATCHING: register allocation (integer and float)
    BOOL level = OSDisableInterrupts();
    if ((unk0->unk8 & 0x400) || (unk0->unk8 & 2)) {
        v = v * 0.8f;
    }
    float dB = -960.0f * (0.11f / (0.1f + v) - 0.1f);
    Struct_80071684_Handle* h = this;
    do {
        if (h->unk8 != 0) {
            MIXSetInput(h->unk8->unk4, (int)dB);
        }
        h = h->unkC;
    } while (h != this);
    OSRestoreInterrupts(level);
}

void Struct_80071684_Handle::fn_800742C8(float pitch) {
    BOOL level = OSDisableInterrupts();
    float ratio = 22050.0f * (float)pow(2.0, pitch / 12.0f) / 32000.0f;
    Struct_80071684_Handle* h = this;
    do {
        if (h->unk8 != 0) {
            AXSetVoiceSrcRatio(h->unk8->unk4, ratio);
        }
        h = h->unkC;
    } while (h != this);
    OSRestoreInterrupts(level);
}

bool Struct_80071684_Handle::fn_80074370() {
    // NON-MATCHING: branch layout; register allocation
    BOOL level = OSDisableInterrupts();
    bool ready = true;
    Struct_80071684_Handle* h = this;
    do {
        Struct_80071684_Stream* st = h->unk4;
        if (st != 0 && st->unk8 >= st->unk4) {
            ready = false;
            break;
        }
        h = h->unkC;
    } while (h != this);
    OSRestoreInterrupts(level);
    return ready;
}

// A voice was taken back by the DSP
static void fn_800743E4(void* p) {
    // NON-MATCHING: register allocation
    AXVPB* voice = (AXVPB*)p;
    Struct_80071684_Voice* slot = &lbl_804E6820->unk20[voice->index];
    MIXReleaseChannel(voice);
    Struct_80071684_Handle* first = slot->unk8;
    if (first != 0) {
        BOOL level = OSDisableInterrupts();
        Struct_80071684_Handle* h = first;
        do {
            if (h->unk8 != 0) {
                h->unk8->unk0 = 5;
                h->unk8->unk8 = 0;
                h->unk8 = 0;
            }
            if (h->unk4 != 0) {
                h->unk4->fn_800738EC();
                h->unk4 = 0;
            }
            h = h->unkC;
        } while (h != first);
        OSRestoreInterrupts(level);
    }
    slot->unk0 = 0;
    slot->unk4 = 0;
}

// Stops the voices of a ring
static inline void fn_stopRing(Struct_80071684_Handle* first) {
    BOOL level = OSDisableInterrupts();
    Struct_80071684_Handle* h = first;
    do {
        if (h->unk8 != 0) {
            AXSetVoiceState(h->unk8->unk4, 0);
            h->unk8->unk0 = 4;
        }
        if (h->unk4->unk40 != 0) {
            h->unk4->unk40->unk63 = true;
        }
        h = h->unkC;
    } while (h != first);
    OSRestoreInterrupts(level);
}

void Struct_80071684::fn_800744F8() {
    // NON-MATCHING: register moves, loads and stores, comparisons, branch layout; register allocation (6 fewer instructions than the original)
    for (int i = 0; i < 64; i++) {
        Struct_80071684_Voice* slot = &unk20[i];
        AXVPB* voice = slot->unk4;
        if (voice == 0) {
            continue;
        }
        switch (slot->unk0) {
        case 1:
            AXSetVoiceState(voice, 1);
            slot->unk0 = 2;
            break;
        case 2:
            slot->unk0 = 3;
            break;
        case 3: {
            if (voice->pb.state != 0) {
                Struct_80071684_Handle* h = slot->unk8;
                u32 pos = *(u32*)&voice->pb.addr.currentAddressHi;
                Struct_80071684_Stream* st = h->unk4;
                if (st != 0) {
                    int off = (pos >> 1) - st->unk34;
                    int buf = 0;
                    if (off >= 0 && (buf = off / 0x4000) < 2) {
                        int played = st->unk8;
                        int got = st->unkCC[buf];
                        if (got == played) {
                            if (st->unkCC[(buf + 1) % 2] < got && got < st->unkC &&
                                off % 0x4000 > 0x3999) {
                                fn_stopRing(h);
                            }
                            break;
                        }
                        if (got > played) {
                            if (buf == 0 && got / 2 == st->unkC / 2) {
                                AXSetVoiceLoop(voice, 0);
                                int rest = st->unk38->unk4 & 0x7FFF;
                                if (rest > 0) {
                                    u32 end = (st->unk34 + rest) * 2 - 6;
                                    AXSetVoiceEndAddr(slot->unk4, end);
                                    if (pos >= end) {
                                        slot->unk0 = 5;
                                    }
                                }
                                AXSetVoiceLoopAddr(slot->unk4, unk3C4);
                            }
                            st->unk8 = got;
                            if (got > st->unkC) {
                                slot->unk0 = 5;
                            }
                        } else if (played < st->unkC) {
                            fn_stopRing(h);
                        } else {
                            slot->unk0 = 5;
                        }
                    } else {
                        slot->unk0 = 5;
                    }
                } else {
                    if (pos < h->unk0->unk0) {
                        slot->unk0 = 5;
                    }
                }
            } else {
                slot->unk0 = 5;
            }
            if (slot->unk0 != 5) {
                break;
            }
            Struct_80071684_Handle* first = slot->unk8;
            BOOL level = OSDisableInterrupts();
            Struct_80071684_Handle* h = first;
            do {
                if (h->unk8 != 0) {
                    h->unk8->unk0 = 5;
                    h->unk8->unk8 = 0;
                    h->unk8 = 0;
                }
                if (h->unk4 != 0) {
                    h->unk4->fn_800738EC();
                    h->unk4 = 0;
                }
                h = h->unkC;
            } while (h != first);
            OSRestoreInterrupts(level);
        }
        case 5:
            AXSetVoiceState(slot->unk4, 0);
            MIXReleaseChannel(slot->unk4);
            AXFreeVoice(slot->unk4);
            slot->unk0 = 0;
            slot->unk4 = 0;
            break;
        case 6:
            AXSetVoiceState(voice, 0);
            slot->unk0 = 7;
            break;
        case 8:
            AXSetVoiceState(voice, 1);
            slot->unk0 = 2;
            break;
        }
    }
}

Struct_8007490C* fn_8007490C() {
    return new Struct_80071684;
}

static int fn_80074944(const void* a, const void* b) {
    return strcmp((const char*)a, (const char*)b);
}

static unsigned int fn_80074964(const void* key) {
    // NON-MATCHING: instruction order; register allocation
    unsigned int c;
    unsigned int h = 0;
    for (const unsigned char* p = (const unsigned char*)key; (c = *p) != 0; p++) {
        h = c + (h << 5) + h;
    }
    return h;
}
