// The file name is made up (the original's isn't known).
// The progress map: the part of its object flies the camera over the locations up to the player's
// progress, puts a clapperboard and icons on their screens, and then shows the leaders' scores.
// With its scripts' functions. The names are made up.
#include "game/menus/unk_802B0BE8.h"
#include "game/system/unk_800C5BDC.h"
#include "game/system/unk_800CB2A0.h"
#include "game/system/unk_800FD4DC.h"
#include "game/ui/unk_802AE2AC.h"
#include "game/ui/unk_801E47AC.h"
#include "game/ui/unk_801E1008.h"
#include "game/ui/widgets/unk_801F377C.h"
#include "game/ui/widgets/unk_801F4F98.h"
#include "game/unk_ids.h"
#include "engine/camera/unk_80023FF8.h"
#include "engine/objects/unk_80027A14.h"
#include "gmThread.h"
#include "gmMachine.h"

extern "C" {
RwFrame* RwFrameTransform(RwFrame* frame, const RwMatrixTag* m, int combine);
}

// A billboard object (type 0x51), only the parts used
class Struct_802B0F24_Billboard : public Struct_80027A14 {
public:
    /* 0x70 */ float unk70;
    /* 0x74 */ const char* unk74;
    /* 0x78 */ bool unk78;
    /* 0x7C */ Struct_801E47AC* unk7C;

    // The screen its HUD shows
    Struct_801E1A2C* fn_screen() const { return unk7C->unk54; }
};

static int fn_802B3DB0(gmThread* a_thread);

// The progress map of the script's object (0 if it isn't one)
static Struct_802B0C74* fn_802B3FA0(gmThread* a_thread);

// The sounds for arriving at each location
static const char* lbl_803A1EA0[8] = {
    "progmap_krusty", "progmap_goo",   "progmap_boat",   "progmap_bowl",
    "progmap_chum",   "progmap_jelly", "progmap_prison", "progmap_town",
};

// Each location's role
static const char* lbl_803A1EC0[9] = {
    "waiter", "lookout", "police", "maestro", "captive", "hunter", "prison", "stunt", "hermit",
};

// The leaders' places on screen, and their sizes
static float lbl_803A1EE4[4] = {0.75f, 0.6f, 0.37f, 0.12f};
static float lbl_803A1EF4[4] = {0.15f, 0.18f, 0.22f, 0.3f};

// 0x802B0BE8
Struct_802B0C74_Location::Struct_802B0C74_Location()
{
}

// 0x802B0BF4
Struct_802B0C74::~Struct_802B0C74()
{
}

// 0x802B0C74
Struct_802B0C74* fn_802B0C74(Struct_80021F3C* o, Struct_802B0C74_Data* data)
{
    Struct_802B0C74* p =
        static_cast<Struct_802B0C74*>(fn_800959F4(sizeof(Struct_802B0C74), 0));
    new (p) Struct_802B0C74;
    p->fn_vt10(o);
    p->unk5C = data->unk64;
    p->unk4C = data->unk68;
    for (int i = 0; i < 9; i++) {
        p->unk64[i].unk0 = data->unk78[i].unk0;
        p->unk64[i].unk8 = Struct_80026CAC();
        p->unk64[i].unk4 = data->unk78[i].unk4;
        p->unk64[i].unk18 = 0;
        p->unk64[i].unk1C = 0;
        p->unk64[i].unk20 = 0;
    }
    p->unk1A8 = data->unkC0;
    for (int i = 0; i < 6; i++) {
        p->unk1AC[i] = data->unkC4[i];
    }
    p->unk1C4 = data->unkDC;
    p->unk1C8 = data->unkE0;
    p->unk214 = data->unkE4;
    p->unk218 = data->unkE8;
    fn_802B3F74(lbl_804E6770);
    return p;
}

// 0x802B0EE0
void Struct_802B0C74::fn_vt0C()
{
    this->~Struct_802B0C74();
    fn_80095A24(this);
}

