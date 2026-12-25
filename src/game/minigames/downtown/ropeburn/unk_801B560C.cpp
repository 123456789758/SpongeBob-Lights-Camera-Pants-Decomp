// Rope Burn: The winch puzzle's manager part, which keeps the batteries, the sockets and winches
// they go on and the players; picking batteries up, carrying them, putting them into sockets or
// back on the floor, and the scripts' functions for registering them. The file name and the names
// in it are made up.
// NON-MATCHING: 12 functions

#include "game/minigames/downtown/ropeburn/unk_801B560C.h"
#include "game/minigames/downtown/ropeburn/unk_801B25DC.h"
#include "engine/objects/unk_80021BB0.h"
#include "game/minigames/downtown/ropeburn/unk_8019023C.h"
#include "engine/objects/parts/unk_8002A6E8.h"
#include "engine/objects/parts/unk_80032EE0.h"
#include "engine/objects/parts/unk_800446B4.h"
#include "engine/memory/unk_8009597C.h"
#include "gmCallScript.h"

// 0x80007C74 (the out-of-line copy)
inline Struct_80007C74::Struct_80007C74() {
    // NON-MATCHING: first draft
}

// 0x801B560C
Struct_801B5690::~Struct_801B5690() {
}

// Sets up the winches and sockets' places
inline Struct_801B5690_Places::Struct_801B5690_Places() {
    // NON-MATCHING: first draft
    unk58 = 1.0f;
    unk5C = 1.5f;
    unk60 = 2.0f;
    unk64[0] = 0;
    unk6C[0] = Struct_80007C74(0.0f, 0.0f, 0.0f);
    unk64[1] = 0;
    unk6C[1] = Struct_80007C74(0.0f, 0.0f, 0.0f);
    for (int i = 0; i < 4; i++) {
        unk8[i] = 0;
        unk18[i] = (Struct_80021F3C*)0;
        unk28[i] = 0;
        unk38[i] = (Struct_80021F3C*)0;
        unk48[i] = 0;
    }
}

inline Struct_801B5690::Struct_801B5690() : Struct_8002CE84(0, 4, 0) {
    // NON-MATCHING: first draft
    unkB8 = 0;
    unkB0[0] = (Struct_80021F3C*)0;
    unkB0[1] = (Struct_80021F3C*)0;
}

// 0x801B5690
// The manager part of o, set up from its data
Struct_801B5690* fn_801B5690(Struct_80021F3C* o, Struct_801B5690_Data* data) {
    // NON-MATCHING: first draft
    Struct_801B5690* p = (Struct_801B5690*)fn_800959F4(sizeof(Struct_801B5690), 0);
    new (p) Struct_801B5690;
    p->fn_vt10(o);
    p->unk28.unk0 = data->unk78;
    p->unk28.unk4 = data->unk7C;
    p->unk28.unk84 = data->unk80;
    p->unk28.unk58 = data->unkA4;
    p->unk28.unk5C = data->unkA8;
    p->unk28.unk60 = data->unkAC;
    p->unk28.unk64[0] = data->unkB0;
    p->unk28.unk64[1] = data->unkB4;
    p->unk28.unk28[0] = data->unk84[0].unk0;
    p->unk28.unk8[0] = data->unk84[0].unk4;
    p->unk28.unk28[1] = data->unk84[1].unk0;
    p->unk28.unk8[1] = data->unk84[1].unk4;
    p->unk28.unk28[2] = data->unk84[2].unk0;
    p->unk28.unk8[2] = data->unk84[2].unk4;
    p->unk28.unk28[3] = data->unk84[3].unk0;
    p->unk28.unk8[3] = data->unk84[3].unk4;
    fn_801B80D4(lbl_804E6770);
    return p;
}

