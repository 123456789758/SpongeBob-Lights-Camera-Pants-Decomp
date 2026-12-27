// Flippin' Out: The kitchen's bench's part, with its six places: the food rises onto them, is
// flipped between the characters and thrown at the customers; and the script functions for it. The
// file name and the names in it are made up.
#include "game/minigames/krustykrab/flippinout/unk_80104D88.h"
#include "game/minigames/krustykrab/flippinout/unk_801090C0.h"
#include "game/util/unk_80104D88_Matrix.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/world/unk_8006E550.h"
#include "engine/objects/parts/unk_80042014.h"
#include "engine/objects/unk_80021BB0.h"
#include "engine/unk_types.h"
#include "gmCallScript.h"
#include "gmArrayLib.h"
#include "gmMachine.h"
#include "gmThread.h"
#include <math.h>

inline Struct_80007C74::Struct_80007C74() {}

// The point t of the way from a to b
static inline Struct_80007C74 fn_lerp(Struct_80007C74 a, const Struct_80007C74& b, float t) {
    return a + (b - a) * t;
}

// 0x80104D88
// Frees the bench's part
Struct_80104D88::~Struct_80104D88() {
}

// Copies a kind of food's data, turning its spin into radians
static inline void fn_copyBlock(Struct_80104E6C_Block* to, const Struct_80104E6C_Block& from) {
    to->unk0 = from.unk0;
    to->unk4 = from.unk4;
    to->unk8 = from.unk8;
    to->unkC = from.unkC;
    to->unk10 = from.unk10;
    to->unk14 = from.unk14;
    to->unk18 = 0.017453292f * from.unk18;
    to->unk1C = from.unk1C;
}

// 0x80104E6C
// Makes the bench's part for o from its data
Struct_8002CE84* fn_80104E6C(Struct_80021F3C* o, Struct_80022270* data) {
    Struct_80104E6C_Data* d = static_cast<Struct_80104E6C_Data*>(data);
    Struct_80104D88* part = (Struct_80104D88*)fn_800959F4(sizeof(Struct_80104D88), 0);
    new (part) Struct_80104D88;
    part->fn_vt10(o);
    fn_copyBlock(&part->unk34[0], d->unk64);
    fn_copyBlock(&part->unk34[1], d->unk84);
    part->unk74 = d->unkA4;
    part->unk78[0] = d->unkA8;
    part->unk78[1] = d->unkAC;
    part->unkCC = d->unkB0;
    part->unk128 = 0.0f;
    part->unk12C = part->unkCC;
    part->unkD0 = d->unkB4;
    part->unkD4 = d->unkB8;
    part->unkD8 = d->unkBC;
    for (int i = 0; i < 6; i++) {
        part->unkDC[i] = d->unkC0[i];
    }
    fn_80108F98(lbl_804E6770);
    return part;
}

// 0x801050A4
// Releases it: frees the food on its way and the customers, and itself
void Struct_80104D88::fn_vt0C() {
    // Lets go of the food flying, thrown and dropped
    unsigned int i;
    for (i = 0; i < unk80.unk4; i++) {
        Struct_80105F8C* item = unk80.unk0[i];
        Struct_80021F3C* o = fn_findObject(item->unk0);
        if (o != 0) {
            o->fn_vt20();
        }
        delete item;
    }
    unk80.fn_clear();
    for (i = 0; i < unk90.unk4; i++) {
        Struct_80105F8C* item = unk90.unk0[i];
        Struct_80021F3C* o = fn_findObject(item->unk0);
        if (o != 0) {
            o->fn_vt20();
        }
        delete item;
    }
    unk90.fn_clear();
    for (i = 0; i < unkA0.unk4; i++) {
        Struct_80105F8C* item = unkA0.unk0[i];
        Struct_80021F3C* o = fn_findObject(item->unk0);
        if (o != 0) {
            o->fn_vt20();
        }
        delete item;
    }
    unkA0.fn_clear();
    unk100.fn_clear();
    unk110.fn_clear();
    this->~Struct_80104D88();
    fn_80095A24(this);
}

