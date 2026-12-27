// Jig on the Brig: The dancer's part: a player (or the computer) presses the buttons as the arrows
// arrive, then dances the move the manager picks, turning to face the camera or each other as the
// move's animation says. Its object's script hears of each step. The file name and the names in it
// are made up.
#include "game/minigames/sandstadium/jigonthebrig/unk_802578C4.h"
#include "engine/system/unk_8002096C.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/input/unk_80029550.h"
#include "engine/objects/parts/unk_80031DC8.h"
#include "engine/objects/parts/unk_80032EE0.h"
#include "engine/input/unk_8006FB30.h"
#include "engine/memory/unk_8009597C.h"
#include "game/system/unk_800DA9D0.h"
#include "game/unk_ids.h"
#include "game/system/unk_800DA790.h"
#include "engine/world/unk_8005C3B0.h"
#include "gmMachine.h"
#include <math.h>
#include <new>
#include <stdio.h>
#include <string.h>

// How far each place turns for each kind of turn
const float lbl_8038EC08[4][4] = {
    {1.5707964f, 0.0f, 0.7853982f, 1.5707964f},
    {0.0f, -1.5707964f, -0.7853982f, -1.5707964f},
    {0.0f, -1.5707964f, -0.7853982f, -1.5707964f},
    {1.5707964f, 0.0f, 0.7853982f, 1.5707964f},
};

#pragma explicit_zero_data on
float lbl_804E6000 = 0.0f;
#pragma explicit_zero_data off
float lbl_804E6004 = 0.01f;

// Turns the two axes a and b round each other (c and s: the angle's cosine and sine)
static inline void fn_turnAxes(Struct_80007C74& a, Struct_80007C74& b, float c, float s) {
    float z, y, ns, x;
    ns = -s;
    x = a.x;
    a.x = x * c + b.x * ns;
    b.x = x * s + b.x * c;
    y = a.y;
    a.y = y * c + b.y * ns;
    b.y = y * s + b.y * c;
    z = a.z;
    a.z = z * c + b.z * ns;
    b.z = z * s + b.z * c;
}

// Turns m's right and at axes by angle
static inline void fn_turn(RwMatrixTag& m, float angle) {
    float s = sin(angle);
    float c = cos(angle);
    fn_turnAxes(reinterpret_cast<Struct_80007C74&>(m.right),
        reinterpret_cast<Struct_80007C74&>(m.at), c, s);
}

// Whether a button (through the pad's button map) went down this frame
static inline bool fn_pressed(Struct_80029550* pad, unsigned char button) {
    unsigned char b = pad->unkC != 0 ? pad->unkC[button] : button;
    return (pad->unk18 & (1 << b)) != 0 && (pad->unk14 & (1 << b)) == 0;
}

// 0x802578C4
Struct_802578C4::~Struct_802578C4() {
}

// 0x80257968
// Makes a dancer's part from its data
Struct_802578C4* fn_80257968(Struct_80021F3C* o, Struct_80022270* data) {
    Struct_802578C4* p = (Struct_802578C4*)fn_800959F4(sizeof(Struct_802578C4), 0);
    new (p) Struct_802578C4;
    Struct_80257968_Data* d = (Struct_80257968_Data*)data;
    p->fn_vt10(o);
    p->fn_800BEBE8(d, true);
    p->unk68.unk8C = true;
    p->unk3D8 = d->unkC4;
    p->unk3E0 = d->unkC8;
    p->fn_80257BF0(0);
    fn_80259588(lbl_804E6770);
    return p;
}

// 0x80257A98
// Releases it
void Struct_802578C4::fn_vt0C() {
    this->~Struct_802578C4();
    fn_80095A24(this);
}