// 0x801B58D0
// Releases it: frees the batteries' objects
void Struct_801B5690::fn_vt0C() {
    for (unsigned int i = 0; i < unkBC.unk4; i++) {
        Struct_801B5F90* b = unkBC.unk0[i];
        Struct_80021F3C* battery = fn_getObject(b->unk0);
        if (battery != 0) {
            battery->fn_vt20();
        }
        delete b;
    }
    unkBC.fn_clear();
    this->~Struct_801B5690();
    fn_80095A24(this);
}

// 0x801B59CC
// Finds the sockets, winches and starting places by name
bool Struct_801B5690::fn_vt14() {
    int i;
    for (i = 0; i < 4; i++) {
        Struct_80021F3C* winch = Struct_80023F8C::unk4->unk50->fn_8005E4E0(unk28.unk28[i]);
        if (winch != 0) {
            unk28.unk38[i] = winch;
        }
        Struct_80021F3C* socket = Struct_80023F8C::unk4->unk50->fn_8005E4E0(unk28.unk8[i]);
        if (socket != 0) {
            unk28.unk18[i] = socket;
        }
    }
    for (i = 0; i < 2; i++) {
        Struct_80021F3C* place = Struct_80023F8C::unk4->unk50->fn_8005E4E0(unk28.unk64[i]);
        if (place != 0) {
            unk28.unk6C[i] = fn_posOf(place);
        }
    }
    return true;
}

// 0x801B5AC8
// Steps the batteries on
void Struct_801B5690::fn_vt2C(float dt) {
    fn_801B5BA4(dt);
}

// 0x801B5AE8
// Adds a player
void Struct_801B5690::fn_801B5AE8(Struct_80021F3C* player) {
    // NON-MATCHING: first draft
    if (unkB8 < 2) {
        unkB0[unkB8] = player;
        unkB8++;
    }
}

// 0x801B5B38
// The player that isn't o
Struct_80021F3C* Struct_801B5690::fn_801B5B38(Struct_80021F3C* o) {
    Struct_80021F3C* p = fn_getObject(unkB0[0]);
    if (p != o) {
        return p;
    }
    return fn_getObject(unkB0[1]);
}

// 0x801B5BA4
// Drops the batteries whose objects are gone, and keeps the carried and socketed ones in place
void Struct_801B5690::fn_801B5BA4(float dt) {
    for (int i = 0; i < (int)unkBC.unk4; i++) {
        Struct_801B5F90* b = unkBC[i];
        Struct_80021F3C* battery = fn_getObject(b->unk0);
        if (battery != 0) {
            switch (b->unk4) {
                case 0:
                    break;
                case 1:
                    fn_801B691C(dt, b, battery);
                    break;
                case 2:
                    fn_801B6BB8(dt, b, battery);
                    break;
            }
        } else {
            unkBC.fn_removeAt(i);
            i--;
            delete b;
        }
    }
}

// 0x801B5CE8
// The nearest battery on the floor that o could pick up, of the colour (-1 for any)
Struct_80021F3C* Struct_801B5690::fn_801B5CE8(Struct_80021F3C* o, int colour) {
    // NON-MATCHING: first draft
    Struct_80021F3C* best = 0;
    float center = Struct_80023F8C::unk4->unk6C->unk10.unk30.x;
    float half = 0.5f * unk28.unk84;
    Struct_80007C74 from(o->unk6C->unk10.unk30);
    float bestDist = unk28.unk58;
    for (int i = 0; i < (int)unkBC.unk4; i++) {
        Struct_801B5F90* b = unkBC[i];
        if (b->unk4 == 0 && (colour == -1 || colour == b->unk1C)) {
            Struct_80021F3C* battery = fn_getObject(b->unk0);
            if (battery != 0) {
                Struct_80007C74 at(battery->unk6C->unk10.unk30);
                if (at.x > center - half && at.x < center + half) {
                    Struct_80007C74 d = at - from;
                    d.y = 0.0f;
                    float dist = sqrtf(d.fn_lengthSq());
                    if (dist < bestDist && dist > 0.000001f) {
                        best = battery;
                        bestDist = dist;
                    }
                }
            }
        }
    }
    return best;
}

