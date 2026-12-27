// The file name is made up (the original's isn't known).
// The character select screen: up to four players join, pick their characters and the computer
// players' characters and skills, which are saved in the profile before going on to the level
// select. The names are made up.

#include "game/menus/unk_80293A48.h"
#include "game/menus/unk_80179FA4.h"
#include "game/menus/unk_8026FD28.h"

#include "engine/camera/unk_80023FF8.h"
#include "engine/input/unk_80029550.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/sound/unk_80047788.h"
#include "engine/world/unk_8005C3B0.h"
#include "game/rendering/unk_8010BC20.h"
#include "engine/input/unk_8006FB30.h"
#include "game/system/unk_800C5BDC.h"
#include "game/system/unk_800CB2A0.h"
#include "engine/system/unk_8002096C.h"
#include "game/system/unk_800FD4DC.h"
#include "game/ui/widgets/unk_801F377C.h"
#include "game/ui/widgets/unk_801F4F98.h"
#include "game/ui/unk_80260A60.h"
#include "game/ui/widgets/unk_80262414.h"
#include "game/ui/widgets/unk_80262F40.h"
#include "game/unk_ids.h"
#include <new>
#include <string.h>

extern "C" int stricmp(const char* a, const char* b);

// The camera's mode part, as this unit reads it
struct Struct_80298364_Mode {
    /* 0x00 */ char unk0[0x2C];
    /* 0x2C */ float unk2C;  // how far it's faded in
};

// The parts of the textures the frames are cut from: each quarter, and all of it
static const float lbl_803905F0[4] = {0.0f, 0.0f, 0.5f, 0.5f};
static const float lbl_80390600[4] = {0.5f, 0.0f, 1.0f, 0.5f};
static const float lbl_80390610[4] = {0.0f, 0.5f, 0.5f, 1.0f};
static const float lbl_80390620[4] = {0.5f, 0.5f, 1.0f, 1.0f};
static const float lbl_80390630[4] = {0.0f, 0.0f, 1.0f, 1.0f};

// The screen's strings, fonts, widgets and textures (nothing uses the ones named by what they say:
// the linker left those pointers out of the game, but their strings are still there)
const char* lbl_804E61B8 = "1000-305";
const char* lbl_804E61BC = "sbOptions.fon";
const char* lbl_804E61C0 = "sbcharselprompts.fon";
const char* lbl_804E61C4 = "CharSelection";
const char* lbl_804E61C8 = "PlayerBackground";
const char* lbl_804E61CC = "PlayerSkill";
const char* lbl_804E61D0 = "PlayerNumber";
const char* lbl_804E61D4 = "PlayerSelected";
const char* lbl_804E61D8 = "CharSpinner";
const char* lbl_804E61DC = "Character";
const char* lbl_playerFx = "PlayerFx";
const char* lbl_skillMenu = "SkillMenu";
const char* lbl_804E61E0 = "PlayerPrompt";
const char* lbl_804E61E4 = "tx8_fe_character_square";
const char* lbl_804E61E8 = "tx8_fe_character_square_selected";
const char* lbl_804E61EC = "tx8_fe_character_square_com";
const char* lbl_804E61F0 = "tx8_hud_bubble";
const char* lbl_804E61F4 = "tx8_hud_bubble_pop";
const char* lbl_804E61F8 = "tx8_hud_bubble_choose_com";
const char* lbl_bubbleComCharacter = "tx8_hud_bubble_com_character";
const char* lbl_804E61FC = "tx8_hud_bubble_press_start";
const char* lbl_804E6200 = "tx8_hud_bubble_no_gamepad";
const char* lbl_804E6204 = "tx8_fe_player_number";
const char* lbl_804E6208 = "_in";
const char* lbl_804E620C = "_out";
const char* lbl_804E6210 = "tx8_fe_sponge";
const char* lbl_804E6214 = "tx8_fe_squidward";
const char* lbl_804E6218 = "tx8_fe_sandy";
const char* lbl_804E621C = "tx8_fe_plankton";
const char* lbl_804E6220 = "tx8_fe_patrick";
const char* lbl_804E6224 = "tx8_fe_krabs";
const char* lbl_countDown = "CountDown";
const char* lbl_804E6228 = "tx8_fe_countdown";
const char* lbl_playerBubble = "FX_PlayerBubble";
const char* lbl_playerBubblePop = "FX_PlayerBubblePop";
const char* lbl_804E622C = "1000-450";
const char* lbl_804E6230 = "1000-451";
const char* lbl_804E6234 = "1000-452";
const char* lbl_804E6238 = "1000-453";
const char* lbl_804E623C = "1000-454";
const char* lbl_804E6240 = "1000-455";
const char* lbl_804E6244 = "SkillMenuEasy";
const char* lbl_804E6248 = "SkillMenuMed";
const char* lbl_804E624C = "SkillMenuHard";
const char* lbl_804E6250 = "fe_bubble";
const char* lbl_804E6254 = "css_bubblepop";
const char* lbl_804E6258 = "1000-461";
const char* lbl_804E625C = "1000-460";
const char* lbl_1000_462 = "1000-462";
const char* lbl_1000_463 = "1000-463";
const char* lbl_1000_464 = "1000-464";
const char* lbl_1000_465 = "1000-465";
const char* lbl_1000_466 = "1000-466";
const char* lbl_1000_467 = "1000-467";
const char* lbl_804E6260 = "1000-468";
const char* lbl_804E6264 = "1000-469";
const char* lbl_804E6268 = "1000-470";
const char* lbl_804E626C = "1000-471";

// The characters whose names are compared first
static Struct_80399968* lbl_803A17A8[4] = {
    fn_800C5C6C(0),
    fn_800C5C6C(4),
    fn_800C5C6C(2),
    fn_800C5C6C(1),
};

// 0x80293A48
Struct_80293A48::Struct_80293A48() {
    unk20F = 0;
    unk210 = 0;
    unk20A = false;
    unk20B = false;
    unk20C = false;
    unk1D0 = 0;
    unk1CC = 0;
    unk209 = true;
    unk1B8 = -1;
    unk1BC = 0;
    unk1C0 = 0;
    unk1C4 = false;
    unk1C8 = 0;
    unk20D = false;
    unk211 = false;
    unk200 = 0;
    unk208 = false;
    unk214 = -1;
    unk204 = -1;
    unk20E = false;
}

// 0x80293C6C
Struct_80293A48::~Struct_80293A48() {
    if (unk20C) {
        fn_vt18();
    }
}

// Makes a widget on a screen
template <class T>
static inline T* fn_addWidget(Struct_801E1A2C* screen, const Struct_8009A2A8& name) {
    T* w = new T(name);
    screen->fn_801E1A2C(w, -1);
    w->fn_vt10();
    return w;
}

// Loads a screen's texture
static inline void fn_loadTexture(Struct_801E1A2C* screen, const char* name) {
    screen->fn_801E243C(name, "texture");
}