// 0x80257ADC
// Switches it on and joins the manager
bool Struct_802578C4::fn_vt14() {
    bool ok = Struct_800BE874::fn_vt14();
    if (unk3E0 < 0 || unk3E0 > 3) {
        unk3E0 = 0;
    }
    if (unk148 >= 0) {
        Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
        if (pad != 0) {
            pad->unk8 = lbl_804E6000 > -1.0f ? lbl_804E6000 : -1.0f;
        }
    }
    Struct_800BE874_Object* obj = fn_object();
    Struct_80021F3C* m = obj->unk50->fn_8005E4E0(unk3D8);
    if (m != 0 && m->fn_vt44() == 0x81) {
        unk3DC = m->unk58;
        Struct_80253BD8* mgr = static_cast<Struct_80253BD8*>(m->unk34);
        if (mgr != 0) {
            float strength = unk150;
            Struct_80026CAC h = obj->fn_80061590();
            mgr->fn_80254D30(h, unk3E0, unk148 < 0, strength);
        }
    }
    return ok;
}

// 0x80257BF0
// Sets its state, and how its mover moves
void Struct_802578C4::fn_80257BF0(int state) {
    if (state != unk39C) {
        Struct_800331EC* mover = static_cast<Struct_800331EC*>(fn_object()->unk28);
        mover->fn_vt64(0);
        mover->fn_vt98(0.0f);
        mover->fn_vt54(0);
        switch (state) {
        case 0:
            mover->fn_vt64(0x400);
            mover->fn_vt98(unk144);
            break;
        case 1:
        case 2:
        case 3:
            break;
        }
        unk39C = state;
    }
}

// 0x80257CCC
// Steps it on
void Struct_802578C4::fn_vt2C(float dt) {
    switch (unk39C) {
    case 0:
        fn_80257D60();
        break;
    case 1:
        fn_80257DA8();
        break;
    case 2:
        fn_80257DF0();
        break;
    case 3:
        fn_8025815C(dt);
        break;
    }
    fn_vt70(dt);
}

// 0x80257D60
// Waits, idling
void Struct_802578C4::fn_80257D60() {
    unk68.fn_8001CE00(fn_object()->unk30);
    unk3F0[0].unkC = 1.0f;
    unk68.fn_8001CE54();
}

// 0x80257DA8
// Idles between sets
void Struct_802578C4::fn_80257DA8() {
    unk68.fn_8001CE00(fn_object()->unk30);
    unk3F0[0].unkC = 1.0f;
    unk68.fn_8001CE54();
}

// 0x80257DF0
// Reads the player's button and marks it
void Struct_802578C4::fn_80257DF0() {
    Struct_8001DA18* anim = fn_object()->unk30;
    if (unk148 >= 0 && unk3B4.unk8 < (int)unk3B4.unkC.unk4) {
        int button = fn_80257EE8();
        if (button >= 0) {
            Struct_80258F38& b = unk3B4.fn_button(unk3B4.unk8);
            if (b.unk0 == 0) {
                if (unk3B4.unk8 == unk3B4.unk4) {
                    if (b.unk4) {
                        if (button == b.unk8) {
                            fn_80258B30(1);
                        } else {
                            fn_80258B30(2);
                        }
                    } else {
                        fn_80258B30(3);
                    }
                } else {
                    fn_80258B30(3);
                }
            }
        }
    }
    unk68.fn_8001CE00(anim);
    unk3F0[0].unkC = 1.0f;
    unk68.fn_8001CE54();
}

// 0x80257EE8
// The button pressed this frame (the stick's directions count as the four arrows)
int Struct_802578C4::fn_80257EE8() {
    int button = -1;
    Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
    if (pad != 0) {
        for (int i = 4; i < 8; i++) {
            if (fn_pressed(pad, i + 0x6e)) {
                button = i;
            }
        }
        float x = pad->fn_80029FFC(0) / 127.0f;
        float y = pad->fn_80029FFC(1) / 127.0f;
        bool moved = false;
        if (x < -0.8f) {
            moved = true;
            if (!unk3E8) {
                button = 2;
                unk3E8 = true;
            }
        } else if (x > 0.8f) {
            moved = true;
            if (!unk3E8) {
                button = 3;
                unk3E8 = true;
            }
        }
        if (y < -0.8f) {
            moved = true;
            if (!unk3E8) {
                button = 0;
                unk3E8 = true;
            }
        } else if (y > 0.8f) {
            moved = true;
            if (!unk3E8) {
                button = 1;
                unk3E8 = true;
            }
        }
        if (unk3E8 && !moved) {
            unk3E8 = false;
        }
    }
    return button;
}

