// The file name is made up (the original's isn't known).
// An animation playing in a blender (unk_8001BE4C.cpp): its own interpolator, its time (stepped on
// by its speed, looping or not, forwards or backwards), its weight (faded in and out at the ends),
// the events it passes, and its handle in the scripts. The names are made up.
#include "engine/animation/unk_8001BE4C.h"
#include "gmMachine.h"
#include "gmUserObject.h"
#include <math.h>

// The scripts' machine, and the type of a playing animation in it
extern gmMachine* lbl_804E6770;
extern gmType lbl_804E67A8;
// Set while an interpolator's animation is being set
extern int lbl_804E6818;

#pragma explicit_zero_data on
float lbl_804E5448 = 0.0f;
#pragma explicit_zero_data off

// 0x8001E37C
bool Struct_8001E37C::fn_8001E37C(Struct_8001BDBC* anim, int x) {
    unk14 = 0;
    unk18 = 0.0f;
    unk1C = 0.0f;
    unk20 = 0.0f;
    unk2C = 1.0f;
    unk24 = 0.0f;
    unk28 = 0.0f;
    unk30 = 0.0f;
    unk34 = 0.0f;
    unk8 = 0;
    unk38 = 0;
    int nodes = fn_8037CE58(anim->unk3C);
    unkC = RtAnimInterpolatorCreate(nodes, anim->unk3C->interpInfo->interpKeyFrameSize);
    lbl_804E6818 = 1;
    fn_8037CF68(unkC, anim->unk3C);
    lbl_804E6818 = 0;
    RtAnimInterpolatorSetCurrentTime(unkC, 0.0f);
    unk8 = anim;
    unk8->unk40++;
    return true;
}

// 0x8001E444
void Struct_8001E37C::fn_8001E444() {
    fn_8001E9A0();
    if (unk38 != 0) {
        unk38->m_user = 0;
        unk38 = 0;
    }
    if (unkC != 0) {
        RtAnimInterpolatorDestroy(unkC);
        unkC = 0;
    }
    if (unk8 != 0) {
        fn_8001BE4C(unk8);
        unk8 = 0;
    }
}

// 0x8001E4B8
bool Struct_8001E37C::fn_8001E4B8(float dt) {
    unk1C = unk18;
    if (unk14 & 1) {
        return true;
    }
    if (unk14 & 0x200) {
        // Jump to the time set
        unk18 = unk20;
        unk14 &= ~0x200;
    } else if (unk14 & 4) {
        unk18 -= dt * unk2C;
    } else {
        unk18 += dt * unk2C;
    }
    if (unk14 & 2) {
        // Looping: wrap round, and fade in (or out) over the fade times
        if (unk18 < 0.0f) {
            unk18 = fmod(unk18, unk8->unk8);
            unk18 += unk8->unk8;
        } else if (unk18 >= unk8->unk8) {
            unk18 = fmod(unk18, unk8->unk8);
        }
        if (unk24 > 0.0f && unk30 < unk34) {
            unk30 += dt * unk34 / unk24;
            if (unk30 >= unk34) {
                unk30 = unk34;
                unk24 = 0.0f;
            }
        } else if (unk28 > 0.0f && unk30 > 0.0f) {
            unk30 -= dt * unk34 / unk28;
            if (unk30 <= 0.0f) {
                unk30 = 0.0f;
                return false;
            }
        } else {
            unk30 = unk34;
        }
    } else {
        // Playing once: fade in at the start and out at the end (or hold the end)
        bool playing = false;
        float length = unk8->unk8;
        if (unk14 & 4) {
            if (unk18 > length - unk24) {
                playing = true;
                unk30 = unk34 * ((length - unk18) / unk24);
            } else if (unk14 & 8) {
                if (unk18 >= 0.0f) {
                    playing = true;
                    unk30 = unk34;
                } else if (unk18 > -unk28) {
                    playing = true;
                    unk30 = unk34 * (1.0f - -unk18 / unk28);
                }
            } else if (unk18 >= unk28) {
                playing = true;
                unk30 = unk34;
            } else if (unk18 > 0.0f) {
                playing = true;
                unk30 = unk34 * (unk18 / unk28);
            }
        } else {
            if (unk18 < unk24) {
                playing = true;
                unk30 = unk34 * (unk18 / unk24);
            } else if (unk14 & 8) {
                if (unk18 <= length) {
                    playing = true;
                    unk30 = unk34;
                } else if (unk18 < length + unk28) {
                    playing = true;
                    unk30 = unk34 * (1.0f - (unk18 - length) / unk28);
                }
            } else if (unk18 <= length - unk28) {
                playing = true;
                unk30 = unk34;
            } else if (unk18 < length) {
                playing = true;
                unk30 = unk34 * ((length - unk18) / unk28);
            }
        }
        if (!playing) {
            unk30 = 0.0f;
            return false;
        }
    }
    return true;
}