// 0x8010530C
// Starts it: makes a place for each of the six names (where each place is, if its object's
// there)
bool Struct_80104D88::fn_vt14() {
    RwMatrixTag* base = &fn_object()->unk6C->unk10;
    unkF4.x = base->pos.x;
    unkF4.y = base->pos.y;
    unkF4.z = base->pos.z;
    for (int i = 0; i < 6; i++) {
        Struct_80104D88_Slot* slot = new Struct_80104D88_Slot;
        Struct_80021F3C* at = fn_object()->unk50->fn_8005E4E0(unkDC[i]);
        if (at != 0) {
            slot->unk10 = Struct_80104D88_Matrix(*RwFrameGetLTM(at->unk6C));
        } else {
            slot->unk10.fn_identity();
        }
        unkB0[i] = slot;
    }
    unk28 = true;
    return true;
}

// 0x80105574
// Switches it off: lets go of the food on the places, and the places
void Struct_80104D88::fn_vt18() {
    for (int i = 0; i < 6; i++) {
        Struct_80104D88_Slot* slot = unkB0[i];
        if (slot->unk50 != 0) {
            Struct_80021F3C* o = fn_findObject(slot->unk50->unk0);
            if (o != 0) {
                o->fn_vt20();
            }
            delete slot->unk50;
        }
        delete slot;
        unkB0[i] = 0;
    }
}

// 0x80105634
// Steps it on by dt (at the speed it's set to, if it isn't paused)
void Struct_80104D88::fn_vt2C(float dt) {
    float t = dt * unkC8;
    if (!unk29) {
        fn_801062D0(t);
        fn_80106CF0(t);
        fn_80107578(t);
        fn_80107BBC(t);
        fn_80107FBC(t);
    }
}

// 0x801056B8
// Sets a side's character
void Struct_80104D88::fn_801056B8(const Struct_80026CAC& h, int side) {
    if (side == 0 || side == 1) {
        unk2C[side] = h;
    }
}

// 0x801056DC
// The name of a side's character's object ("" if it has none)
Struct_8009A2A8 Struct_80104D88::fn_801056DC(int side) {
    if (side == 0 || side == 1) {
        Struct_80021F3C* o = fn_findObject(unk2C[side]);
        if (o != 0) {
            return o->unk48;
        }
    }
    return Struct_8009A2A8("");
}

// 0x80105760
// Looks for a place on a side that has food on it that can be flipped, starting at a random one
bool Struct_80104D88::fn_80105760(int side, int* lane, int* type) {
    if (side < 0 || side > 1) {
        return false;
    }
    int base = 0;
    if (side == 1) {
        base = 3;
    }
    int start = (int)fn_randRange(0.0f, 3.0f);
    for (int i = 0; i < 3; i++) {
        int l = (i + start) % 3;
        if (unkB0[l + base]->unk1) {
            *lane = l;
            *type = unkB0[l + base]->unk50->unk48;
            return true;
        }
    }
    return false;
}

// The i'th piece of food of a list
static inline Struct_80105F8C* fn_itemAt(const Struct_80009A94<Struct_80105F8C*>& items, unsigned int i) {
    return items.unk0[i];
}

// Tints a piece of food's model (it fades as it's opacity goes down)
static inline void fn_tint(Struct_80021F3C* o, Struct_80105F8C* item) {
    Struct_80042090* model = o->unk38;
    if (model != 0) {
        unsigned char c = item->unk4C;
        unsigned char rgba[4];
        rgba[0] = rgba[1] = rgba[2] = c;
        rgba[3] = 0xFF;
        model->fn_vt4C(true, rgba);
    }
}

// Spins an object by angle round its middle axis, and puts it at p
static inline void fn_spinAt(Struct_80021F3C* o, Struct_80104D88_Matrix& m, float angle, const Struct_80007C74& p) {
    m.fn_identity();

    float s = sinf(angle);
    float c = cosf(angle);
    m.unk0.right.x = c;
    m.unk0.up.y = c;
    m.unk0.right.y = s;
    m.unk0.up.x = -s;
    m.unk0.pos.x = p.x;
    m.unk0.pos.y = p.y;
    m.unk0.pos.z = p.z;
    fn_place(o, m);
}

// How far a piece of food is on its way (0 to 1)
static inline float fn_progress(const Struct_80105F8C* item) {
    return item->unk28 / item->unk2C;
}

// Sets r to the point t of the way from a to b
static inline void fn_setLerp(Struct_80007C74& r, const Struct_80007C74& a, const Struct_80007C74& b, float t) {
    r = a * (1.0f - t);
    r += b * t;
}