// 0x80293D38
// Makes the screen: its textures and each place's widgets
bool Struct_80293A48::fn_vt0C() {
    unk1CC = unk1D0->fn_vt58(lbl_804E61C4, Struct_8009A2A8::fn_empty());
    if (unk1CC == 0) {
        return false;
    }
    fn_loadTexture(unk1CC, lbl_804E61E4);
    fn_loadTexture(unk1CC, lbl_804E61E8);
    fn_loadTexture(unk1CC, lbl_804E61EC);
    fn_loadTexture(unk1CC, lbl_804E61F8);
    fn_loadTexture(unk1CC, lbl_804E61FC);
    fn_loadTexture(unk1CC, lbl_804E6200);
    fn_loadTexture(unk1CC, lbl_804E6204);
    Struct_8009A2A8 name;
    name.fn_8009B4D8("%s%s", lbl_804E6210, lbl_804E6208);
    fn_loadTexture(unk1CC, name.fn_80069074());
    name.fn_8009B4D8("%s%s", lbl_804E6210, lbl_804E620C);
    fn_loadTexture(unk1CC, name.fn_80069074());
    name.fn_8009B4D8("%s%s", lbl_804E6214, lbl_804E6208);
    fn_loadTexture(unk1CC, name.fn_80069074());
    name.fn_8009B4D8("%s%s", lbl_804E6214, lbl_804E620C);
    fn_loadTexture(unk1CC, name.fn_80069074());
    name.fn_8009B4D8("%s%s", lbl_804E6218, lbl_804E6208);
    fn_loadTexture(unk1CC, name.fn_80069074());
    name.fn_8009B4D8("%s%s", lbl_804E6218, lbl_804E620C);
    fn_loadTexture(unk1CC, name.fn_80069074());
    name.fn_8009B4D8("%s%s", lbl_804E621C, lbl_804E6208);
    fn_loadTexture(unk1CC, name.fn_80069074());
    name.fn_8009B4D8("%s%s", lbl_804E621C, lbl_804E620C);
    fn_loadTexture(unk1CC, name.fn_80069074());
    name.fn_8009B4D8("%s%s", lbl_804E6220, lbl_804E6208);
    fn_loadTexture(unk1CC, name.fn_80069074());
    name.fn_8009B4D8("%s%s", lbl_804E6220, lbl_804E620C);
    fn_loadTexture(unk1CC, name.fn_80069074());
    name.fn_8009B4D8("%s%s", lbl_804E6224, lbl_804E6208);
    fn_loadTexture(unk1CC, name.fn_80069074());
    name.fn_8009B4D8("%s%s", lbl_804E6224, lbl_804E620C);
    fn_loadTexture(unk1CC, name.fn_80069074());
    fn_loadTexture(unk1CC, lbl_804E6228);
    unk1CC->unk5C = 1;
    unk1CC->unk60 = 2;
    unk1CC->unk48 = 4;
    fn_80297388();
    for (int i = 0; i < 4; i++) {
        if (!fn_80294F2C(i) || !fn_802953C8(i) || !fn_8029521C(i) || !fn_80295944(i) || !fn_8029675C(i)) {
            return false;
        }
    }
    unk1CC->fn_vt18();
    unk1CC->unk68 = false;
    unk20C = true;
    return true;
}

// Whether any of a pad's inputs in mask happened
static inline bool fn_pressed(unsigned int input, unsigned int mask)
{
    return input & mask ? true : false;
}

// 0x80294210
// Reads the pads, and moves each place on
bool Struct_80293A48::fn_vt10(float dt) {
    if (!unk20C) {
        return false;
    }
    if (fn_phase() == 3) {
        static_cast<Struct_80179FA4*>(unk10)->fn_vt2C(7);
        unk210 = 4;
        return true;
    }
    Struct_801E1A2C* shown = unk1D0->unk54;
    if (shown != 0 && shown->unk18.fn_size() != 0 && stricmp(shown->unk18.fn_80069074(), lbl_804E61C4) != 0) {
        return true;
    }
    if (unk214 >= 0) {
        return true;
    }
    if (unk20B && fn_phase() == 1 && unk1CC->unk3C == 0) {
        for (int i = 0; i < 4; i++) {
            char name[64];
            unk1D8.fn_80298364(dt, i);
            if (unk28[i].unk40) {
                fn_802960BC(i);
                unk28[i].unk40 = false;
            }
            lbl_804E675C->fn_vt0C(i, 0x40000);
            if (unk1C0 == 4 && fn_pressed(unk1D8.unk0[i], 0x2000) && unk28[i].unk41 == 3) {
                if (lbl_804E69C0->unkB10 == 0) {
                    fn_802974F0();
                    fn_800C8668();
                    fn_8006CA64("success");
                    unk209 = true;
                    unk210 = 4;
                    static_cast<Struct_80179FA4*>(unk10)->fn_vt2C(3);
                } else {
                    fn_802976DC();
                    unk20E = true;
                }
                return true;
            }
            switch (unk28[i].unk41) {
            case 0:
                if (fn_pressed(unk1D8.unk0[i], 0x8000)) {
                    fn_800C5D18("ui_accept");
                    fn_80296A0C(i, 1);
                    if (unk1BC == unk200) {
                        fn_802970BC();
                    }
                } else if (fn_pressed(unk1D8.unk0[i], 0x10000) && unk1BC == 0) {
                    fn_800C5D18("ui_cancel");
                    fn_80298880();
                }
                break;
            case 5: {
                int chooser = unk28[i].unk28;
                if (fn_pressed(unk1D8.unk0[chooser], 4) || fn_pressed(unk1D8.unk0[chooser], 8)) {
                    fn_80298338("css_changecharacter", false, false, 0.0f);
                    int c;
                    if (fn_pressed(unk1D8.unk0[chooser], 8)) {
                        c = fn_80297FD8(i, true);
                    } else {
                        c = fn_80297FD8(i, false);
                    }
                    fn_80297D50(c, name);
                    unk28[i].unk20 = name;
                    unk28[i].unk8->fn_802628E4(c, true);
                } else if (fn_pressed(unk1D8.unk0[chooser], 0x2000)) {
                    fn_80298338(lbl_804E6254, false, false, 0.0f);
                    fn_80296A0C(i, 6);
                } else if (fn_pressed(unk1D8.unk0[chooser], 0x10000)) {
                    fn_800C5D18("ui_cancel");
                    fn_80294E6C();
                }
                break;
            }
            case 1:
                if (fn_pressed(unk1D8.unk0[i], 4) || fn_pressed(unk1D8.unk0[i], 8)) {
                    fn_80298338("css_changecharacter", false, false, 0.0f);
                    int c;
                    if (fn_pressed(unk1D8.unk0[i], 8)) {
                        c = fn_80297FD8(i, true);
                    } else {
                        c = fn_80297FD8(i, false);
                    }
                    fn_80297D50(c, name);
                    unk28[i].unk20 = name;
                    unk28[i].unk8->fn_802628E4(c, true);
                } else if (fn_pressed(unk1D8.unk0[i], 0x2000)) {
                    fn_80298338(lbl_804E6254, false, false, 0.0f);
                    fn_80296A0C(i, 2);
                } else if (fn_pressed(unk1D8.unk0[i], 0x10000)) {
                    fn_800C5D18("ui_cancel");
                    fn_80294E6C();
                }
                break;
            case 6: {
                int chooser = unk28[i].unk28;
                if (fn_pressed(unk1D8.unk0[chooser], 4) || fn_pressed(unk1D8.unk0[chooser], 8)) {
                    fn_80298338("css_changeskill", false, false, 0.0f);
                    if (fn_pressed(unk1D8.unk0[chooser], 8)) {
                        unk28[i].unk14->fn_80263414(1);
                    } else {
                        unk28[i].unk14->fn_80263414(0);
                    }
                } else if (fn_pressed(unk1D8.unk0[chooser], 0x2000)) {
                    fn_800C5D18("ui_accept");
                    fn_80296A0C(i, 7);
                } else if (fn_pressed(unk1D8.unk0[chooser], 0x10000)) {
                    fn_800C5D18("ui_cancel");
                    fn_80294E6C();
                }
                break;
            }
            case 2:
                if (fn_pressed(unk1D8.unk0[i], 4) || fn_pressed(unk1D8.unk0[i], 8)) {
                    fn_800C5D18("ui_change");
                    if (fn_pressed(unk1D8.unk0[i], 8)) {
                        unk28[i].unk14->fn_80263414(1);
                    } else {
                        unk28[i].unk14->fn_80263414(0);
                    }
                } else if (fn_pressed(unk1D8.unk0[i], 0x2000)) {
                    fn_80298338("css_changeskill", false, false, 0.0f);
                    fn_80296A0C(i, 3);
                } else if (fn_pressed(unk1D8.unk0[i], 0x10000)) {
                    fn_800C5D18("ui_cancel");
                    fn_80294E6C();
                }
                break;
            case 7:
                if (fn_pressed(unk1D8.unk0[unk28[i].unk28], 0x10000)) {
                    fn_800C5D18("ui_cancel");
                    fn_80294E6C();
                }
                break;
            case 3:
                if (fn_pressed(unk1D8.unk0[i], 0x8000) && unk1C0 >= unk200 && i == unk204) {
                    for (int j = 0; j < 4; j++) {
                        if (unk28[j].unk41 == 4) {
                            int n = unk28[i].unk2C.unk4;
                            if (n == 0 || unk28[unk28[i].unk2C[n - 1]].unk41 == 7) {
                                unk28[i].unk2C.fn_80009A94(j);
                                unk28[j].unk28 = i;
                                fn_80296A0C(j, 5);
                                break;
                            }
                        }
                    }
                }
                if (fn_pressed(unk1D8.unk0[i], 0x10000) && unk28[i].unk2C.unk4 == 0) {
                    fn_80294E6C();
                }
                break;
            }
        }
    }
    return true;
}

