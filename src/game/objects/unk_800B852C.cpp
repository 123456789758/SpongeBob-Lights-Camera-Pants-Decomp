// The file name is made up (the original's isn't known).
// The rest of the object with a rope part (it plays the animation it was given when it's
// loaded), and an object that draws text in the world: a text file's lines wrapped to the
// object's width, scrolled up a line at a time with the first and last faded, and shown or hidden,
// coloured and shadowed by script functions (TextEnable, SetColor, SetShadowEnable). The part it
// makes tells the script when the text has scrolled all the way through. The names are made up.
// NON-MATCHING: 3 functions
#include "game/objects/unk_800B852C.h"
#include "game/objects/unk_800B81F8.h"
#include "game/objects/unk_800B962C.h"
#include "engine/math/unk_80007C74.h"
#include "engine/animation/unk_8001C9D4.h"
#include "engine/objects/parts/unk_80031DC8.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/scripts/unk_8006D004.h"
#include "engine/math/unk_80093884.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/text/unk_800A14C0.h"
#include "gmThread.h"
#include "gmMachine.h"
#include "gmVector3Lib.h"
#include <math.h>
#include <new>

extern "C" {
RwMatrix* RwFrameGetLTM(RwFrame* frame);
}

// The vector's default constructor, which leaves it unset
inline Struct_80007C74::Struct_80007C74() {}

// 0x800B852C
// Takes a line of the wrapped text: keeps a copy of it
void fn_800B852C(void* user, const unsigned short* line, int, int, int, bool end) {
    static_cast<Struct_800B854C*>(user)->fn_800B8EBC(line);
}

// 0x800B854C
// Made as a text object that's shown, in white with a shadow
Struct_800B854C::Struct_800B854C(const Struct_80026CAC& h) : Struct_80021F3C(h, 0) {
    unk80 = 0.0f;
    unk84 = 0;
    unkF8 = 255.0f;
    unkFC = 255.0f;
    unk100 = 255.0f;
    unk104 = true;
}

// 0x800B85CC
Struct_800B854C::~Struct_800B854C() {
    for (unsigned int i = 0; i < unk70.unk4; i++) {
        fn_80095A24(unk70.unk0[i]);
        unk70.fn_resize(0);
    }
}

// 0x800B8698
// Sets it up from its data: wraps the text to the object's width, works out where the first line
// is (by how it's aligned), and makes its render part and its scrolling part
bool Struct_800B854C::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_800B854C_Data* d = static_cast<Struct_800B854C_Data*>(data);
    Struct_80021F3C::fn_vt24(world, data);
    unkD8 = d->unk60;
    unkDC = d->unk64;
    unkE0 = d->unk68;
    unkE4 = d->unk6C;
    unkE8 = d->unk70;
    unkEC = d->unk74;
    unkF0 = d->unk78;
    unkF4 = d->unk7C != 0;
    unkF5 = d->unk7D != 0;
    const unsigned short* text;
    if (!fn_8006E018(unkDC, &text, 0)) {
        return false;
    }
    for (int i = 0; i < unkE4; i++) {
        unk70.fn_80009A94(0);
    }
    fn_800A1AB0(unkD8);
    int width;
    fn_800A3DDC(text, &width, &unk8C, &unk88);
    unk90 = unk8C - unk88 + 2;
    Struct_80031DC8_Matrix m = *RwFrameGetLTM(unk6C);
    unk94 = m.unk30;
    unkA0 = m.unk0;
    unkAC = m.unk10;
    Struct_80007C74 scale;
    fn_80094F10(&m, &scale);
    fn_normalize(unkA0);
    fn_normalize(unkAC);
    unkD0 = unkD4 = scale.y / (float)(unkE0 * unk90);
    unkD0 *= unkF0;
    unkD4 *= unkF0;
    fn_800A3F74(text, (int)(scale.x / unkD0), fn_800B852C, this);
    unkC4 = -unkAC * (unkD4 * (float)unk90);
    switch (unkE8) {
    case 0:
        unk94 -= unkA0 * (0.5f * scale.x);
        unk94 += unkAC * (0.5f * scale.y);
        break;
    case 1:
        unk94 += unkAC * (0.5f * scale.y);
        break;
    case 2:
        unk94 += unkA0 * (0.5f * scale.x);
        unk94 += unkAC * (0.5f * scale.y);
        break;
    default:
        return false;
    }
    unk94 -= unkAC * ((float)unk8C * unkD4);
    unk94 += unkC4;
    unk38 = fn_80042014(this, (void (*)())&fn_800B8F54);
    unk34 = new Struct_800B9494(this);
    return true;
}

// 0x800B8EBC
// Keeps a copy of a line of the text
void Struct_800B854C::fn_800B8EBC(const unsigned short* line) {
    unsigned short* copy = (unsigned short*)fn_800959F4(fn_8006DCF8(line) * 2 + 1, 0);
    fn_8006DCBC(copy, line);
    unk70.fn_80009A94(copy);
}