// The location to fly to: from the data, else the save's progress (the last one once every game's
// played)
static inline void fn_findTarget(int override, int& target)
{
    if (override >= 0 && override < 9) {
        target = override;
        return;
    }
    int hermit = -1;
    if (lbl_804E67C8 != 0) {
        hermit = static_cast<Struct_800CB2A0*>(lbl_804E67C8)->fn_800CCCA4("hermit");
    }
    if (lbl_804E69C0->fn_profile()->fn_80100908() && hermit != -1) {
        target = 8;
    } else {
        int place = lbl_804E69C0->fn_profile()->unk2D4;
        target = place;
        if (target == -1) {
            target = 0;
        }
    }
}

// 0x802B0F24
bool Struct_802B0C74::fn_vt14()
{
    Struct_80021F3C* owner = fn_owner();
    Struct_80021F3C* camera = owner->unk50->fn_8005E4E0(unk5C);
    if (camera != 0 && (camera->unk54 & 8)) {
        unk60 = camera->unk58;
        static_cast<Struct_80023FF8*>(camera)->fn_8002563C(owner, 1.0f);
    }
    unk44 = 0;
    fn_findTarget(unk214, unk48);
    for (int i = 0; i < 9; i++) {
        Struct_80021F3C* o = owner->unk50->fn_8005E4E0(unk64[i].unk0);
        if (o != 0 && o->fn_vt44() == 0x51) {
            Struct_802B0F24_Billboard* b = static_cast<Struct_802B0F24_Billboard*>(o);
            unk64[i].unk8 = o->unk58;
            if (i == 0) {
                RwMatrixTag* m = RwFrameGetLTM(o->unk6C);
                m->flags &= ~0x20000;
                RwFrameTransform(owner->unk6C, m, 0);
            }
            unk64[i].unkC = RwFrameGetLTM(o->unk6C)->pos;
            Struct_8009A2A8 name;
            name.fn_8009B4D8("Location%d", i);
            Struct_801F_Size size;
            size.unk0 = 320.0f;
            size.unk4 = 240.0f;
            b->unk7C->fn_vt78(&size);
            Struct_801E1A2C* screen = b->unk7C->fn_vt58(name, Struct_8009A2A8::fn_empty());
            if (screen != 0) {
                fn_802B11AC(i, screen);
                screen->fn_vt18();
                screen->unk48 = 4;
                b->unk7C->fn_vt70(name);
            }
            b->unk78 = false;
        }
    }
    fn_802B2830(0);
    return true;
}

// An item of a list of numbers
static inline int fn_itemAt(const Struct_80009A94<int>& list, unsigned int i)
{
    return list.unk0[i];
}

