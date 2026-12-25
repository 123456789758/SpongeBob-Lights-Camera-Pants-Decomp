// The file name is made up (the original's isn't known).
// The overlay screen drawn over the game and the menus: two bars for widescreen shots, the
// heading with up to three button prompts under it, and the message shown when the controller
// can't be read. The names are made up.
// NON-MATCHING: 1 function

#include "game/ui/unk_80260A60.h"
#include "game/ui/widgets/unk_801F377C.h"
#include "game/ui/widgets/unk_801F4F98.h"

// The buttons' places in their textures (u0, v0, u1, v1)
static const float lbl_8038F2B8[4] = {0.0f, 0.0f, 0.5f, 0.5f};
static const float lbl_8038F2C8[4] = {0.5f, 0.0f, 1.0f, 0.5f};
static const float lbl_8038F2D8[4] = {0.0f, 0.0f, 1.0f, 1.0f};
static const float lbl_8038F2E8[4] = {0.0f, 0.0f, 0.5f, 0.5f};
static const float lbl_8038F2F8[4] = {0.5f, 0.0f, 1.0f, 0.5f};
static const float lbl_8038F308[4] = {0.0f, 0.5f, 1.0f, 1.0f};
static const float lbl_8038F318[4] = {0.5f, 0.0f, 1.0f, 0.5f};
static const float lbl_8038F328[4] = {0.0f, 0.0f, 0.5f, 0.5f};
static const float lbl_8038F338[4] = {0.0f, 0.5f, 0.5f, 1.0f};
// The bars' size and a button icon's size
static const float lbl_804EA888[2] = {670.0f, 84.0f};
static const float lbl_804EA890[2] = {32.0f, 32.0f};

// The larger of a and b
static inline float fn_max(float a, float b)
{
    return a > b ? a : b;
}

// Gives a widget its colour at once
static inline void fn_setColor(Struct_801E8300* w, int red, int green, int blue, int alpha)
{
    Struct_801F_Color color;
    color.unk0 = red;
    color.unk1 = green;
    color.unk2 = blue;
    color.unk3 = alpha;
    w->fn_801E8E20(&color, 0.0f);
}

// Gives an icon its place in its texture at once
static inline void fn_setUV(Struct_801F4F98* icon, const float* uv)
{
    // NON-MATCHING: first draft
    icon->fn_801F5DC8(uv[0], uv[1], uv[2], uv[3], 0.0f, 3);
}

// The font of the overlay's text
const char* lbl_804E6028 = "sbhud.fon";

// The controller error messages
const char* lbl_803A0970[8] = {
    "999-218", "999-219", "999-220", "999-221", "999-222", "999-223", "999-224", "999-227",
};

// Makes a sprite, adds it to the screen and sets it up (only inlined in the caller)
inline Struct_801F4F98* Struct_80260A60::fn_addSprite(const Struct_8009A2A8& name)
{
    // NON-MATCHING: first draft
    Struct_801F4F98* w = new Struct_801F4F98(name);
    fn_801E1A2C(w, -1);
    w->fn_vt10();
    return w;
}

// The same for a text widget (only inlined in the caller)
inline Struct_801F377C* Struct_80260A60::fn_addText(const Struct_8009A2A8& name)
{
    // NON-MATCHING: first draft
    Struct_801F377C* w = new Struct_801F377C(name);
    fn_801E1A2C(w, -1);
    w->fn_vt10();
    return w;
}

// 0x80260A60
Struct_80260A60::Struct_80260A60(const Struct_8009A2A8& name) : Struct_801E1A2C(name), unk6C(0), unk70(0)
{
    unkB8 = false;
    unkB0 = 0;
    unkB4 = 0;
}

// 0x80260AD4
Struct_80260A60::~Struct_80260A60()
{
}