// 0x801B5ED0
// o picks the battery up: its colour, or -1 if it can't be
int Struct_801B5690::fn_801B5ED0(Struct_80021F3C* o, const char* bone, Struct_80021F3C* battery) {
    for (int i = 0; i < (int)unkBC.unk4; i++) {
        Struct_801B5F90* b = unkBC[i];
        Struct_80021F3C* obj = fn_getObject(b->unk0);
        if (obj != 0 && obj == battery) {
            if (b->unk4 == 0) {
                fn_801B5F90(b, o, bone);
                return b->unk1C;
            }
            return -1;
        }
    }
    return -1;
}

// 0x801B5F90
// Gives the battery to holder, on its bone
void Struct_801B5690::fn_801B5F90(Struct_801B5F90* b, Struct_80021F3C* holder, const char* bone) {
    b->unk8 = holder;
    b->unk4 = 1;
    b->unkC = bone;
}

// 0x801B5FE4
// o puts down the battery it has: into the socket in front of it if it takes its colour, else
// back on the floor (false if it can't)
bool Struct_801B5690::fn_801B5FE4(Struct_80021F3C* o, Struct_80007C74& pos, Struct_80021F3C** winchOut) {
    // NON-MATCHING: first draft
    if (winchOut != 0) {
        *winchOut = 0;
    }
    Struct_801B5F90* held = 0;
    for (unsigned int i = 0; i < unkBC.unk4; i++) {
        Struct_801B5F90* b = unkBC.unk0[i];
        if (fn_getObject(b->unk8) == o) {
            held = b;
            break;
        }
    }
    if (held == 0) {
        return true;
    }
    Struct_80007C74 from(o->unk6C->unk10.unk30);
    Struct_80007C74 at(o->unk6C->unk10.unk20);
    Struct_80021F3C* socket = 0;
    Struct_80021F3C* winch = 0;
    Struct_80021F3C* winches[2];
    winches[0] = 0;
    winches[1] = 0;
    int colours[2];
    fn_801B73B4(pos, &winches[0], &winches[1], true, &colours[0], &colours[1]);
    if (winches[0] == 0 || winches[1] == 0) {
        return false;
    }
    for (unsigned int i = 0; i < 4; i++) {
        Struct_80021F3C* s = fn_getObject(unk28.unk18[i]);
        Struct_80021F3C* w = fn_getObject(unk28.unk38[i]);
        if (w == 0 || (w != winches[0] && w != winches[1]) || s == 0) {
            continue;
        }
        Struct_80007C74 d(s->unk6C->unk10.unk30);
        d -= from;
        d.y = 0.0f;
        float dist = sqrtf(d.fn_lengthSq());
        if (dist < unk28.unk5C && dist > 0.000001f) {
            d *= 1.0f / dist;
            if (fn_dot(d, at) > 0.0f) {
                unsigned int j;
                for (j = 0; j < unkBC.unk4; j++) {
                    Struct_801B5F90* b = unkBC.unk0[j];
                    if (b != held && fn_getObject(b->unk8) == s) {
                        break;
                    }
                }
                if (j >= unkBC.unk4) {
                    if (held->unk1C == unk28.unk48[i]) {
                        socket = s;
                        winch = fn_getObject(unk28.unk38[i]);
                        break;
                    }
                    fn_801B6F54("OnWrongWinchColour", o, i);
                    return false;
                }
            }
        }
    }
    if (socket != 0) {
        held->unk8 = socket;
        held->unk4 = 2;
        if (winch != 0 && winch->fn_vt44() == 0x59U) {
            Struct_8019023C* part = static_cast<Struct_8019023C*>(winch->unk34);
            if (fn_getObject(held->unk0) != 0) {
                part->fn_80190A9C();
                fn_801B6D2C("OnWinchWindUp", winch);
            }
        }
        if (winchOut != 0) {
            *winchOut = winch;
        }
        return true;
    } else {
        // Back onto the floor, where it came from
        float half = 0.5f * unk28.unk84;
        float center = Struct_80023F8C::unk4->unk6C->unk10.unk30.x;
        if (from.x < center - half || from.x > center + half) {
            return false;
        }
        Struct_80007C74 d(from.x, held->unk10.y, held->unk10.z);
        d -= from;
        d.y = 0.0f;
        float dist = sqrtf(d.fn_lengthSq());
        if (dist < unk28.unk5C && dist > 0.000001f) {
            d *= 1.0f / dist;
            if (fn_dot(d, at) > 0.0f) {
                Struct_80021F3C* battery = fn_getObject(held->unk0);
                if (battery != 0) {
                    Struct_80007C74 back(from.x, held->unk10.y, held->unk10.z);
                    for (unsigned int j = 0; j < unkBC.unk4; j++) {
                        Struct_801B5F90* b = unkBC.unk0[j];
                        if (b != held) {
                            Struct_80021F3C* other = fn_getObject(b->unk0);
                            if (other != 0) {
                                Struct_80007C74 p(other->unk6C->unk10.unk30);
                                float gap = sqrtf((p - back).fn_lengthSq());
                                if (gap < 1.95f * unk28.unk4) {
                                    fn_801B6D2C("OnBatteryReturnCollide", o);
                                    return false;
                                }
                            }
                        }
                    }
                    held->unk8 = (Struct_80021F3C*)0;
                    held->unk4 = 0;
                    held->unk10 = back;
                    Struct_80031DC8_Matrix m = battery->fn_matrix();
                    m.unk30.x = back.x;
                    m.unk30.y = back.y;
                    m.unk30.z = back.z;
                    m.unkC &= ~0x20000;
                    RwFrameTransform(battery->unk6C, &m, 0);
                    fn_801B6D2C("OnBatteryReturn", battery);
                }
                return true;
            }
        }
        return false;
    }
}

