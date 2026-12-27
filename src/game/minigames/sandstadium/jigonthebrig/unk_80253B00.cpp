// Jig on the Brig: The manager: its part reads the dance's file of events, builds each set's
// timeline of button presses for the four dancers, scrolls the arrows down their lanes, keeps the
// combos and plays its own animations. With the helpers that call the objects' scripts and the
// scripts' functions. The file name and the names in it are made up.
#include "game/minigames/sandstadium/jigonthebrig/unk_80253B00.h"
#include "game/minigames/bonus/motherofpearl/unk_80244088.h"
#include "game/minigames/sandstadium/jigonthebrig/unk_802578C4.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/sound/unk_80047788.h"
#include "engine/files/unk_80098F50.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/files/unk_8009EB0C.h"
#include "game/ui/unk_801F65A4.h"
#include "game/system/unk_800DA790.h"
#include "engine/world/unk_8005C3B0.h"
#include "gmArrayLib.h"
#include "gmMachine.h"

Struct_80253BD8* fn_80256CA0(gmThread* a_thread);

// 0x80253B00
// A random move from min to max that isn't avoid
int fn_80253B00(int min, int max, int avoid) {
    int r = (int)fn_randRange((float)min, (float)(max + 1));
    if (r == avoid) {
        if (r == min) {
            r++;
        } else {
            r--;
        }
    }
    return r;
}

// 0x80253BD4
Struct_80253BD4::Struct_80253BD4() {
}

// Constructor (inlined where the part is made)
Struct_80253BD8::Struct_80253BD8() {
    unk400 = false;
    unk3DC = false;
    unk3E0 = 0;
    unk6F0 = 0;
    for (int i = 0; i < 4; i++) {
        unk610[i] = 0;
    }
    unk60C = 0;
    unk468 = 1.0f;
    unk46C = 1.0f;
    unk470 = 1;
    unk3FC = -1;
}

// 0x80253BD8
// Stops the music
Struct_80253BD8::~Struct_80253BD8() {
    if (unk3E0 != 0) {
        unk3E0->fn_whenDone(0, 0);
        unk3E0->fn_80047AB4(0.0f, false);
        unk3E0 = 0;
    }
}

#pragma explicit_zero_data on
float lbl_804E5FF0 = 0.0f;
#pragma explicit_zero_data off
float lbl_804E5FF4 = 1.0f;

// 0x80253CE8
// Makes a manager's part from its data
Struct_80253BD8* fn_80253CE8(Struct_80021F3C* o, Struct_80022270* data) {
    Struct_80253BD8* p = (Struct_80253BD8*)fn_800959F4(sizeof(Struct_80253BD8), 0);
    new (p) Struct_80253BD8;
    Struct_80253CE8_Data* d = (Struct_80253CE8_Data*)data;
    p->fn_vt10(o);
    p->fn_800BEBE8(d, false);
    p->unk3D0 = d->unkC4;
    p->unk47C = d->unkC8;
    for (int i = 0; i < 4; i++) {
        p->unk480[i] = d->unkCC[i];
    }
    p->unk600 = d->unk10C;
    p->unk604 = d->unk110;
    p->unk608 = d->unk114;
    for (int i = 0; i < 2; i++) {
        p->unk620[i] = d->unk118[i];
    }
    p->unk3D4 = d->unk128;
    p->unk474 = d->unk12C;
    p->unk478 = fn_clamp(d->unk130, lbl_804E5FF0, lbl_804E5FF4);
    p->fn_80254254(0);
    fn_80256C70(lbl_804E6770);
    return p;
}

// 0x80253FAC
// Releases it
void Struct_80253BD8::fn_vt0C() {
    this->~Struct_80253BD8();
    fn_80095A24(this);
}

// 0x80253FF0
// Switches it on and reads the dance
bool Struct_80253BD8::fn_vt14() {
    bool ok = Struct_800BE874::fn_vt14();
    fn_80254030();
    return ok;
}