// 0x80260B34
// Makes the overlay's widgets
bool Struct_80260A60::fn_vt18()
{
    // NON-MATCHING: first draft
    unkA8 = fn_addSprite("widescreen_top");
    unkA8->fn_801F5CB0("tex_hud_black");
    unkA8->fn_801F5DC8(0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 3);
    unkA8->unk68 = 3;
    unkA8->fn_801F61FC(lbl_804EA888[0], lbl_804EA888[1]);
    unkA8->unk6E = false;
    unkA8->fn_801E8F3C(0.5f, -0.25f, 0.0f, 3);
    unkA8->fn_801E8CDC(0.0f, 0.0f);

    unkAC = fn_addSprite("widescreen_bottom");
    unkA8->fn_vt20(unkAC);
    unkAC->fn_801E8F3C(0.5f, 1.25f, 0.0f, 3);
    unkAC->unk68 = 5;

    unk6C = fn_801E155C("OverlayHeadingParent", 4, -1);
    unk6C->unk6E = false;

    unk70 = fn_addText("OverlayHeadingLabel");
    unk70->unk6E = false;
    unk70->fn_801EAACC(true, true);
    unk70->fn_801E8F3C(0.0f, 0.0f, 0.0f, 3);
    unk70->fn_setOffset(0.5f, 0.25f);
    unk70->unk68 = 3;
    unk70->fn_801E8CDC(0.0f, 0.0f);
    unk70->fn_801F4774(lbl_804E6028);
    unk6C->fn_vt38(unk70);
    unk6C->unk68 = 3;
    unk6C->fn_801E8F3C(0.5f, 0.0f, 0.0f, 3);

    for (int i = 0; i < 3; i++) {
        unk74[i].unk0 = 0;
        Struct_8009A2A8 number;
        number.fn_8009B4D8("%d", i);
        unk74[i].unk4 = fn_801E155C(Struct_8009A2A8("parent_") + number, 4, -1);
        unk74[i].unk4->unk6E = false;
        unk74[i].unkC = fn_addText(Struct_8009A2A8("label_") + number);
        unk74[i].unkC->unk6E = false;
        unk74[i].unkC->fn_801EAACC(true, true);
        unk74[i].unkC->fn_801E8F3C(0.0f, 0.0f, 0.0f, 3);
        unk74[i].unkC->fn_setOffset(0.0f, 0.85f);
        unk74[i].unkC->unk68 = 2;
        unk74[i].unkC->fn_801E8CDC(0.0f, 0.0f);
        unk74[i].unkC->fn_801F4774(lbl_804E6028);
        unk74[i].unkC->fn_vt28(false);
        unk74[i].unk8 = fn_addSprite(Struct_8009A2A8("icon_") + number);
        unk74[i].unk8->fn_801F61FC(lbl_804EA890[0], lbl_804EA890[1]);
        unk74[i].unk8->unk6E = false;
        unk74[i].unk8->fn_801EAACC(true, true);
        unk74[i].unk8->fn_801E8F3C(0.0f, 0.0f, 0.0f, 3);
        unk74[i].unk8->unk68 = 8;
        unk74[i].unk8->fn_setOffset(1.0f, 1.0f);
        unk74[i].unk8->fn_801E8CDC(0.0f, 0.0f);
        unk74[i].unk8->fn_vt28(false);
        unk74[i].unk4->fn_vt38(unk74[i].unkC);
        unk74[i].unk4->fn_vt38(unk74[i].unk8);

        Struct_801F_Size size;
        float height = fn_max(unk74[i].unk8->unk40.unk4, unk74[i].unkC->unk40.unk4);
        float width = unk74[i].unkC->unk40.unk0 + unk74[i].unk8->unk40.unk0;
        size.unk4 = height;
        size.unk0 = width;
        unk74[i].unk4->fn_vt24(&size);
    }

    unk74[0].unk4->unk68 = 2;
    unk74[0].unk4->fn_801E8F3C(0.08f, 1.0f, 0.0f, 3);
    unk74[1].unk4->unk68 = 5;
    unk74[1].unk4->fn_801E8F3C(0.5f, 1.0f, 0.0f, 3);
    unk74[2].unk4->unk68 = 8;
    unk74[2].unk4->fn_801E8F3C(0.92f, 1.0f, 0.0f, 3);

    unkB4 = (Struct_801F4F98*)fn_801E155C("PadErrorBG", 1, -1);
    if (unkB4 != 0) {
        unkB4->fn_801F5CB0("tex_hud_black");
        unkB4->fn_801F5DC8(0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 3);
        unkB4->unk68 = 4;
        unkB4->unk6E = false;
        unkB4->fn_801E8F3C(0.5f, 0.5f, 0.0f, 3);
        unkB4->fn_vt28(false);
    }

    unkB0 = (Struct_801F377C*)fn_801E155C("NoPadError", 0, -1);
    unkB0->unk6E = false;
    unkB0->fn_801E8F3C(0.5f, 0.5f, 0.0f, 3);
    unkB0->unk68 = 4;
    unkB0->fn_801F4774(lbl_804E6028);
    fn_setColor(unkB0, 0xFF, 0xFF, 0, 0);
    unkB0->unk94 = 4;
    unkB0->fn_801F4E00(2);
    unkB0->fn_vt28(false);

    bool ok = Struct_801E1A2C::fn_vt18();
    fn_80261D30(0);
    return ok;
}