// 0x802B11AC
void Struct_802B0C74::fn_802B11AC(int i, Struct_801E1A2C* screen)
{
    Struct_8009A2A8 screenName = screen->unk18;
    if (i == unk48 && i != 8) {
        Struct_801F4F98* base =
            static_cast<Struct_801F4F98*>(screen->fn_801E155C("ClapperBoardBase", 1, -1));
        if (base != 0) {
            base->fn_801F5CB0(unk1C4);
            base->fn_801F5DC8(0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 3);
            base->unk68 = 0;
            if (i % 2 == 1) {
                base->fn_801E8F3C(0.25f, 0.5f, 0.0f, 3);
            } else {
                base->fn_801E8F3C(0.25f, 0.7f, 0.0f, 3);
            }
            Struct_801F_Size upperSize;
            Struct_801F_Size size;
            size.unk0 = 0.4f;
            size.unk4 = 0.4f;
            base->fn_vt24(&size);
            base->unk6E = false;
            base->fn_vt14(0.0f);
            unk1CC = base;

            Struct_801F4F98* upper =
                static_cast<Struct_801F4F98*>(screen->fn_801E155C("ClapperBoardUpper", 1, -1));
            if (upper != 0) {
                base->fn_vt38(upper);
                upper->fn_801F5CB0(unk1C8);
                upper->fn_801F5DC8(0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 3);
                upper->unk68 = 2;
                upper->fn_801EAACC(true, false);
                upper->fn_801E8F3C(0.0f, 0.0f, 0.0f, 3);
                upperSize.unk0 = 0.4f;
                upperSize.unk4 = 0.4f;
                upperSize.unk4 *= 0.25f;
                upper->fn_vt24(&upperSize);
                upper->unk6E = false;
                upper->fn_801E9090(-0.7853982f, 0.0f, 3);
                upper->fn_vt14(0.0f);
                unk1D0 = upper;
            }
            unk1CC->fn_vt28(false);
            unk1CC->fn_801E96B8(0.01f, 0.01f, 0.0f, 3);
            unk1D0->fn_vt28(false);
            unk1D0->fn_801E96B8(0.01f, 0.01f, 0.0f, 3);

            Struct_801F377C* roleText =
                static_cast<Struct_801F377C*>(screen->fn_801E155C("RoleText", 0, -1));
            if (roleText != 0) {
                base->fn_vt38(roleText);
                roleText->fn_vt54("999-819");
                roleText->unk68 = 5;
                roleText->fn_801EAACC(true, true);
                roleText->fn_801E8F3C(0.0f, 0.0f, 0.0f, 3);
                roleText->unk34 = 0.3f;
                roleText->unk38 = 0.665f;
                roleText->fn_801E96B8(0.7f, 0.7f, 0.0f, 3);
                roleText->fn_801F4774("sbprogressmap.fon");
                roleText->unk94 = 4;
                roleText->unk6E = false;
                roleText->fn_vt14(0.0f);
                unk1DC = roleText;
                unk1DC->fn_vt28(false);
            }
            Struct_801F377C* hostText =
                static_cast<Struct_801F377C*>(screen->fn_801E155C("HostText", 0, -1));
            if (hostText != 0) {
                base->fn_vt38(hostText);
                hostText->fn_vt54("999-839");
                hostText->unk68 = 5;
                hostText->fn_801EAACC(true, true);
                hostText->fn_801E8F3C(0.0f, 0.0f, 0.0f, 3);
                hostText->unk34 = 0.3f;
                hostText->unk38 = 0.35f;
                hostText->fn_801E96B8(0.7f, 0.7f, 0.0f, 3);
                hostText->fn_801F4774("sbprogressmap.fon");
                hostText->unk94 = 4;
                hostText->unk6E = false;
                hostText->fn_vt14(0.0f);
                unk1E0 = hostText;
                unk1E0->fn_vt28(false);
            }
            Struct_801F377C* roleName =
                static_cast<Struct_801F377C*>(screen->fn_801E155C("RoleName", 0, -1));
            if (roleName != 0) {
                base->fn_vt38(roleName);
                roleName->fn_vt54(fn_800C5CFC(i)->unk20);
                roleName->unk68 = 5;
                roleName->fn_801EAACC(true, true);
                roleName->fn_801E8F3C(0.0f, 0.0f, 0.0f, 3);
                roleName->unk34 = 0.5f;
                roleName->unk38 = 0.832f;
                roleName->fn_801E96B8(0.7f, 0.7f, 0.0f, 3);
                roleName->fn_801F4774("sbprogressmap.fon");
                roleName->unk94 = 4;
                roleName->unk6E = false;
                roleName->fn_vt14(0.0f);
                unk1D4 = roleName;
                unk1D4->fn_vt28(false);
            }
            Struct_801F377C* hostName =
                static_cast<Struct_801F377C*>(screen->fn_801E155C("HostName", 0, -1));
            if (hostName != 0) {
                base->fn_vt38(hostName);
                hostName->fn_vt54(fn_800C5CFC(i)->unk60);
                hostName->unk68 = 5;
                hostName->fn_801EAACC(true, true);
                hostName->fn_801E8F3C(0.0f, 0.0f, 0.0f, 3);
                hostName->unk34 = 0.5f;
                hostName->unk38 = 0.515f;
                hostName->fn_801E96B8(0.7f, 0.7f, 0.0f, 3);
                hostName->fn_801F4774("sbprogressmap.fon");
                hostName->unk94 = 4;
                hostName->unk6E = false;
                hostName->fn_vt14(0.0f);
                unk1D8 = hostName;
                unk1D8->fn_vt28(false);
            }
        }
    }

    Struct_8009A2A8 name;
    name.fn_8009B4D8("%s_icon", screenName.unk0);
    Struct_801F4F98* icon =
        static_cast<Struct_801F4F98*>(screen->fn_801E155C(name.unk0, 1, -1));
    if (icon != 0) {
        icon->fn_801F5CB0(unk64[i].unk4);
        icon->fn_801F5DC8(0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 3);
        icon->unk68 = 4;
        if (i % 2 == 1 || i == 8) {
            icon->fn_801E8F3C(0.25f, 0.5f, 0.0f, 3);
        } else {
            icon->fn_801E8F3C(0.25f, 0.7f, 0.0f, 3);
        }
        Struct_801F_Size size;
        size.unk0 = 0.6f;
        size.unk4 = 0.6f;
        icon->fn_vt24(&size);
        icon->unk6E = false;
        icon->fn_vt14(0.0f);
        unk64[i].unk18 = icon;
    }

    if (i < unk48 || i == 8) {
        Struct_8009A2A8 bgName;
        bgName.fn_8009B4D8("%s_rolebackground", screenName.unk0);
        Struct_801F4F98* bg =
            static_cast<Struct_801F4F98*>(screen->fn_801E155C(bgName.unk0, 1, -1));
        if (bg != 0) {
            bg->fn_801F5CB0(unk1A8);
            bg->fn_801F5DC8(0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 3);
            bg->unk68 = 4;
            bg->fn_801E8F3C(0.45f, 0.25f, 0.0f, 3);
            Struct_801F_Size size;
            size.unk0 = 0.3f;
            size.unk4 = 0.3f;
            bg->fn_vt24(&size);
            bg->unk6E = false;
            bg->fn_vt14(0.0f);
            bg->fn_801E9B18(0.9f, 1.1f, 0.5f, 0.0f);
            unk64[i].unk1C = bg;
            if (i == 8) {
                bg->fn_vt28(false);
            }
        }
        Struct_8009A2A8 winName;
        winName.fn_8009B4D8("%s_roleWinner", screenName.unk0);
        Struct_801F4F98* win =
            static_cast<Struct_801F4F98*>(screen->fn_801E155C(winName.unk0, 1, -1));
        if (win != 0) {
            int winner;
            if (unk218 >= 0 && unk218 < 6) {
                winner = unk218;
            } else if (lbl_804E67C8 != 0) {
                winner = static_cast<Struct_800CB2A0*>(lbl_804E67C8)->fn_800CCCA4(lbl_803A1EC0[i]);
            } else {
                winner = 0;
            }
            win->fn_801F5CB0(unk1AC[winner]);
            win->fn_801F5DC8(0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 3);
            win->unk68 = 4;
            win->fn_801E8F3C(0.45f, 0.25f, 0.0f, 3);
            Struct_801F_Size size;
            size.unk0 = 0.3f;
            size.unk4 = 0.3f;
            win->fn_vt24(&size);
            win->unk6E = false;
            win->fn_vt14(0.0f);
            win->fn_801E9B18(1.1f, 0.9f, 0.5f, 0.0f);
            if (i == 8) {
                win->fn_vt28(false);
            }
            unk64[i].unk20 = win;
        }
    }
    if (i == 8 && unk48 != 0) {
        fn_802B1EF0(screen);
    }
}

