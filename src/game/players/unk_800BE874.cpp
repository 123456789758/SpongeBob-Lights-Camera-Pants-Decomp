// The file name is made up (the original's isn't known).
// The base of the player-like characters' behaviour parts: it sets up the animation controller
// with the animations a character blends, keeps the invincibility timer and blinks the character
// while it runs, reads the rumble curves, starts the toon effects the animations' events name
// (attached to a bone or put where it stands, picked at random from the lists the names give),
// moves the object between two places, and answers the scripts' functions for it (the player's
// camera, playing a toon effect, the pad's index, invincibility). The names are made up.
// NON-MATCHING: 12 functions
#include "game/players/unk_800BE874.h"
#include "game/system/unk_800CB2A0.h"
#include "game/util/unk_8019C608.h"
#include "engine/math/unk_80007C74.h"
#include "engine/system/unk_80020014.h"
#include "engine/camera/unk_80023FF8.h"
#include "engine/input/unk_80029550.h"
#include "engine/objects/parts/unk_80032EE0.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/objects/parts/unk_8002EAFC.h"
#include "engine/physics/unk_80013D40.h"
#include "engine/objects/parts/unk_80030B20.h"
#include "engine/objects/parts/unk_80039F30.h"
#include "engine/objects/parts/unk_80042014.h"
#include "engine/rendering/unk_80062F18.h"
#include "engine/world/unk_8006E550.h"
#include "engine/memory/unk_8009597C.h"
#include "engine/math/unk_80093884.h"
#include "engine/files/unk_80097604.h"
#include "game/rendering/unk_8010BC20.h"
#include "gmCallScript.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>
#include <new>
#include <stdlib.h>
#include <string.h>

extern "C" {
RwMatrix* RwMatrixOptimize(RwMatrix* m, const void* tolerance);
}

// The name of the property giving where a level starts its players (other units use it)
extern const char* const lbl_804E8258 = "m_startPos";

// The events that start toon effects: attached and placed ones, and scripted ones
extern const char lbl_803860B0[] = "AutoToonEffectAttach(";
extern const char lbl_803860C8[] = "AutoToonEffectNonAttached(";
extern const char lbl_803860E4[] = "ToonEffect(";

// How long "ToonEffect(" is (the events that start with it are scripted)
static const unsigned int lbl_804E6990 = strlen(lbl_803860E4);

inline Struct_80007C74::Struct_80007C74() {}

// 0x800BE874
Struct_800BE874::Struct_800BE874()
    : Struct_8002CE84(0, 1, 0), unk28(0.0f), unk2C(0.0f), unk30(0.0f), unk31C(false), unk320(-1.0f),
      unk324(0.0f), unk334(-1.0f), unk340(0), unk344(-1), unk348(true), unk349(false), unk34A(false),
      unk34C(0.0f), unk350(0.0f, 0.0f, 0.0f), unk35C(0.0f, 0.0f, 0.0f), unk368(0.0f), unk36C(1.0f),
      unk370(0.0f), unk374(1.0f), unk378(8) {
    // NON-MATCHING: first draft
    unk5C = 1.0f;
    unk60 = 1.0f;
    unk58 = 0;
    unk64 = true;
    unk148 = -1;
    unk14C = -1;
    for (int i = 0; i < 5; i++) {
        unk154[i] = 0;
        unk168[i] = -1.0f;
        unk17C[i] = 0.0f;
    }
    // The probes look all round it
    float angle = 0.0f;
    for (int i = 0; i < 16; i++) {
        float x = sin(angle);
        float z = cos(angle);
        unk190[i].unk0 = x;
        unk190[i].unk4 = 0.0f;
        unk190[i].unk8 = z;
        angle += 0.3926991f;
    }
    unk338 = "";
    unk33C = false;
    unk398 = false;
    unk399 = false;
}

// 0x800BEB04
Struct_800BE874::~Struct_800BE874() {
    // NON-MATCHING: first draft
    if (unk399) {
        static_cast<Struct_800CB2A0*>(fn_object()->unk50)->fn_800CBD7C(fn_object());
        unk399 = false;
    }
}