// Where a piece of food is on its way: along the line from where it started to where it ends,
// arcing up in between
static inline void fn_arcPos(Struct_80007C74& p, const Struct_80105F8C* item) {
    float t = fn_progress(item);
    fn_setLerp(p, item->unk4, item->unk10, t);
    float h = item->unk30 * sinf(3.1415927f * t);
    p.y += h;
}

// Spins a piece of food on a bit (by dt, and round when it has gone all the way)
static inline void fn_spin(Struct_80105F8C* item, float dt) {
    item->unk34 = item->unk38 * dt + item->unk34;
    if (item->unk34 > 6.2831855f) {
        item->unk34 = item->unk34 - 6.2831855f;
    }
}

// 0x80105880
// Catches or flips the food on a place. Gives how it went, and what it scores in score:
// 0 it was caught, 1 there was nothing to catch, 2 it was flipped, 3 nothing to flip, 4 it
// can't be done.
int Struct_80104D88::fn_80105880(int side, int lane, bool catching, int* score) {
    if (lane < 0 || lane > 2) {
        return 4;
    }
    if (side < 0 || side > 1) {
        return 4;
    }
    int index = lane;
    if (side == 1) {
        index += 3;
    }
    int result;
    if (unkB0[index]->unk1) {
        Struct_80105F8C* item = unkB0[index]->unk50;
        if (catching || item->unk48 == 1) {
            if (catching) {
                result = 0;
                if (item->unk48 == 0) {
                    *score = unk34[item->unk48].unk1C;
                }
            } else {
                result = 2;
                if (item->unk48 == 1) {
                    *score = unk34[item->unk48].unk1C;
                }
            }
            unkB0[index]->unk0 = true;
            unkB0[index]->unk1 = false;
            unkB0[index]->unk50 = 0;
            if (item != 0) {
                Struct_80021F3C* o = fn_object();
                Struct_8004729C* script = o->unk24;
                if (script != 0 &&
                    gmCallScript::BeginObject("OnFlipItem", &script->unk18, script->fn_8004724C(), true)) {
                    gmCallScript::Thread()->m_user = (int)o;
                    Struct_80021F3C* food = fn_findObject(item->unk0);
                    if (food != 0) {
                        gmCallScript::AddParamString(food->unk48.unk0);
                    } else {
                        gmCallScript::AddParamString("");
                    }
                    gmCallScript::AddParamInt(item->unk48);
                    gmCallScript::End();
                }
                if (item->unk48 == 2) {
                    delete item;
                } else {
                    bool thrown = false;
                    if (item->unk48 == 1 && !catching) {
                        thrown = true;
                    }
                    Struct_80021F3C* food = fn_findObject(item->unk0);
                    RwMatrixTag* m = &food->unk6C->unk10;
                    item->unk4.x = m->pos.x;
                    item->unk4.y = m->pos.y;
                    item->unk4.z = m->pos.z;
                    food->unk38->fn_80023FD4(true);
                    item->unk28 = 0.0f;
                    item->unk34 = 0.0f;
                    item->unk38 = unk34[item->unk48].unk18;
                    if ((side == 0 && !thrown) || (side == 1 && thrown)) {
                        item->unk38 *= -1.0f;
                    }
                    if (thrown) {
                        item->unk3C = 0;
                        if (side == 1) {
                            item->unk10 = unkB0[0]->unk10.unk0.pos;
                        } else {
                            item->unk10 = unkB0[5]->unk10.unk0.pos;
                        }
                        item->unk10 -= item->unk4;
                        item->unk10 *= -1.0f;
                        item->unk10 += item->unk4;
                    } else {
                        item->unk3C = fn_801062B0(side);
                        Struct_801090C0* catcher = 0;
                        Struct_80021F3C* c = fn_findObject(item->unk3C);
                        if (c != 0 && c->fn_vt44() == 0x38) {
                            catcher = static_cast<Struct_801090C0*>(c->unk34);
                            item->unk10 = catcher->fn_80109B84(lane);
                            if (item->unk48 == 1) {
                                catcher->fn_8010A428(item->unk40, true);
                            } else {
                                catcher->fn_8010A428(item->unk40, false);
                            }
                        }
                    }
                    unk80.fn_80009A94(item);
                }
            }
        } else {
            result = 4;
        }
    } else if (catching) {
        result = 1;
    } else {
        result = 3;
    }
    return result;
}