// Sets a widget's colour
static inline void fn_setColor(Struct_801E8300* w, int red, int green, int blue, int alpha) {
    Struct_801F_Color color;
    color.unk0 = red;
    color.unk1 = green;
    color.unk2 = blue;
    color.unk3 = alpha;
    w->fn_801E8E20(&color, 0.0f);
}

// 0x802B1EF0
void Struct_802B0C74::fn_802B1EF0(Struct_801E1A2C* screen)
{
    if (screen == 0) {
        return;
    }
    Struct_801F377C* title =
        static_cast<Struct_801F377C*>(screen->fn_801E155C("LeaderTitle", 0, -1));
    if (title != 0) {
        if (unk48 == 8) {
            title->fn_vt54("1000-105");
        } else {
            title->fn_vt54("1000-104");
        }
        title->unk68 = 5;
        title->fn_801E8F3C(0.5f, 0.95f, 0.0f, 3);
        title->fn_801E96B8(0.7f, 0.7f, 0.0f, 3);
        title->fn_801F4774("sbspongeboy.fon");
        fn_setColor(title, 0xFF, 0xFF, 0, 0);
        title->unk6E = false;
        title->fn_vt14(0.0f);
        title->fn_vt28(true);
    }

    // The players, from the lowest score to the highest
    Struct_80009A94<int> icons;
    Struct_80009A94<int> scores;
    for (int i = 0; i < 4; i++) {
        int score = 0;
        Struct_800FF250* player = lbl_804E69C0->fn_profile()->fn_player(i);
        if (player != 0) {
            score = (int)player->fn_800FF2D8();
        }
        if (i == 0) {
            scores.fn_80009A94(score);
            icons.fn_80009A94(fn_800C5C88(player->unk0));
        } else {
            bool placed = false;
            for (int j = 0; j < i; j++) {
                if (score < fn_itemAt(scores, j)) {
                    scores.fn_insert(j, score);
                    icons.fn_insert(j, fn_800C5C88(player->unk0));
                    placed = true;
                    break;
                }
            }
            if (!placed) {
                scores.fn_80009A94(score);
                icons.fn_80009A94(fn_800C5C88(player->unk0));
            }
        }
    }

    for (int i = 0; i < 4; i++) {
        Struct_8009A2A8 name;
        name.fn_8009B4D8("score_%d", i);
        Struct_801F4F98* w =
            static_cast<Struct_801F4F98*>(screen->fn_801E155C(name.unk0, 1, -1));
        if (w != 0) {
            w->fn_801F5CB0(unk1A8);
            w->fn_801F5DC8(0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 3);
            w->unk68 = 4;
            w->fn_801E8F3C(0.8f, lbl_803A1EE4[i], 0.0f, 3);
            Struct_801F_Size size;
            size.unk0 = lbl_803A1EF4[i];
            size.unk4 = lbl_803A1EF4[i];
            w->fn_vt24(&size);
            w->unk6E = false;
            w->fn_vt14(0.0f);
            unk1E4[i][0] = w;
        }

        Struct_8009A2A8 iconName;
        iconName.fn_8009B4D8("scoreIcon_%d", i);
        Struct_801F4F98* icon =
            static_cast<Struct_801F4F98*>(screen->fn_801E155C(iconName.unk0, 1, -1));
        if (icon != 0) {
            icon->fn_801F5CB0(unk1AC[icons[i]]);
            icon->fn_801F5DC8(0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 3);
            icon->unk68 = 4;
            icon->fn_801E8F3C(0.8f, lbl_803A1EE4[i], 0.0f, 3);
            Struct_801F_Size size;
            size.unk0 = lbl_803A1EF4[i];
            size.unk4 = lbl_803A1EF4[i];
            icon->fn_vt24(&size);
            icon->unk6E = false;
            icon->fn_vt14(0.0f);
            unk1E4[i][1] = icon;
        }

        Struct_8009A2A8 textName;
        textName.fn_8009B4D8("scoretext_%d", i);
        Struct_801F377C* text =
            static_cast<Struct_801F377C*>(screen->fn_801E155C(textName.unk0, 0, -1));
        if (text != 0) {
            text->fn_vt54("1000-0");
            Struct_8009A2A8 value;
            value.fn_8009B4D8("%d", scores[i]);
            text->fn_vt5C(value);
            text->unk68 = 7;
            text->fn_801E8F3C(0.68f, lbl_803A1EE4[i], 0.0f, 3);
            text->fn_801E96B8(0.6f, 0.6f, 0.0f, 3);
            text->fn_801F4774("sbspongeboy.fon");
            fn_setColor(text, 0xFF, 0xFF, 0, 0);
            text->unk6E = false;
            text->fn_vt14(0.0f);
            unk1E4[i][2] = text;
        }
        fn_802B3814(i, false);
    }
}