// 0x80254030
// Reads the dance's file
void Struct_80253BD8::fn_80254030() {
    Struct_8009F1C0 doc;
    Struct_80099910 file;
    if (file.fn_800999C8(unk3D0, 1) && doc.fn_8009F884(&file)) {
        Struct_8009F0C0* const root = doc.unk0;
        const char* version = root->unk8.fn_8009EB0C("version");
        if (version != 0 && atoi(version) != 4) {
            return;
        }
        unk3D8 = root->unk8.fn_8009EB0C("music");
        Struct_8009F0C0* events = root->fn_8009F040("Events");
        if (events != 0) {
            if (events->unk8.fn_8009EB0C("count") != 0) {
                int count = atoi(events->unk8.fn_8009EB0C("count"));
                unk3E4.fn_800218DC(count);
                int i = 0;
                Struct_80254D8C* ev;
                for (Struct_8009F0C0* e = events->fn_800A0220(); e != 0; e = e->fn_8009F0C0()) {
                    ev = &unk3E4.unk0[i++];
                    ev->unk0 = atof(e->unk8.fn_8009EB0C("time"));
                    ev->unk4 = e->unk8.fn_8009EB0C("data");
                    int space = ev->unk4.fn_8009B318(' ');
                    if (space >= 0) {
                        ev->unk8 = ev->unk4.fn_8009AB30(space + 1);
                        ev->unk8.fn_8009AFB8();
                        ev->unk4.fn_8009B250(space, -1);
                    } else {
                        ev->unk8 = "";
                    }
                }
            }
        }
    }
}

// 0x80254254
void Struct_80253BD8::fn_80254254(int state) {
    unk39C = state;
}

// 0x8025425C
// Steps it on
void Struct_80253BD8::fn_vt2C(float dt) {
    switch (unk39C) {
    case 0:
        fn_802542D0();
        break;
    case 1:
        fn_80254344(dt);
        break;
    }
    fn_vt70(dt);
}

// 0x802542D0
// Waits for the music to load, then starts it
void Struct_80253BD8::fn_802542D0() {
    unk68.fn_8001CE00(fn_object()->unk30);
    unk630[0].unkC = 1.0f;
    unk68.fn_8001CE54();
    if (unk3DC) {
        unk3F4 = 0;
        unk3F8 = 0.0f;
        unk3E0->fn_80047BE8();
        unk39C = 1;
    }
}