// 0x801B691C
// Keeps a carried battery on its holder (at its bone, a little ahead of where it's going)
void Struct_801B5690::fn_801B691C(float dt, Struct_801B5F90* b, Struct_80021F3C* battery) {
    // NON-MATCHING: first draft
    Struct_80021F3C* holder = fn_getObject(b->unk8);
    if (holder != 0) {
        Struct_80031DC8_Matrix m = holder->fn_matrix();
        Struct_80007C74 pos(m.unk30);
        m = battery->fn_matrix();
        Struct_8002CF54* tree = holder->fn_80022E30();
        if (tree != 0) {
            int bone = tree->fn_8002D820(b->unkC.fn_80069074());
            if (bone >= 0) {
                pos = static_cast<Struct_8001DA18*>(holder->unk30)->fn_8002B0CC(bone, false);
            }
        }
        if (holder->unk28 != 0) {
            Struct_80007C74* v = static_cast<Struct_800331EC*>(holder->unk28)->fn_vtFC();
            pos.x += v->x * dt;
            pos.z += v->z * dt;
        }
        pos.y += unk28.unk0;
        m.unk30.x = pos.x;
        m.unk30.y = pos.y;
        m.unk30.z = pos.z;
        m.unkC &= ~0x20000;
        RwFrameTransform(battery->unk6C, &m, 0);
    } else {
        b->unk8 = (Struct_80021F3C*)0;
        b->unk4 = 0;
    }
}