// 0x802B2830
void Struct_802B0C74::fn_802B2830(int state)
{
    if (state == 1) {
        for (int i = 0; i < 9; i++) {
            Struct_80021F3C* o = fn_getObject(unk64[i].unk8);
            if (o != 0) {
                static_cast<Struct_802B0F24_Billboard*>(o)->unk78 = true;
            }
        }
        if (unk48 != 0) {
            fn_802B3D78("progmap_star");
        }
    }
    unk3C = 0.0f;
    unk38 = state;
    unk40 = 0;
}

// 0x802B2970
void Struct_802B0C74::fn_vt2C(float dt)
{
    switch (unk38) {
    case 1:
        fn_802B29E4(dt);
        break;
    case 2:
        fn_802B2DDC(dt);
        break;
    case 3:
        fn_802B2FB4(dt);
        break;
    case 4:
        fn_802B30A8(dt);
        break;
    case 5:
        fn_802B3430(dt);
        break;
    case 6:
        fn_802B3510(dt);
        break;
    case 7:
        fn_802B36B0(dt);
        break;
    }
}

// t eased from 0 to 1 (between lo and hi)
static inline float fn_ease(float t, const float& lo, const float& hi)
{
    return -0.5f * cosf(3.1415927f * fn_clamp(t, lo, hi)) + 0.5f;
}