// 0x800B8F54
// Draws the lines of text (the first fades in as it scrolls on, and the last fades out)
void fn_800B8F54(Struct_80042090* part) {
    // NON-MATCHING: first draft
    Struct_800B854C* o = static_cast<Struct_800B854C*>(part->Struct_80023F8C::unk4);
    if (o->unkF5) {
        fn_800A1AB0(o->unkD8);
        fn_800A1B68(true, o->unk104);
        Struct_80007C74 pos = o->unk94 + o->unkB8;
        int line = o->unk84;
        for (int i = 0; i < o->unkE0 - 1; i++) {
            if (i == 0) {
                fn_800A3DC8((unsigned char)o->unkF8, (unsigned char)o->unkFC, (unsigned char)o->unk100,
                            (unsigned char)(255.0f * (1.0f - o->unk80)));
            } else if (i == o->unkE0 - 2) {
                fn_800A3DC8((unsigned char)o->unkF8, (unsigned char)o->unkFC, (unsigned char)o->unk100,
                            (unsigned char)(255.0f * o->unk80));
            } else {
                fn_800A3DC8((unsigned char)o->unkF8, (unsigned char)o->unkFC, (unsigned char)o->unk100, 255);
            }
            unsigned short* text = o->unk70.unk0[line % o->unk70.unk4];
            if (text != 0) {
                fn_800A25A0(o->unkD0, o->unkD4, text, &pos, &o->unkA0, &o->unkAC, o->unkE8);
            }
            line++;
            pos += o->unkC4;
        }
        fn_800A1B68(false, false);
    }
}

// 0x800B919C
// TextEnable(on): shows or hides the text
int fn_800B919C(gmThread* a_thread) {
    GM_INT_PARAM(on, 0, 1);
    Struct_800B854C* o = (Struct_800B854C*)a_thread->ThisUser_NoChecks();
    if (o != 0) {
        o->unkF5 = on != 0;
    }
    return GM_OK;
}

// 0x800B9214
// SetColor(colour): sets the text's colour
int fn_800B9214(gmThread* a_thread) {
    Struct_80007C74* c = (Struct_80007C74*)a_thread->ParamUser(0);
    Struct_800B854C* o = (Struct_800B854C*)a_thread->ThisUser_NoChecks();
    if (o != 0) {
        o->unkF8 = c->x;
        o->unkFC = c->y;
        o->unk100 = c->z;
    }
    return GM_OK;
}

// 0x800B9298
// SetShadowEnable(on): gives the text a shadow, or not
int fn_800B9298(gmThread* a_thread) {
    GM_INT_PARAM(on, 0, 1);
    Struct_800B854C* o = (Struct_800B854C*)a_thread->ThisUser_NoChecks();
    if (o != 0) {
        o->unk104 = on != 0;
    }
    return GM_OK;
}

// The text object's script functions
gmFunctionEntry lbl_80397070[] = {
    {"TextEnable", fn_800B919C},
    {"SetColor", fn_800B9214},
    {"SetShadowEnable", fn_800B9298},
};

// 0x800B9310
// Registers the functions for objects
void fn_800B9310(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_80397070, 3);
}

// From a to b by t
static inline Struct_80007C74 fn_lerp(const Struct_80007C74& a, const Struct_80007C74& b, float t) {
    // NON-MATCHING: first draft
    return Struct_80007C74(t * (b.x - a.x) + a.x, t * (b.y - a.y) + a.y, t * (b.z - a.z) + a.z);
}

// 0x800B9340
// Scrolls the text on: a line is done when it's gone a whole line up, and when it's through the
// last line it's switched off (or goes round again), and the script is told
void Struct_800B9494::fn_vt2C(float dt) {
    // NON-MATCHING: first draft
    Struct_800B854C* o = static_cast<Struct_800B854C*>(Struct_80023F8C::unk4);
    if (o->unkF5) {
        o->unk80 += dt * fabsf(o->unkEC);
        while (o->unk80 >= 1.0f) {
            o->unk80 -= 1.0f;
            o->unk84++;
        }
        if (o->unk84 >= (int)o->unk70.unk4 && o->unkF4) {
            o->unkF5 = false;
            o->unk84 = 0;
            o->unk80 = 0.0f;
            o->unkB8 = Struct_80007C74(0.0f, 0.0f, 0.0f);
            if (o->unk24 != 0 && static_cast<Struct_8004729C*>(o->unk24)->fn_8004724C() != 0) {
                gmVariable v;
                v.SetUser(static_cast<Struct_8004729C*>(o->unk24)->fn_8004724C());
                lbl_804E6770->Signal(v, 0, 0);
            }
        } else {
            o->unk84 %= o->unk70.unk4;
            o->unkB8 = fn_lerp(Struct_80007C74(0.0f, 0.0f, 0.0f), -o->unkC4, o->unk80);
        }
    }
}

// 0x800B9494
// Releases it
void Struct_800B9494::fn_vt0C() {
    delete this;
}

// 0x800B94CC
Struct_800B9494::~Struct_800B9494() {
}

// 0x800B9624
unsigned int Struct_800B854C::fn_vt44() {
    // NON-MATCHING: first draft
    return 0x27;
}