// 0x800BEBE8
// Sets it up from its data
void Struct_800BE874::fn_800BEBE8(Struct_800BEBE8_Data* data, bool attach) {
    fn_800BF7F4();
    Struct_800CB2A0* level = static_cast<Struct_800CB2A0*>(fn_object()->unk50);
    if (attach) {
        unk399 = true;
        level->fn_800CBCEC(fn_object());
    }
    if (fn_mover() != 0) {
        if (fn_mover()->fn_vt4C() == 3) {
            fn_mover()->fn_vt64(9);
            unk144 = fn_mover()->fn_vt94();
            fn_mover()->fn_vt98(0.0f);
        } else {
            fn_mover()->fn_vt4C();
        }
    }
    memcpy(&unk140, &data->unk78, 4);
    unk5C = data->unk7C;
    unk60 = data->unk80;
    unk148 = data->unk84;
    if (unk148 >= 0) {
        Struct_80029550* pad = lbl_804E675C->fn_vt0C(unk148, 4);
        if (pad != 0) {
            pad->fn_8002A2B0();
        }
    }
    unk14C = data->unk88;
    unk150 = data->unk8C;
    unk34 = data->unkAC;
    unk38 = data->unkB0;
    unk3C = data->unkB4;
    unk40 = data->unkB8;
    if (fn_object()->unk50->unk14 != 0) {
        for (int i = 0; i < 5; i++) {
            if (data->unk90[i] != 0) {
                unk154[i] = (Struct_8002A578*)fn_80097834(data->unk90[i]);
            }
        }
    }
    unk320 = data->unkA4;
    unk324 = data->unkA8;
    unk338 = data->unkBC;
    unk33C = data->unkC0 != 0;
    fn_800C25A8(lbl_804E6770);
}

// 0x800BEDDC
// Releases it
void Struct_800BE874::fn_vt0C() {
    this->~Struct_800BE874();
    fn_80095A24(this);
}

// 0x800BEE20
// Steps it on by dt
void Struct_800BE874::fn_vt2C(float dt) {
    if (fn_object()->unk40 != 0) {
        static_cast<Struct_8002EB70*>(fn_object()->unk40)->fn_8002EDA4(true);
    }
    fn_800BEE7C(true, dt);
}

// 0x800BEE7C
// Blinks the object while it can't be hurt
void Struct_800BE874::fn_800BEE7C(bool b, float dt) {
    // NON-MATCHING: first draft
    unk28 += dt;
    if (!fn_timeOver()) {
        float t = fmod(fn_timeLeft(), unk3C);
        if (t > 0.5f * unk3C) {
            if (b) {
                fn_object()->fn_80023934(false);
            } else if (fn_object()->unk38 != 0) {
                fn_object()->unk38->fn_80023FD4(false);
            }
        } else {
            if (b) {
                fn_object()->fn_80023934(true);
            } else if (fn_object()->unk38 != 0) {
                fn_object()->unk38->fn_80023FD4(true);
            }
        }
    } else {
        if (b) {
            fn_object()->fn_80023934(true);
        } else if (fn_object()->unk38 != 0) {
            fn_object()->unk38->fn_80023FD4(true);
        }
    }
}

// 0x800BEFD8
// Switches it on
bool Struct_800BE874::fn_vt14() {
    if (fn_object()->unk30 != 0) {
        fn_object()->unk30->unkB0 = &unk68;
    }
    return true;
}

// 0x800BEFF8
void Struct_800BE874::fn_vt18() {
}

// One of the nearest things: the object, and how far it is
struct Struct_800BEFFC_Near {
    /* 0x00 */ Struct_80021F3C* unk0;
    /* 0x04 */ float unk4;
};

// Sets how fast o follows its key frames (if it follows any)
static inline void fn_setPathSpeed(Struct_80021F3C* o, float speed) {
    if (o->unk28 != 0 && o->unk28->fn_vt4C() == 2) {
        static_cast<Struct_8003A240*>(o->unk28)->fn_vt84(speed);
    }
}

// Starts or stops lighting o up: shows or hides its model, and starts or stops it
static inline void fn_setLit(Struct_80021F3C* o, bool lit) {
    if (o != 0 && o->unk38 != 0) {
        o->unk38->fn_80023FD4(lit);
    }
    if (o != 0) {
        fn_setPathSpeed(o, lit ? 0.5f : 0.0f);
    }
}

// Gives o's model the first of the two icons its resources have
static inline void fn_setIcon(Struct_80021F3C* o, const char* interact, const char* invent) {
    if (o->unk38 != 0 && o->unk10) {
        void* icon = o->fn_800646D0(interact);
        if (icon != 0) {
            o->unk38->fn_vt54(icon);
        } else {
            icon = o->fn_800646D0(invent);
            if (icon != 0) {
                o->unk38->fn_vt54(icon);
            }
        }
    }
}