// 0x80254344
// Runs the file's events and the set's timeline
void Struct_80253BD8::fn_80254344(float dt) {
    unk3F8 += dt;
    if (unk400) {
        fn_80256530();
        while (unk414 < unk404.unk4 && unk404[unk414].unk0 < unk3F8) {
            if (strcmp(unk404[unk414].unk4.fn_80069074(), "PlayerSignal") == 0) {
                Struct_802562B4 icon = unk4C0[unk404[unk414].unk14];
                Struct_802578C4* d = fn_80256234(icon.unkC);
                if (d != 0) {
                    d->fn_80258C70();
                    for (unsigned int i = 0; i < unk428[icon.unkC].unk4; i++) {
                        d->fn_80258F38(unk428[icon.unkC].unk0[i]);
                    }
                }
            } else if (strcmp(unk404[unk414].unk4.fn_80069074(), "StartScrollMove") == 0) {
                fn_8025648C(unk404[unk414].unk14);
            } else if (strcmp(unk404[unk414].unk4.fn_80069074(), "StartPointAnim") == 0) {
                if (unk6F0 == 2 && unk630[2].unk4 != 0) {
                    unk630[2].unk4->fn_setPhase(0.0f);
                }
                unk6F0 = 2;
            } else if (strcmp(unk404[unk414].unk4.fn_80069074(), "PressStart") == 0) {
                Struct_802562B4 icon = unk4C0[unk404[unk414].unk14];
                fn_80257084(fn_object(), "OnPressStart", icon.unk4->unk20);
                Struct_802578C4* d = fn_80256234(icon.unkC);
                if (d != 0) {
                    d->fn_80258E28(unk404[unk414].unkC);
                }
            } else if (strcmp(unk404[unk414].unk4.fn_80069074(), "BotPress") == 0) {
                Struct_802562B4 icon = unk4C0[unk404[unk414].unk14];
                Struct_802578C4* d = fn_80256234(icon.unkC);
                if (d != 0) {
                    d->fn_80258ED0(unk404[unk414].unkC);
                }
            } else if (strcmp(unk404[unk414].unk4.fn_80069074(), "PressEnd") == 0) {
                Struct_802562B4 icon = unk4C0[unk404[unk414].unk14];
                fn_80257084(fn_object(), "OnPressEnd", icon.unk4->unk20);
                Struct_802578C4* d = fn_80256234(icon.unkC);
                if (d != 0) {
                    d->fn_80258E64();
                }
            }
            unk414++;
        }
    }
    while (unk3F4 < unk3E4.unk4 && unk3E4[unk3F4].unk0 < unk3F8) {
        if (strcmp(unk3E4[unk3F4].unk4.fn_80069074(), "Display") == 0) {
            fn_802552AC(unk3F4);
            Struct_80021F3C* o = fn_object();
            Struct_8004729C* script = o->unk24;
            if (script != 0 && gmCallScript::BeginObject("OnDisplaySet", &script->unk18,
                                                         script->fn_8004724C(), true)) {
                gmCallScript::Thread()->m_user = (int)o;
                gmUserArray* buttons =
                    gmUserArray_Create(gmCallScript::Thread()->GetMachine(), unk470);
                for (int i = 0; i < unk470; i++) {
                    gmVariable v;
                    v.SetInt(unk418[i] + 1);
                    buttons->SetAt(i, v);
                }
                gmCallScript::AddParamUser(buttons, GM_ARRAY);
                gmCallScript::End();
            }
            unk6F0 = 1;
        } else if (strcmp(unk3E4[unk3F4].unk4.fn_80069074(), "StartSet") == 0) {
            unk400 = true;
            fn_800DA790(fn_object(), "OnStartSet");
            unk6F0 = 0;
        } else if (strcmp(unk3E4[unk3F4].unk4.fn_80069074(), "Move") == 0) {
            const char c = unk3E4[unk3F4].unk8.fn_80069074()[0];
            if (c == 'S') {
                unk60C = unk600;
            } else if (c == 'M') {
                unk60C = unk604;
            } else {
                unk60C = unk608;
            }
            fn_80257084(fn_object(), "OnMoveEvent", unk3E4[unk3F4].unk8);
            for (int p = 0; p < 4; p++) {
                Struct_802578C4* d = fn_80256234(p);
                if (d != 0) {
                    d->fn_802587EC(unk3E4[unk3F4].unk10);
                }
            }
        } else if (strcmp(unk3E4[unk3F4].unk4.fn_80069074(), "EndSet") == 0) {
            unk400 = false;
            fn_80256680();
            fn_800DA790(fn_object(), "OnEndSet");
        } else if (strcmp(unk3E4[unk3F4].unk4.fn_80069074(), "SpeedChange") == 0) {
            float speed = atof(unk3E4[unk3F4].unk8.fn_80069074());
            for (int p = 0; p < 4; p++) {
                Struct_802578C4* d = fn_80256234(p);
                if (d != 0) {
                    d->unk68.fn_8001D71C(speed);
                }
            }
            fn_80257084(fn_object(), "OnSpeedChange", speed);
        } else if (strcmp(unk3E4[unk3F4].unk4.fn_80069074(), "TimeChangeAnim") == 0) {
            unk6F0 = 3;
            fn_800DA790(fn_object(), "OnTimeChangeAnim");
        } else {
            fn_80257084(fn_object(), unk3E4[unk3F4].unk4.fn_80069074(), unk3E4[unk3F4].unk8);
        }
        unk3F4++;
    }
    unk68.fn_8001CE00(fn_object()->unk30);
    if (unk6F0 != 0) {
        Struct_8001E37C* blend = unk630[unk6F0].fn_blend();
        float phase = blend != 0 ? blend->fn_phase() : 0.0f;
        if (phase > 0.95f) {
            unk6F0 = 0;
        }
    }
    unk630[unk6F0].fn_setWeight(1.0f);
    unk68.fn_8001CE54();
}

