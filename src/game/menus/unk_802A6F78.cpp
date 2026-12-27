// The file name is made up (the original's isn't known).
// The collection browser's mode part: a shelf of trading cards, figurines or developers' figurines
// that is moved about with the pad, with the camera zooming on an unlocked entry, which can then be
// turned around. With its scripts' functions. The names are made up.
#include "game/menus/unk_802A6F78.h"
#include "game/menus/unk_802A6B50.h"
#include "engine/input/unk_80029550.h"
#include "engine/sound/unk_80047788.h"
#include "engine/camera/unk_80023FF8.h"
#include "engine/world/unk_8005C3B0.h"
#include "engine/math/unk_80093884.h"
#include "engine/memory/unk_8009597C.h"
#include "game/system/unk_800C5BDC.h"
#include "game/system/unk_800DA9D0.h"
#include "game/system/unk_800DAB78.h"
#include "game/system/unk_800FD4DC.h"
#include "game/util/unk_80104D88_Matrix.h"
#include "game/ui/widgets/unk_801F377C.h"
#include "game/ui/unk_801E47AC.h"
#include "game/ui/unk_801F65A4.h"
#include "game/rendering/unk_8010BC20.h"
#include "game/ui/unk_80260A60.h"
#include "game/unk_ids.h"
#include "gmMachine.h"
#include "gmThread.h"

extern gmFunctionEntry lbl_803A1CD0[3];

const char* lbl_804E6290 = "sbHeadings.fon";
const char* lbl_804E6294 = "sbpausemenu.fon";
const char* lbl_804E6298 = "Browser";
const char* lbl_804E629C = "sfx_0000_trophy_lp_1";
const char* lbl_804E62A0 = "CAM_Zoomed_Tiny";
const char* lbl_804E62A4 = "CAM_Zoomed_Small";
const char* lbl_804E62A8 = "CAM_Zoomed_Medium";
const char* lbl_804E62AC = "CAM_Zoomed_Large";
const char* lbl_804E62B0 = "CAM_Zoomed_SC";

// The default constructor of the engine's vector, used before the classes that hold one
inline Struct_80007C74::Struct_80007C74() {}

// The first view's camera (0 if there's no view)
static inline Struct_80023FF8* fn_camera() {
    Struct_8010BFDC* view = lbl_804E6A20->fn_first();
    return view != 0 ? view->fn_8010C1A0() : 0;
}

// Whether an entry of a mini game's awards is unlocked
static inline unsigned char fn_isUnlocked(int game, int kind) {
    Struct_80100E9C& awards = lbl_804E69C0->unk8CC;
    // (the game's four flags, by kind)
    return awards.fn_isGame(game) ? (&awards.unk0[game].unk0)[kind] : 0;
}

// Sets the space between the lines of a text
static inline void fn_setSpacing(Struct_801F377C* text, float spacing) {
    text->unkC0 = spacing;
    text->unkCC = true;
}

// Turns a matrix about its up axis
static inline void fn_turn(RwMatrixTag* m, float angle) {
    float s = sinf(angle);
    float c = cosf(angle);
    float x = m->right.x;
    m->right.x = m->right.x * c + m->at.x * -s;
    m->at.x = x * s + m->at.x * c;
    float y = m->right.y;
    m->right.y = m->right.y * c + m->at.y * -s;
    m->at.y = y * s + m->at.y * c;
    float z = m->right.z;
    m->right.z = m->right.z * c + m->at.z * -s;
    m->at.z = z * s + m->at.z * c;
}

// Puts an object at a matrix
static inline void fn_setMatrix(Struct_80021F3C* o, RwMatrixTag* m) {
    m->flags &= ~0x20000;
    RwFrameTransform(o->unk6C, m, 0);
}

// Moves a matrix
static inline void fn_setPos(RwMatrixTag* m, const Struct_80007C74& pos) {
    m->pos.x = pos.x;
    m->pos.y = pos.y;
    m->pos.z = pos.z;
}

// Scales the axes of a matrix
static inline void fn_scale(RwMatrixTag* m, float x, float y, float z) {
    m->right.x *= x;
    m->right.y *= x;
    m->right.z *= x;
    m->up.x *= y;
    m->up.y *= y;
    m->up.z *= y;
    m->at.x *= z;
    m->at.y *= z;
    m->at.z *= z;
}

// Gives a matrix new scales
static inline void fn_setScale(RwMatrixTag* m, float x, float y, float z) {
    fn_80094B58(reinterpret_cast<Struct_80007BC8*>(m), 0);
    fn_scale(m, x, y, z);
}

// Sizes the spotlight's matrix for an entry that has the size scale
static inline void fn_fitSpotlight(RwMatrixTag* m, const Struct_80007C74& scale) {
    fn_setScale(m, 0.7f * scale.x, 0.7f * scale.y, 1.0f);
}