// 0x800BEFFC
// Finds what it can interact with: the nearest 3 things its awareness part sees are lit up (fading
// in, and out again once they're not near), and the nearest of them shows its interaction icon
int Struct_800BE874::fn_800BEFFC(float dt) {
    // NON-MATCHING: first draft
    Struct_8002EB70* awareness = static_cast<Struct_8002EB70*>(fn_object()->unk40);
    if (awareness != 0 && unk64) {
        Struct_80021F3C* target = 0;
        Struct_8002FBB4* seen = awareness->unk24;
        float targetDist = unk5C;
        Struct_80021F3C* old = fn_getObject(unk54);
        unk58++;

        // The nearest ones, nearest first
        Struct_800BEFFC_Near near[4];
        int count = 0;
        if (seen != 0) {
            for (unsigned int i = 0; i < seen->unk0.unk4; i++) {
                const Struct_8002F3E8& s = seen->unk0[i];
                if (s.unk4 == 2 && s.unk8 < unk5C) {
                    Struct_80021F3C* o = fn_getObject(s.unk0);
                    if (o != 0) {
                        int at;
                        for (at = count - 1; at >= 0; at--) {
                            if (near[at].unk4 < s.unk8) {
                                break;
                            }
                        }
                        at++;
                        if (at < 3) {
                            for (int j = count; j > at; j--) {
                                near[j] = near[j - 1];
                            }
                            near[at].unk4 = s.unk8;
                            near[at].unk0 = o;
                            if (count < 3) {
                                count++;
                            }
                        }
                    }
                }
            }
            if (count != 0) {
                target = near[0].unk0;
                targetDist = near[0].unk4;
            }
        }

        // Starts lighting up the new ones
        for (int i = 0; i < count; i++) {
            Struct_80021F3C* o = near[i].unk0;
            unsigned int at = -1;
            for (unsigned int j = 0; j < unk44.unk4; j++) {
                if (unk44[j].unk0 == o->unk58) {
                    at = j;
                    break;
                }
            }
            if (at != -1) {
                unk44[at].unk4 = unk58;
            } else {
                Struct_800BE874_Attached& lit = unk44.fn_add();
                lit.unk0 = o->unk58;
                lit.unk4 = unk58;
                lit.unk8 = 0.0f;
                fn_setLit(o, true);
            }
        }

        // Fades them in and out
        float step = 5.0f * dt;
        for (unsigned int i = 0; i < unk44.unk4;) {
            bool tint = false;
            bool on = false;
            Struct_80021F3C* o = fn_getObject(unk44[i].unk0);
            float fade = 0.0f;
            if (unk58 != unk44[i].unk4) {
                unk44[i].unk8 -= step;
                if (unk44[i].unk8 <= 0.0f) {
                    if (o != 0) {
                        fn_setLit(o, false);
                    }
                    unk44.fn_removeAt(i);
                } else {
                    fade = unk44[i].unk8;
                    tint = true;
                    on = true;
                    i++;
                }
            } else {
                if (unk44[i].unk8 < 1.0f) {
                    unk44[i].unk8 += step;
                    tint = true;
                    if (unk44[i].unk8 >= 1.0f) {
                        unk44[i].unk8 = 1.0f;
                        on = false;
                    } else {
                        on = true;
                        fade = unk44[i].unk8;
                    }
                }
                i++;
            }
            if (o != 0 && o->unk38 != 0 && tint) {
                unsigned char rgba[4];
                rgba[0] = rgba[1] = rgba[2] = 255;
                rgba[3] = 255.0f * fade;
                o->unk38->fn_vt4C(on, rgba);
            }
        }

        if (target != 0 && targetDist > unk60) {
            target = 0;
        }
        if (target != old) {
            if (old != 0) {
                fn_setPathSpeed(old, 0.5f);
                fn_setIcon(old, "obj_0000_interact_icon_off.rws", "obj_0000_invent_icon_off.rws");
                unk54.unk0 = 0;
            }
            if (target != 0) {
                fn_setPathSpeed(target, 1.0f);
                fn_setIcon(target, "obj_0000_interact_icon.rws", "obj_0000_invent_icon.rws");
                unk54 = target;
            }
        }
    }
    return 1;
}

// 0x800BF79C
// Calls the part's vt58 for the animation controller
static void fn_800BF79C(void* data) {
    static_cast<Struct_800BE874*>(data)->fn_vt58();
}

// 0x800BF7C8
// Calls the part's vt5C for the animation controller
static void fn_800BF7C8(void* data, Struct_8001C9D4* s, const char* event) {
    static_cast<Struct_800BE874*>(data)->fn_vt5C(s, event);
}

// 0x800BF7F4
// Sets up the animation controller
void Struct_800BE874::fn_800BF7F4() {
    unk68.fn_8001CC78(fn_vt4C(), fn_vt50());
    unk68.unk24 = reinterpret_cast<Struct_8001D32C*>(this);
    unk68.unk1C = fn_800BF79C;
    unk68.unk20 = fn_800BF7C8;
    int count = 0;
    Struct_8001C9D4* anims = fn_vt54(&count);
    for (int i = 0; i < count; i++) {
        unk68.fn_8001CCD4(&anims[i]);
    }
    unk68.fn_8001CC84();
}

// 0x800BF8D8
// Keeps the fastest of the animations' lengths
void Struct_800BE874::fn_800BF8D8(Struct_8001C9D4* a) {
    if (a->unk0 != 0) {
        Struct_80031DC8* mover = fn_object()->unk28;
        if (mover != 0 && mover->fn_vt4C() == 3) {
            float v = a->unk0 != 0 ? a->unk0->unk14 : 0.0f;
            if (v > unk144) {
                unk144 = v;
            }
        }
    }
}