// 0x801B6BB8
// Keeps a socketed battery between where it is and its socket
void Struct_801B5690::fn_801B6BB8(float dt, Struct_801B5F90* b, Struct_80021F3C* battery) {
    // NON-MATCHING: first draft
    Struct_80021F3C* socket = fn_getObject(b->unk8);
    if (socket != 0) {
        Struct_80031DC8_Matrix m = battery->fn_matrix();
        Struct_80007C74 mid(m.unk30);
        mid *= 0.5f;
        Struct_80007C74 to(socket->unk6C->unk10.unk30);
        to *= 0.5f;
        mid += to;
        m.unk30.x = mid.x;
        m.unk30.y = mid.y;
        m.unk30.z = mid.z;
        m.unkC &= ~0x20000;
        RwFrameTransform(battery->unk6C, &m, 0);
    } else {
        b->unk8 = (Struct_80021F3C*)0;
        b->unk4 = 0;
    }
}

// 0x801B6D2C
// Calls o's script function of the name
void Struct_801B5690::fn_801B6D2C(const char* name, Struct_80021F3C* o) {
    Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
    if (script != 0) {
        if (gmCallScript::BeginObject(name, &script->unk18, script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)o;
            gmCallScript::End();
        }
    }
}

// 0x801B6F54
// Calls o's script function of the name with a socket's number
void Struct_801B5690::fn_801B6F54(const char* name, Struct_80021F3C* o, int socket) {
    Struct_8004729C* script = static_cast<Struct_8004729C*>(o->unk24);
    if (script != 0) {
        if (gmCallScript::BeginObject(name, &script->unk18, script->fn_8004724C(), true)) {
            gmCallScript::Thread()->m_user = (int)o;
            gmCallScript::AddParamInt(socket);
            gmCallScript::End();
        }
    }
}

// 0x801B71A4
// Pushes o out of the starting place on pos' side
void Struct_801B5690::fn_801B71A4(Struct_80021F3C* o, Struct_80007C74& pos) {
    // NON-MATCHING: first draft
    Struct_80007C74 place;
    Struct_80007C74 at(o->unk6C->unk10.unk30);
    if (pos.x - Struct_80023F8C::unk4->unk6C->unk10.unk30.x < 0.0f) {
        place = unk28.unk6C[1];
    } else {
        place = unk28.unk6C[0];
    }
    Struct_80007C74 d = at - place;
    d.y = 0.0f;
    float dist = sqrtf(d.fn_lengthSq());
    if (dist == 0.0f) {
        d = Struct_80007C74(0.0f, 0.0f, 0.0f);
    } else {
        d *= 1.0f / dist;
    }
    if (dist < unk28.unk60) {
        d *= unk28.unk60 - dist;
        Struct_800331EC* mover = static_cast<Struct_800331EC*>(o->unk28);
        if (mover != 0) {
            mover->fn_vt118(&d, true);
        }
    }
}

// 0x801B73B4
// The two winches on pos' side of the middle (on the other side if same is false), and their
// colours
void Struct_801B5690::fn_801B73B4(Struct_80007C74 pos, Struct_80021F3C** first,
                                  Struct_80021F3C** second, bool same, int* firstColour,
                                  int* secondColour) {
    // NON-MATCHING: first draft
    float center = Struct_80023F8C::unk4->unk6C->unk10.unk30.x;
    float side = pos.x - center;
    if (!same) {
        side *= -1.0f;
    }
    bool found = false;
    for (int i = 0; i < 4; i++) {
        Struct_80021F3C* winch = fn_getObject(unk28.unk38[i]);
        if (winch != 0 && (winch->unk6C->unk10.unk30.x - center) * side > 0.0f) {
            if (found) {
                *second = winch;
                *secondColour = unk28.unk48[i];
                return;
            }
            *first = winch;
            found = true;
            *firstColour = unk28.unk48[i];
        }
    }
}

// 0x801B7518
// Where the socket of the winch is (false if the winch isn't one of the manager's)
bool Struct_801B5690::fn_801B7518(Struct_80021F3C* winch, Struct_80007C74* out) {
    for (int i = 0; i < 4; i++) {
        if (fn_getObject(unk28.unk38[i]) == winch) {
            Struct_80021F3C* socket = fn_getObject(unk28.unk18[i]);
            if (socket != 0) {
                *out = fn_posOf(socket);
            }
            return true;
        }
    }
    return false;
}