// 0x80294934
bool Struct_80293A48::fn_vt14(float dt) {
    return true;
}

// 0x8029493C
// Lets go of everything
bool Struct_80293A48::fn_vt18() {
    unk1CC->fn_801E1DAC();
    unk1BC = 0;
    unk1C0 = 0;
    for (int i = 0; i < 4; i++) {
        Struct_802988EC& p = unk28[i];
        p.unk54.fn_clear();
        p.unk44.fn_clear();
        p.unk8 = 0;
        p.unkC = 0;
        p.unk10 = 0;
        p.unk41 = 0;
        p.unk0 = 0;
        p.unk4 = 0;
        p.unk14 = 0;
        p.unk18 = 0;
        p.unk1C = 0;
        p.unk20 = Struct_8009A2A8::fn_empty();
        p.unk28 = -1;
        p.unk2C.fn_clear();
    }
    unk1D0 = 0;
    unk1CC = 0;
    if (unk1C8 != 0) {
        fn_802982D4();
        unk1C8 = 0;
    }
    unk20C = false;
    return true;
}

// 0x80294A74
void fn_80294A74(Struct_80293A48* select, Struct_801F65A4* hud) {
    if (select->unk1D0 != 0) {
        Struct_801E47AC* old = select->unk1CC->unk1C;
        if (hud != old) {
            old->fn_801E5770(select->unk1CC->unk18, hud);
            select->unk1D0 = static_cast<Struct_801F65A4*>(select->unk1CC->unk1C);
        }
    } else {
        select->unk1D0 = hud;
    }
}

// 0x80294AD8
void Struct_80293A48::fn_vt1C(bool show) {
    if (unk1CC != 0 && unk20C) {
        unk210 = 2;
        if (show && !unk20A) {
            unk20A = true;
        } else if (unk20A) {
            unk20A = false;
        }
        unk210 = 1;
    }
}

// 0x80294B38
// Enters the screen (putting up its heading), or leaves it
void Struct_80293A48::fn_vt20(bool enter) {
    unk210 = 2;
    if (enter) {
        fn_80297388();
        if (unk20D) {
            unk200 = 0;
            bool found = false;
            for (int i = 0; i < 4; i++) {
                if (unk28[i].unk24 >= 0) {
                    unk28[i].unk41 = 3;
                    if (!found) {
                        unk204 = i;
                        found = true;
                    }
                    unk200++;
                } else {
                    unk28[i].unk41 = 7;
                }
            }
            unk20D = false;
            fn_802976DC();
            return;
        }
        unk1D0->fn_vt70(unk1CC->unk18);
        if (lbl_804E675C->unk8[lbl_804E675C->unk4 - 1] != 0x40000) {
            lbl_804E675C->fn_80041FE8(0x40000);
        }
        Struct_801F65A4* hud = fn_801F66E8();
        unk20F = hud->unkE0->unkA4;
        Struct_801F377C* heading = hud->unkE0->unk70;
        if (heading != 0) {
            unk1D4 = *heading->fn_vt58();
            heading->fn_vt54(lbl_804E61B8);
            unk208 = hud->unkE0->unkB8;
            hud->unkE0->fn_802623AC(true, 0.0f);
        }
        unk1CC->unk68 = true;
        if (unk20E) {
            hud->unkE0->fn_80261D30(0x12);
        } else {
            hud->unkE0->fn_80261D30(5);
            fn_80298248();
            fn_80294E6C();
        }
        unk20B = true;
    } else if (unk20B) {
        fn_802982D4();
        unk1CC->unk68 = false;
        fn_801F66E8()->unkE0->fn_80261D30(unk20F);
        unk20B = false;
        if (lbl_804E675C->unk8[lbl_804E675C->unk4 - 1] == 0x40000) {
            lbl_804E675C->fn_80042004(0x40000);
        }
    }
    unk210 = 1;
}

// 0x80294E1C
void fn_80294E1C(void* data) {
    Struct_802988EC* p = static_cast<Struct_802988EC*>(data);
    if (p != 0) {
        p->unk3C = 0;
        p->unk40 = true;
    }
}

// 0x80294E38
void fn_80294E38(void* data) {
    Struct_802988EC* p = static_cast<Struct_802988EC*>(data);
    if (p != 0) {
        p->unk3C = 1;
        p->unk40 = true;
    }
}

// 0x80294E50
void fn_80294E50(void* data) {
    Struct_802988EC* p = static_cast<Struct_802988EC*>(data);
    if (p != 0) {
        p->unk3C = 2;
        p->unk40 = true;
    }
}