// 0x80105F8C
// Puts a piece of food of a kind (0 or 1) on a free place; whether it did
bool Struct_80104D88::fn_80105F8C(int type, int side, int lane) {
    bool made = false;
    if (lane < 0 || lane > 2) {
        return false;
    }
    if (side < 0 || side > 1) {
        return false;
    }
    if (type != 1) {
        type = 0;
    }
    int index = lane;
    if (side == 1) {
        index = lane + 3;
    }
    if (unkB0[index]->unk0) {
        Struct_80021F3C* food = fn_object()->unk50->fn_vt48(unk34[type].unk0, 0, fn_object()->unk60[0]->unk2C->unk8, true);
        if (food != 0) {
            Struct_80104D88_Matrix m = unkB0[index]->unk10;
            Struct_80007C74 pos = m.unk0.pos;
            pos.y -= unkD8;
            m.fn_setPos(pos);
            RwFrameTransform(food->unk6C, &m.unk0, 0);
            Struct_80105F8C* item = new Struct_80105F8C;
            made = true;
            item->unk0 = food->unk58;
            item->unk48 = type;
            item->unk40 = lane;
            item->unk2C = unkCC;
            item->unk30 = unkD0;
            item->unk28 = 0.0f;
            unkB0[index]->unk50 = item;
            unkB0[index]->unk0 = false;
            unkB0[index]->unk1 = false;
        }
    }
    return made;
}

// 0x801061EC
// Where a place is (the first one if there's no such place)
Struct_80104D88_Matrix Struct_80104D88::fn_801061EC(int side, int lane) {
    if (lane < 0 || lane > 2) {
        lane = 0;
    }
    if (side < 0 || side > 1) {
        side = 0;
    }
    if (side == 1) {
        lane += 3;
    }
    return unkB0[lane]->unk10;
}

// 0x801062B0
// The handle of the character a side throws to
Struct_80026CAC Struct_80104D88::fn_801062B0(int side) {
    if (side == 0) {
        return unk2C[1];
    }
    return unk2C[0];
}

// Catches the food on a place (what it scores isn't used)
static inline void fn_catch(Struct_80104D88* part, int side, int lane) {
    int score = 0;
    part->fn_80105880(side, lane, true, &score);
}