// 0x802B29E4
void Struct_802B0C74::fn_802B29E4(float dt)
{
    if (unk44 == unk48) {
        if (unk48 == 8) {
            fn_802B2830(5);
        } else {
            fn_802B3D78("progmap_clapper_appear");
            fn_802B2830(2);
        }
        return;
    }
    unk3C += dt;
    if (unk40 == 0) {
        fn_802B3D78("progmap_camera");
        unk40++;
    }
    if (unk3C >= unk4C.unk0) {
        unk44++;
        unk3C = 0.0f;
        unk40 = 0;
        Struct_80021F3C* o = Struct_80023F8C::unk4;
        Struct_80031DC8_Matrix m = o->fn_matrix();
        m.pos = unk64[unk44].unkC;
        m.flags &= ~0x20000;
        RwFrameTransform(o->unk6C, &m, 0);
    } else {
        if (unk40 == 1 && unk44 + 1 < unk48 && unk3C >= 0.95 * unk4C.unk0) {
            fn_802B3D78("progmap_star");
            unk40++;
        }
        Struct_80021F3C* o = Struct_80023F8C::unk4;
        Struct_80031DC8_Matrix m = o->fn_matrix();
        float t = unk3C / unk4C.unk0;
        Struct_80007C74 from = unk64[unk44].unkC;
        Struct_80007C74 to = unk64[unk44 + 1].unkC;
        float e = -0.5f * cosf(3.1415927f * fn_clamp(t, 0.0f, 1.0f)) + 0.5f;
        float h = (from.y - to.y) / 2.0f;
        float c = (float)cos(3.1415927f * e);
        m.pos.x = e * (to.x - from.x) + from.x;
        m.pos.y = (h * c + from.y) - h;
        m.pos.z = e * (to.z - from.z) + from.z;
        m.flags &= ~0x20000;
        RwFrameTransform(o->unk6C, &m, 0);
    }
}

// 0x802B2DDC
void Struct_802B0C74::fn_802B2DDC(float dt)
{
    unk3C += dt;
    if (unk3C >= unk4C.unk4) {
        if (unk1D4 != 0) {
            unk1D4->fn_vt28(true);
        }
        if (unk1D8 != 0) {
            unk1D8->fn_vt28(true);
        }
        if (unk1DC != 0) {
            unk1DC->fn_vt28(true);
        }
        if (unk1E0 != 0) {
            unk1E0->fn_vt28(true);
        }
        fn_802B2830(3);
    } else {
        if (unk40 == 0) {
            unk40++;
            if (unk64[unk48].unk18 != 0) {
                unk64[unk48].unk18->fn_801E9B18(1.0f, 1.6f, 0.25f, 0.0f);
                unk64[unk48].unk18->fn_801E9C80(unk4C.unk4);
                fn_802B3D78(lbl_803A1EA0[unk48]);
            }
            if (unk1CC != 0) {
                unk1CC->fn_vt28(true);
                unk1CC->fn_801E96B8(1.0f, 1.0f, unk4C.unk4, 3);
                unk1D0->fn_vt28(true);
                unk1D0->fn_801E96B8(1.0f, 1.0f, unk4C.unk4, 3);
                unk1CC->fn_801E8F3C(0.55f, 0.5f, unk4C.unk4, 1);
            }
        }
    }
}

// 0x802B2FB4
void Struct_802B0C74::fn_802B2FB4(float dt)
{
    unk3C += dt;
    if (unk40 == 0) {
        if (unk3C >= unk4C.unk8) {
            unk40++;
            unk1D0->fn_801E9090(0.0f, 0.25f, 1);
        }
    } else if (unk3C >= 0.25f + unk4C.unk8) {
        fn_802B3D78("progmap_clapper");
        if (unk48 != 0) {
            fn_802B3D78("progmap_camera");
            fn_802B2830(4);
        } else {
            fn_802B2830(7);
        }
    }
}