// 0x801B75D0
// The nearest battery of the colour on the floor, on this side
Struct_80021F3C* Struct_801B5690::fn_801B75D0(const Struct_80007C74* pos, int colour) {
    // NON-MATCHING: first draft
    Struct_80021F3C* best = 0;
    float half = 0.5f * unk28.unk84;
    float bestDist = 1000.0f;
    float center = Struct_80023F8C::unk4->unk6C->unk10.unk30.x;
    for (unsigned int i = 0; i < unkBC.unk4; i++) {
        Struct_801B5F90* b = unkBC.unk0[i];
        if (b->unk4 == 0 && b->unk1C == colour) {
            Struct_80021F3C* battery = fn_getObject(b->unk0);
            if (battery != 0) {
                Struct_80007C74 at(battery->unk6C->unk10.unk30);
                if (at.x > center - half && at.x < center + half) {
                    Struct_80007C74 d = at - *pos;
                    float dist = sqrtf(d.fn_lengthSq());
                    if (dist < bestDist) {
                        best = battery;
                        bestDist = dist;
                    }
                }
            }
        }
    }
    return best;
}

// 0x801B77B0
// A clear place on the floor beside pos' side to put a battery back (false if there's none)
bool Struct_801B5690::fn_801B77B0(Struct_80007C74* out, const Struct_80007C74& pos) {
    // NON-MATCHING: first draft
    bool found = false;
    Struct_80007C74 place;
    for (unsigned int i = 0; i < unkBC.unk4; i++) {
        Struct_801B5F90* b = unkBC.unk0[i];
        if (b->unk4 != 2) {
            place.y = b->unk10.y;
            place.z = b->unk10.z;
            found = true;
            break;
        }
    }
    if (found) {
        float center = Struct_80023F8C::unk4->unk6C->unk10.unk30.x;
        float side = 1.0f;
        if (pos.x - center > 0.0f) {
            side = -1.0f;
        }
        place.x = center - 0.5f * side * unk28.unk84;
        while (side * place.x < 0.5f * side * unk28.unk84 + center) {
            bool clear = true;
            for (unsigned int i = 0; i < unkBC.unk4; i++) {
                Struct_801B5F90* b = unkBC.unk0[i];
                Struct_80021F3C* battery = fn_getObject(b->unk0);
                if (battery != 0) {
                    Struct_80007C74 at(battery->unk6C->unk10.unk30);
                    if (sqrtf((at - place).fn_lengthSq()) < 1.95f * unk28.unk4) {
                        place.x = 2.0f * side * unk28.unk4 + at.x;
                        clear = false;
                        break;
                    }
                }
            }
            if (clear) {
                *out = place;
                return true;
            }
        }
    }
    return false;
}

// The manager part of the object the script's running on (0 if it isn't a manager)
static inline Struct_801B5690* fn_getManager(gmThread* a_thread) {
    // NON-MATCHING: first draft
    Struct_80021F3C* o = static_cast<Struct_80021F3C*>(a_thread->ThisUser_NoChecks());
    if (o == 0) {
        return 0;
    }
    if (o->fn_vt44() != 0x5AU) {
        return 0;
    }
    return static_cast<Struct_801B5690*>(o->unk34);
}