// 0x801062D0
// Steps the food on the places: it rises (and fades if it has to), and when it has been there too
// long it goes
void Struct_80104D88::fn_801062D0(float dt) {
    for (int i = 0; i < 6; i++) {
        Struct_80104D88_Slot* slot = unkB0[i];
        if (slot->unk0) {
            continue;
        }
        Struct_80105F8C* item = slot->unk50;
        if (item->unk48 == 2) {
            continue;
        }
        item->unk28 += dt;
        Struct_80021F3C* o = fn_findObject(item->unk0);
        if (o != 0 && unk34[item->unk48].unk14 > 0.01f) {
            fn_tint(o, item);
        }
        if (unkB0[i]->unk1) {
            if (unk34[item->unk48].unk8 > 0.0f) {
                if (unk34[item->unk48].unk14 > 0.01f) {
                    float f = item->unk28 / unk34[item->unk48].unk8;
                    f = fn_clamp(f, 0.0f, 1.0f);
                    if (f > 0.5f) {
                        float g = (item->unk28 - unk34[item->unk48].unk8 / 2.0f) / 0.5f;
                        g = fn_clamp(g, 0.0f, 1.0f);
                        g *= unk34[item->unk48].unk14;
                        item->unk4C = (int)(255.0f * (1.0f - g));
                    }
                }
                if (unk34[item->unk48].unkC > 0.0f && (unk34[item->unk48].unk8 - item->unk28) < unk34[item->unk48].unkC) {
                    Struct_80042090* model = o->unk38;
                    if ((float)fmod(item->unk28, unk34[item->unk48].unk10) > 0.5f * unk34[item->unk48].unk10) {
                        model->fn_80023FD4(false);
                    } else {
                        model->fn_80023FD4(true);
                    }
                }
                if (item->unk28 > unk34[item->unk48].unk8) {
                    int side = i / 3;
                    int lane = i % 3;
                    if (item->unk48 == 1) {
                        fn_catch(this, side, lane);
                        Struct_80021F3C* owner = fn_object();
                        Struct_8004729C* script = owner->unk24;
                        if (script != 0 &&
                            gmCallScript::BeginObject("OnSpring", &script->unk18, script->fn_8004724C(), true)) {
                            gmCallScript::Thread()->m_user = (int)owner;
                            gmCallScript::AddParamInt(side);
                            gmCallScript::AddParamString(o->unk48.unk0);
                            gmCallScript::End();
                        }
                    } else {
                        item->unk48 = 2;
                        Struct_80021F3C* old = fn_findObject(item->unk0);
                        old->fn_vt20();
                        Struct_80021F3C* burnt = fn_object()->unk50->fn_vt48(unk74, 0, fn_object()->unk60[0]->unk2C->unk8, true);
                        if (burnt != 0) {
                            item->unk0 = burnt->unk58;
                            fn_place(burnt, unkB0[i]->unk10);
                        }
                        Struct_80021F3C* owner = fn_object();
                        Struct_8004729C* script = owner->unk24;
                        if (script != 0 &&
                            gmCallScript::BeginObject("OnBurnKrabbyPattie", &script->unk18, script->fn_8004724C(), true)) {
                            gmCallScript::Thread()->m_user = (int)owner;
                            gmCallScript::AddParamInt(side);
                            gmCallScript::AddParamInt(lane);
                            if (burnt != 0) {
                                gmCallScript::AddParamString(burnt->unk48.unk0);
                            } else {
                                gmCallScript::AddParamString("");
                            }
                            gmCallScript::End();
                        }
                    }
                }
            }
        } else {
            if (o != 0) {
                Struct_80104D88_Matrix m = fn_matrix(o);
                Struct_80007C74 pos = m.unk0.pos;
                float speed = unkD8 / unkD4;
                pos.y += speed * dt;
                m.fn_setPos(pos);
                RwFrameTransform(o->unk6C, &m.unk0, 0);
            }
            if (item->unk28 > unkD4) {
                item->unk28 = 0.0f;
                unkB0[i]->unk1 = true;
                fn_place(o, unkB0[i]->unk10);
            }
        }
    }
}

// 0x80106CF0
// Steps the food that's flying from one character to the other: it arcs and spins, and the
// character it's flying to catches it, or lets it fall
void Struct_80104D88::fn_80106CF0(float dt) {
    for (int i = 0; i < (int)unk80.unk4; i++) {
        Struct_80105F8C* item = unk80[i];
        Struct_80021F3C* food = fn_findObject(item->unk0);
        bool drop = false;
        item->unk28 += dt;
        if (food != 0) {
            if (unk34[item->unk48].unk14 > 0.01f) {
                fn_tint(food, item);
            }
            Struct_80104D88_Matrix m = fn_matrix(food);
            Struct_80007C74 pos;
            fn_arcPos(pos, item);
            fn_spin(item, dt);
            fn_spinAt(food, m, item->unk34, pos);
            if (!item->unk44) {
                Struct_80021F3C* c = fn_findObject(item->unk3C);
                if (c != 0) {
                    if (c->fn_vt44() == 0x38) {
                        Struct_801090C0* catcher = static_cast<Struct_801090C0*>(c->unk34);
                        int caught = catcher->fn_80109BDC(&pos, item->unk48);
                        if (caught == 1) {
                            item->unk44 = true;
                            int points = unk34[item->unk48].unk4;
                            if (item->unk48 == 0 && item->unk4C < 0xFA) {
                                points /= 2;
                            }
                            catcher->fn_8010B254(points, item->unk48);
                            unk80.fn_removeAt(i);
                            Struct_80021F3C* owner = fn_object();
                            Struct_8004729C* script = owner->unk24;
                            if (script != 0 &&
                                gmCallScript::BeginObject("OnCatchFood", &script->unk18, script->fn_8004724C(), true)) {
                                gmCallScript::Thread()->m_user = (int)owner;
                                gmCallScript::AddParamUser(food->fn_80022D64()->fn_8004724C());
                                gmCallScript::AddParamInt(item->unk48);
                                gmCallScript::End();
                            }
                            Struct_80021F3C* next = fn_object()->unk50->fn_vt48(unk78[item->unk48], 0, fn_object()->unk60[0]->unk2C->unk8, true);
                            if (next != 0) {
                                item->unk0 = next->unk58;
                            }
                            item->unk1C.z = 0.0f;
                            item->unk1C.y = 0.0f;
                            item->unk1C.x = 0.0f;
                            item->unk28 = 0.0f;
                            item->unk3C = 0;
                            item->unk40 = 0;
                            item->unk44 = false;
                            item->unk4C = 0xFF;
                            item->unk4.x = pos.x;
                            item->unk4.y = pos.y;
                            item->unk4.z = pos.z;
                            item->unk10.x = unkF4.x;
                            item->unk10.y = unkF4.y;
                            item->unk10.z = unkF4.z;
                            item->unk30 *= 2.0f;
                            unkA0.fn_80009A94(item);
                            i--;
                            continue;
                        } else if (caught == 2) {
                            item->unk10.y -= dt * (item->unk30 / (item->unk2C / 2.0f));
                        } else if (caught == 3) {
                            drop = true;
                        }
                    }
                } else if (item->unk28 > item->unk2C) {
                    drop = true;
                }
            }
        }
        if (drop) {
            unk80.fn_removeAt(i);
            unk90.fn_80009A94(item);
            i--;
            item->unk1C.z = 0.0f;
            item->unk1C.y = 0.0f;
            item->unk1C.x = 0.0f;
            item->unk1C.y = -item->unk30 / (item->unk2C / 2.0f);
        }
    }
}