// The place of player
static inline Struct_80256D48& fn_place(Struct_80253BD8* set, int player) {
    return set->unk3A0[player];
}

// 0x80254D30
// Puts a dancer in place player, if it's free
void Struct_80253BD8::fn_80254D30(const Struct_80026CAC& h, int player, bool cpu,
                                  float strength) {
    Struct_80256D48& place = fn_place(this, player);
    if (fn_getObject(place.unk0) == 0) {
        place.unk0 = h;
        unk3A0[player].unk4 = strength;
        unk3A0[player].unk8 = cpu;
    }
}

// 0x80254D8C
// Adds an event to the set's timeline, keeping it in order of time
void Struct_80253BD8::fn_80254D8C(Struct_80254D8C e) {
    if (unk404.unk4 == 0) {
        unk404.fn_push(e);
    } else if (e.unk0 >= unk404[unk404.unk4 - 1].unk0) {
        unk404.fn_push(e);
    } else if (e.unk0 < unk404.unk0[0].unk0) {
        unk404.fn_8001FC14(0, e);
    } else {
        int i = unk404.unk4 - 1;
        while (e.unk0 < unk404[i].unk0) {
            i--;
        }
        unk404.fn_8001FC14(i + 1, e);
    }
}

// 0x802552AC
// Makes the timeline of the set from event index of the file
void Struct_80253BD8::fn_802552AC(unsigned int index) {
    unk404.fn_8001FE08();
    unk414 = 0;
    unk418.fn_clear();
    for (int p = 0; p < 4; p++) {
        unk428[p].fn_clear();
    }
    unsigned int i = index;
    while (i < unk3E4.unk4 && strcmp(unk3E4.unk0[i].unk4.fn_80069074(), "StartSet") != 0) {
        i++;
    }
    float start = unk3E4.unk0[i].unk0;
    while (i < unk3E4.unk4 && strcmp(unk3E4.unk0[i].unk4.fn_80069074(), "Move") != 0) {
        i++;
    }
    if (unk3E4.unk0[i].unk0 - start < (unk470 - 1) * unk46C + unk468) {
        return;
    }
    float half = unk630[2].unk0 != 0 ? unk630[2].unk0->unk8 : 0.0f;
    half *= 0.5f;
    if (atoi(unk3E4.unk0[i].unk8.fn_80069074()) > 0) {
        int button = (int)fn_randRange(0.0f, 8.0f);
        unk418.fn_insert(0, button);
        for (int p = 0; p < 4; p++) {
            Struct_802578C4* d = fn_80256234(p);
            if (d != 0) {
                d->unk3E9 = true;
            }
            int icon = fn_802562F0(p, unk3E4.unk0[i].unk0 - unk468);
            if (icon == -1) {
                return;
            }
            unk428[p].fn_80009A94(icon);
            Struct_80254D8C scroll;
            scroll.unk4 = "StartScrollMove";
            scroll.unk0 = unk3E4.unk0[i].unk0 - unk468;
            scroll.unk8 = unk3E4.unk0[i].unk8;
            scroll.unkC = button;
            scroll.unk14 = icon;
            fn_80254D8C(scroll);
        }
    } else {
        const char* text = unk3E4[i].unk8.fn_80069074();
        char c = text[0];
        if (text[0] == 'S') {
            unk3E4[i].unk10 = fn_80253B00(1, 4, unk3FC);
        } else if (text[0] == 'M') {
            unk3E4[i].unk10 = fn_80253B00(5, 8, unk3FC);
        } else if (text[0] == 'F') {
            unk3E4[i].unk8.fn_8009B050('F');
            int move = atoi(unk3E4[i].unk8.fn_80069074());
            if (move >= 5 && move <= 8) {
                c = 'M';
            } else if (move >= 9 && move <= 12) {
                c = 'L';
            } else {
                c = 'L';
                move = 12;
            }
            unk3E4[i].unk8 = c;
            unk3E4[i].unk10 = move;
        } else {
            unk3E4[i].unk10 = fn_80253B00(9, 12, unk3FC);
        }
        unk3FC = unk3E4[i].unk10;
        for (int j = 0; j < unk470; j++) {
            int button;
            if (c == 'L') {
                button = (int)fn_randRange(4.0f, 8.0f);
            } else {
                button = (int)fn_randRange(0.0f, 8.0f);
            }
            unk418.fn_insert(0, button);
        }
        for (int p = 0; p < 4; p++) {
            float window = unk474;
            if (!unk3A0[p].unk8) {
                window *= 1.0f + fn_800BF968(0, false, unk3A0[p].unk4);
            }
            if (window < 0.01f) {
                window = 0.01f;
            }
            for (int j = 0; j < unk470; j++) {
                float when = unk3E4.unk0[i].unk0 - j * unk46C;
                int icon = fn_802562F0(p, when - unk468);
                if (icon == -1) {
                    return;
                }
                unk428[p].fn_insert(0, icon);
                Struct_80254D8C press;
                float d = window;
                if (j != unk470 - 1 && unk470 > 1 && 2.0f * window > unk46C) {
                    d = unk46C / 2.0f - 0.01f;
                }
                press.unk0 = when - d;
                press.unk4 = "PressStart";
                press.unk8 = unk3E4.unk0[i].unk8;
                press.unk14 = icon;
                press.unkC = unk418[unk470 - j - 1];
                Struct_80254D8C scroll = press;
                scroll.unk4 = "StartScrollMove";
                scroll.unk0 = when - unk468;
                Struct_80254D8C end = press;
                end.unk4 = "PressEnd";
                d = window;
                if (j != 0 && unk470 > 1 && 2.0f * window > unk46C) {
                    d = unk46C / 2.0f - 0.01f;
                }
                end.unk0 = when + d;
                if (j == unk470 - 1) {
                    Struct_80254D8C signal = press;
                    signal.unk4 = "PlayerSignal";
                    signal.unk0 = unk478 * (press.unk0 - scroll.unk0) + scroll.unk0;
                    fn_80254D8C(signal);
                }
                fn_80254D8C(scroll);
                fn_80254D8C(press);
                if (unk3A0[p].unk8) {
                    Struct_80254D8C bot = press;
                    bot.unk4 = "BotPress";
                    float t = fn_randRange(0.2f, 0.8f);
                    bot.unk0 = t * (end.unk0 - press.unk0) + press.unk0;
                    fn_80254D8C(bot);
                }
                fn_80254D8C(end);
            }
        }
    }
    Struct_80254D8C point;
    point.unk4 = "StartPointAnim";
    point.unk0 = unk3E4.unk0[i].unk0 - half;
    point.unk8 = unk3E4.unk0[i].unk8;
    fn_80254D8C(point);
    float window = unk474;
    window *= 1.0f + fn_800BF968(0, false, 0.0f);
    if (window < 0.01f) {
        window = 0.01f;
    }
    unk3E4.unk0[i].unk0 += 0.1f + window;
}