// 0x802A6F78
Struct_802A6F78::Struct_802A6F78() : Struct_8002CE84(0, 4, 0) {
    unk1F8 = -1;
    unk1F4 = 0;
    unk1FC = 0.5f;
    unk200 = false;
    unk204 = 0.0f;
    unk20A = false;
    unk20B = false;
    unk208 = false;
    unk209 = true;
    unk20C = 0.0f;
    unk210 = 0.0f;
    unk214 = 0.0f;
    unk218 = 0.0f;
    unk21C = 0.0f;
    unk220 = 0.0f;
    unk224 = 0.0f;
    unk228 = 0.0f;
    unk22C = 0;
    unk230 = 0;
    unk234 = 0;
    unk238 = false;
    unk23C = 0;
    unk240 = 0;
    unk244 = false;
    unk248 = 0;
    unk250 = 0;
    unk24C = 0;
    unk269 = false;
    unk254 = true;
    unk258.unk0 = 0xFF;
    unk258.unk1 = 0xF2;
    unk258.unk2 = 0;
    unk258.unk3 = 0xFF;
    unk25C.unk0 = 0xF9;
    unk25C.unk1 = 0x7C;
    unk25C.unk2 = 0x21;
    unk25C.unk3 = 0xFF;
    unk260 = 0.0f;
    unk264 = 0.0f;
    unk268 = false;
}

// 0x802A70A0
Struct_802A6F78::~Struct_802A6F78() {
    fn_802A9124();
}

// 0x802A7128
Struct_802A6F78* fn_802A7128(Struct_80021F3C* o, Struct_802AA500_Data* data) {
    Struct_802A6F78* part =
        static_cast<Struct_802A6F78*>(fn_800959F4(sizeof(Struct_802A6F78), 0));
    new (part) Struct_802A6F78;
    part->fn_vt10(o);
    switch (data->unk78) {
    case 0:
        part->unk28 = 0;
        break;
    case 1:
        part->unk28 = 1;
        break;
    case 2:
        part->unk28 = 2;
        break;
    }
    fn_802AA3E0(lbl_804E6770);
    return part;
}

// 0x802A71E8
void Struct_802A6F78::fn_vt0C() {
    this->~Struct_802A6F78();
    fn_80095A24(this);
    fn_802A9124();
}

// 0x802A7234
bool Struct_802A6F78::fn_vt14() {
    return true;
}

// 0x802A723C
// Sets the browser up: its screen, the entries, the title and number, and the spotlight
void Struct_802A6F78::fn_802A723C() {
    unk24C = fn_801F66E8();
    unk248 = unk24C->fn_vt58(lbl_804E6298, Struct_8009A2A8::fn_empty());
    if (unk248 == 0) {
        return;
    }
    unk248->unk1C = unk24C;
    unk248->unk5C = 1;
    unk248->unk60 = 2;
    unk248->unk48 = 4;
    {
        Struct_8009A2A8 text;
        unk23C = 0;
        if (unk28 == 1) {
            unk23C = 0x32;
        }
        if (unk28 == 2) {
            unk23C = 0x64;
        }
        fn_802A8F08();
        unk24C->fn_vt70(lbl_804E6298);
        unk22C = static_cast<Struct_801F377C*>(unk248->fn_801E155C("cardsHeader", 0, -1));
        if (unk22C != 0) {
            text.fn_8009B4D8("%i-%i", 0x3ED, unk23C + 0x28);
            unk22C->unk68 = 3;
            unk22C->unk6E = false;
            unk22C->fn_801E8F3C(0.5f, 0.05f, 0.0f, 3);
            unk22C->fn_801F4774(lbl_804E6290);
            unk22C->fn_vt54(text);
            unk22C->fn_801E96B8(2.0f, 2.0f, 0.0f, 3);
            unk22C->fn_vt28(true);
        }
        unk230 = static_cast<Struct_801F377C*>(unk248->fn_801E155C("cardText", 0, -1));
        if (unk230 != 0) {
            if (unk1F8 == -1) {
                unk1F8 = 0;
            }
            // The number of the first one (99 while it's locked)
            text.fn_8009B4D8("%i-%i", 0x3ED, unk2C[unk1F8]->unk4 ? unk1F8 + 1 + unk23C : 0x63);
            unk230->unk68 = 5;
            unk230->unk6E = false;
            unk230->fn_801E8F3C(0.5f, 0.925f, 0.0f, 3);
            unk230->fn_801F4774(lbl_804E6294);
            unk230->fn_vt54(text);
            if (!unk2C.unk0[unk1F8]->unk4) {
                unk230->fn_801E8E20(&unk25C, 0.0f);
            } else {
                unk230->fn_801E8E20(&unk258, 0.0f);
            }
            unk230->unk94 = 4;
            unk230->fn_801F4E00(2);
            fn_setSpacing(unk230, 0.3f);
            unk230->fn_vt28(true);
        }
        unk248->unk68 = true;
    }
    unk240 = Struct_80023F8C::unk4->unk50->fn_8005E4E0("Spotlight_Mask");
    Struct_8009A2A8 name;
    Struct_8009A2A8 prefix;
    switch (unk28) {
    case 1:
        prefix = "DUM_Figurine_";
        break;
    case 0:
        prefix = "DUM_Card_";
        break;
    case 2:
        prefix = "DUM_csFig_";
        break;
    }
    name.fn_8009B4D8("%s%i", prefix.fn_80069074(), unk1F8);
    Struct_80007C74 pos(0.0f, 0.0f, 0.0f);
    Struct_80021F3C* dummy = Struct_80023F8C::unk4->unk50->fn_8005E4E0(name.fn_80069074());
    Struct_80104D88_Matrix dummyMatrix;
    if (dummy != 0) {
        dummyMatrix = fn_matrix(dummy);
        pos = dummyMatrix.unk0.pos;
    }
    if (unk240 != 0) {
        Struct_80104D88_Matrix m = fn_matrix(unk240);
        Struct_80007C74 scale;
        fn_80094F10(&dummyMatrix.unk0, &scale);
        Struct_80007C74 at(0.5f + pos.x, pos.y, pos.z);
        fn_setPos(&m.unk0, at);
        fn_scale(&m.unk0, 0.7f * scale.x, 0.7f * scale.y, 1.0f);
        fn_setMatrix(unk240, &m.unk0);
    }
    if (sqrtf(pos.fn_lengthSq()) > 0.0f) {
        fn_802A98F0(&pos);
    }
    unk1F4 = unk1F8;
}

