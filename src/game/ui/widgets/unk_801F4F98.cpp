// The file name is made up (the original's isn't known).
// The sprite widget: it loads a texture by name and draws it as a quad in the world (flipped and
// with an address mode if asked), with texture coordinates that effects can animate. The names are
// made up.
// NON-MATCHING: 3 functions
#include "game/ui/widgets/unk_801F4F98.h"
#include "game/ui/widgets/unk_802B7504.h"
#include "game/ui/unk_801E1008.h"
#include "game/ui/unk_801E47AC.h"
#include "game/ui/widgets/unk_801F377C.h"
#include "game/rendering/unk_80175B84.h"
#include "game/rendering/unk_801786C8.h"
#include "engine/files/unk_80063AFC.h"
#include "engine/objects/unk_80021BB0.h"
#include <math.h>
#include <string.h>

struct RwTexture {
    /* 0x00 */ RwRaster* raster;
};

// Puts an effect on the end of a widget's list
static inline void fn_addEffect(Struct_80008A8C* head, Struct_80008A8C* effect) {
    // NON-MATCHING: first draft
    effect->unk4 = head->unk4;
    effect->unk0 = head;
    head->unk4->unk0 = effect;
    head->unk4 = effect;
}

struct RwTexture;
struct RwRaster {
    /* 0x00 */ int unk0[3];
    /* 0x0C */ int width;
    /* 0x10 */ int height;
};

// 0x801F4F98
Struct_801F4F98::Struct_801F4F98(const Struct_8009A2A8& name) : Struct_801E8300(name) {
    unk78 = 0;
    unk7C = 0;
    unk74 = "";
    unk80[0].unk0 = 0.0f;
    unk80[0].unk4 = 0.0f;
    unk80[1].unk0 = 1.0f;
    unk80[1].unk4 = 1.0f;
    unk90.unk0 = 640.0f;
    unk90.unk4 = 480.0f;
    unk98 = false;
    unk9C = 0;
    unkA0 = 0;
}

// 0x801F505C
Struct_801F4F98::~Struct_801F4F98() {
    fn_vt1C();
}

// 0x801F50DC
bool Struct_801F4F98::fn_vt10() {
    if (unk70) {
        return true;
    }
    return Struct_801E8300::fn_vt10();
}

// 0x801F5110
// Waits for its texture, then runs its effects (at twice the speed)
bool Struct_801F4F98::fn_vt14(float dt) {
    if (!unk6F) {
        fn_vt34();
    }
    if (fn_vt48() && unk8->unk6C) {
        return Struct_801E8300::fn_vt14(dt);
    }
    if (!unk6C && unk98 && !fn_801F64B8()) {
        return false;
    }
    return Struct_801E8300::fn_vt14(2.0f * dt);
}