// 0x8001E830
bool Struct_8001E37C::fn_8001E830() {
    float d = fn_clamp(unk18, lbl_804E5448, unk8->unk8) - unkC->currentTime;
    if (d != 0.0f) {
        if (d > 0.0f) {
            RtAnimInterpolatorAddAnimTime(unkC, d);
        } else {
            RtAnimInterpolatorSubAnimTime(unkC, -d);
        }
    }
    // Keep the root where it is, and the next frame along the axes it doesn't move on
    RpHAnimInterpFrame* root = (RpHAnimInterpFrame*)unkC->fn_frame(0);
    root->unk18 = 0.0f;
    root->unk1C = 0.0f;
    root->unk20 = 0.0f;
    if (unk8->unk4 < 1) {
        return true;
    }
    RpHAnimInterpFrame* f = (RpHAnimInterpFrame*)unkC->fn_frame(1);
    if (unk14 & 0x20) {
        f->unk18 = 0.0f;
    }
    if (unk14 & 0x40) {
        f->unk1C = 0.0f;
    }
    if (unk14 & 0x80) {
        f->unk20 = 0.0f;
    }
    return true;
}

// 0x8001E928
void Struct_8001E37C::fn_8001E928(float time) {
    if (unk8->unk14 > 0.0f) {
        unk2C = time / unk8->unk14;
    } else {
        unk2C = 0.0f;
    }
}

// 0x8001E950
gmUserObject* Struct_8001E37C::fn_8001E950() {
    if (unk38 != 0) {
        return unk38;
    }
    unk38 = lbl_804E6770->AllocUserObject(this, lbl_804E67A8);
    return unk38;
}

// 0x8001E9A0
void Struct_8001E37C::fn_8001E9A0() {
    if (unk38 != 0) {
        gmVariable v(lbl_804E67A8, (gmptr)unk38);
        lbl_804E6770->Signal(v, 0, 0);
    }
}

// 0x8001E9E8
bool Struct_8001E37C::fn_8001E9E8(void (*cb)(const char* event, void* data), void* data) {
    if (unk14 & 0x10) {
        return true;
    }
    if (unk1C == unk18) {
        return true;
    }
    if (unk14 & 2) {
        if (unk14 & 4) {
            if (unk18 > unk1C) {
                // Wrapped round backwards
                fn_8001EB08(0.0f, unk1C, cb, data);
                fn_8001EB08(unk18, unk8->unk8, cb, data);
            } else {
                fn_8001EB08(unk18, unk1C, cb, data);
            }
        } else if (unk18 < unk1C) {
            // Wrapped round
            fn_8001EB08(unk1C, unk8->unk8, cb, data);
            fn_8001EB08(0.0f, unk18, cb, data);
        } else {
            fn_8001EB08(unk1C, unk18, cb, data);
        }
    } else if (unk14 & 4) {
        fn_8001EB08(unk18, unk1C, cb, data);
    } else {
        fn_8001EB08(unk1C, unk18, cb, data);
    }
    return true;
}

// 0x8001EB08
bool Struct_8001E37C::fn_8001EB08(float from, float to, void (*cb)(const char* event, void* data),
                                  void* data) {
    bool any = false;
    for (unsigned int i = 0; i < unk8->unk2C.unk4; i++) {
        Struct_8001BECC_Entry* e = &unk8->unk2C.unk0[i];
        if (e->unk0 >= from && e->unk0 < to) {
            any = true;
            if (cb != 0) {
                cb(e->unk4.unk0, data);
            }
        }
    }
    return any;
}