// 0x80107578
// Steps the food that's been thrown at the customers: it arcs and spins, and when it gets there
// the customer catches it
void Struct_80104D88::fn_80107578(float dt) {
    for (int i = 0; i < (int)unkA0.unk4; i++) {
        Struct_80105F8C* const item = fn_itemAt(unkA0, i);
        Struct_80021F3C* food = fn_findObject(item->unk0);
        item->unk28 += dt;
        if (food != 0) {
            Struct_80104D88_Matrix m = fn_matrix(food);
            Struct_80007C74 pos;
            fn_arcPos(pos, item);
            fn_spin(item, dt);
            fn_spinAt(food, m, item->unk34, pos);
            if (item->unk28 > item->unk2C) {
                unkA0.fn_eraseOrdered(0);
                fn_80107F28();
                Struct_80021F3C* owner = fn_object();
                Struct_8004729C* script = owner->unk24;
                if (script != 0 &&
                    gmCallScript::BeginObject("OnCustomerCatch", &script->unk18, script->fn_8004724C(), true)) {
                    gmCallScript::Thread()->m_user = (int)owner;
                    gmCallScript::AddParamUser(food->fn_80022D64()->fn_8004724C());
                    Struct_80021F3C* customer = fn_findObject(unk100.unk0[unk120]);
                    if (customer != 0) {
                        gmCallScript::AddParamUser(customer->fn_80022D64()->fn_8004724C());
                    }
                    gmCallScript::AddParamInt(item->unk48);
                    gmCallScript::End();
                }
                delete item;
                i--;
            }
        }
    }
}

// 0x80107BBC
// Steps the food that's fallen: it drops, spins, fades, and is freed after a while
void Struct_80104D88::fn_80107BBC(float dt) {
    for (int i = 0; i < (int)unk90.unk4; i++) {
        Struct_80105F8C* const item = fn_itemAt(unk90, i);
        Struct_80021F3C* food = fn_findObject(item->unk0);
        item->unk1C.y = item->unk1C.y + -10.0f * dt;
        item->unk28 += dt;
        if (food != 0) {
            if (unk34[item->unk48].unk14 > 0.01f) {
                fn_tint(food, item);
            }
            Struct_80104D88_Matrix m = fn_matrix(food);
            Struct_80007C74 pos = m.unk0.pos;
            pos += item->unk1C * dt;
            fn_spin(item, dt);
            fn_spinAt(food, m, item->unk34, pos);
            if (item->unk28 > 10.0f) {
                unk90.fn_removeAt(i);
                if (food != 0) {
                    food->fn_vt20();
                }
                delete item;
                i--;
            }
        }
    }
}