// 0x800BF968
// The strength of rumble curve i at strength
float Struct_800BE874::fn_800BF968(int i, bool half, float strength) {
    if (i < 0 || i >= 5) {
        return 0.0f;
    }
    float r = 0.0f;
    if (strength > 0.99f) {
        strength = 0.99f;
    }
    if (fabsf(strength - unk168[i]) < 0.000001f) {
        return unk17C[i];
    }
    unk168[i] = strength;
    if (unk154[i] != 0) {
        r = unk154[i]->fn_8002A578(strength);
    }
    if (half) {
        r = 0.5f * (1.0f + r);
    }
    unk17C[i] = r;
    return r;
}

// 0x800BFA38
// Steers it round what's in its way: 16 probes are cast around it, and if any of them hits
// something it heads the way of the clear one closest to its target (or if none is clear, of the
// one that gets furthest), easing into it unless dt is negative
void Struct_800BE874::fn_800BFA38(Struct_800331EC* mover, bool b, float dt) {
    // NON-MATCHING: first draft
    if (!(mover->fn_vt50() & 1)) {
        return;
    }
    if (dt >= 0.0f && unk334 >= 0.0f) {
        unk334 -= dt;
    }
    Struct_800146B8* world = fn_object()->unk50->unk58;
    if (world == 0) {
        return;
    }
    Struct_8000A870 hit;
    Struct_80031DC8_Matrix m = fn_object()->unk6C->unk10;
    Struct_80007C74 pos(m.unk30);
    float room = unk320 - unk324;
    Struct_80007C74 dir = mover->fn_vt84();
    dir -= pos;
    float length = sqrtf(dir.fn_lengthSq());
    if (length - unk324 < room) {
        room = length - unk324;
    }
    if (room <= 0.0f) {
        return;
    }
    fn_normalize(dir);
    int i;
    for (i = 0; i < 16; i++) {
        unk190[i].unk14 = true;
        Struct_80007C74 way;
        unk190[i].fn_way(&way);
        unk190[i].unkC = fn_dot(way, dir);
        unk190[i].unk10 = room;
    }

    // Its own collision object is left out while the probes are cast
    Struct_80009DAC* body = fn_object()->unk2C->unk14;
    int mask = body->unk5C;
    body->unk5C = 0;
    Struct_80009A94<Struct_80009DAC*> obstacles;
    bool allClear = true;
    bool allBlocked = true;
    if (b) {
        fn_8019C94C(&obstacles, fn_object()->unk58);
    }
    for (i = 0; i < 16; i++) {
        Struct_80007C74 from(pos);
        from.y += 0.3f;
        Struct_80007C74 to;
        unk190[i].fn_way(&to);
        to *= room;
        to += from;
        from.y += unk324;
        to.y += unk324;
        bool blocked;
        if (b) {
            blocked = world->fn_800159A8(unk324, &from, &to, &hit, &obstacles);
        } else {
            blocked = world->fn_80015144(unk324, &from, &to, &hit, 6,
                                         (unsigned int)fn_object()->unk60[0]);
        }
        if (blocked && fabsf(hit.unk0.y) < 0.5f) {
            unk190[i].unk14 = false;
            from -= hit.unkC;
            unk190[i].unk10 = sqrtf(from.fn_lengthSq());
        }
        allClear &= unk190[i].unk14;
        allBlocked &= !unk190[i].unk14;
    }
    fn_object()->unk2C->unk14->unk5C = mask;

    if (allClear) {
        // It heads back to the target it was given
        if (dt >= 0.0f && unk334 > 0.0f) {
            Struct_80007C74 target = mover->fn_vt84();
            unk310 = target;
            unk31C = true;
            Struct_80007C74 step = target - unk328;
            step *= 2.0f * dt;
            step += unk328;
            mover->fn_vt90(&step);
            unk328 = step;
        }
        return;
    }

    int best = -1;
    if (allBlocked) {
        float bestDist = -1.0f;
        for (i = 0; i < 16; i++) {
            if (unk190[i].unk10 > bestDist) {
                best = i;
                bestDist = unk190[i].unk10;
            }
        }
    } else {
        float bestDot = -1.5f;
        for (i = 0; i < 16; i++) {
            if (unk190[i].unk14 && unk190[i].unkC > bestDot) {
                best = i;
                bestDot = unk190[i].unkC;
            }
        }
    }
    if (best >= 0) {
        Struct_80007C74 way;
        unk190[best].fn_way(&way);
        way *= 2.0f * unk320;
        way += pos;
        unk310 = mover->fn_vt84();
        unk31C = true;
        if (dt >= 0.0f) {
            if (unk334 <= 0.0f) {
                unk328 = unk310;
            }
            unk334 = 0.5f;
            Struct_80007C74 step = way - unk328;
            step *= 2.0f * dt;
            step += unk328;
            mover->fn_vt90(&step);
            unk328 = step;
        } else {
            mover->fn_vt90(&way);
        }
    }
}