// 0x80294E6C
void Struct_80293A48::fn_80294E6C() {
    fn_800C5D18("ui_cancel");
    for (int i = 0; i < 4; i++) {
        fn_80296474(i, true);
        fn_80296A0C(i, 0);
        unk28[i].unk2C.fn_clear();
    }
    fn_801F66E8()->unkE0->fn_80261D30(5);
    unk20E = false;
}

// 0x80294F2C
// Makes place i's frame and number
bool Struct_80293A48::fn_80294F2C(int i) {
    Struct_8009A2A8 num;
    num.fn_8009B4D8("%d", i);
    unk28[i].unk0 = fn_addWidget<Struct_801F4F98>(unk1CC, Struct_8009A2A8(lbl_804E61C8 + num));
    if (unk28[i].unk0 == 0) {
        return false;
    }
    float x = 0.26f;
    float anchor = 0.15f;
    const float* uv = lbl_803905F0;
    float y = x;
    switch (i) {
    case 3:
        x = 0.74f;
        uv = lbl_80390620;
        y = 0.75f;
        anchor = 0.85f;
        break;
    case 2:
        y = 0.75f;
        uv = lbl_80390610;
        break;
    case 1:
        x = 0.74f;
        uv = lbl_80390600;
        anchor = 0.85f;
        break;
    case 0:
        break;
    }
    fn_8029791C(unk28[i].unk0, lbl_804E61E4, lbl_80390630, 4, false, 2, x, y, 256.0f, 200.0f);
    unk28[i].unk4 = fn_addWidget<Struct_801F4F98>(unk1CC, Struct_8009A2A8(lbl_804E61D0 + num));
    if (unk28[i].unk4 == 0) {
        return false;
    }
    fn_8029791C(unk28[i].unk4, lbl_804E6204, uv, 4, false, 2, 0.0f, 0.0f, 64.0f, 64.0f);
    unk28[i].unk4->fn_801EAACC(true, true);
    fn_setAnchor(unk28[i].unk4, anchor, 0.2f);
    unk28[i].unk4->fn_801E9DB4(0.9f, 1.0f, 0.8f + i / 10.0f, 0.0f);
    unk28[i].unk0->fn_vt38(unk28[i].unk4);
    return true;
}

// 0x8029521C
// Makes the computer's thought bubble
bool Struct_80293A48::fn_8029521C(int i) {
    Struct_8009A2A8 num;
    num.fn_8009B4D8("%d", i);
    unk28[i].unk10 = fn_addWidget<Struct_801F4F98>(unk1CC, Struct_8009A2A8(lbl_804E61D4 + num));
    if (unk28[i].unk10 == 0) {
        return false;
    }
    fn_8029791C(unk28[i].unk10, lbl_804E6204, lbl_80390630, 4, false, 2, 0.0f, 0.0f, 156.0f, 156.0f);
    unk28[i].unk10->fn_801EAACC(true, true);
    fn_setAnchor(unk28[i].unk10, 0.5f, 0.4f);
    unk28[i].unk10->fn_vt28(false);
    unk28[i].unk0->fn_vt38(unk28[i].unk10);
    return true;
}

// Pops the computer's thought bubble up (a little aside for the first character, on the left). The
// function isn't in the game by itself, only as part of fn_80296A0C; its name is ours
void Struct_80293A48::fn_showThought(int i, const char* character) {
    float off = 0.0f;
    if (i == 0 || i == 2) {
        if (stricmp(character, fn_800C5C6C(0)->unk0) == 0) {
            off = 0.08f;
        }
    }
    fn_setAnchor(unk28[i].unk10, 0.5f + off, 0.4f);
    unk28[i].unk10->fn_vt28(true);
    unk28[i].unk10->fn_801E96B8(0.3f, 0.3f, 0.0f, 3);
    unk28[i].unk10->fn_801E96B8(1.0f, 1.0f, 0.25f, 3);
}

// 0x802953C8
// Makes the character spinner with its portraits, and the thought bubble
bool Struct_80293A48::fn_802953C8(int i) {
    Struct_8009A2A8 num;
    num.fn_8009B4D8("%d", i);
    unk28[i].unk8 = fn_addWidget<Struct_80262414>(unk1CC, Struct_8009A2A8(lbl_804E61D8 + num));
    if (unk28[i].unk8 == 0) {
        return false;
    }
    unk28[i].unk8->fn_801E8F3C(0.0f, 0.0f, 0.0f, 3);
    unk28[i].unk8->unk68 = 4;
    unk28[i].unk8->unk6E = false;
    unk28[i].unk8->fn_801EAACC(true, true);
    fn_setAnchor(unk28[i].unk8, 0.5f, 0.55f);
    unk28[i].unk8->unk90 = 0.04f;
    unk28[i].unk0->fn_vt38(unk28[i].unk8);
    unk28[i].fn_portraits().fn_resize(fn_800C5C80());
    for (int c = 0; c < fn_800C5C80(); c++) {
        Struct_8009A2A8 key;
        key.fn_8009B4D8("%d%d", i, c);
        unk28[i].fn_portraits()[c] =
            fn_addWidget<Struct_801F4F98>(unk1CC, Struct_8009A2A8(lbl_804E61DC + key));
        if (unk28[i].fn_portraits()[c] == 0) {
            return false;
        }
        char texture[64];
        fn_80297E30(c, texture, false);
        fn_8029791C(unk28[i].fn_portraits()[c], texture, lbl_80390630, 4, false, 2, 0.0f,
                    0.0f, 132.0f, 132.0f);
        unk28[i].fn_portraits()[c]->fn_801EAACC(true, true);
        fn_setAnchor(unk28[i].fn_portraits()[c], 0.5f, 0.5f);
        unk28[i].fn_portraits()[c]->fn_801E9DB4(0.9f, 1.0f, 0.8f + i / 10.0f, 0.0f);
        unk28[i].unk8->fn_80262988(unk28[i].fn_portraits()[c]);
        unk28[i].unk8->fn_vt38(unk28[i].fn_portraits()[c]);
    }
    unk28[i].unk8->fn_802628E4(0, true);
    unk28[i].unk8->fn_vt28(false);
    num.fn_8009B4D8("_bubble%d", i);
    unk28[i].unkC = fn_addWidget<Struct_801F4F98>(unk1CC, Struct_8009A2A8(lbl_804E61DC + num));
    if (unk28[i].unkC == 0) {
        return false;
    }
    fn_8029791C(unk28[i].unkC, lbl_804E61F0, lbl_80390630, 4, false, 2, 0.0f, 0.0f, 156.0f, 156.0f);
    unk28[i].unkC->fn_801EAACC(true, true);
    fn_setAnchor(unk28[i].unkC, 0.5f, 0.5f);
    unk28[i].unkC->fn_801E9DB4(0.9f, 1.0f, 0.8f + i / 10.0f, 0.0f);
    unk28[i].unk0->fn_vt38(unk28[i].unkC);
    return true;
}