// 0x80256234
// The dancer in place p (0 if there isn't one)
Struct_802578C4* Struct_80253BD8::fn_80256234(int p) {
    Struct_80021F3C* o = fn_getObject(unk3A0[p].unk0);
    if (o != 0) {
        return static_cast<Struct_802578C4*>(o->unk34);
    }
    return 0;
}

// 0x80256288
// Waits for the music to be ready, and forgets it when it's done
void Struct_80253BD8::fn_80256288(Struct_800477D4* s, void* data, int x) {
    Struct_80253BD8* mgr = (Struct_80253BD8*)data;
    if (x == 3) {
        mgr->unk3DC = true;
    } else if (x == 0) {
        mgr->unk3DC = false;
        mgr->unk3E0 = 0;
    }
}

// 0x802562B4
// The name of icon i's widget
const char* Struct_80253BD8::fn_802562B4(int i) {
    if (i >= 0 && i < 20 && unk4C0[i].unk4 != 0) {
        return unk4C0[i].unk4->unk20.fn_80069074();
    }
    return "";
}

// Frees every icon and finds its widget
void Struct_80253BD8::fn_findIcons() {
    Struct_801E1A2C* screen;
    for (int i = 0; i < 20; i++) {
        unk4C0[i].unk0 = false;
        unk4C0[i].unk8 = 0.0f;
        unk4C0[i].unkC = 0;
        screen = fn_801F66E8()->unk54;
        Struct_8009A2A8 name;
        name.fn_8009B4D8("%s%d", unk47C, i + 1);
        Struct_801E8300* w = screen->fn_801E1E7C(name);
        if (w != 0) {
            unk4C0[i].unk4 = w;
            w->fn_vt28(false);
        }
    }
}