// 0x800C0580
// Gives the mover the point it's been given
void Struct_800BE874::fn_800C0580(Struct_800331EC* mover) {
    if (unk31C) {
        mover->fn_vt8C(&unk310);
        unk31C = false;
    }
}

// 0x800C05D4
// What an animation's event does: set the effects an event starts, or start a scripted one
void Struct_800BE874::fn_vt5C(Struct_8001C9D4* s, const char* event) {
    if (event != 0) {
        if (strstr(event, lbl_803860B0) == event) {
            unk394 = event;
            return;
        }
        if (strstr(event, lbl_803860C8) == event) {
            unk384.fn_add(Struct_8009A2A8(event));
            return;
        }
        if (event == strstr(event, lbl_803860E4)) {
            char* end = strchr((char*)&event[lbl_804E6990], ')');
            if (end != 0) {
                Struct_8004729C* script = static_cast<Struct_8004729C*>(fn_object()->unk24);
                const char* arg = &event[lbl_804E6990];
                *end = 0;
                if (script != 0) {
                    if (gmCallScript::BeginObject("OnToonEvent", &script->unk18,
                                                  script->fn_8004724C(), true)) {
                        gmCallScript::Thread()->m_user = (int)fn_object();
                        gmCallScript::AddParamString(arg);
                        gmCallScript::End();
                    }
                }
                *end = ')';
            }
        }
    }
}

// 0x800C092C
// Reads the names in an event and starts the effects they give
void Struct_800BE874::fn_800C092C(Struct_8009A2A8 name, int pos, bool attach) {
    // NON-MATCHING: first draft
    Struct_800C2814_List* found = unk378.fn_find(name);
    if (found != 0) {
        fn_vt74(found);
        return;
    }
    Struct_800C2814_List list;
    while (pos < name.fn_size()) {
        Struct_800C0C10 e;
        if (fn_800C0C10(name, &pos, &e)) {
            list.fn_add(e);
        } else {
            return;
        }
    }
    float total = 0.0f;
    for (Struct_800C28CC_Entry* e = list.unk0; e != 0; e = Struct_800C28CC_List::fn_next(e)) {
        total += e->unkC;
    }
    list.unk8 = total;
    list.unkC = attach;
    unk378.fn_insert(name, list);
    fn_vt74(&list);
}

// 0x800C0C10
// Reads one effect from the text, from pos on (false if it isn't one)
bool fn_800C0C10(Struct_8009A2A8& text, int* pos, Struct_800C0C10* out) {
    int state = 0;
    do {
        int end = text.fn_8009B3A0(",:;)", *pos);
        char delim = 0;
        Struct_8009A2A8 token;
        if (end >= 0) {
            delim = text.unk0[end];
            token = text.fn_8009AB68(*pos, end - *pos);
        } else {
            token = text.fn_8009ADB4(*pos);
        }
        token.fn_8009AEF0();
        switch (state) {
        case 0:
            out->unk0 = token;
            break;
        case 1:
            out->unk4 = token;
            break;
        case 2:
            out->unk8 = atof(token.fn_80069074());
            break;
        case 3:
            out->unkC = atof(token.fn_80069074());
            break;
        default:
            return false;
        }
        if (end < 0) {
            return false;
        }
        *pos = end + 1;
        if (delim == ':') {
            if (state >= 3) {
                return false;
            }
            state = 3;
        } else if (delim == ';') {
            state = 4;
        } else if (delim == ')') {
            state = 4;
        } else {
            if (state >= 2) {
                return false;
            }
            state++;
        }
    } while (*pos < text.fn_size() && state < 4);
    return true;
}

// 0x800C0E28
// Adds the names for base to the line
void Struct_800BE874::fn_800C0E28(Struct_800C0E28_List* list, const Struct_8009A2A8& base) {
    if (unk338 != 0) {
        const char* type = fn_object()->unk48.fn_80069074();
        Struct_8009A2A8 a = (base + "_") + unk338;
        Struct_8009A2A8 b = (base + "_") + type;
        if (unk33C && strlen(unk338) != 0) {
            b += "_";
            b += unk338[0];
        }
        a.fn_8009AE88();
        b.fn_8009AE88();
        Struct_800C0E28_Pair p;
        p.unk0 = a;
        p.unk4 = b;
        Struct_800C0E28_Pair* n =
            new (fn_800959F4(sizeof(Struct_800C0E28_Pair), 0)) Struct_800C0E28_Pair;
        n->unk0 = p.unk0;
        n->unk4 = p.unk4;
        if (list->unk4 == 0) {
            list->unk4 = n;
            list->unk0 = n;
            n->unkC = 0;
            n->unk8 = 0;
        } else {
            list->unk4->unkC = n;
            n->unk8 = list->unk4;
            n->unkC = 0;
            list->unk4 = n;
        }
    }
}