// Sets a text's line spacing
static inline void fn_setSpacing(Struct_801F377C* text, float spacing) {
    text->unkC0 = spacing;
    text->unkCC = true;
}

// 0x80295944
// Makes the computer's skill menu
bool Struct_80293A48::fn_80295944(int i) {
    Struct_8009A2A8 num;
    num.fn_8009B4D8("%d", i);
    unk28[i].unk14 = fn_addWidget<Struct_80262F40>(unk1CC, Struct_8009A2A8(lbl_804E61CC + num));
    if (unk28[i].unk14 == 0) {
        return false;
    }
    Struct_801F377C* easy = fn_addWidget<Struct_801F377C>(unk1CC, Struct_8009A2A8(lbl_804E6244 + num));
    Struct_801F377C* med = fn_addWidget<Struct_801F377C>(unk1CC, Struct_8009A2A8(lbl_804E6248 + num));
    Struct_801F377C* hard = fn_addWidget<Struct_801F377C>(unk1CC, Struct_8009A2A8(lbl_804E624C + num));
    if (easy == 0 || med == 0 || hard == 0) {
        return false;
    }
    easy->fn_801F4774(lbl_804E61BC);
    easy->fn_801F4E00(1);
    easy->fn_vt54(lbl_804E622C);
    easy->unk68 = 4;
    easy->unk6E = false;
    easy->fn_801E8F3C(0.0f, 0.0f, 0.0f, 3);
    easy->fn_801EAACC(true, true);
    fn_setAnchor(easy, 0.2f, 0.85f);
    med->fn_801F4774(lbl_804E61BC);
    med->fn_801F4E00(1);
    med->fn_vt54(lbl_804E6230);
    med->unk68 = 4;
    med->unk6E = false;
    med->fn_801E8F3C(0.0f, 0.0f, 0.0f, 3);
    med->fn_801EAACC(true, true);
    fn_setAnchor(med, 0.5f, 0.85f);
    hard->fn_801F4774(lbl_804E61BC);
    hard->fn_801F4E00(1);
    hard->fn_vt54(lbl_804E6234);
    hard->unk68 = 4;
    hard->unk6E = false;
    hard->fn_801E8F3C(0.0f, 0.0f, 0.0f, 3);
    hard->fn_801EAACC(true, true);
    fn_setAnchor(hard, 0.8f, 0.85f);
    unk28[i].unk0->fn_vt38(easy);
    unk28[i].unk0->fn_vt38(med);
    unk28[i].unk0->fn_vt38(hard);
    unk28[i].unk14->fn_8026309C(easy);
    unk28[i].unk14->fn_8026309C(med);
    unk28[i].unk14->fn_8026309C(hard);
    unk28[i].unk14->fn_802634E8(easy, Struct_8026350C(fn_8026377C, easy));
    unk28[i].unk14->fn_80263550(easy, Struct_8026350C(fn_80263808, easy));
    unk28[i].unk14->fn_802635B8(easy, Struct_8026350C(fn_80294E1C, &unk28[i]));
    unk28[i].unk14->fn_802634E8(med, Struct_8026350C(fn_8026377C, med));
    unk28[i].unk14->fn_80263550(med, Struct_8026350C(fn_80263808, med));
    unk28[i].unk14->fn_802635B8(med, Struct_8026350C(fn_80294E38, &unk28[i]));
    unk28[i].unk14->fn_802634E8(hard, Struct_8026350C(fn_8026377C, hard));
    unk28[i].unk14->fn_80263550(hard, Struct_8026350C(fn_80263808, hard));
    unk28[i].unk14->fn_802635B8(hard, Struct_8026350C(fn_80294E50, &unk28[i]));
    unk28[i].unk14->fn_80263134(easy, 1, med);
    unk28[i].unk14->fn_80263134(easy, 0, hard);
    unk28[i].unk14->fn_80263134(med, 1, hard);
    unk28[i].unk14->fn_80263134(med, 0, easy);
    unk28[i].unk14->fn_80263134(hard, 1, easy);
    unk28[i].unk14->fn_80263134(hard, 0, med);
    unk28[i].unk14->fn_802632EC();
    unk28[i].unk14->fn_8026320C(med);
    Struct_80009A94<Struct_801E8300*>& texts = unk28[i].unk54;
    texts.fn_80009A94(easy);
    texts.fn_80009A94(med);
    texts.fn_80009A94(hard);
    fn_80296988(i, false);
    return true;
}

// 0x802960BC
void Struct_80293A48::fn_802960BC(int i) {
    Struct_8009A2A8 num;
    num.fn_8009B4D8("%d", i);
    Struct_801E8300* a;
    Struct_801E8300* b;
    Struct_801E8300* picked;
    switch (unk28[i].unk3C) {
    case 0:
        a = unk1CC->fn_801E1E7C(Struct_8009A2A8(lbl_804E6248 + num));
        b = unk1CC->fn_801E1E7C(Struct_8009A2A8(lbl_804E624C + num));
        picked = unk1CC->fn_801E1E7C(Struct_8009A2A8(lbl_804E6244 + num));
        break;
    case 1:
        a = unk1CC->fn_801E1E7C(Struct_8009A2A8(lbl_804E6244 + num));
        b = unk1CC->fn_801E1E7C(Struct_8009A2A8(lbl_804E624C + num));
        picked = unk1CC->fn_801E1E7C(Struct_8009A2A8(lbl_804E6248 + num));
        break;
    case 2:
    default:
        a = unk1CC->fn_801E1E7C(Struct_8009A2A8(lbl_804E6244 + num));
        b = unk1CC->fn_801E1E7C(Struct_8009A2A8(lbl_804E6248 + num));
        picked = unk1CC->fn_801E1E7C(Struct_8009A2A8(lbl_804E624C + num));
        break;
    }
    a->fn_vt28(false);
    b->fn_vt28(false);
    picked->fn_801E9594(0.0f);
    picked->fn_801E96B8(1.3f, 1.3f, 0.0f, 3);
    picked->fn_801E9DB4(1.0f, 1.5f, 0.25f, 0.0f);
    picked->fn_801E9F1C(0.25f);
    fn_setAnchor(picked, 0.5f, 0.85f);
}

// 0x80296474
// Puts place i's skill texts back, as picking (its own) or as picked
void Struct_80293A48::fn_80296474(int i, bool cpu) {
    Struct_8009A2A8 num;
    num.fn_8009B4D8("%d", i);
    Struct_801F377C* text =
        static_cast<Struct_801F377C*>(unk1CC->fn_801E1E7C(Struct_8009A2A8(lbl_804E6244 + num)));
    fn_setAnchor(text, 0.2f, 0.85f);
    text->fn_vt28(true);
    text->fn_801E96B8(1.0f, 1.0f, 0.0f, 3);
    text->fn_vt54(cpu ? lbl_804E622C : lbl_804E6238);
    text = static_cast<Struct_801F377C*>(unk1CC->fn_801E1E7C(Struct_8009A2A8(lbl_804E6248 + num)));
    fn_setAnchor(text, 0.5f, 0.85f);
    text->fn_vt28(true);
    text->fn_801E96B8(1.0f, 1.0f, 0.0f, 3);
    unk28[i].unk14->fn_80263230(text->unk20);
    text->fn_vt54(cpu ? lbl_804E6230 : lbl_804E623C);
    text = static_cast<Struct_801F377C*>(unk1CC->fn_801E1E7C(Struct_8009A2A8(lbl_804E624C + num)));
    fn_setAnchor(text, 0.8f, 0.85f);
    text->fn_vt28(true);
    text->fn_801E96B8(1.0f, 1.0f, 0.0f, 3);
    text->fn_vt54(cpu ? lbl_804E6234 : lbl_804E6240);
}