// 0x8025815C
// Dances: turns to face as the move says, plays it, and turns back
void Struct_802578C4::fn_8025815C(float dt) {
    Struct_800BE874_Object* obj = fn_object();
    Struct_8001DA18* anim = obj->unk30;
    unk3A0 += dt;
    unk68.fn_8001CE00(anim);
    float duration = 0.0f;
    Struct_80021F3C* m = fn_getObject(unk3DC);
    if (m != 0 && m->unk34 != 0) {
        duration = static_cast<Struct_80253BD8*>(m->unk34)->unk3D4;
    }
    if (unk3A4 == 0) {
        unk3F0[0].unkC = 1.0f;
        Struct_80031DC8_Matrix matrix = obj->unk6C->unk10;
        if (duration < 1e-6f || unk3A0 > duration) {
            fn_turn(matrix, lbl_8038EC08[unk3E0][unk3AC] - unk3B0);
            unk3A4 = 1;
        } else {
            float angle = dt * lbl_8038EC08[unk3E0][unk3AC] / duration;
            fn_turn(matrix, angle);
            unk3B0 += angle;
        }
        matrix.flags &= ~0x20000;
        RwFrameTransform(obj->unk6C, &matrix, 0);
    } else if (unk3A4 == 1) {
        fn_anim(unk3A8).unkC = 1.0f;
        Struct_8001E37C* blend = fn_anim(unk3A8).unk4;
        float phase = blend != 0 ? blend->fn_phase() : 0.0f;
        if (phase > 0.95f) {
            if (unk3AC != -1) {
                unk3A0 = 0.0f;
                unk3A4 = 2;
                unk3B0 = 0.0f;
            } else {
                fn_80257BF0(1);
            }
        }
    } else if (unk3A4 == 2) {
        unk3F0[0].unkC = 1.0f;
        Struct_80031DC8_Matrix matrix = obj->unk6C->unk10;
        if (duration < 1e-6f || unk3A0 > duration) {
            fn_turn(matrix, -lbl_8038EC08[unk3E0][unk3AC] - unk3B0);
            unk3A4 = 1;
            unk3B0 = 0.0f;
            fn_80257BF0(1);
        } else {
            float angle = dt * -lbl_8038EC08[unk3E0][unk3AC] / duration;
            fn_turn(matrix, angle);
            unk3B0 += angle;
        }
        matrix.flags &= ~0x20000;
        RwFrameTransform(obj->unk6C, &matrix, 0);
    }
    unk68.fn_8001CE54();
}