// 0x800C1078
// Puts an effect on the object, and keeps it there
void Struct_800BE874::fn_vt64(Struct_80021F3C* effect, int bone, float t) {
    fn_vt6C();
    unk34A = true;
    unk340 = effect;
    unk344 = bone;
    unk34C = t;
    fn_vt70(0.0f);
}

// 0x800C1110
// The name of the effect an event gives (for attached ones or not)
static Struct_8009A2A8 fn_800C1110(const Struct_8009A2A8& name, bool attach) {
    if (attach) {
        return "TMP_" + name.fn_8009B800() + "_a";
    }
    return "TMP_" + name.fn_8009B800() + "_na";
}

// 0x800C11E4
// Starts one of the effects in list, picked at random by how likely each is
void Struct_800BE874::fn_vt74(Struct_800C2814_List* list) {
    // NON-MATCHING: first draft
    float total = list->unk8;
    float pick = fn_randRange(0.0f, total);
    bool done = false;
    float from = 0.0f;
    for (Struct_800C28CC_Entry* e = list->unk0; e != 0; e = Struct_800C28CC_List::fn_next(e)) {
        float w = e->unkC;
        float to = from + w;
        if (pick >= from && pick < to) {
            fn_vt78(e, list->unkC);
            done = true;
            break;
        }
        from += w;
    }
    if (!done) {
        if (list->fn_count() != 0) {
            fn_vt78(list->unk4, list->unkC);
        }
    }
}

// 0x800C130C
// Starts an effect
void Struct_800BE874::fn_vt78(Struct_800C28CC_Entry* e, bool attach) {
    // NON-MATCHING: first draft
    if (e->unk0.fn_size() > 0) {
        if (stricmp(e->unk0.fn_80069074(), "null") == 0) {
            return;
        }
        Struct_8009A2A8 name = fn_800C1110(e->unk0, attach);
        fn_800C20B8(name.fn_80069074(), e->unk4.fn_80069074(), attach, e->unk8);
    }
}

// 0x800C13C4
// Takes an effect off
void Struct_800BE874::fn_vt6C() {
    if (unk34A) {
        unk34A = false;
        Struct_80021F3C* o = fn_getObject(unk340);
        if (o != 0) {
            o->fn_vt20();
        }
        unk340 = 0;
    }
}

// 0x800C144C
// Steps its effects on by dt
void Struct_800BE874::fn_vt70(float dt) {
    if (!unk398) {
        unk398 = true;
        if (unk394.fn_size() > 0) {
            unsigned int len = strlen(lbl_803860B0);
            fn_800C092C(unk394, len, true);
        }
        unk394.fn_8009A2FC();
        for (unsigned int i = 0; i < unk384.unk4; i++) {
            unsigned int len = strlen(lbl_803860C8);
            fn_800C092C(unk384.unk0[i], len, false);
        }
        unk384.fn_8004C8C4(0);
        unk398 = false;
    }
    if (unk34A) {
        Struct_80021F3C* o = fn_getObject(unk340);
        if (o == 0) {
            fn_vt6C();
            return;
        }
        fn_vt68(o, unk344, unk34C, dt);
    }
}

// Scales the axes of m
static inline void fn_scaleAxes(RwMatrix* m, const Struct_80007C74& scale) {
    m->unk0.x *= scale.x;
    m->unk0.y *= scale.x;
    m->unk0.z *= scale.x;
    m->unk10.x *= scale.y;
    m->unk10.y *= scale.y;
    m->unk10.z *= scale.y;
    m->unk20.x *= scale.z;
    m->unk20.y *= scale.z;
    m->unk20.z *= scale.z;
}

// Makes out the turn m makes (without its scale and position)
static inline void fn_turnOf(RwMatrix* out, const RwMatrix* m) {
    *out = *m;
    fn_80094B58((Struct_80007BC8*)out, 0);
    out->unk30.x = 0.0f;
    out->unk30.y = 0.0f;
    out->unk30.z = 0.0f;
}

// Makes m a turn about y
static inline void fn_turnY(RwMatrix* m, float angle) {
    m->unk0.x = 1.0f;
    m->unk10.x = 0.0f;
    m->unk20.x = 0.0f;
    m->unk30.x = 0.0f;
    m->unk0.y = 0.0f;
    m->unk10.y = 1.0f;
    m->unk20.y = 0.0f;
    m->unk30.y = 0.0f;
    m->unk0.z = 0.0f;
    m->unk10.z = 0.0f;
    m->unk20.z = 1.0f;
    m->unk30.z = 0.0f;
    m->unkC = 0;
    m->unk1C = 0;
    m->unk2C = 0;
    m->unk3C = 0;
    float s = sin(angle);
    float c = cos(angle);
    m->unk20.x = s;
    m->unk0.x = c;
    m->unk20.z = c;
    m->unk0.z = -s;
}