// Sets a widget's colour
static inline void fn_setColor(Struct_801E8300* w, unsigned char r, unsigned char g,
                               unsigned char b, unsigned char a)
{
    Struct_801F_Color color;
    color.unk0 = r;
    color.unk1 = g;
    color.unk2 = b;
    color.unk3 = a;
    w->fn_801E8E20(&color, 0.0f);
}

// 0x8029675C
// Makes the prompt under place i
bool Struct_80293A48::fn_8029675C(int i) {
    Struct_8009A2A8 num;
    num.fn_8009B4D8("%d", i);
    unk28[i].unk1C = fn_addWidget<Struct_801F377C>(unk1CC, Struct_8009A2A8(lbl_804E61E0 + num));
    if (unk28[i].unk1C == 0) {
        return false;
    }
    unk28[i].unk1C->fn_801F4774(lbl_804E61C0);
    unk28[i].unk1C->unk94 = 4;
    fn_setSpacing(unk28[i].unk1C, 0.1f);
    unk28[i].unk1C->fn_vt54(lbl_804E6258);
    unk28[i].unk1C->unk68 = 4;
    unk28[i].unk1C->unk6E = false;
    unk28[i].unk1C->fn_801E8F3C(0.0f, 0.0f, 0.0f, 3);
    unk28[i].unk1C->fn_801EAACC(true, true);
    fn_setAnchor(unk28[i].unk1C, 0.5f, 0.5f);
    fn_setColor(unk28[i].unk1C, 255, 255, 255, 0);
    unk28[i].unk0->fn_vt38(unk28[i].unk1C);
    return true;
}

// 0x80296988
void Struct_80293A48::fn_80296988(int i, bool show) {
    for (unsigned int j = 0; j < unk28[i].unk54.unk4; j++) {
        unk28[i].unk54.unk0[j]->fn_vt28(show);
    }
}

// Gives a place's bubble its picture and fades it
static inline void fn_setBubble(Struct_802988EC& place, const char* texture, float from, float to)
{
    place.unkC->fn_801F5CB0(texture);
    place.unkC->fn_801E8CDC(from, to);
}

// Gives the computer's bubble a character's picture
static inline void fn_setCharacter(Struct_80293A48* screen, Struct_802988EC& place,
                                   const char* character)
{
    char texture[64];
    screen->fn_80297A1C(character, texture, true);
    place.unk10->fn_801F5CB0(texture);
}

// 0x80296A0C
// Moves place i to a state, and shows it
void Struct_80293A48::fn_80296A0C(int i, int state) {
    bool allDone = false;
    switch (state) {
    case 0:
        unk1C4 = false;
        unk1BC = 0;
        unk1C0 = 0;
        unk28[i].unk20 = Struct_8009A2A8::lbl_804E68E8;
        unk28[i].unk0->fn_801F5CB0(lbl_804E61E4);
        unk28[i].unk8->fn_802628E4(0, true);
        fn_80296988(i, false);
        unk28[i].unk10->fn_vt28(false);
        unk28[i].unk10->fn_801E96B8(0.3f, 0.3f, 0.0f, 3);
        unk28[i].unk10->fn_801E96B8(1.0f, 1.0f, 0.25f, 3);
        unk28[i].unk8->fn_vt28(true);
        fn_setBubble(unk28[i], lbl_804E61F0, 1.0f, 0.0f);
        unk28[i].unk8->fn_vt28(false);
        unk28[i].unkC->fn_vt28(false);
        unk28[i].unk24 = -1;
        unk28[i].unk1C->fn_vt54(lbl_804E6258);
        unk28[i].unk1C->fn_vt28(true);
        break;
    case 1: {
        unk28[i].unk8->fn_vt28(false);
        int c = fn_80297FD8(i, false);
        char name[64];
        fn_80297D50(c, name);
        unk28[i].unk20 = name;
        unk28[i].unk8->fn_802628E4(c, true);
        unk1BC++;
        unk28[i].unk1C->fn_vt28(false);
        unk28[i].unk8->fn_vt28(true);
        unk28[i].unkC->fn_vt28(true);
        unk28[i].unk24 = i;
        fn_801F66E8()->unkE0->fn_80261D30(0x10);
        break;
    }
    case 2:
    case 6: {
        if (state == 6) {
            fn_80296474(i, false);
        } else {
            fn_80296474(i, true);
        }
        fn_80296988(i, true);
        char prompt[32];
        fn_80297BB4(unk28[i].unk20.fn_80069074(), prompt);
        fn_80298338(prompt, false, false, 0.0f);
        const char* character = unk28[i].unk20.fn_80069074();
        fn_setCharacter(this, unk28[i], character);
        fn_showThought(i, character);
        unk28[i].unk8->fn_vt28(false);
        fn_setBubble(unk28[i], lbl_804E61F4, 0.0f, 0.5f);
        break;
    }
    case 3:
    case 7:
        unk28[i].unk14->fn_802634A8();
        if (state == 7) {
            unk28[i].unk0->fn_801F5CB0(lbl_804E61EC);
        } else {
            unk28[i].unk0->fn_801F5CB0(lbl_804E61E8);
        }
        unk1C0++;
        if (unk1BC == unk200 && unk1C0 >= unk1BC) {
            unk1C4 = true;
            fn_80297128();
            allDone = true;
        }
        if (unk1C0 == 4) {
            fn_801F66E8()->unkE0->fn_80261D30(0x12);
        } else {
            fn_801F66E8()->unkE0->fn_80261D30(0x11);
        }
        break;
    case 5: {
        unk28[i].unk8->fn_vt28(false);
        int c = fn_80297FD8(i, false);
        char name[64];
        fn_80297D50(c, name);
        unk28[i].unk20 = name;
        unk28[i].unk8->fn_802628E4(c, true);
        unk28[i].unk1C->fn_vt28(false);
        unk28[i].unk8->fn_vt28(true);
        unk28[i].unkC->fn_vt28(true);
        unk28[i].unk24 = -1;
        fn_801F66E8()->unkE0->fn_80261D30(0x10);
        break;
    }
    case 4:
        unk28[i].unk1C->fn_vt54(lbl_804E625C);
        break;
    }
    unk28[i].unk41 = state;
    if (allDone) {
        fn_80297194();
    }
}

// 0x802970BC
void Struct_80293A48::fn_802970BC() {
    for (int i = 0; i < 4; i++) {
        if (unk28[i].unk41 == 0) {
            fn_80296A0C(i, 4);
        }
    }
}