// 0x801B7A18
// RB_Manager_RegisterBattery(battery, colour, socket): adds a battery, on the floor or (socket
// 0-3) already in a socket
int fn_801B7A18(gmThread* a_thread) {
    // NON-MATCHING: first draft
    GM_CHECK_NUM_PARAMS(2);
    Struct_801B5690* mgr = fn_getManager(a_thread);
    if (mgr == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, battery, 0);
    GM_CHECK_INT_PARAM(colour, 1);
    int slot = a_thread->ParamInt(2, -1);
    if (battery != 0) {
        Struct_801B5F90* b = new Struct_801B5F90;
        b->unk0 = battery;
        if (slot < 0 || slot > 3) {
            b->unk10 = fn_posOf(battery);
            b->unk1C = colour;
        } else {
            Struct_80021F3C* socket = fn_getObject(mgr->unk28.unk18[slot]);
            Struct_80021F3C* winch = fn_getObject(mgr->unk28.unk38[slot]);
            if (socket != 0) {
                b->unk8 = socket;
                b->unk4 = 2;
                b->unk1C = mgr->unk28.unk48[slot];
                if (winch != 0 && winch->fn_vt44() == 0x59U) {
                    static_cast<Struct_8019023C*>(winch->unk34)->fn_80190A9C();
                    mgr->fn_801B6D2C("OnWinchWindUp", winch);
                }
            }
        }
        mgr->unkBC.fn_80009A94(b);
    }
    return GM_OK;
}

// 0x801B7CF8
// RB_Manager_UnregisterBattery(battery): takes a battery off the books (telling the player that had
// it, or the winch it was on)
int fn_801B7CF8(gmThread* a_thread) {
    // NON-MATCHING: first draft
    GM_CHECK_NUM_PARAMS(1);
    Struct_801B5690* mgr = fn_getManager(a_thread);
    if (mgr == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_USER_PARAM(Struct_80021F3C*, lbl_804E6800, battery, 0);
    for (unsigned int i = 0; i < mgr->unkBC.unk4; i++) {
        Struct_801B5F90* b = mgr->unkBC.unk0[i];
        if (fn_getObject(b->unk0) == battery) {
            mgr->unkBC.fn_removeAt(i);
            Struct_80021F3C* const holder = fn_getObject(b->unk8);
            if (holder != 0) {
                if (holder->fn_vt44() == 0x58U) {
                    Struct_801B2660* c = static_cast<Struct_801B2660*>(holder->unk34);
                    c->unk574 = -1;
                    c->unk58C = false;
                } else {
                    for (int j = 0; j < 4; j++) {
                        if (holder == fn_getObject(mgr->unk28.unk18[j])) {
                            Struct_80021F3C* winch = fn_getObject(mgr->unk28.unk38[j]);
                            if (winch != 0) {
                                if (winch->fn_vt44() == 0x59U) {
                                    static_cast<Struct_8019023C*>(winch->unk34)->fn_80190AA8();
                                    mgr->fn_801B6D2C("OnBatteryExpired", winch);
                                }
                                break;
                            }
                        }
                    }
                }
            }
            delete b;
        }
    }
    return GM_OK;
}

// 0x801B7FA8
// RB_Manager_SetWinchColours(a, b, c, d): the colour each socket takes
int fn_801B7FA8(gmThread* a_thread) {
    GM_CHECK_NUM_PARAMS(4);
    Struct_801B5690* mgr = fn_getManager(a_thread);
    if (mgr == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_INT_PARAM(a, 0);
    GM_CHECK_INT_PARAM(b, 1);
    GM_CHECK_INT_PARAM(c, 2);
    GM_CHECK_INT_PARAM(d, 3);
    mgr->unk28.unk48[0] = a;
    mgr->unk28.unk48[1] = b;
    mgr->unk28.unk48[2] = c;
    mgr->unk28.unk48[3] = d;
    return GM_OK;
}

gmFunctionEntry lbl_8039E018[] = {
    {"RB_Manager_RegisterBattery", fn_801B7A18},
    {"RB_Manager_UnregisterBattery", fn_801B7CF8},
    {"RB_Manager_SetWinchColours", fn_801B7FA8},
};

// 0x801B80D4
// Registers the scripts' functions for managers
void fn_801B80D4(gmMachine* a_machine) {
    a_machine->RegisterTypeLibrary(lbl_804E6800, lbl_8039E018,
                                   sizeof(lbl_8039E018) / sizeof(lbl_8039E018[0]));
}