// 0x802562F0
// Takes a free icon for a lane, starting it scrolling at time
int Struct_80253BD8::fn_802562F0(int lane, float time) {
    int index = -1;
    for (int i = 0; i < 20; i++) {
        if (!unk4C0[i].unk0) {
            index = i;
            break;
        }
    }
    if (index == -1) {
        return -1;
    }
    unk4C0[index].unk8 = time;
    unk4C0[index].unkC = lane;
    if (unk4C0[index].unk4 != 0) {
        unk4C0[index].unk0 = true;
        unk4C0[index].unk1 = false;
        unk4C0[index].unk4->fn_801E8F3C(unk480[lane].unk0.x, unk480[lane].unk0.y, 0.0f, 3);
    } else {
        return -1;
    }
    return index;
}

// 0x8025648C
// Starts an icon scrolling
void Struct_80253BD8::fn_8025648C(int i) {
    if (unk4C0[i].unk4 != 0) {
        unk4C0[i].unk1 = true;
        unk4C0[i].unk4->fn_801E8F3C(unk480[unk4C0[i].unkC].unk0.x, unk480[unk4C0[i].unkC].unk0.y, 0.0f, 3);
        unk4C0[i].unk4->fn_vt28(true);
        fn_80257084(fn_object(), "OnStartIconScroll", unk4C0[i].unk4->unk20);
    }
}

// 0x80256530
// Moves the scrolling icons down their lanes
void Struct_80253BD8::fn_80256530() {
    for (int i = 0; i < 20; i++) {
        if (unk4C0[i].unk0 && unk4C0[i].unk1) {
            if (unk4C0[i].unk4 != 0) {
                float f = (unk3F8 - unk4C0[i].unk8) / (2.0f * unk468);
                if (f < 0.0f) {
                    f = 0.0f;
                }
                if (f >= 1.0f) {
                    unk4C0[i].unk0 = false;
                    unk4C0[i].unk1 = false;
                    unk4C0[i].unk4->fn_vt28(false);
                    fn_80257084(fn_object(), "OnStopIconScroll", unk4C0[i].unk4->unk20);
                } else {
                    int lane = unk4C0[i].unkC;
                    Struct_802466C0_Vec2 from = unk480[lane].unk0;
                    Struct_802466C0_Vec2 at = from + (unk480[lane].unk8 - from) * f;
                    unk4C0[i].unk4->fn_801E8F3C(at.x, at.y, 0.0f, 3);
                }
            } else {
                unk4C0[i].unk0 = false;
                unk4C0[i].unk1 = false;
            }
        }
    }
}

// 0x80256680
// Hides every icon
void Struct_80253BD8::fn_80256680() {
    for (int i = 0; i < 20; i++) {
        unk4C0[i].unk0 = false;
        unk4C0[i].unk1 = false;
        unk4C0[i].unk8 = 0.0f;
        unk4C0[i].unk4->fn_vt28(false);
    }
}