// Puts o at m (without the flag that says it's the identity)
static inline void fn_placeAt(Struct_80021F3C* o, RwMatrix* m) {
    m->unkC &= ~0x20000;
    RwFrameTransform(o->unk6C, m, 0);
}

// 0x800C15EC
// Puts an effect where the object is (or at a bone), facing the player's camera, and t nearer to
// the camera (on the line between them, so that it stays in the same place on the screen)
void Struct_800BE874::fn_vt68(Struct_80021F3C* effect, int bone, float t, float dt) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = fn_object();
    Struct_8010BFDC* view = lbl_804E6A20->fn_get(unk14C);
    Struct_80023FF8* camera = view != 0 ? view->fn_8010C1A0() : 0;
    const RwMatrix* old = &effect->unk6C->unk10;
    if (old == 0) {
        return;
    }
    Struct_80007C74 scale;
    fn_80094F10(old, &scale);
    Struct_80007C74 pos(o->unk6C->unk10.unk30);

    // The camera's axes with the effect's scale, turned round to look back at it
    Struct_80031DC8_Matrix m = camera->unk6C->unk10;
    fn_80094B58((Struct_80007BC8*)&m, 0);
    fn_scaleAxes(&m, scale);
    Struct_80031DC8_Matrix turn;
    turn.unkC = 0;
    fn_turnY(&turn, 3.14159f);
    fn_800953D0(&m, &turn);

    if (bone >= 0 && o->unk30 != 0) {
        pos = o->unk30->fn_8002B0CC(bone, false);
    }
    Struct_80007C74 offset(camera->unk6C->unk10.unk30);
    offset -= pos;
    if (t > 0.000001f) {
        float length = sqrtf(offset.fn_lengthSq());
        if (length > 0.000001f) {
            offset *= 1.0f / length;
            offset *= t;
            Struct_80031DC8_Matrix axes;
            fn_turnOf(&axes, &m);
            fn_place(&offset, (Struct_80007BC8*)&axes);
            offset *= t / offset.z;
            fn_80094840(&axes);
            fn_place(&offset, (Struct_80007BC8*)&axes);
            offset += pos;
            Struct_80007C74 at(m.unk20);
            at *= t;
            offset -= pos + at;
            pos += offset;
        }
    }
    m.unk30.x = pos.x;
    m.unk30.y = pos.y;
    m.unk30.z = pos.z;
    fn_placeAt(effect, &m);
}

// 0x800C1BEC
// GetPlayerCamera(): the camera the player's view is drawn with
int fn_800C1BEC(gmThread* a_thread) {
    // NON-MATCHING: first draft
    GM_CHECK_NUM_PARAMS(0);
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    Struct_800BE874* part = o != 0 ? static_cast<Struct_800BE874*>(o->unk34) : 0;
    if (part == 0) {
        return GM_EXCEPTION;
    }
    Struct_8010BFDC* view = lbl_804E6A20->fn_get(part->unk14C);
    Struct_80023FF8* camera = view != 0 ? view->fn_8010C1A0() : 0;
    if (camera != 0) {
        Struct_8004729C* script = static_cast<Struct_8004729C*>(camera->unk24);
        if (script != 0) {
            a_thread->PushUser(script->fn_8004724C());
        }
    }
    return GM_OK;
}

// 0x800C1D28
// PlayToonEffect(name, bone, time): starts a toon effect on the object
int fn_800C1D28(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    GM_CHECK_STRING_PARAM(name, 0);
    GM_STRING_PARAM(bone, 1, "");
    GM_FLOAT_PARAM(t, 2, 0.0f);
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    Struct_800BE874* part = o != 0 ? static_cast<Struct_800BE874*>(o->unk34) : 0;
    if (part == 0) {
        return GM_EXCEPTION;
    }
    if (!part->fn_800C20B8(name, bone, true, t)) {
        return GM_EXCEPTION;
    }
    return GM_OK;
}