// 0x80297128
void Struct_80293A48::fn_80297128() {
    for (int i = 0; i < 4; i++) {
        if (unk28[i].unk41 == 0) {
            fn_80296A0C(i, 4);
        }
    }
}

// Has the first player who's joined choose (nobody if there's none)
inline void Struct_80293A48::fn_pickChooser() {
    for (int i = 0; i < 4; i++) {
        if (unk28[i].unk41 == 1 || unk28[i].unk41 == 2 || unk28[i].unk41 == 3) {
            unk204 = i;
            return;
        }
    }
    unk204 = -1;
}

// 0x80297194
void Struct_80293A48::fn_80297194() {
    fn_pickChooser();
    int chooser = fn_getChooser();
    for (int i = 0; i < 4; i++) {
        if (unk28[i].unk41 == 4) {
            switch (chooser) {
            case 3:
                unk28[i].unk1C->fn_vt54(lbl_804E626C);
                break;
            case 2:
                unk28[i].unk1C->fn_vt54(lbl_804E6268);
                break;
            case 1:
                unk28[i].unk1C->fn_vt54(lbl_804E6264);
                break;
            case 0:
            default:
                unk28[i].unk1C->fn_vt54(lbl_804E6260);
                break;
            }
        }
    }
}

// 0x80297388
// Reads each place from the profile
void Struct_80293A48::fn_80297388() {
    for (int i = 0; i < 4; i++) {
        unk28[i].unk24 = lbl_804E69C0->fn_profile()->fn_player(i)->unkA8;
        unk28[i].unk20 = lbl_804E69C0->fn_profile()->fn_player(i)->unk0;
        Struct_800FF250* player = lbl_804E69C0->fn_profile()->fn_player(i);
        if (player->unkA0 < 0.5f) {
            unk28[i].unk3C = 0;
        } else if (player->unkA0 > 0.5f) {
            unk28[i].unk3C = 2;
        } else {
            unk28[i].unk3C = 1;
        }
    }
}

// Sets a player's skill
static inline void fn_setSkill(Struct_800FF250* player, float skill) {
    player->unkA0 = skill;
}

// 0x802974F0
void Struct_80293A48::fn_802974F0() {
    for (int i = 0; i < 4; i++) {
        Struct_802988EC& place = unk28[i];
        lbl_804E69C0->fn_profile()->fn_player(i)->unkA8 = place.unk24;
        lbl_804E69C0->fn_profile()->fn_player(i)->fn_800FF370(place.unk20.fn_80069074());
        switch (place.unk3C) {
        case 0:
            fn_setSkill(lbl_804E69C0->fn_profile()->fn_player(i), 0.0f);
            break;
        case 2:
            fn_setSkill(lbl_804E69C0->fn_profile()->fn_player(i), 1.0f);
            break;
        case 1:
        default:
            fn_setSkill(lbl_804E69C0->fn_profile()->fn_player(i), 0.5f);
            break;
        }
    }
}

// 0x802976DC
void Struct_80293A48::fn_802976DC() {
    fn_802982D4();
    fn_802974F0();
    fn_800C8668();
    unk209 = false;
    Struct_80061FC8* systems = fn_800213F0(lbl_804E674C);
    if (systems != 0) {
        Struct_8026FD28* select =
            reinterpret_cast<Struct_8026FD28*>(systems->fn_8006202C("LevelSelectModule"));
        if (select != 0) {
            select->fn_80270580(unk1D0);
            unk210 = 3;
        }
    }
}

// 0x8029791C
void Struct_80293A48::fn_8029791C(Struct_801F4F98* w, const char* texture, const float* uv, int a,
                                  bool b, int c, float x, float y, float width, float height) {
    w->fn_801F5CB0(texture);
    w->fn_801E8F3C(x, y, 0.0f, 3);
    w->fn_801F61FC(width, height);
    w->unk68 = a;
    w->fn_801F5DC8(uv[0], uv[1], uv[2], uv[3], 0.0f, 3);
    w->unk6E = b;
    w->unk9C = c;
}

// 0x80297A1C
void Struct_80293A48::fn_80297A1C(const char* name, char* out, bool out_) {
    if (stricmp(name, fn_800C5C6C(0)->unk0) == 0) {
        fn_80297E30(0, out, out_);
    } else if (stricmp(name, fn_800C5C6C(1)->unk0) == 0) {
        fn_80297E30(1, out, out_);
    } else if (stricmp(name, fn_800C5C6C(2)->unk0) == 0) {
        fn_80297E30(2, out, out_);
    } else if (stricmp(name, fn_800C5C6C(3)->unk0) == 0) {
        fn_80297E30(3, out, out_);
    } else if (stricmp(name, fn_800C5C6C(4)->unk0) == 0) {
        fn_80297E30(4, out, out_);
    } else if (stricmp(name, fn_800C5C6C(5)->unk0) == 0) {
        fn_80297E30(5, out, out_);
    } else {
        fn_80297E30(0, out, out_);
    }
}

// 0x80297BB4
void Struct_80293A48::fn_80297BB4(const char* name, char* out) {
    if (stricmp(name, fn_800C5C6C(0)->unk0) == 0) {
        strcpy(out, fn_800C5C6C(0)->unk60);
    } else if (stricmp(name, fn_800C5C6C(1)->unk0) == 0) {
        strcpy(out, fn_800C5C6C(1)->unk60);
    } else if (stricmp(name, fn_800C5C6C(2)->unk0) == 0) {
        strcpy(out, fn_800C5C6C(2)->unk60);
    } else if (stricmp(name, fn_800C5C6C(3)->unk0) == 0) {
        strcpy(out, fn_800C5C6C(3)->unk60);
    } else if (stricmp(name, fn_800C5C6C(4)->unk0) == 0) {
        strcpy(out, fn_800C5C6C(4)->unk60);
    } else if (stricmp(name, fn_800C5C6C(5)->unk0) == 0) {
        strcpy(out, fn_800C5C6C(5)->unk60);
    } else {
        strcpy(out, fn_800C5C6C(0)->unk60);
    }
}

// 0x80297D50
void Struct_80293A48::fn_80297D50(int character, char* out) {
    switch (character) {
    case 0:
        strcpy(out, fn_800C5C6C(0)->unk0);
        break;
    case 1:
        strcpy(out, fn_800C5C6C(1)->unk0);
        break;
    case 2:
        strcpy(out, fn_800C5C6C(2)->unk0);
        break;
    case 3:
        strcpy(out, fn_800C5C6C(3)->unk0);
        break;
    case 4:
        strcpy(out, fn_800C5C6C(4)->unk0);
        break;
    default:
        strcpy(out, fn_800C5C6C(5)->unk0);
        break;
    }
}