// 0x80256708
// Counts a press towards a player's combo and gives the combo's bonus; the points it's worth
int Struct_80253BD8::fn_80256708(int player, bool hit, int* bonus) {
    if (hit) {
        unk610[player]++;
        for (int i = 0; i < 2; i++) {
            if (unk610[player] == unk620[i].unk0) {
                *bonus = unk620[i].unk4;
                fn_80257568(fn_object(), "OnConsecutiveScore", i, unk3A0[player].unk0);
            }
        }
        if (unk610[player] == unk620[1].unk0) {
            unk610[player] = 0;
        }
    } else {
        unk610[player] = 0;
    }
    return hit ? unk60C : 0;
}

// 0x80256804
// Its animations
void Struct_80253BD8::fn_vt58() {
    unk630[0].unk14 = 2;
    unk630[0].unk28 = "Idle";
    unk630[1].unk14 = 8;
    unk630[1].unk28 = "Display";
    unk630[1].unk1C = 0.1f;
    unk630[2].unk14 = 8;
    unk630[2].unk28 = "Point";
    unk630[2].unk1C = 0.1f;
    unk630[3].unk14 = 8;
    unk630[3].unk28 = "Bash";
    unk630[3].unk1C = 0.1f;
}

// 0x802568B4
// Tells the script of an animation's "hit"
void Struct_80253BD8::fn_vt5C(Struct_8001C9D4* s, const char* event) {
    Struct_800BE874::fn_vt5C(s, event);
    Struct_8009A2A8 name(event);
    name.fn_8009AE88();
    if (strcmp(name.fn_80069074(), "hit") == 0) {
        fn_80257084(fn_object(), "OnPlayAnimSound", name);
    }
}

// 0x80256940
// Finds the icons' widgets and loads the music
int fn_80256940(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_80253BD8* mgr = fn_80256CA0(a_thread);
    if (mgr == 0) {
        return GM_EXCEPTION;
    }
    mgr->fn_findIcons();
    mgr->unk3E0 = lbl_804E67C8->unk64->fn_80048FD4(mgr->unk3D8, false, 0.0f);
    if (mgr->unk3E0 != 0) {
        mgr->unk3E0->fn_80047BA4();
        Struct_800477D4* sound = mgr->unk3E0;
        sound->fn_whenDone(Struct_80253BD8::fn_80256288, mgr);
    }
    return GM_OK;
}

// 0x80256A80
// Sets how many buttons a set has
int fn_80256A80(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    Struct_80253BD8* mgr = fn_80256CA0(a_thread);
    if (mgr == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(n, 0);
    mgr->unk470 = n;
    return GM_OK;
}

// 0x80256B00
// Sets how long an icon scrolls
int fn_80256B00(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    Struct_80253BD8* mgr = fn_80256CA0(a_thread);
    if (mgr == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_FLOAT_PARAM(time, 0);
    mgr->unk468 = time;
    return GM_OK;
}

// 0x80256BB8
// Sets the time between a set's buttons
int fn_80256BB8(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    Struct_80253BD8* mgr = fn_80256CA0(a_thread);
    if (mgr == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_FLOAT_PARAM(time, 0);
    mgr->unk46C = time;
    return GM_OK;
}

gmFunctionEntry lbl_803A0760[] = {
    {"SD_Start", fn_80256940},
    {"SD_SetNumButtons", fn_80256A80},
    {"SD_SetNotificationTime", fn_80256B00},
    {"SD_SetButtonTime", fn_80256BB8},
};

// 0x80256C70
// Registers the manager's script functions
void fn_80256C70(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_803A0760, 4);
}

// 0x80256CA0
// The manager of the object a script's function was called on (0 if it isn't one)
Struct_80253BD8* fn_80256CA0(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return 0;
    }
    if (o->fn_vt44() != 0x81) {
        return 0;
    }
    return static_cast<Struct_80253BD8*>(o->unk34);
}