// 0x802A7A44
// Moves the selection, zooms in and out, and turns the entry
void Struct_802A6F78::fn_vt2C(float dt) {
    if (!unk268) {
        return;
    }
    unk238 = false;
    if (unk200) {
        unk204 += dt;
        if (unk204 >= unk1FC) {
            unk200 = false;
            unk204 = 0.0f;
        }
    } else if (!unk20A && !unk20B && !unk200) {
        Struct_80023FF8* camera = fn_camera();
        Struct_800C7EFC_Nav nav = lbl_804C30D8;
        if (camera != 0 && (!unk208 || (unk208 && unk28 == 1) || (unk208 && unk28 == 2))) {
            bool moved = false;
            if (unk28 == 0) {
                if (nav.unk10 == 4) {
                    if (unk1F4 != 9 && unk1F4 != 0x12 && unk1F4 != 0x1B) {
                        moved = true;
                        unk1F4++;
                    }
                } else if (nav.unk10 == 3) {
                    if (unk1F4 != 0 && unk1F4 != 0xA && unk1F4 != 0x13) {
                        moved = true;
                        unk1F4--;
                    }
                } else if (nav.unk10 == 1 && unk1F4 > 9) {
                    if (unk1F4 >= 0xA && unk1F4 <= 0xD) {
                        moved = true;
                        unk1F4 -= 0xA;
                    } else if (unk1F4 >= 0xE && unk1F4 <= 0x1B) {
                        moved = true;
                        unk1F4 -= 9;
                    }
                } else if (nav.unk10 == 2 && unk1F4 < 0x13) {
                    if (unk1F4 >= 0 && unk1F4 <= 4) {
                        moved = true;
                        unk1F4 += 0xA;
                    } else if (unk1F4 >= 5 && unk1F4 <= 0x12) {
                        moved = true;
                        unk1F4 += 9;
                    }
                }
            } else if (!unk208 && unk28 == 1) {
                if (nav.unk10 == 4 && unk1F4 != 2 && unk1F4 != 6 && unk1F4 != 0xB && unk1F4 != 0x13 &&
                    unk1F4 < 0x1A) {
                    if (unk1F4 == 0xD) {
                        moved = true;
                        unk1F4 = 0xB;
                    } else if (unk1F4 < 0x1B) {
                        moved = true;
                        unk1F4++;
                    }
                } else if (nav.unk10 == 3 && unk1F4 > 0 && unk1F4 != 3 && unk1F4 != 7 &&
                           unk1F4 != 0xE && unk1F4 != 0x14) {
                    if (unk1F4 == 0xC) {
                        moved = true;
                        unk1F4 = 7;
                    } else if (unk1F4 > 0) {
                        moved = true;
                        unk1F4--;
                    }
                } else if (nav.unk10 == 1) {
                    int step = fn_802A9750();
                    moved = true;
                    unk1F4 += step;
                } else if (nav.unk10 == 2) {
                    int step = fn_802A982C();
                    moved = true;
                    unk1F4 += step;
                }
            } else if (!unk208 && unk28 == 2) {
                if (nav.unk10 == 4 && unk1F4 != 2 && unk1F4 != 5 && unk1F4 != 8) {
                    moved = true;
                    unk1F4++;
                } else if (nav.unk10 == 3 && unk1F4 != 6 && unk1F4 != 3 && unk1F4 != 0) {
                    moved = true;
                    unk1F4--;
                } else if (nav.unk10 == 1 && unk1F4 != 0 && unk1F4 != 1 && unk1F4 != 2) {
                    moved = true;
                    unk1F4 -= 3;
                } else if (nav.unk10 == 2 && unk1F4 != 6 && unk1F4 != 7 && unk1F4 != 8) {
                    moved = true;
                    unk1F4 += 3;
                }
            } else if (unk208 && (unk28 == 1 || unk28 == 2)) {
                bool turned = false;
                if (nav.unk10 == 4) {
                    Struct_80104D88_Matrix m = fn_matrix(unk234);
                    fn_turn(&m.unk0, 0.05f);
                    unk260 += 0.05f;
                    fn_setMatrix(unk234, &m.unk0);
                    unk238 = true;
                    turned = true;
                    unk254 = false;
                } else if (nav.unk10 == 3) {
                    Struct_80104D88_Matrix m = fn_matrix(unk234);
                    fn_turn(&m.unk0, -0.05f);
                    unk260 -= 0.05f;
                    fn_setMatrix(unk234, &m.unk0);
                    unk238 = true;
                    turned = true;
                    unk254 = false;
                } else {
                    unk238 = false;
                }
                if (!unk254) {
                    if (turned) {
                        if (unk250 == 0) {
                            unk250 = Struct_80023F8C::unk4->fn_80022EF4()
                                         ->fn_80047F68(lbl_804E629C, false, 0.0f);
                        }
                    } else if (unk250 != 0) {
                        unk250->fn_80047AB4(0.0f, false);
                        unk250 = 0;
                    }
                }
            }
            if (moved) {
                Struct_8009A2A8 name;
                Struct_8009A2A8 prefix;
                switch (unk28) {
                case 1:
                    prefix = "DUM_Figurine_";
                    break;
                case 0:
                    prefix = "DUM_Card_";
                    break;
                case 2:
                    prefix = "DUM_csFig_";
                    break;
                }
                name.fn_8009B4D8("%s%i", prefix.fn_80069074(), unk1F4);
                Struct_80021F3C* dummy =
                    Struct_80023F8C::unk4->unk50->fn_8005E4E0(name.fn_80069074());
                camera->fn_8002563C(dummy, 1.0f);
                Struct_80031DC8_Matrix dummyMatrix = dummy->unk6C->unk10;
                Struct_80007C74 scale(0.0f, 0.0f, 0.0f);
                fn_80094F10(&dummyMatrix, &scale);
                unk200 = true;
                unk204 = 0.0f;
                int number;
                if (unk2C.unk0[unk1F4]->unk4) {
                    number = unk1F4 + unk23C + 1;
                    fn_801F66E8()->unkE0->fn_80261D30(0xD);
                    unk230->fn_801E8E20(&unk258, 0.0f);
                } else {
                    number = 0x63;
                    fn_801F66E8()->unkE0->fn_80261D30(0xC);
                    unk230->fn_801E8E20(&unk25C, 0.0f);
                }
                Struct_8009A2A8 text;
                text.fn_8009B4D8("%i-%i", 0x3ED, number);
                unk230->fn_vt54(text);
                Struct_80021F3C* o = fn_getObject(unk2C.unk0[unk1F4]->unk0);
                if (o != 0) {
                    Struct_80031DC8_Matrix objectMatrix = o->unk6C->unk10;
                    Struct_80007C74 pos = objectMatrix.pos;
                    Struct_80104D88_Matrix m = fn_matrix(unk240);
                    if (unk1F4 == 9 && unk28 == 1) {
                        fn_setPos(&m.unk0, Struct_80007C74(0.7f + pos.x, pos.y, pos.z));
                    } else {
                        fn_setPos(&m.unk0, Struct_80007C74(0.5f + pos.x, pos.y, pos.z));
                    }
                    fn_fitSpotlight(&m.unk0, scale);
                    fn_setMatrix(unk240, &m.unk0);
                    fn_802A98F0(&pos);
                }
            }
        }
        if (lbl_804C30D8.fn_isDown(13) && !unk208 && unk2C.unk0[unk1F4]->unk4) {
            unk209 = false;
            Struct_8010BFDC* zoomView = lbl_804E6A20->fn_first();
            const char* cameraName = "";
            cameraName = "CAM_Zoomed";
            if (unk28 == 1) {
                switch (fn_802A9EB0(unk1F4)) {
                case 0:
                    cameraName = lbl_804E62A8;
                    break;
                case 1:
                    cameraName = lbl_804E62A0;
                    break;
                case 2:
                    cameraName = lbl_804E62A4;
                    break;
                case 3:
                    cameraName = lbl_804E62A8;
                    break;
                case 4:
                    cameraName = lbl_804E62AC;
                    break;
                default:
                    cameraName = lbl_804E62A8;
                    break;
                }
            }
            if (unk28 == 0 && fn_802AA024(unk1F4)) {
                cameraName = lbl_804E62B0;
            }
            zoomView->fn_8010C3A8(static_cast<Struct_80023FF8*>(
                                      Struct_80023F8C::unk4->unk50->fn_8005E4E0(cameraName)),
                                  false, 0.5f);
            unk20A = true;
            unk209 = false;
            if (unk28 == 1 || unk28 == 2) {
                fn_801F66E8()->unkE0->fn_80261D30(0xE);
            } else {
                fn_801F66E8()->unkE0->fn_80261D30(0xF);
            }
        }
        if (lbl_804C30D8.fn_isDown(16)) {
            if (unk208) {
                lbl_804E6A20->fn_first()->fn_8010C9A0(0.5f);
                unk20B = true;
                unk208 = false;
                if (unk28 == 1 || unk28 == 2) {
                    fn_802AA0A8();
                }
            }
            if (unk209) {
                fn_802A9DD8();
            }
        }
    } else if (unk20A || unk20B) {
        unk224 += dt;
        unk228 = unk224 / 0.5f;
        Struct_8010BFDC* view = lbl_804E6A20->fn_first();
        if (view != 0) {
            view->fn_8010C1A0();
        }
        if (unk20B && (unk28 == 1 || unk28 == 2) && unk234 != 0) {
            Struct_80104D88_Matrix m = fn_matrix(unk234);
            fn_turn(&m.unk0, unk264);
            fn_setMatrix(unk234, &m.unk0);
        }
        if (unk228 >= 1.0f) {
            unk228 = 0.0f;
            unk224 = 0.0f;
            if (unk20A) {
                unk208 = true;
                unk20A = false;
                Struct_8009A2A8 none("");
                unk22C->fn_vt5C(none.fn_80069074());
                unk230->fn_vt5C(none.fn_80069074());
                if (unk28 == 1 || unk28 == 2) {
                    unk254 = true;
                }
            }
            if (unk20B) {
                unk20B = false;
                unk209 = true;
                Struct_8009A2A8 text;
                text.fn_8009B4D8("%i-%i", 0x3ED, unk23C + 0x28);
                unk22C->fn_vt54(text);
                int number;
                if (unk2C.unk0[unk1F4]->unk4) {
                    number = unk1F4 + unk23C + 1;
                    fn_801F66E8()->unkE0->fn_80261D30(0xD);
                } else {
                    number = 0x63;
                    fn_801F66E8()->unkE0->fn_80261D30(0xC);
                }
                text.fn_8009B4D8("%i-%i", 0x3ED, number);
                unk230->fn_vt54(text);
                unk260 = 0.0f;
            }
        }
    }
    if (unk208 && (unk28 == 1 || unk28 == 2)) {
        Struct_802A91F4_Entry* entry = unk2C.unk0[unk1F4];
        if (entry->unk4 && !unk238 && unk254) {
            unk234 = fn_getObject(entry->unk0);
            Struct_80104D88_Matrix m = fn_matrix(unk234);
            fn_turn(&m.unk0, 0.025f);
            unk260 += 0.025f;
            fn_setMatrix(unk234, &m.unk0);
            if (unk250 == 0) {
                unk250 = Struct_80023F8C::unk4->fn_80022EF4()
                             ->fn_80047F68(lbl_804E629C, false, 0.0f);
            }
        }
    }
    if (unk209 && (unk28 == 1 || unk28 == 2)) {
        if (unk250 != 0) {
            unk250->fn_80047AB4(0.0f, false);
            unk250 = 0;
        }
    }
}