// 0x80261430
// Puts a button prompt in one of the heading's three places
void Struct_80260A60::fn_80261430(int place, int button)
{
    unk74[place].unk0 = button;
    unkA4 = 1;
    unk74[place].unk8->fn_801F61FC(lbl_804EA890[0], lbl_804EA890[1]);
    switch (button) {
    default:
        unk74[place].unkC->fn_801E8CDC(0.0f, 0.25f);
        unk74[place].unk8->fn_801E8CDC(0.0f, 0.25f);
        return;
    case 1:
        unk74[place].unkC->fn_vt54("999-200");
        unk74[place].unk8->fn_801F5CB0("tx8_fe_buttons");
        fn_setUV(unk74[place].unk8, lbl_8038F2B8);
        break;
    case 2:
        unk74[place].unkC->fn_vt54("999-201");
        unk74[place].unk8->fn_801F5CB0("tx8_fe_buttons");
        fn_setUV(unk74[place].unk8, lbl_8038F2B8);
        break;
    case 3:
        unk74[place].unkC->fn_vt54("999-202");
        unk74[place].unk8->fn_801F5CB0("tx8_fe_buttons");
        fn_setUV(unk74[place].unk8, lbl_8038F2B8);
        break;
    case 4:
        unk74[place].unkC->fn_vt54("999-203");
        unk74[place].unk8->fn_801F5CB0("tx8_fe_buttons");
        fn_setUV(unk74[place].unk8, lbl_8038F2B8);
        break;
    case 6:
        unk74[place].unkC->fn_vt54("999-205");
        unk74[place].unk8->fn_801F5CB0("tx8_fe_buttons");
        fn_setUV(unk74[place].unk8, lbl_8038F2C8);
        break;
    case 5:
        unk74[place].unkC->fn_vt54("999-204");
        unk74[place].unk8->fn_801F5CB0("tx8_fe_buttons");
        fn_setUV(unk74[place].unk8, lbl_8038F2C8);
        break;
    case 7:
        unk74[place].unkC->fn_vt54("999-206");
        unk74[place].unk8->fn_801F5CB0("tx8_fe_buttons");
        fn_setUV(unk74[place].unk8, lbl_8038F2C8);
        break;
    case 8:
        unk74[place].unkC->fn_vt54("999-207");
        unk74[place].unk8->fn_801F5CB0("tx8_hud_dpad");
        fn_setUV(unk74[place].unk8, lbl_8038F2D8);
        break;
    case 9:
        unk74[place].unkC->fn_vt54("999-213");
        unk74[place].unk8->fn_801F5CB0("tx8_fe_buttons");
        fn_setUV(unk74[place].unk8, lbl_8038F2B8);
        break;
    case 10:
        unk74[place].unkC->fn_vt54("999-214");
        unk74[place].unk8->fn_801F5CB0("tx8_fe_buttons");
        fn_setUV(unk74[place].unk8, lbl_8038F2F8);
        break;
    case 11:
        unk74[place].unkC->fn_vt54("999-215");
        unk74[place].unk8->fn_801F5CB0("tx8_hud_arrow_lr");
        fn_setUV(unk74[place].unk8, lbl_8038F308);
        unk74[place].unk8->fn_801F61FC(42.0f, 26.0f);
        break;
    case 12:
        unk74[place].unkC->fn_vt54("999-192");
        unk74[place].unk8->fn_801F5CB0("tx8_fe_buttons");
        fn_setUV(unk74[place].unk8, lbl_8038F318);
        break;
    case 13:
        unk74[place].unkC->fn_vt54("999-190");
        unk74[place].unk8->fn_801F5CB0("tx8_fe_buttons");
        fn_setUV(unk74[place].unk8, lbl_8038F328);
        break;
    case 14:
        unk74[place].unkC->fn_vt54("999-191");
        unk74[place].unk8->fn_801F5CB0("tx8_fe_buttons");
        fn_setUV(unk74[place].unk8, lbl_8038F338);
        break;
    }
    unk74[place].unkC->fn_vt28(true);
    unk74[place].unk8->fn_vt28(true);
    unk74[place].unkC->fn_801E8CDC(1.0f, 0.25f);
    unk74[place].unk8->fn_801E8CDC(1.0f, 0.25f);

    Struct_801F_Size size;
    const Struct_801F_Size& text = unk74[place].unkC->unk40;
    const Struct_801F_Size& icon = unk74[place].unk8->unk40;
    float height = fn_max(text.unk4, icon.unk4);
    float width = 1.25f * icon.unk0 + text.unk0;
    size.unk4 = height;
    size.unk0 = width;
    unk74[place].unk4->fn_vt24(&size);
}