// 0x800C1E64
// GetGamepadIndex(): which pad steers the object
int fn_800C1E64(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    Struct_800BE874* part = o != 0 ? static_cast<Struct_800BE874*>(o->unk34) : 0;
    if (part == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(part->unk148);
    return GM_OK;
}

// 0x800C1EDC
// IsInvincible(): whether the object can't be hurt
int fn_800C1EDC(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    Struct_800BE874* part = o != 0 ? static_cast<Struct_800BE874*>(o->unk34) : 0;
    if (part == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(!(part->unk2C + part->unk28 >= part->unk30) ? 1 : 0);
    return GM_OK;
}

// 0x800C1F78
// EnableInvincibility(time): the object can't be hurt for a while (a random one if none is given)
int fn_800C1F78(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    Struct_800BE874* part = o != 0 ? static_cast<Struct_800BE874*>(o->unk34) : 0;
    if (part == 0) {
        return GM_EXCEPTION;
    }
    if (a_thread->GetNumParams() > 0) {
        GM_CHECK_FLOAT_PARAM(time, 0);
        part->fn_setInvincible(time);
    } else {
        part->fn_setInvincible(fn_randRange(part->unk34, part->unk38));
    }
    return GM_OK;
}

// 0x800C20B8
// Starts the effect with the name on the object (attached, or placed where it is)
bool Struct_800BE874::fn_800C20B8(const char* name, const char* bone, bool attach, float t) {
    Struct_80021F3C* o = fn_object();
    if (o->unk60[0]->unk2C->unk8 == 0 || name == 0) {
        return false;
    }
    Struct_80021F3C* effect = o->unk50->fn_vt48(name, 0, o->unk60[0]->unk2C->unk8, true);
    if (effect == 0) {
        return false;
    }
    int boneIndex = -1;
    if (bone != 0 && *bone != 0) {
        Struct_8002CF54* tree = fn_object()->fn_80022E30();
        if (tree != 0) {
            boneIndex = tree->fn_8002D820(bone);
            if (boneIndex < 0) {
                return false;
            }
        }
    }
    if (attach) {
        fn_vt64(effect, boneIndex, t);
    } else {
        fn_vt68(effect, boneIndex, t, 0.0f);
    }
    return true;
}

// 0x800C21E4
// Starts moving the object between two places
void Struct_800BE874::fn_800C21E4(const Struct_80007C74* from, const Struct_80007C74* to, float t,
                                  float scale, float ease) {
    unk350 = *from;
    unk35C = *to;
    unk368 = 0.0f;
    unk36C = t;
    unk370 = ease;
    unk374 = scale;
}

// 0x800C222C
// Steps the object's move on by dt (true when it's done)
bool Struct_800BE874::fn_800C222C(float dt) {
    // NON-MATCHING: first draft
    unk368 += dt;
    if (unk368 > unk36C) {
        fn_800C2498();
        return true;
    }
    Struct_80021F3C* o = fn_object();
    Struct_80031DC8_Matrix m = o->unk6C->unk10;
    fn_80094B58((Struct_80007BC8*)&m, 0);
    float f = unk368 / unk36C;
    if (unk370 > 0.0001f) {
        float c = cos(3.1415927f * f);
        f = f * (1.0f - unk370) + (1.0f - c) * 0.5f * unk370;
    }
    Struct_80007C74 pos(f * (unk35C.x - unk350.x) + unk350.x, f * (unk35C.y - unk350.y) + unk350.y,
                        f * (unk35C.z - unk350.z) + unk350.z);
    m.unk30.x = pos.x;
    m.unk30.y = pos.y;
    m.unk30.z = pos.z;
    if (unk374 - 1.0f > 0.01f) {
        if (f > 0.5) {
            f = 1.0f - f;
        }
        float grow = f * 2.0f * unk374;
        Struct_80007C74 scale(1.0f + grow, 1.0f, 1.0f);
        fn_scaleAxes(&m, scale);
        RwMatrixOptimize(&m, 0);
    }
    fn_placeAt(o, &m);
    return false;
}

// 0x800C2498
// Puts the object in the end place of its move
void Struct_800BE874::fn_800C2498() {
    Struct_80031DC8_Matrix m = fn_object()->unk6C->unk10;
    fn_80094B58((Struct_80007BC8*)&m, 0);
    m.unk30.x = unk35C.x;
    m.unk30.y = unk35C.y;
    m.unk30.z = unk35C.z;
    RwMatrixOptimize(&m, 0);
    fn_placeAt(fn_object(), &m);
}

// The scripts' functions for the part
gmFunctionEntry lbl_803972F8[] = {
    {"GetPlayerCamera", fn_800C1BEC},
    {"PlayToonEffect", fn_800C1D28},
    {"GetGamepadIndex", fn_800C1E64},
    {"IsInvincible", fn_800C1EDC},
    {"EnableInvincibility", fn_800C1F78},
};

// 0x800C25A8
// Registers the scripts' functions for the part
void fn_800C25A8(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_803972F8, 5);
}

// 0x800C26D8
// Whether it can't be hurt (the object's float at 0x74 is 0 then)
bool Struct_800BE874::fn_vt44() {
    return fn_object()->unk74 == 0.0f;
}

// 0x800C26F4
// Whether a pad steers it, and it can be hurt
bool Struct_800BE874::fn_vt48() {
    bool r = false;
    if (unk148 >= 0 && !fn_vt44()) {
        r = true;
    }
    return r;
}

// 0x800C26D0
// The animation controller's blend time and speed
float Struct_800BE874::fn_vt4C() {
    return 0.1f;
}

// 0x800C26C8
float Struct_800BE874::fn_vt50() {
    return 0.1f;
}

// 0x800C26B8
// Its animations (none)
Struct_8001C9D4* Struct_800BE874::fn_vt54(int* count) {
    *count = 0;
    return 0;
}

// 0x800C26B4
void Struct_800BE874::fn_vt58() {
}

// 0x800C2748
void Struct_800BE874::fn_vt60() {
}