// 0x802B30A8
void Struct_802B0C74::fn_802B30A8(float dt)
{
    unk3C += dt;
    if (unk3C >= unk4C.unk0) {
        Struct_80021F3C* o = Struct_80023F8C::unk4;
        Struct_80031DC8_Matrix m = o->fn_matrix();
        m.pos = unk64[8].unkC;
        m.flags &= ~0x20000;
        RwFrameTransform(o->unk6C, &m, 0);
        if (unk1CC != 0) {
            unk1CC->fn_vt28(false);
        }
        if (unk1D0 != 0) {
            unk1D0->fn_vt28(false);
        }
        if (unk1D4 != 0) {
            unk1D4->fn_vt28(false);
        }
        if (unk1D8 != 0) {
            unk1D8->fn_vt28(false);
        }
        if (unk1DC != 0) {
            unk1DC->fn_vt28(false);
        }
        if (unk1E0 != 0) {
            unk1E0->fn_vt28(false);
        }
        fn_802B2830(5);
    } else {
        Struct_80021F3C* o = Struct_80023F8C::unk4;
        Struct_80031DC8_Matrix m = o->fn_matrix();
        float t = unk3C / unk4C.unk0;
        Struct_80007C74 from = unk64[unk44].unkC;
        Struct_80007C74 to = unk64[8].unkC;
        float e = fn_ease(t, 0.0f, 1.0f);
        m.pos.x = e * (to.x - from.x) + from.x;
        m.pos.y = e * (to.y - from.y) + from.y;
        m.pos.z = e * (to.z - from.z) + from.z;
        m.flags &= ~0x20000;
        RwFrameTransform(o->unk6C, &m, 0);
    }
}

// 0x802B3430
void Struct_802B0C74::fn_802B3430(float dt)
{
    unk3C += dt;
    if (unk40 < 4) {
        if (unk3C >= unk4C.unkC) {
            fn_802B3D78("progmap_player_stamp");
            fn_802B3814(unk40, true);
            unk40++;
            unk3C = 0.0f;
        }
    } else if (unk3C >= unk4C.unkC) {
        if (unk48 == 8) {
            fn_802B2830(6);
        } else {
            fn_802B2830(7);
        }
    }
}

// 0x802B3510
void Struct_802B0C74::fn_802B3510(float dt)
{
    unk3C += dt;
    if (unk40 == 0) {
        fn_802B3D78("progmap_winner_stap");
        if (unk64[unk48].unk1C != 0) {
            unk64[unk48].unk1C->fn_801E8F3C(0.35f, 0.7f, 0.0f, 3);
            unk64[unk48].unk1C->fn_vt28(true);
            unk64[unk48].unk1C->fn_801E9B18(1.0f, 1.5f, unk4C.unkC / 4.0f, 0.0f);
            unk64[unk48].unk1C->fn_801E9C80(unk4C.unkC);
        }
        if (unk64[unk48].unk20 != 0) {
            unk64[unk48].unk20->fn_801E8F3C(0.35f, 0.7f, 0.0f, 3);
            unk64[unk48].unk20->fn_vt28(true);
            unk64[unk48].unk20->fn_801E9B18(1.0f, 1.5f, unk4C.unkC / 4.0f, 0.0f);
            unk64[unk48].unk20->fn_801E9C80(unk4C.unkC);
        }
        unk40++;
    } else {
        fn_802B2830(7);
    }
}

// 0x802B36B0
void Struct_802B0C74::fn_802B36B0(float dt)
{
    unk3C += dt;
    if (unk3C >= 3.0f) {
        fn_802B36F0();
    }
}

// 0x802B36F0
void Struct_802B0C74::fn_802B36F0()
{
    fn_802B2830(0);
    fn_802B38C0();
    for (int i = 0; i < 9; i++) {
        Struct_80021F3C* o = fn_getObject(unk64[i].unk8);
        if (o != 0) {
            static_cast<Struct_802B0F24_Billboard*>(o)->unk78 = false;
        }
    }
    fn_8006CA64("Done");
}