// 0x802587EC
// Scores the set and dances the move (or a failure's move)
void Struct_802578C4::fn_802587EC(int move) {
    unk3A0 = 0.0f;
    unk3B0 = 0.0f;
    unk3A4 = 1;
    unk3AC = -1;
    unk3A8 = move;
    if (unk3E9) {
        unk3EC++;
        if (unk39C != 1) {
            return;
        }
    } else {
        Struct_80021F3C* m = fn_getObject(unk3DC);
        if (m != 0) {
            Struct_80253BD8* mgr = static_cast<Struct_80253BD8*>(m->unk34);
            if (mgr != 0) {
                int bonus = 0;
                if (unk3B4.unk0 == 4) {
                    unk3A8 = 14;
                    mgr->fn_80256708(unk3E0, false, &bonus);
                } else if (unk3B4.unk0 == 3) {
                    unk3A8 = 14;
                    mgr->fn_80256708(unk3E0, false, &bonus);
                } else if (unk3B4.unk0 == 1) {
                    if (unk3A8 >= 1 && unk3A8 <= 4) {
                        unk3A8 = fn_80253B00(1, 4, unk3E4);
                    }
                    unk3E4 = unk3A8;
                    fn_80258FBC(mgr->fn_80256708(unk3E0, true, &bonus), true);
                    if (bonus > 0) {
                        fn_80258FBC(bonus, false);
                    }
                } else if (unk3B4.unk0 == 2) {
                    unk3A8 = 13;
                    mgr->fn_80256708(unk3E0, false, &bonus);
                } else {
                    return;
                }
            }
        }
    }
    Struct_8001BDBC* a = fn_anim(unk3A8).unk0;
    if (a != 0) {
        Struct_8009A2A8 event("");
        for (unsigned int i = 0; i < a->unk2C.unk4; i++) {
            event = a->unk2C.unk0[i].unk4;
            if (strcmp(event.fn_80069074(), "clockwise") == 0) {
                unk3A4 = 0;
                unk3AC = 0;
                break;
            }
            if (strcmp(event.fn_80069074(), "anticlockwise") == 0) {
                unk3A4 = 0;
                unk3AC = 1;
                break;
            }
            if (strcmp(event.fn_80069074(), "center") == 0) {
                unk3A4 = 0;
                unk3AC = 2;
                break;
            }
            if (strcmp(event.fn_80069074(), "opposite") == 0) {
                unk3A4 = 0;
                unk3AC = 3;
                break;
            }
        }
    }
    fn_80257084(fn_object(), "OnDanceStart", unk3A8);
    fn_80257BF0(3);
}

// 0x80258B30
// Records the next button's result and tells the script
void Struct_802578C4::fn_80258B30(int result) {
    Struct_8009A2A8 name("");
    Struct_80021F3C* m = fn_getObject(unk3DC);
    if (m != 0 && m->unk34 != 0) {
        name = static_cast<Struct_80253BD8*>(m->unk34)->fn_802562B4(
            unk3B4.fn_button(unk3B4.unk8).unkC);
    }
    fn_80257568(fn_object(), "OnButtonResult", result, name);
    unk3B4.fn_button(unk3B4.unk8).unk0 = result;
    unk3B4.unk8++;
    if (unk3B4.unk0 == 0 || unk3B4.unk0 == 1) {
        unk3B4.unk0 = result;
    }
    if (unk3B4.unk0 == 1 && unk3B4.unk8 == (int)unk3B4.unkC.unk4) {
        fn_800DA790(fn_object(), "OnAllButtonsCorrect");
    }
}

// 0x80258C70
// Starts a set of buttons (deciding how a computer player will do)
void Struct_802578C4::fn_80258C70() {
    unk3B4.unkC.fn_clear();
    unk3B4.unk0 = 0;
    unk3B4.unk8 = 0;
    unk3B4.unk4 = 0;
    unk3D0 = 1;
    if (unk148 < 0) {
        float chance = fn_800BF968(1, false, unk150);
        float least = lbl_804E6004;
        chance = least > chance ? least : chance;
        if (fn_randRange(0.0f, 1.0f) > chance) {
            if (fn_randRange(0.0f, 1.0f) < 0.5f) {
                unk3D0 = 4;
            } else {
                unk3D0 = 2;
            }
        } else {
            unk3D0 = 1;
        }
    }
    if (!unk3E9) {
        fn_80257BF0(2);
    }
}

// 0x80258E28
// Lets the current button be pressed
void Struct_802578C4::fn_80258E28(int button) {
    if (unk39C == 2) {
        unk3B4.fn_button(unk3B4.unk4).unk8 = button;
        unk3B4.fn_button(unk3B4.unk4).unk4 = true;
    }
}

// 0x80258E64
// Ends the current button's time (missing it if it wasn't pressed)
void Struct_802578C4::fn_80258E64() {
    if (unk3B4.fn_button(unk3B4.unk4).unk0 == 0) {
        fn_80258B30(4);
    }
    unk3B4.fn_button(unk3B4.unk4).unk4 = false;
    unk3B4.unk4++;
}

// 0x80258ED0
// Presses the button for a computer player
void Struct_802578C4::fn_80258ED0(int button) {
    if (unk148 < 0) {
        if (unk3B4.unk8 == 0) {
            if (unk3D0 == 1) {
                fn_80258B30(1);
            } else if (unk3D0 == 2) {
                fn_80258B30(2);
            }
        } else {
            fn_80258B30(1);
        }
    }
}