// 0x80261D30
// Sets the prompts up for a style of heading
void Struct_80260A60::fn_80261D30(int style)
{
    switch (style) {
    default:
        fn_80261430(0, 0);
        fn_80261430(1, 0);
        fn_80261430(2, 0);
        break;
    case 1:
        break;
    case 2:
        fn_80261430(0, 0);
        fn_80261430(1, 1);
        fn_80261430(2, 0);
        break;
    case 3:
        fn_80261430(0, 0);
        fn_80261430(1, 2);
        fn_80261430(2, 0);
        break;
    case 4:
        fn_80261430(0, 0);
        fn_80261430(1, 4);
        fn_80261430(2, 0);
        break;
    case 5:
        fn_80261430(0, 0);
        fn_80261430(1, 6);
        fn_80261430(2, 0);
        break;
    case 6:
        fn_80261430(0, 0);
        fn_80261430(1, 5);
        fn_80261430(2, 0);
        break;
    case 7:
        fn_80261430(0, 6);
        fn_80261430(1, 0);
        fn_80261430(2, 1);
        break;
    case 8:
        fn_80261430(0, 6);
        fn_80261430(1, 0);
        fn_80261430(2, 2);
        break;
    case 9:
        fn_80261430(0, 5);
        fn_80261430(1, 0);
        fn_80261430(2, 1);
        break;
    case 10:
        fn_80261430(0, 8);
        fn_80261430(1, 0);
        fn_80261430(2, 1);
        break;
    case 11:
        fn_80261430(0, 8);
        fn_80261430(1, 6);
        fn_80261430(2, 1);
        break;
    case 12:
        fn_80261430(0, 8);
        fn_80261430(1, 6);
        fn_80261430(2, 0);
        break;
    case 13:
        fn_80261430(0, 8);
        fn_80261430(1, 6);
        fn_80261430(2, 9);
        break;
    case 14:
        fn_80261430(0, 11);
        fn_80261430(1, 0);
        fn_80261430(2, 10);
        break;
    case 15:
        fn_80261430(0, 0);
        fn_80261430(1, 0);
        fn_80261430(2, 10);
        break;
    case 16:
        fn_80261430(0, 8);
        fn_80261430(1, 12);
        fn_80261430(2, 1);
        break;
    case 17:
        fn_80261430(0, 0);
        fn_80261430(1, 12);
        fn_80261430(2, 0);
        break;
    case 18:
        fn_80261430(0, 12);
        fn_80261430(1, 0);
        fn_80261430(2, 1);
        break;
    case 19:
        fn_80261430(0, 6);
        fn_80261430(1, 13);
        fn_80261430(2, 14);
        break;
    case 20:
        fn_80261430(0, 13);
        fn_80261430(1, 0);
        fn_80261430(2, 14);
        break;
    case 21:
        fn_80261430(0, 6);
        fn_80261430(1, 0);
        fn_80261430(2, 14);
        break;
    }
    if (style == 0) {
        unk68 = false;
    } else {
        unk68 = true;
    }
    unkA4 = style;
}

// 0x80262194
// Shows or hides the controller error message
void Struct_80260A60::fn_80262194(bool show, int message)
{
    if (unkB0 != 0) {
        unkB0->fn_vt28(show);
        if (unkB4 != 0) {
            unkB4->fn_vt28(show);
        }
        if (show) {
            unkB0->fn_vt54(lbl_803A0970[message]);
            if (unkB4 != 0) {
                Struct_801F_Size size;
                float width = 0.1f;
                float height = 0.1f;
                width += unkB0->unk40.unk0;
                height += unkB0->unk40.unk4 + unk4C;
                size.unk0 = width;
                size.unk4 = height;
                unkB4->fn_vt24(&size);
            }
        }
    }
}

// 0x802622A0
// Whether the error message is up
bool Struct_80260A60::fn_802622A0()
{
    if (unkB0 != 0) {
        return unkB0->unk6D;
    }
    return false;
}

// 0x802622BC
// Brings the widescreen bars in or takes them out
void Struct_80260A60::fn_802622BC(bool show, float time)
{
    unkB9 = show;
    if (unkB9) {
        unkA8->fn_801E8F3C(0.5f, -0.1f, time, 3);
        unkAC->fn_801E8F3C(0.5f, 1.1f, time, 3);
        unkA8->fn_801E8CDC(1.0f, time);
        unkAC->fn_801E8CDC(1.0f, time);
    } else {
        unkA8->fn_801E8F3C(0.5f, -0.25f, time, 3);
        unkAC->fn_801E8F3C(0.5f, 1.25f, time, 3);
        unkA8->fn_801E8CDC(0.0f, time);
        unkAC->fn_801E8CDC(0.0f, time);
    }
}

// 0x802623AC
// Fades the heading in or out
void Struct_80260A60::fn_802623AC(bool show, float time)
{
    unkB8 = show;
    if (unkB8) {
        unk70->fn_801E8CDC(1.0f, time);
    } else {
        unk70->fn_801E8CDC(0.0f, time);
    }
}
