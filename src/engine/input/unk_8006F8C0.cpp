// The file name is made up (the original's isn't known).
// The controller pads: the four pads, read each frame from a source (the hardware's), with a
// stack of masks saying which can be read. The names are made up.
// NON-MATCHING: only fn_vt14 (99%).
#include "engine/objects/unk_80021BB0.h"
#include "engine/scripts/unk_8006D004.h"

Struct_8006F8C0::~Struct_8006F8C0() {
    delete unk2E8;
}

Struct_80029550* Struct_8006F8C0::fn_vt0C(int chan, unsigned int mask) {
    if ((mask & unk8[unk4 - 1]) == 0) {
        return 0;
    }
    if (chan >= 0 && chan < 4) {
        unsigned int flags = unk48[chan].unk3C;
        if ((flags & 2) == 2 && ((flags & 1) == 1 || (flags & 0x40) == 0x40)) {
            return &unk48[chan];
        }
    }
    return 0;
}

void Struct_8006F8C0::fn_vt10(int chan, bool on) {
    unk48[chan].fn_8002967C(on);
}

int Struct_8006F8C0::fn_vt14(int chan) {
    // NON-MATCHING: register allocation
    if ((unk48[chan].unk3C & 2) != 2) {
        return 1;
    }
    if ((unk48[chan].unk3C & 1) == 1) {
        return unk2E8->fn_vt14();
    }
    return 2;
}

bool Struct_8006F8C0::fn_vt18(int chan, int a, int b) {
    unk48[chan].unkC = (unsigned char*)a;
    unk48[chan].unk10 = b;
    return true;
}

void Struct_8006F8C0::fn_vt24(float dt) {
    fn_800707EC();
    for (int i = 0; i < 4; i++) {
        if ((unk48[i].unk3C & 2) == 2) {
            unk48[i].fn_800296B8(dt);
            unk2E8->fn_vt10(i, &unk48[i]);
            unk48[i].fn_800297E4(dt);
        }
    }
}

inline Struct_8006F8C0::Struct_8006F8C0() {
    unk2E8 = fn_80071250();
}

Struct_8006FB30* fn_8006FB30() {
    return new Struct_8006F8C0;
}

int Struct_8006F8C0::fn_vt1C() {
    return 0;
}

int Struct_8006F8C0::fn_vt20() {
    return 0;
}
