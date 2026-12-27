// The file name is made up (the original's isn't known).
// A light (an object of type 5): a RenderWare light on the object's frame, of the kind, colour and
// radius its data gives, added to the world's lights. The names are made up.
#include "engine/objects/unk_80021BB0.h"
#include "game/rendering/unk_80175B84.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/objects/unk_8002780C.h"
#include "engine/objects/unk_80027490.h"

// RenderWare (only the parts used)
extern "C" {
RpLight* RpLightCreate(int type);
bool RpLightDestroy(RpLight* light);
RpLight* RpLightSetColor(RpLight* light, const RwRGBAReal* color);
RpLight* RpLightSetRadius(RpLight* light, float radius);
void* _rwObjectHasFrameSetFrame(void* object, RwFrame* frame);
}

// 0x80027490
Struct_80027490::Struct_80027490(const Struct_80026CAC& h, int type)
    : Struct_8002780C(h, type | 0x20) {
    unk74 = 0;
    unk70 = 0.0f;
    unk78 = 0xFF;
}

// 0x80027500
Struct_80027490::~Struct_80027490() {}

// 0x80027584
void Struct_80027490::fn_vt20() {
    fn_80176014()->unk108.fn_800AB044(unk78);
    unk78 = 0xFF;
    if (unk74 != 0) {
        _rwObjectHasFrameSetFrame(unk74, 0);
        RpLightDestroy(unk74);
        unk74 = 0;
    }
    Struct_80021F3C::fn_vt20();
}

// 0x800275F0
bool Struct_80027490::fn_vt24(Struct_8005DF84* world, Struct_80022270* data) {
    Struct_800275F0* d = static_cast<Struct_800275F0*>(data);
    if (!Struct_8002780C::fn_vt24(world, data)) {
        return false;
    }
    // The world's lights, and RenderWare's light type (ambient, directional or point)
    Struct_800AAF34* lights;
    unsigned int type;
    switch (d->unk6C) {
    case 0:
        type = 2;
        break;
    case 1:
        type = 1;
        break;
    case 2:
        type = 0x80;
        break;
    default:
        return false;
    }
    unk74 = RpLightCreate(type);
    _rwObjectHasFrameSetFrame(unk74, unk6C);
    lights = &fn_80176014()->unk108;
    if (lights != 0) {
        unk78 = lights->fn_800AAF34(unk74, 0);
    }
    RwRGBAReal color;
    color.red = d->unk70 / 255.0f;
    color.green = d->unk71 / 255.0f;
    color.blue = d->unk72 / 255.0f;
    color.alpha = d->unk73 / 255.0f;
    RpLightSetColor(unk74, &color);
    unk70 = d->unk78;
    RpLightSetRadius(unk74, unk70);
    if (type == 2) {
        lights->fn_800AB698(unk78);
    }
    return true;
}

// 0x8002777C
void Struct_80027490::fn_vt0C() {}

// 0x80027780
void Struct_80027490::fn_80027780(float radius) {
    unk70 = radius;
    RpLightSetRadius(unk74, unk70);
}

// 0x800277B0
void Struct_80027490::fn_800277B0(const RwRGBAReal* color) {
    RpLightSetColor(unk74, color);
}

// 0x800277D4
void Struct_80027490::fn_vt48() {
    Struct_80021F3C::fn_vt48();
}