// 0x802A8F08
// Makes the entries and points the camera at the first unlocked one
void Struct_802A6F78::fn_802A8F08() {
    int count;
    switch (unk28) {
    case 0:
        count = 0x1C;
        fn_802A9B5C();
        break;
    case 1:
        count = 0x1B;
        fn_802A9C98();
        break;
    case 2:
        return;
    }
    for (int i = 0; i < count; i++) {
        Struct_802A91F4_Entry* entry = fn_802A91F4(i);
        unk2C.fn_80009A94(entry);
        if (unk1F8 == -1 && entry->unk4) {
            unk1F8 = i;
        }
    }
    Struct_80023FF8* camera = fn_camera();
    Struct_8009A2A8 name;
    Struct_8009A2A8 prefix;
    switch (unk28) {
    case 1:
        prefix = "DUM_Figurine_";
        break;
    case 0:
        prefix = "DUM_Card_";
        break;
    case 2:
        prefix = "DUM_csFig_";
        break;
    }
    name.fn_8009B4D8("%s%i", prefix.fn_80069074(), unk1F8);
    camera->fn_8002563C(Struct_80023F8C::unk4->unk50->fn_8005E4E0(name.fn_80069074()), 1.0f);
}

// 0x802A9124
// Deletes the entries and their objects
void Struct_802A6F78::fn_802A9124() {
    while (fn_numEntries() > 0) {
        Struct_802A91F4_Entry* entry = unk2C.unk0[0];
        Struct_80021F3C* o = fn_getObject(entry->unk0);
        unk2C.fn_removeAt(0);
        delete entry;
        if (o != 0) {
            o->fn_vt20();
        }
    }
}