// 0x802B3814
void Struct_802B0C74::fn_802B3814(int i, bool visible)
{
    if (unk1E4[i][0] != 0) {
        unk1E4[i][0]->fn_vt28(visible);
    }
    if (unk1E4[i][1] != 0) {
        unk1E4[i][1]->fn_vt28(visible);
    }
    if (unk1E4[i][2] != 0) {
        unk1E4[i][2]->fn_vt28(visible);
    }
}

// 0x802B38C0
void Struct_802B0C74::fn_802B38C0()
{
    unk44 = 0;
    int target;
    fn_findTarget(unk214, target);
    Struct_80021F3C* o = Struct_80023F8C::unk4;
    Struct_80031DC8_Matrix m = o->fn_matrix();
    m.pos = unk64[0].unkC;
    m.flags &= ~0x20000;
    RwFrameTransform(o->unk6C, &m, 0);
    if (target != unk48) {
        unk48 = target;
        fn_802B3C78();
    } else {
        if (unk1CC != 0) {
            unk1CC->fn_vt28(false);
            unk1CC->fn_801E96B8(0.01f, 0.01f, 0.0f, 3);
            if (target % 2 == 1) {
                unk1CC->fn_801E8F3C(0.25f, 0.5f, 0.0f, 3);
            } else {
                unk1CC->fn_801E8F3C(0.25f, 0.7f, 0.0f, 3);
            }
        }
        if (unk1D0 != 0) {
            unk1D0->fn_vt28(false);
            unk1D0->fn_801E96B8(0.01f, 0.01f, 0.0f, 3);
            unk1D0->fn_801E9090(-0.7853982f, 0.0f, 3);
        }
        if (unk1D4 != 0) {
            unk1D4->fn_vt28(false);
        }
        if (unk1D8 != 0) {
            unk1D8->fn_vt28(false);
        }
        if (unk1DC != 0) {
            unk1DC->fn_vt28(false);
        }
        if (unk1E0 != 0) {
            unk1E0->fn_vt28(false);
        }
        if (unk64[8].unk20 != 0) {
            unk64[8].unk20->fn_vt28(false);
        }
        if (unk64[8].unk1C != 0) {
            unk64[8].unk1C->fn_vt28(false);
        }
        for (int i = 0; i < 4; i++) {
            fn_802B3814(i, false);
        }
    }
}

// 0x802B3C78
void Struct_802B0C74::fn_802B3C78()
{
    fn_clearWidgets();
    for (int i = 0; i < 9; i++) {
        unk64[i].unk18 = 0;
        unk64[i].unk1C = 0;
        unk64[i].unk20 = 0;
        Struct_80021F3C* o = fn_getObject(unk64[i].unk8);
        if (o != 0) {
            Struct_802B0F24_Billboard* b = static_cast<Struct_802B0F24_Billboard*>(o);
            if (b->unk7C != 0) {
                Struct_801E1A2C* screen = b->fn_screen();
                if (screen != 0) {
                    screen->fn_801E1DAC();
                    fn_802B11AC(i, screen);
                }
            }
        }
    }
}

// 0x802B3D78
void Struct_802B0C74::fn_802B3D78(const char* name)
{
    if (lbl_804E67C8 != 0) {
        static_cast<Struct_800CB2A0*>(lbl_804E67C8)->fn_800CBA54(0.0f, name, true, false);
    }
}

// 0x802B3DB0
// PMM_Start(): starts it, returning it for the script to wait on
static int fn_802B3DB0(gmThread* a_thread)
{
    GM_CHECK_NUM_PARAMS(0);
    Struct_802B0C74* p = fn_802B3FA0(a_thread);
    if (p == 0) {
        return GM_EXCEPTION;
    }
    p->fn_802B38C0();
    p->fn_802B2830(1);
    a_thread->PushUser(p->fn_8006CA14());
    return GM_OK;
}

static gmFunctionEntry lbl_804E62F8[] = {
    {"PMM_Start", fn_802B3DB0},
};

// 0x802B3F74
void fn_802B3F74(gmMachine* a_machine)
{
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_804E62F8, 1);
}

// 0x802B3FA0
static Struct_802B0C74* fn_802B3FA0(gmThread* a_thread)
{
    Struct_80021F3C* self = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (self == 0) {
        return 0;
    }
    if (self->fn_vt44() != 0x8D) {
        return 0;
    }
    return static_cast<Struct_802B0C74*>(self->unk34);
}
