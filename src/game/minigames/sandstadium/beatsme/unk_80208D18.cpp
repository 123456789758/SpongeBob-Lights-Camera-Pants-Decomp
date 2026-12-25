// Beats Me: The beat match's tracks: a track keeps timed events and listeners, moves a cursor
// through the events and tells the listeners about each one passed. Also the object type a beat
// match runs on, and a few of the event player's methods. The file name and the names in it are
// made up.
// NON-MATCHING: 2 functions

#include "game/minigames/sandstadium/beatsme/unk_80207C28.h"
#include "game/minigames/sandstadium/beatsme/unk_80208D18.h"
#include "game/minigames/sandstadium/beatsme/unk_80209A88.h"
#include "game/minigames/sandstadium/beatsme/unk_80209CBC.h"
#include "game/minigames/sandstadium/beatsme/unk_8020DAE8.h"
#include <new>

// 0x80208D18
Struct_80208D18::Struct_80208D18(const Struct_80026CAC& h) : Struct_80027A14(h, 0)
{
}

// 0x80208D60
Struct_80208D18::~Struct_80208D18()
{
}

// 0x80208DC8
// Makes its beat match
bool Struct_80208D18::fn_vt24(Struct_8005DF84* world, Struct_80022270* data)
{
    Struct_80027A14::fn_vt24(world, data);
    unk34 = fn_8020A0B8(this, data);
    return true;
}

// 0x80208E14
bool Struct_80208D18::fn_vt34()
{
    return Struct_80021F3C::fn_vt34();
}

// 0x80208E34
void Struct_80208D18::fn_vt0C()
{
    Struct_80021F3C::fn_vt0C();
}

// 0x80208E54
Struct_80209CBC* Struct_80208D18::fn_80208E54()
{
    return static_cast<Struct_80209CBC*>(unk34);
}

// 0x80208E5C
int fn_80208E5C(const void* a, const void* b)
{
    Struct_80209784* x = *(Struct_80209784* const*)a;
    Struct_80209784* y = *(Struct_80209784* const*)b;
    return fn_80208E94(x, y);
}

// 0x80208E94
int fn_80208E94(const Struct_80209784* const& a, const Struct_80209784* const& b)
{
    if (a->unk4 < b->unk4) {
        return -1;
    }
    return a->unk4 > b->unk4;
}

// 0x80208EC0
bool Struct_80209014::fn_80208EC0()
{
    if (unk24.unk4 != 0 && unk24.unk0[unk24.unk4 - 1].fn_802097D0(unk20)) {
        return true;
    }
    return unk0.unk0 >= unk34;
}

// 0x80208F34
float Struct_80209014::fn_80208F34()
{
    if (unk24.unk4 != 0) {
        return unk24[unk24.unk4 - 1].unk4 - unk0.unk0;
    }
    return unk34 - unk0.unk0;
}

// 0x80208F70
Struct_80209784* Struct_80209014::fn_80208F70()
{
    if (unk24.unk4 != 0) {
        return &unk24.unk0[unk24.unk4 - 1];
    }
    return 0;
}

// 0x80208F98
void Struct_80209014::fn_80208F98()
{
    for (unsigned int i = 0; i < unk24.unk4; i++) {
        unk24.unk0[i].fn_8020979C();
    }
    unk0.unk4 = 0;
    unk0.unk0 = 0.0f;
    unk8.unk4 = 0;
    unk8.unk0 = 0.0f;
}

// 0x80209014
Struct_80209014::Struct_80209014()
    : unk20(0), unk34(0.0f), unk38(0.0f), unk3C(0.0f)
{
    unk10.fn_resize(4);
    unk10.fn_resize(0);
}

// 0x802090E8
void Struct_80209014::fn_802090E8()
{
    unk3C = 100.0f;
    if (unk24.unk4 != 0) {
        for (unsigned int i = 0; i < unk24.unk4 - 1; i++) {
            float d = unk24[i + 1].unk4 - unk24[i].unk4;
            unk3C = unk3C < d ? unk3C : d;
            if (d < 0.0f) {
                break;
            }
        }
    }
    if (unk3C < 0.0f) {
        unk24.fn_resize(0);
    }
}