// Not in the game (the linker stripped it): its strings come before "Card_" in the pool. What it did
// is a guess: finds a figurine's model.
Struct_80021F3C* fn_figurine(Struct_8005DF84* world, int i) {
    Struct_8009A2A8 name;
    name.fn_8009B4D8("%s%i", "Figurine_", i + 1);
    Struct_80021F3C* o = world->fn_vt48(name.fn_80069074(), 0, "zpw", false);
    if (o == 0) {
        o = world->fn_vt48("Unattained_Card", 0, "zpw", false);
    }
    return o;
}

// 0x802A91F4
// Makes entry i: its object, put where its dummy is
Struct_802A91F4_Entry* Struct_802A6F78::fn_802A91F4(int i) {
    Struct_8005DF84* world = Struct_80023F8C::unk4->unk50;
    Struct_802A91F4_Entry* entry = new Struct_802A91F4_Entry;
    entry->unk4 = false;
    const char* game;
    int award;
    switch (unk28) {
    case 0: {
        const Struct_802A9B5C_Item& item = unk3C[i];
        game = item.unk0;
        award = item.unk4;
        break;
    }
    case 1: {
        const Struct_802A9B5C_Item& item = unk11C[i];
        game = item.unk0;
        award = item.unk4;
        break;
    }
    case 2:
        entry->unk4 = true;
        break;
    }
    if (unk28 != 2) {
        int index = fn_800C5BF0(game);
        switch (award) {
        case 0:
            if (fn_isUnlocked(index, 1)) {
                entry->unk4 = true;
            }
            break;
        case 1:
            if (fn_isUnlocked(index, 2)) {
                entry->unk4 = true;
            }
            break;
        case 2:
            if (fn_isUnlocked(index, 3)) {
                entry->unk4 = true;
            }
            break;
        }
    }
    Struct_8009A2A8 prefix;
    switch (unk28) {
    case 0:
        prefix = "Card_";
        break;
    case 1:
        prefix = "Figurine_";
        break;
    case 2:
        prefix = "csFig_";
        break;
    }
    Struct_8009A2A8 name;
    int number = i;
    if (unk28 == 1) {
        number = i + 1;
    }
    if (entry->unk4) {
        name.fn_8009B4D8("%s%i", prefix.fn_80069074(), number);
    } else {
        name = "Unattained_Card";
    }
    Struct_80021F3C* o;
    if (unk28 == 2) {
        if (strcmp(name.fn_80069074(), "Unattained_Card") == 0) {
            o = world->fn_vt48(name.fn_80069074(), 0, "zpw", false);
        } else {
            o = world->fn_8005E4E0(name.fn_80069074());
        }
    } else {
        o = world->fn_vt48(name.fn_80069074(), 0, "zpw", false);
    }
    if (o != 0) {
        entry->unk0 = o->unk58;
    }
    if (entry != 0) {
        Struct_8009A2A8 dummyName;
        Struct_8009A2A8 dum("DUM_");
        dummyName.fn_8009B4D8("%s%s%i", dum.fn_80069074(), prefix.fn_80069074(), i);
        Struct_80021F3C* dummy = world->fn_8005E4E0(dummyName.fn_80069074());
        if (dummy != 0) {
            Struct_80031DC8_Matrix dummyMatrix = dummy->unk6C->unk10;
            Struct_80007C74 pos = dummyMatrix.pos;
            if (o != 0) {
                Struct_80104D88_Matrix m = fn_matrix(o);
                fn_setPos(&m.unk0, pos);
                fn_setMatrix(o, &m.unk0);
            }
        }
    }
    return entry;
}