// 0x80258F38
// Adds a button to the set
void Struct_802578C4::fn_80258F38(int icon) {
    Struct_80258F38& b = unk3B4.unkC.fn_add();
    b.unk0 = 0;
    b.unk4 = false;
    b.unk8 = -1;
    b.unkC = icon;
}

// 0x80258FBC
// Adds points (telling the script if notify)
void Struct_802578C4::fn_80258FBC(int points, bool notify) {
    unk3D4 += points;
    if (unk3D4 < 0) {
        unk3D4 = 0;
    }
    if (notify) {
        fn_80257568(fn_object(), "OnScore", unk3D4, points);
    }
}

// 0x80259024
// Its animations
void Struct_802578C4::fn_vt58() {
    unk3F0[0].unk14 = 2;
    unk3F0[0].unk28 = "Idle";
    for (int i = 1; i <= 12; i++) {
        char name[16];
        sprintf(name, "Dance%d", i);
        unk3F0[i].unk14 = 8;
        unk3F0[i].unk28 = name;
        unk3F0[i].unk1C = 0.1f;
    }
    unk3F0[13].unk14 = 8;
    unk3F0[13].unk28 = "Wrong";
    unk3F0[13].unk1C = 0.1f;
    unk3F0[14].unk14 = 8;
    unk3F0[14].unk28 = "Missed";
    unk3F0[14].unk1C = 0.1f;
}

// 0x80259110
// Tells the script of the animations' sounds
void Struct_802578C4::fn_vt5C(Struct_8001C9D4* s, const char* event) {
    Struct_800BE874::fn_vt5C(s, event);
    Struct_8009A2A8 name(event);
    name.fn_8009AE88();
    if (strcmp(name.fn_80069074(), "clap") == 0 || strcmp(name.fn_80069074(), "slap") == 0 ||
        strcmp(name.fn_80069074(), "jump") == 0 ||
        strcmp(name.fn_80069074(), "footstep") == 0) {
        fn_80257568(fn_object(), "OnPlayAnimSound", name, unk3E0);
    }
}

// The dancer of the object a script's function was called on (0 if it isn't one)
// The object a script's function was called on
static inline Struct_80021F3C* fn_thisObject(gmThread* t) {
    return (Struct_80021F3C*)t->ThisUser_NoChecks();
}

static inline Struct_802578C4* fn_dancer(gmThread* a_thread) {
    Struct_80021F3C* o = fn_thisObject(a_thread);
    if (o == 0) {
        return 0;
    }
    if (o->fn_vt44() != 0x80) {
        return 0;
    }
    return static_cast<Struct_802578C4*>(o->unk34);
}

// 0x802591F4
// Adds points to the score
int fn_802591F4(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_INT_PARAM(points, 0);
    Struct_802578C4* dancer = fn_dancer(a_thread);
    if (dancer == 0) {
        return GM_EXCEPTION;
    }
    dancer->fn_80258FBC(points, true);
    return GM_OK;
}

// 0x802592C8
// Gets the score
int fn_802592C8(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_802578C4* dancer = fn_dancer(a_thread);
    if (dancer == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(dancer->unk3D4);
    return GM_OK;
}

// 0x802593A8
// Lets the object's script move it (0 takes it back)
int fn_802593A8(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    Struct_802578C4* dancer = fn_dancer(a_thread);
    if (dancer == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(on, 0);
    if (on == 0) {
        dancer->fn_80257BF0(1);
    } else {
        dancer->fn_80257BF0(0);
    }
    return GM_OK;
}

gmFunctionEntry lbl_803A0800[] = {
    {"SD_AddToScore", fn_802591F4},
    {"SD_GetScore", fn_802592C8},
    {"SD_ScriptedStateEnable", fn_802593A8},
};

// 0x80259588
// Registers the dancer's script functions
void fn_80259588(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_803A0800, 3);
}