// 0x801F51E4
// Draws the quad
bool Struct_801F4F98::fn_vt18(RwMatrix* m, unsigned int depth) {
    // NON-MATCHING: first draft
    if (fn_vt48() && unk8->unk6C) {
        return Struct_801E8300::fn_vt18(m, 0);
    }
    if (!unk6C && unk6D && unk78 != 0) {
        Struct_801F_Color color = fn_drawColor(this);
        if (color.unk3 != 0) {
            Struct_80031DC8_Matrix mat = *m;
            Struct_801E47AC* view = unk4->unk1C;
            fn_moveBy(mat, unk2C, unk30, 0.0f);
            float height = view->fn_vt8C();
            fn_scaleBy(mat, 1.0f, height, 1.0f);
            fn_turnBy(mat, unk72 ? unk8->unk3C + unk3C : unk3C);
            fn_scaleBy(mat, unk48, unk4C / height, 1.0f);
            float x = 0.0f;
            if (unk68 / 3 == 2) {
                x = -unk40.unk0;
            } else if (unk68 / 3 == 1) {
                x = -unk40.unk0 * 0.5f;
            }
            float y = 0.0f;
            if (unk68 % 3 == 2) {
                y = -unk40.unk4;
            } else if (unk68 % 3 == 1) {
                y = -unk40.unk4 * 0.5f;
            }
            fn_moveBy(mat, x, y, 0.0f);
            if (depth != 0) {
                fn_setVector(mat.unk30, mat.unk30.x, mat.unk30.y,
                             mat.unk30.z + 0.5f * depth);
            }
            RwV3d corners[4];
            switch (unkA0) {
            case 1:
                fn_setVector(corners[0], 0.0f, unk40.unk4, 0.0f);
                fn_setVector(corners[1], 0.0f, 0.0f, 0.0f);
                fn_setVector(corners[2], unk40.unk0, unk40.unk4, 0.0f);
                fn_setVector(corners[3], unk40.unk0, 0.0f, 0.0f);
                break;
            case 2:
                fn_setVector(corners[0], unk40.unk0, 0.0f, 0.0f);
                fn_setVector(corners[1], unk40.unk0, unk40.unk4, 0.0f);
                fn_setVector(corners[2], 0.0f, 0.0f, 0.0f);
                fn_setVector(corners[3], 0.0f, unk40.unk4, 0.0f);
                break;
            case 0:
            default:
                fn_setVector(corners[0], 0.0f, 0.0f, 0.0f);
                fn_setVector(corners[1], 0.0f, unk40.unk4, 0.0f);
                fn_setVector(corners[2], unk40.unk0, 0.0f, 0.0f);
                fn_setVector(corners[3], unk40.unk0, unk40.unk4, 0.0f);
                break;
            }
            for (int i = 0; i < 4; i++) {
                fn_placeBy(mat, corners[i]);
            }
            unsigned char r = color.unk0;
            unsigned char g = color.unk1;
            unsigned char b = color.unk2;
            // the renderer's immediate-mode pass for the world
            Struct_80175B84* renderer = fn_80176014();
            Struct_801788E0* pass = (Struct_801788E0*)renderer->unk0.unk0[6];
            pass->fn_80178CFC(1, (int)unk78->raster);
            switch (unk9C) {
            case 1:
                pass->fn_80178CFC(2, 2);
                break;
            case 2:
                pass->fn_80178CFC(2, 3);
                break;
            case 3:
                pass->fn_80178CFC(2, 4);
                break;
            case 0:
            default:
                pass->fn_80178CFC(2, 1);
                break;
            }
            Struct_800A14C0_Vertex3D* vertices = pass->fn_80178D84(4, 4, 0x19);
            for (int i = 0; i < 4; i++) {
                vertices[i].unk0.x = corners[i].x;
                vertices[i].unk0.y = corners[i].y;
                vertices[i].unk0.z = corners[i].z;
                vertices[i].unk18.red = r;
                vertices[i].unk18.green = g;
                vertices[i].unk18.blue = b;
                vertices[i].unk18.alpha = color.unk3;
                switch (i) {
                case 0:
                    vertices[i].unk1C = unk80[0].unk0;
                    vertices[i].unk20 = unk80[0].unk4;
                    break;
                case 1:
                    vertices[i].unk1C = unk80[0].unk0;
                    vertices[i].unk20 = unk80[1].unk4;
                    break;
                case 2:
                    vertices[i].unk1C = unk80[1].unk0;
                    vertices[i].unk20 = unk80[0].unk4;
                    break;
                case 3:
                    vertices[i].unk1C = unk80[1].unk0;
                    vertices[i].unk20 = unk80[1].unk4;
                    break;
                }
            }
        }
    }
    return Struct_801E8300::fn_vt18(m, 0);
}

// 0x801F59EC
// Lets go of its texture
bool Struct_801F4F98::fn_vt1C() {
    if (unk7C != 0) {
        unk7C->fn_80067BCC();
        unk7C = 0;
    }
    unk78 = 0;
    return Struct_801E8300::fn_vt1C();
}

// 0x801F5A3C
// Sets it up from its element: the texture, its coordinates and its dimensions
bool Struct_801F4F98::fn_vt0C(Struct_801E890C_Element* e) {
    // NON-MATCHING: first draft
    if (Struct_801E8300::fn_vt0C(e)) {
        Struct_8009EB0C* params = &e->unk8;
        Struct_8009A2A8 texture(params->fn_8009EB0C("texture"));
        if (texture.fn_length() == 0 || !fn_801F5CB0(texture)) {
            return false;
        }
        Struct_801EAF40 uv;
        if (!fn_801E8BAC(params, "textureCoordinates", &uv)) {
            return false;
        }
        if (uv.unk4 == 4) {
            fn_801F5DC8(uv.unk0[0], uv.unk0[1], uv.unk0[2], uv.unk0[3], 0.0f, 3);
        } else {
            return false;
        }
        Struct_801EAF40 dimensions;
        if (!fn_801E8BAC(params, "dimensions", &dimensions)) {
            return false;
        }
        if (dimensions.unk4 == 2) {
            if (!fn_801F61FC(dimensions.unk0[0], dimensions.unk0[1])) {
                return false;
            }
        } else {
            return false;
        }
        return true;
    }
    return false;
}