// 0x802A9750
// How far down the selection is from the entry above it (figurines)
int Struct_802A6F78::fn_802A9750() {
    int step = 0;
    if (unk1F4 < 4 || unk1F4 == 6) {
        return 0;
    }
    if (unk1F4 >= 0x14 && unk1F4 <= 0x19) {
        return -6;
    }
    switch (unk1F4) {
    case 4:
        return -4;
    case 5:
        return -3;
    case 7:
        return -4;
    case 8:
        return -4;
    case 9:
        return -8;
    case 10:
        return -5;
    case 11:
        return -5;
    case 12:
        return -4;
    case 13:
        return -3;
    case 14:
        return -7;
    case 15:
        return -3;
    case 16:
        return -7;
    case 17:
        return -8;
    case 18:
        return -5;
    case 19:
        return -8;
    case 26:
        step = -7;
    case 6:
    case 20:
    case 21:
    case 22:
    case 23:
    case 24:
    case 25:
        break;
    }
    return step;
}

// 0x802A982C
// How far up the selection is from the entry below it (figurines)
int Struct_802A6F78::fn_802A982C() {
    int step = 0;
    if (unk1F4 > 0x13) {
        return 0;
    }
    if (unk1F4 <= 0x13 && unk1F4 > 0xE) {
        return 7;
    }
    switch (unk1F4) {
    case 0:
        return 4;
    case 1:
        return 8;
    case 2:
        return 3;
    case 3:
        return 4;
    case 4:
        return 4;
    case 5:
        return 5;
    case 6:
        return 5;
    case 7:
        return 7;
    case 8:
        return 4;
    case 9:
        return 7;
    case 10:
        return 3;
    case 11:
        return 8;
    case 12:
        return 3;
    case 13:
        return 5;
    case 14:
        step = 6;
        break;
    }
    return step;
}