// 0x80107F28
// Works out how long the customers' trail takes, and moves it on when the last food has been
// thrown
void Struct_80104D88::fn_80107F28() {
    if (unkA0.unk4 == 0) {
        unk12C = unkCC;
    } else {
        Struct_80105F8C* first = unkA0.unk0[0];
        unk12C = first->unk2C - first->unk28;
    }
    if (unk130) {
        fn_80108240();
        unk130 = false;
    }
    if (unk12C > 0.2f) {
        unk128 = 0.0f;
        unk130 = true;
    }
}

// 0x80107FBC
// Moves the customers along the trail (when it's on), easing between their places
void Struct_80104D88::fn_80107FBC(float dt) {
    if (unk130) {
        unk128 += dt;
        Struct_80104D88_Matrix m;
        float t = fn_clamp(unk128 / unk12C, 0.0f, 1.0f);
        float e = (1.0f - (float)cos(3.1415927f * t)) / 2.0f;
        for (unsigned int i = 0; i < unk100.unk4; i++) {
            Struct_80021F3C* o = fn_findObject(unk100.unk0[i]);
            if (o != 0) {
                m = fn_matrix(o);
                unsigned int n = (i + unk124) % unk110.unk4;
                if (n != unk100.unk4 - 1) {
                    Struct_80007C74 p = fn_lerp(unk110.unk0[n], unk110.unk0[n + 1], e);
                    m.unk0.pos.x = p.x;
                    m.unk0.pos.y = p.y;
                    m.unk0.pos.z = p.z;
                    fn_place(o, m);
                }
            }
        }
        if (unk128 > unk12C) {
            unk130 = false;
            fn_80108240();
        }
    }
}

// 0x80108240
// Puts the customers on the next places of the trail
void Struct_80104D88::fn_80108240() {
    unk120--;
    if (unk120 < 0) {
        unk120 = unk100.unk4 - 1;
    }
    unk124++;
    unk124 = unk124 % (int)unk100.unk4;
    Struct_80104D88_Matrix m;
    for (unsigned int i = 0; i < unk100.unk4; i++) {
        Struct_80021F3C* o = fn_findObject(unk100.unk0[i]);
        if (o != 0) {
            m = fn_matrix(o);
            Struct_80007C74* p = &unk110.unk0[(i + unk124) % unk110.unk4];
            m.unk0.pos.x = p->x;
            m.unk0.pos.y = p->y;
            m.unk0.pos.z = p->z;
            fn_place(o, m);
        }
    }
}

// The object's bench part (0 if it isn't a bench)
static inline Struct_80104D88* fn_benchOf(Struct_80021F3C* o) {
    if (o == 0) {
        return 0;
    }
    if (o->fn_vt44() != 0x39) {
        return 0;
    }
    return static_cast<Struct_80104D88*>(o->unk34);
}

// The bench's part of the object the script function is called on (0 if it isn't a bench)
static Struct_80104D88* fn_bench(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return 0;
    }
    if (o->fn_vt44() != 0x39) {
        return 0;
    }
    return static_cast<Struct_80104D88*>(o->unk34);
}