// 0x801F5CB0
// Sets its texture (false if it can't)
bool Struct_801F4F98::fn_801F5CB0(const Struct_8009A2A8& texture) {
    if (texture.fn_size() == 0 || strcmp(unk74.unk0, texture.unk0) == 0) {
        return false;
    }
    if (unk7C != 0) {
        unk7C->fn_80067BCC();
        unk7C = 0;
    }
    unk78 = 0;
    unk74 = texture;
    if (unk74.fn_length() > 0) {
        const char* name = texture.unk0;
        unk7C = fn_80067744(name, fn_800674C8("texture"), 0);
        if (unk7C == 0) {
            unk64 = 0;
            return false;
        }
        if (unk7C->fn_80067BF8() == 2) {
            unk7C->fn_80067BCC();
            unk7C = 0;
            unk64 = 0;
            return false;
        }
        unk6F = false;
        unk64 = 2;
    }
    return true;
}

// The widget's effect that animates its texture coordinates, made if it has none
static inline Struct_802B7504* fn_getEffect(Struct_801F4F98* widget) {
    Struct_801EB0E0* effect = widget->fn_801EAB98(6);
    if (effect != 0) {
        if (effect->fn_vt0C() == 0xB && effect->fn_vt10()) {
            return static_cast<Struct_802B7504*>(effect);
        }
        fn_8026E824(effect);
    }
    Struct_802B7504* made = new Struct_802B7504(widget);
    fn_addEffect(&widget->unk5C, made);
    return made;
}

// 0x801F5DC8
// Changes its texture coordinates over a time
void Struct_801F4F98::fn_801F5DC8(float u0, float v0, float u1, float v1, float time, int mode) {
    if (time > 0.000001f) {
        fn_getEffect(this)->fn_802B7504(u0, v0, u1, v1, time, mode);
    } else {
        fn_801EACD8(6);
        unk80[0].unk0 = u0;
        unk80[0].unk4 = v0;
        unk80[1].unk0 = u1;
        unk80[1].unk4 = v1;
    }
}

// 0x801F5FE0
// Changes its horizontal texture coordinates over a time
void Struct_801F4F98::fn_801F5FE0(float u0, float u1, float time, int mode) {
    if (time > 0.000001f || fn_801EAC38(0xB)) {
        fn_getEffect(this)->fn_802B755C(u0, u1, time, mode);
    } else {
        fn_801EACD8(6);
        unk80[0].unk0 = u0;
        unk80[1].unk0 = u1;
    }
}

// 0x801F61D8
// Its texture coordinates
void Struct_801F4F98::fn_801F61D8(float* uv) {
    uv[0] = unk80[0].unk0;
    uv[1] = unk80[0].unk4;
    uv[2] = unk80[1].unk0;
    uv[3] = unk80[1].unk4;
}

// 0x801F61FC
// Sets its size from its dimensions
bool Struct_801F4F98::fn_801F61FC(float width, float height) {
    unk90.unk0 = width;
    unk90.unk4 = height;
    fn_801F64B8();
    return true;
}

// 0x801F6228
// Copies it onto dst
bool Struct_801F4F98::fn_vt20(Struct_801E8300* dst) {
    if (Struct_801E8300::fn_vt20(dst) && dst != 0 && (dst->fn_vt2C() == 1 || dst->fn_vt2C() == 2) &&
        dst != 0) {
        Struct_801F4F98* sprite = (Struct_801F4F98*)dst;
        if (unk74.fn_length() != 0) {
            sprite->fn_801F5CB0(unk74);
        }
        sprite->fn_801F61FC(unk90.unk0, unk90.unk4);
        sprite->unk80[0] = unk80[0];
        sprite->unk80[1] = unk80[1];
        return true;
    }
    return false;
}

// 0x801F63D0
// Waits for its texture to load
bool Struct_801F4F98::fn_vt34() {
    if (unk78 == 0 && unk7C != 0) {
        if (unk7C->fn_80067BF8() == 2) {
            unk7C->fn_80067BCC();
            unk7C = 0;
            unk64 = 0;
        } else if (unk7C->fn_80067BF8() == 0) {
            unk78 = (RwTexture*)unk7C->fn_80067BF0();
            unk64 = 2;
            unk6F = true;
            return true;
        } else {
            unk64 = 1;
        }
    } else if (unk78 == 0 && unk7C == 0 && unk64 != 0) {
        unk64 = 0;
        unk6F = true;
        return true;
    }
    unk6F = false;
    return false;
}

// 0x801F64B8
// Works out its size in the view from its dimensions
bool Struct_801F4F98::fn_801F64B8() {
    // NON-MATCHING: first draft
    if (unk4 != 0) {
        Struct_801E47AC* view = unk4->unk1C;
        if (view != 0) {
            float ratio = view->fn_vt88();
            ratio = view->fn_vt8C() / ratio;
            float height = unk90.unk4 / view->fn_vt84() * ratio;
            unk40.unk0 = unk90.unk0 / view->fn_vt80();
            unk40.unk4 = height;
            unk98 = false;
            return true;
        }
    }
    return false;
}

// 0x801F659C
int Struct_801F4F98::fn_vt2C() {
    return 1;
}