// 0x802A98F0
// Updates only the entries near a point
void Struct_802A6F78::fn_802A98F0(const Struct_80007C74* pos) {
    if (fn_numEntries() > 0) {
        for (int i = 0; i < fn_numEntries(); i++) {
            Struct_80021F3C* o = fn_getObject(unk2C[i]->unk0);
            if (o != 0) {
                Struct_80031DC8_Matrix m = o->unk6C->unk10;
                if (sqrtf((*pos - m.pos).fn_lengthSq()) > 3.0f) {
                    o->fn_80022FC8(false);
                } else {
                    o->fn_80023128(false);
                }
            }
        }
    }
}

// 0x802A9B5C
// Which award unlocks each card
void Struct_802A6F78::fn_802A9B5C() {
    unk3C[0].unk0 = "mg_0010";
    unk3C[0].unk4 = 2;
    unk3C[1].unk0 = "mg_0044";
    unk3C[1].unk4 = 0;
    unk3C[2].unk0 = "mg_0017";
    unk3C[2].unk4 = 1;
    unk3C[3].unk0 = "mg_0032";
    unk3C[3].unk4 = 1;
    unk3C[4].unk0 = "mg_0003";
    unk3C[4].unk4 = 1;
    unk3C[5].unk0 = "mg_0042";
    unk3C[5].unk4 = 2;
    unk3C[6].unk0 = "mg_0032";
    unk3C[6].unk4 = 0;
    unk3C[7].unk0 = "mg_0017";
    unk3C[7].unk4 = 0;
    unk3C[8].unk0 = "mg_0026";
    unk3C[8].unk4 = 2;
    unk3C[9].unk0 = "mg_0010";
    unk3C[9].unk4 = 0;
    unk3C[10].unk0 = "mg_0043";
    unk3C[10].unk4 = 2;
    unk3C[11].unk0 = "mg_0026";
    unk3C[11].unk4 = 1;
    unk3C[12].unk0 = "mg_0044";
    unk3C[12].unk4 = 1;
    unk3C[13].unk0 = "mg_0044";
    unk3C[13].unk4 = 2;
    unk3C[14].unk0 = "mg_0042";
    unk3C[14].unk4 = 0;
    unk3C[15].unk0 = "mg_0013";
    unk3C[15].unk4 = 1;
    unk3C[16].unk0 = "mg_0003";
    unk3C[16].unk4 = 2;
    unk3C[17].unk0 = "mg_0003";
    unk3C[17].unk4 = 0;
    unk3C[18].unk0 = "mg_0010";
    unk3C[18].unk4 = 1;
    unk3C[19].unk0 = "mg_0026";
    unk3C[19].unk4 = 0;
    unk3C[20].unk0 = "mg_0008";
    unk3C[20].unk4 = 2;
    unk3C[21].unk0 = "mg_0017";
    unk3C[21].unk4 = 2;
    unk3C[22].unk0 = "mg_0013";
    unk3C[22].unk4 = 0;
    unk3C[23].unk0 = "mg_0043";
    unk3C[23].unk4 = 1;
    unk3C[24].unk0 = "mg_0013";
    unk3C[24].unk4 = 2;
    unk3C[25].unk0 = "mg_0032";
    unk3C[25].unk4 = 2;
    unk3C[26].unk0 = "mg_0043";
    unk3C[26].unk4 = 0;
    unk3C[27].unk0 = "mg_0042";
    unk3C[27].unk4 = 1;
}

// 0x802A9C98
// Which award unlocks each figurine
void Struct_802A6F78::fn_802A9C98() {
    unk11C[0].unk0 = "mg_0001";
    unk11C[0].unk4 = 2;
    unk11C[1].unk0 = "mg_0005";
    unk11C[1].unk4 = 2;
    unk11C[2].unk0 = "mg_0012";
    unk11C[2].unk4 = 2;
    unk11C[3].unk0 = "mg_0002";
    unk11C[3].unk4 = 2;
    unk11C[4].unk0 = "mg_0002";
    unk11C[4].unk4 = 0;
    unk11C[5].unk0 = "mg_0012";
    unk11C[5].unk4 = 0;
    unk11C[6].unk0 = "mg_0011";
    unk11C[6].unk4 = 2;
    unk11C[7].unk0 = "mg_0036";
    unk11C[7].unk4 = 2;
    unk11C[8].unk0 = "mg_0027";
    unk11C[8].unk4 = 0;
    unk11C[9].unk0 = "mg_0046";
    unk11C[9].unk4 = 2;
    unk11C[10].unk0 = "mg_0005";
    unk11C[10].unk4 = 0;
    unk11C[11].unk0 = "mg_0019";
    unk11C[11].unk4 = 2;
    unk11C[12].unk0 = "mg_0001";
    unk11C[12].unk4 = 0;
    unk11C[13].unk0 = "mg_0036";
    unk11C[13].unk4 = 0;
    unk11C[14].unk0 = "mg_0027";
    unk11C[14].unk4 = 2;
    unk11C[15].unk0 = "mg_0002";
    unk11C[15].unk4 = 1;
    unk11C[16].unk0 = "mg_0001";
    unk11C[16].unk4 = 1;
    unk11C[17].unk0 = "mg_0005";
    unk11C[17].unk4 = 1;
    unk11C[18].unk0 = "mg_0012";
    unk11C[18].unk4 = 1;
    unk11C[19].unk0 = "mg_0097";
    unk11C[19].unk4 = 2;
    unk11C[20].unk0 = "mg_0011";
    unk11C[20].unk4 = 0;
    unk11C[21].unk0 = "mg_0019";
    unk11C[21].unk4 = 1;
    unk11C[22].unk0 = "mg_0036";
    unk11C[22].unk4 = 1;
    unk11C[23].unk0 = "mg_0027";
    unk11C[23].unk4 = 1;
    unk11C[24].unk0 = "mg_0097";
    unk11C[24].unk4 = 1;
    unk11C[25].unk0 = "mg_0011";
    unk11C[25].unk4 = 1;
    unk11C[26].unk0 = "mg_0019";
    unk11C[26].unk4 = 0;
}