// 0x80297E30
void Struct_80293A48::fn_80297E30(int character, char* out, bool out_) {
    Struct_8009A2A8 name;
    Struct_8009A2A8 suffix(lbl_804E6208);
    if (out_) {
        suffix.fn_8009B4D8("%s", lbl_804E620C);
    }
    switch (character) {
    case 0:
        name.fn_8009B4D8("%s%s", lbl_804E6210, suffix.fn_80069074());
        break;
    case 1:
        name.fn_8009B4D8("%s%s", lbl_804E6214, suffix.fn_80069074());
        break;
    case 2:
        name.fn_8009B4D8("%s%s", lbl_804E6218, suffix.fn_80069074());
        break;
    case 3:
        name.fn_8009B4D8("%s%s", lbl_804E621C, suffix.fn_80069074());
        break;
    case 4:
        name.fn_8009B4D8("%s%s", lbl_804E6220, suffix.fn_80069074());
        break;
    default:
        name.fn_8009B4D8("%s%s", lbl_804E6224, suffix.fn_80069074());
        break;
    }
    strcpy(out, name.fn_80069074());
}

// The number of the character with a name (-1 if none)
static inline int fn_characterIndex(const char* name) {
    if (stricmp(name, fn_800C5C6C(0)->unk0) == 0) {
        return 0;
    }
    if (stricmp(name, fn_800C5C6C(1)->unk0) == 0) {
        return 1;
    }
    if (stricmp(name, fn_800C5C6C(2)->unk0) == 0) {
        return 2;
    }
    if (stricmp(name, fn_800C5C6C(3)->unk0) == 0) {
        return 3;
    }
    if (stricmp(name, fn_800C5C6C(4)->unk0) == 0) {
        return 4;
    }
    if (stricmp(name, fn_800C5C6C(5)->unk0) == 0) {
        return 5;
    }
    return -1;
}

// 0x80297FD8
int Struct_80293A48::fn_80297FD8(int i, bool back) {
    int c = fn_characterIndex(unk28[i].unk20.fn_80069074());
    while (true) {
        if (back) {
            c--;
            if (c < 0) {
                c = fn_800C5C80() - 1;
            }
        } else {
            c++;
            c %= fn_800C5C80();
        }
        bool taken = false;
        for (int j = 0; j < 4; j++) {
            if (j != i && c == fn_characterIndex(unk28[j].unk20.fn_80069074())) {
                taken = true;
                break;
            }
        }
        if (!taken) {
            return c;
        }
    }
}

// 0x80298248
void Struct_80293A48::fn_80298248() {
    Struct_8005DF84* world = lbl_804E67C8;
    if (world != 0) {
        unk1C8 = world->unk64->fn_80048FD4(lbl_804E6250, false, 0.0f);
        if (unk1C8 != 0) {
            unk1C8->fn_whenDone(fn_80047788, &unk1C8);
        }
    }
}

// 0x802982D4
void Struct_80293A48::fn_802982D4() {
    if (lbl_804E67C8 != 0 && unk1C8 != 0) {
        unk1C8->fn_whenDone(0, 0);
        unk1C8->fn_80047AB4(0.0f, false);
        unk1C8 = 0;
    }
}

// 0x80298338
void Struct_80293A48::fn_80298338(const char* name, bool a, bool b, float time) {
    if (lbl_804E67C8 != 0) {
        static_cast<Struct_800CB2A0*>(lbl_804E67C8)->fn_800CBA54(time, name, a, b);
    }
}

// Takes v if it's further from the centre than out
static inline void fn_takeStick(float& out, float v) {
    if (v >= 0.0f) {
        if (v > out) {
            out = v;
        }
    } else if (v < 0.0f) {
        if (v < out) {
            out = v;
        }
    }
}

// Whether a button was pressed this frame (through the pad's button map)
static inline unsigned char fn_pressed(const Struct_80029550* pad, unsigned char button) {
    unsigned int bit = 1 << fn_mapped(pad, button);
    bool pressed = (pad->unk18 & bit) != 0;
    if (pressed) {
        pressed = (pad->unk14 & bit) == 0;
    }
    return pressed;
}

// Whether the buttons in mask were pressed this frame
static inline bool fn_pressedMask(const Struct_80029550* pad, unsigned int mask) {
    return (pad->unk18 & mask) != 0 && (pad->unk14 & mask) == 0;
}

// 0x80298364
// Reads pad i into what happened (unless the camera is fading)
bool Struct_80298364::fn_80298364(float dt, int i) {
    float x = 0.0f;
    unk0[i] = 0;
    bool confirm = false;
    bool cancel = false;
    float y = 0.0f;
    bool fading = false;
    if (lbl_804E6A20->unk18 != 0) {
        Struct_80023FF8* camera = lbl_804E6A20->unk18->fn_8010C1A0();
        if (camera != 0) {
            fading = reinterpret_cast<Struct_80298364_Mode*>(camera->unk34)->unk2C < 1.0f;
        }
    }
    if (!fading) {
        Struct_80029550* pad = lbl_804E675C->fn_vt0C(i, unk20);
        if (pad != 0) {
            float ax = pad->fn_80029FFC(0) / 127.0f;
            float ay = pad->fn_80029FFC(1) / 127.0f;
            fn_takeStick(y, ay);
            fn_takeStick(x, ax);
            confirm = fn_pressed(pad, 0xD);
            cancel = fn_pressed(pad, 0x10);
            if (fn_pressedMask(pad, 0x40)) {
                unk0[i] |= 0x8000;
            }
        }
        switch (unk24[i]) {
        case 0:
            if (y <= -0.2f) {
                unk0[i] |= 1;
                unk24[i] = 1;
                unk10[i] = 0.0f;
            } else if (y >= 0.2f) {
                unk0[i] |= 2;
                unk24[i] = 2;
                unk10[i] = 0.0f;
            }
            if (x <= -0.2f) {
                unk0[i] |= 4;
                unk24[i] = 3;
                unk10[i] = 0.0f;
            } else if (x >= 0.2f) {
                unk0[i] |= 8;
                unk24[i] = 4;
                unk10[i] = 0.0f;
            } else if (confirm) {
                unk0[i] |= 0x2000;
            } else if (cancel) {
                unk0[i] |= 0x10000;
            }
            break;
        case 1:
            if (y <= -0.2f) {
                if ((unk10[i] += dt) >= 0.25f) {
                    unk0[i] |= 1;
                    unk10[i] = 0.0f;
                }
            } else {
                unk24[i] = 0;
            }
            break;
        case 2:
            if (y >= 0.2f) {
                if ((unk10[i] += dt) >= 0.25f) {
                    unk0[i] |= 2;
                    unk10[i] = 0.0f;
                }
            } else {
                unk24[i] = 0;
            }
            break;
        case 3:
            if (x <= -0.2f) {
                if ((unk10[i] += dt) >= 0.25f) {
                    unk0[i] |= 4;
                    unk10[i] = 0.0f;
                }
            } else {
                unk24[i] = 0;
            }
            break;
        case 4:
            if (x >= 0.2f) {
                if ((unk10[i] += dt) >= 0.25f) {
                    unk0[i] |= 8;
                    unk10[i] = 0.0f;
                }
            } else {
                unk24[i] = 0;
            }
            break;
        }
    }
    return true;
}

// 0x80298880
// Backs out of the screen
void Struct_80293A48::fn_80298880() {
    unk1C4 = false;
    fn_8006CA64("fail");
    unk209 = true;
    unk210 = 4;
    static_cast<Struct_80179FA4*>(unk10)->fn_vt2C(3);
}