// 0x80108418
// IsBenchFree(side, lane): whether the place is free
int fn_80108418(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    Struct_80104D88* bench = fn_bench(a_thread);
    if (bench == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(side, 0);
    GM_CHECK_INT_PARAM(lane, 1);
    a_thread->PushInt(bench->fn_isFree(side, lane));
    return GM_OK;
}

// 0x8010857C
// AddFoodItem(kind, side, lane): puts a piece of food on a place; whether it did
int fn_8010857C(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(3);
    Struct_80104D88* bench = fn_bench(a_thread);
    if (bench == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(type, 0);
    GM_CHECK_INT_PARAM(side, 1);
    GM_CHECK_INT_PARAM(lane, 2);
    bool made = bench->fn_80105F8C(type, side, lane);
    a_thread->PushInt(made);
    return GM_OK;
}

// 0x801086B8
// SetSpeedModifier(speed): how fast the food goes
int fn_801086B8(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(1);
    Struct_80104D88* bench = fn_bench(a_thread);
    if (bench == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_FLOAT_PARAM(speed, 0);
    bench->unkC8 = speed;
    return GM_OK;
}

// What the bench's characters have scored together (-1 if there aren't two)
static inline int fn_score(Struct_80104D88* bench) {
    Struct_80021F3C* a = fn_findObject(bench->unk2C[0]);
    Struct_80021F3C* b = fn_findObject(bench->unk2C[1]);
    if (a != 0 && b != 0) {
        Struct_801090C0* first = 0;
        Struct_801090C0* second = 0;
        if (a->fn_vt44() == 0x38) {
            first = static_cast<Struct_801090C0*>(a->unk34);
        }
        if (b->fn_vt44() == 0x38) {
            second = static_cast<Struct_801090C0*>(b->unk34);
        }
        if (first != 0 && second != 0) {
            return first->unk41C + second->unk41C;
        }
    }
    return -1;
}

// 0x801087C8
// GetScore(): what both characters have scored together (-1 if there aren't two)
int fn_801087C8(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    Struct_80104D88* bench = fn_benchOf(o);
    if (bench == 0) {
        return GM_EXCEPTION;
    }
    a_thread->PushInt(fn_score(bench));
    return GM_OK;
}

// 0x80108970
// Pause(): stops the bench
int fn_80108970(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_80104D88* bench = fn_bench(a_thread);
    if (bench == 0) {
        return GM_EXCEPTION;
    }
    bench->unk29 = true;
    return GM_OK;
}

// 0x80108A18
// Unpause(): starts the bench again
int fn_80108A18(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_80104D88* bench = fn_bench(a_thread);
    if (bench == 0) {
        return GM_EXCEPTION;
    }
    bench->unk29 = false;
    return GM_OK;
}

// 0x80108AC0
// GetPlayerNames(): an array of the names of the two characters' objects
int fn_80108AC0(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(0);
    Struct_80104D88* bench = fn_bench(a_thread);
    if (bench == 0) {
        return GM_EXCEPTION;
    }
    gmUserArray* names = gmUserArray_Create(a_thread->GetMachine(), 2);
    a_thread->PushNewUser(names, GM_ARRAY);
    names->SetAt(0, gmVariable(a_thread->GetMachine()->AllocStringObject(bench->fn_801056DC(0).unk0)));
    names->SetAt(1, gmVariable(a_thread->GetMachine()->AllocStringObject(bench->fn_801056DC(1).unk0)));
    return GM_OK;
}

// 0x80108C60
// RegisterCustomer(name, side): has the customer (the object with the name) watch the bench;
// a customer on side 1 is the one the characters throw food at
int fn_80108C60(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    Struct_80104D88* bench = fn_bench(a_thread);
    if (bench == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_STRING_PARAM(name, 0);
    GM_CHECK_INT_PARAM(side, 1);
    Struct_80021F3C* customer = bench->fn_object()->unk50->fn_8005E4E0(name);
    if (customer != 0) {
        bench->unk100.fn_80009A94(customer->unk58);
        RwMatrixTag* m = &customer->unk6C->unk10;
        Struct_80007C74 p(m->pos);
        bench->unk110.fn_80009A94(p);
        if (side == 1) {
            bench->unk120 = bench->unk100.unk4 - 1;
        }
    }
    return GM_OK;
}

// 0x80108E40
// ClearBench(side, lane): lets go of the food on a free place
int fn_80108E40(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(2);
    Struct_80104D88* bench = fn_bench(a_thread);
    if (bench == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(side, 0);
    GM_CHECK_INT_PARAM(lane, 1);
    bench->fn_clear(side, lane);
    return GM_OK;
}

// The bench's script functions
gmFunctionEntry lbl_8039BAA8[] = {
    {"PM_BM_IsBenchFree", fn_80108418},
    {"PM_BM_AddFoodItem", fn_8010857C},
    {"PM_BM_SetSpeedModifier", fn_801086B8},
    {"PM_BM_GetScore", fn_801087C8},
    {"PM_BM_Pause", fn_80108970},
    {"PM_BM_Unpause", fn_80108A18},
    {"PM_BM_GetPlayerNames", fn_80108AC0},
    {"PM_BM_RegisterCustomer", fn_80108C60},
    {"PM_BM_ClearBench", fn_80108E40},
};

// 0x80108F98
// Registers the bench's script functions for the game's objects
void fn_80108F98(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_8039BAA8, sizeof(lbl_8039BAA8) / sizeof(lbl_8039BAA8[0]));
}