// 0x802091C0
Struct_80209784* Struct_80209014::fn_802091C0()
{
    if (unk0.unk4 < unk24.unk4) {
        return &unk24.unk0[unk0.unk4];
    }
    return 0;
}

// 0x802091E8
void Struct_80209014::fn_802091E8(Struct_80208C28& l, bool add)
{
    if (add) {
        if (unk10.fn_find(&l) == -1) {
            unk10.fn_80009A94(&l);
        }
    } else {
        unk10.fn_remove(&l);
    }
}

// 0x80209338
void Struct_80209014::fn_80209338(float dt)
{
    fn_80209364(dt, &unk0.unk0, &unk0.unk4, 0);
}

// 0x80209364
void Struct_80209014::fn_80209364(float dt, float* time, unsigned int* index, int mode)
{
    // NON-MATCHING: first draft
    *time += dt;
    if (dt < 0.0f) {
        return;
    }
    Struct_80208C28** listeners = unk10.unk0;
    unsigned int n = unk10.unk4;
    Struct_80209784* events = unk24.unk0;
    unsigned int count = unk24.unk4;
    while (*index < count && events[*index].unk4 < *time) {
        for (unsigned int i = 0; i < n; i++) {
            Struct_80208C28* l = listeners[i];
            if (l != 0) {
                switch (mode) {
                case 0:
                    l->fn_vt08(&unk24.unk0[*index]);
                    break;
                case 1:
                    l->fn_vt0C(&unk24.unk0[*index]);
                    break;
                }
            }
        }
        (*index)++;
    }
}

// 0x80209484
// Puts the events of the given type within window of ahead from now into out
void Struct_80209014::fn_80209484(int type, Struct_80009A94<Struct_80209784*>* out, float ahead,
                                  float window)
{
    // NON-MATCHING: first draft
    out->fn_resize(0);
    if (unk24.unk4 == 0) {
        return;
    }
    int start = unk0.unk4 < unk24.unk4 - 1 ? unk0.unk4 : unk24.unk4 - 1;
    float time = unk0.unk0 + ahead;
    float lo = time - window;
    float hi = time + window;
    for (int i = start; i >= 0; i--) {
        Struct_80209784* e = &unk24[i];
        if (e->unk4 >= lo && e->unk4 <= hi && e->unk0 == type) {
            out->fn_80009A94(e);
        }
        if (e->unk4 < lo) {
            break;
        }
    }
    for (int i = unk0.unk4 + 1; i < (int)unk24.unk4; i++) {
        Struct_80209784* e = &unk24[i];
        if (e->unk4 >= lo && e->unk4 <= hi && e->unk0 == type) {
            out->fn_80009A94(e);
        }
        if (e->unk4 > hi) {
            break;
        }
    }
}

// 0x80209658
void Struct_80209014::fn_80209658(int type, float time)
{
    unk24.fn_80009A94(Struct_80209784(type, time));
}

// 0x802096E0
void Struct_80209014::fn_802096E0(float length)
{
    unk34 = length;
}

// 0x802096E8
void Struct_80209014::fn_802096E8(unsigned int mask, bool on)
{
    if (on) {
        unk20 |= mask;
    } else {
        unk20 &= ~mask;
    }
}

// 0x80209710
// Makes room for n events
void Struct_80209014::fn_80209710(unsigned int n)
{
    unk24.fn_resize(n);
    unk24.fn_resize(0);
}

// 0x80209784
Struct_80209784::Struct_80209784(int type, float time) : unk0(type), unk4(time), unk8(0), unkC(0)
{
}

// 0x8020979C
void Struct_80209784::fn_8020979C()
{
    unk8 = 0;
    unkC = 0;
}

// 0x802097AC
void Struct_80209784::fn_802097AC(unsigned int mask, bool b)
{
    unk8 |= mask;
    if (b) {
        unkC |= mask;
    }
}

// 0x802097D0
bool Struct_80209784::fn_802097D0(unsigned int mask) const
{
    return (unk8 & mask) == mask;
}