// 0x802A9DD8
// Leaves the browser
void Struct_802A6F78::fn_802A9DD8() {
    fn_802A9124();
    fn_800DAB80(0);
}

// 0x802A9EB0
// Which of the zoom cameras a figurine takes
int Struct_802A6F78::fn_802A9EB0(int i) {
    static const int tiny[8] = {4, 5, 8, 10, 12, 13, 20, 26};
    static const int small[9] = {15, 16, 17, 18, 21, 22, 23, 24, 25};
    if (i == 9) {
        return 4;
    }
    for (int k = 0; k < 8; k++) {
        if (i == tiny[k]) {
            return 1;
        }
    }
    for (int k = 0; k < 9; k++) {
        if (i == small[k]) {
            return 2;
        }
    }
    return 3;
}

// 0x802AA024
// Whether a card takes the other zoom camera
bool Struct_802A6F78::fn_802AA024(int i) {
    static const int wide[6] = {14, 16, 18, 21, 24, 26};
    for (int k = 0; k < 6; k++) {
        if (i == wide[k]) {
            return true;
        }
    }
    return false;
}

// 0x802AA0A8
// Works out the step that turns the entry back to the front
void Struct_802A6F78::fn_802AA0A8() {
    unk260 = fmod(unk260, 6.2831855f);
    bool forwards = false;
    if ((unk260 > 0.0f && unk260 > 3.1415927f) ||
        (unk260 < 0.0f && fabsf(unk260) < 3.1415927f)) {
        forwards = true;
    }
    float angle;
    if (forwards) {
        if (unk260 < 0.0f) {
            angle = fabsf(unk260);
        } else {
            angle = 6.2831855f - unk260;
        }
    } else {
        if (unk260 > 0.0f) {
            angle = unk260;
        } else {
            angle = 6.2831855f - fabsf(unk260);
        }
    }
    unk264 = angle / 0.5f / 60.0f;
    if (!forwards) {
        unk264 *= -1.0f;
    }
}

// The browser's mode part of a script thread's object (0 if it isn't one)
static inline Struct_802A6F78* fn_thisBrowser(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return 0;
    }
    if (o->fn_vt44() != 0x88) {
        return 0;
    }
    return static_cast<Struct_802A6F78*>(o->unk34);
}

// 0x802AA1AC
// Script: sets the browser up
int fn_802AA1AC(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_802A6F78* part = fn_thisBrowser(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    part->fn_802A723C();
    return GM_OK;
}

// 0x802AA250
// Script: shows the overlay for the first unlocked entry
int fn_802AA250(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_802A6F78* part = fn_thisBrowser(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    Struct_802A91F4_Entry* entry = part->unk2C.unk0[part->unk1F8];
    if (entry != 0) {
        if (entry->unk4) {
            fn_801F66E8()->unkE0->fn_80261D30(0xD);
        } else {
            fn_801F66E8()->unkE0->fn_80261D30(0xC);
        }
    }
    return GM_OK;
}

// 0x802AA338
// Script: turns the browser's input on
int fn_802AA338(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_802A6F78* part = fn_thisBrowser(a_thread);
    if (part == 0) {
        return GM_EXCEPTION;
    }
    part->unk268 = true;
    return GM_OK;
}

gmFunctionEntry lbl_803A1CD0[3] = {
    {"IThinkBrowserManager_PerformInit", fn_802AA1AC},
    {"IThinkBrowserManager_PerformOverlayShow", fn_802AA250},
    {"IThinkBrowserManager_EnableInput", fn_802AA338},
};

// 0x802AA3E0
void fn_802AA3E0(gmMachine* m) {
    m->RegisterTypeLibrary(lbl_804E6800, lbl_803A1CD0, 3);
}
