// The file name is made up (the original's isn't known).
// The sounds: a sound playing (through the sound driver's voices, waiting while it's too far from
// every listener to be heard), the objects' sound parts playing sounds from where they are, and the
// world's sound manager (the sounds' pool, the listeners and where a sound seems to come from
// between them, the voice-overs waiting for their turn, pausing and stopping every sound). Then the
// scripts' functions for sounds, objects' sounds and the sounds as a whole, and adding them. The code
// of the list of sound names and of the table of how often each sound has played (the templates in
// unk_8005CC4C.h and unk_8020D7B0.h) comes last. The names are made up.
#include "engine/sound/unk_80047788.h"
#include "engine/math/unk_80093884.h"
#include "engine/math/unk_8009D3A8.h"
#include "engine/world/unk_8005C3B0.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

inline Struct_80007C74::Struct_80007C74() {}

extern gmMachine* lbl_804E6770;
extern Struct_8005DF84* lbl_804E67C8;

// The scripts' type for the sounds
gmType lbl_804E67B8;

// Whether head's list has nothing in it
static inline bool fn_isEmpty(const Struct_80008A8C* head) {
    return head->unk0 == head;
}

// Takes n out of its list, clearing its links
static inline void fn_unlink(Struct_80008A8C* n) {
    n->unk0->unk4 = n->unk4;
    n->unk4->unk0 = n->unk0;
    n->unk4 = 0;
    n->unk0 = 0;
}

// Takes the first entry out of head's list, clearing its links (0 if the list is empty)
template <class T>
static inline T* fn_popFront(Struct_80008A8C* head) {
    if (head->unk0 == head) {
        return 0;
    }
    Struct_80008A8C* n = head->unk0;
    n->unk0->unk4 = n->unk4;
    n->unk4->unk0 = n->unk0;
    n->unk4 = 0;
    n->unk0 = 0;
    return static_cast<T*>(n);
}

// Takes the first entry out of head's list, leaving its links (0 if the list is empty)
template <class T>
static inline T* fn_takeFront(Struct_80008A8C* head) {
    if (head->unk0 == head) {
        return 0;
    }
    Struct_80008A8C* n = head->unk0;
    n->unk0->unk4 = n->unk4;
    n->unk4->unk0 = n->unk0;
    return static_cast<T*>(n);
}

// Puts n at the end of head's list
template <class T>
static inline void fn_pushBack(Struct_80008A8C* head, T* n) {
    n->Struct_80008A8C::unk4 = head->unk4;
    n->Struct_80008A8C::unk0 = head;
    head->unk4->unk0 = n;
    head->unk4 = n;
}

// How many there are in head's list
static inline int fn_count(Struct_80008A8C* head) {
    int count = 0;
    for (Struct_80008A8C* n = head->unk0; n != head; n = n->unk0) {
        count++;
    }
    return count;
}

// Not moving at all
static inline const Struct_80007C74& fn_noMove() {
    return lbl_804C0F60;
}

// The manager of the world o is in
static inline Struct_800489D8* fn_manager(Struct_80021F3C* o) {
    return o->unk50->unk64;
}

// 0x80047788
// Clears what a sound's done callback points at
void fn_80047788(Struct_800477D4* s, void* data, int x) {
    if (x != 0) {
        return;
    }
    if (*(Struct_800477D4**)data == 0) {
        return;
    }
    *(Struct_800477D4**)data = 0;
}

// 0x800477A8
// A voice is done
static void fn_800477A8(Struct_80071684_Playing* voice, void* data, int x) {
    ((Struct_800477D4*)data)->fn_80047D4C(voice, x);
}

Struct_800477D4::Struct_800477D4() {
    unk4 = 0;
    unk0 = 0;
    unk10 = 0;
    unk50 = 0;
    unk14 = false;
    unk15 = false;
    unk16 = false;
    unk17 = false;
    unk18 = false;
    unk19 = false;
    unk1A = false;
    unk1B = false;
    unk1C = false;
    unk3C = 0;
    unk1D = false;
    unk1E = false;
    unk20.z = 0.0f;
    unk20.y = 0.0f;
    unk20.x = 0.0f;
    unk2C = 0.0f;
    unk30 = 0.0f;
    unk34 = 1.0f;
    unk38 = 0.0f;
    unk40 = 0;
    unk54 = 0;
    unk58 = 0;
}

// 0x800477D4
Struct_800477D4::~Struct_800477D4() {
    fn_80047AB4(0.0f, false);
    if (unk50 != 0) {
        unk50->m_user = 0;
        unk50 = 0;
    }
}

// 0x8004785C
bool Struct_800477D4::fn_8004785C(const Struct_8009A2A8& name, bool delayed, bool x, float start) {
    unkC = name;
    fn_80047AB4(0.0f, false);
    unsigned int flags;
    if (lbl_804E6758->fn_vt14(name.unk0, &flags, 0, &unk38, 0, &unk34, &unk2C)) {
        unk17 = flags & 1;
        unk18 = (flags >> 4) & 1;
        unk19 = (flags >> 3) & 1;
        unk1A = (flags >> 2) & 1;
        unk1B = (flags >> 1) & 1;
        unk16 = delayed;
        unk1C = x;
        if (delayed) {
            return true;
        }
        return fn_80047974(start);
    }
    return false;
}

// 0x80047974
bool Struct_800477D4::fn_80047974(float start) {
    if (unk10 != 0) {
        return true;
    }
    unk16 = false;
    unk10 = lbl_804E6758->fn_vt18(unkC.unk0, fn_800477A8, this, start);
    if (unk10 != 0) {
        unk14 = true;
        Struct_8007490C* d = lbl_804E6758;
        d->fn_vt2C(unk10, unk2C);
        d->fn_vt30(unk10, unk34);
        if (unk40 > 0) {
            d->fn_vt58(unk10, unk40, unk44, unk48, unk4C);
        }
        if (fn_isPlaying()) {
            d->fn_vt20(unk10);
        }
        return true;
    }
    return false;
}

// 0x80047AB4
void Struct_800477D4::fn_80047AB4(float fade, bool keep) {
    if (!unk14 && !unk16) {
        return;
    }
    if (fade >= 0.1f && unk14 && unk10 != 0) {
        lbl_804E6758->fn_vt1C(unk10, fade);
        return;
    }
    unk14 = false;
    unk16 = keep;
    if (unk10 != 0) {
        lbl_804E6758->fn_vt28(unk10);
        lbl_804E6758->fn_vt1C(unk10, 0.0f);
        unk10 = 0;
    }
    if (!keep) {
        fn_80047D4C(unk10, 0);
    }
}

// 0x80047BA4
void Struct_800477D4::fn_80047BA4() {
    unk15 = true;
    if (unk10 != 0) {
        lbl_804E6758->fn_vt20(unk10);
    }
}

// 0x80047BE8
void Struct_800477D4::fn_80047BE8() {
    unk15 = false;
    if (unk10 != 0) {
        lbl_804E6758->fn_vt24(unk10);
    }
}

// 0x80047C2C
void Struct_800477D4::fn_80047C2C(float pitch) {
    unk2C = pitch;
    if (unk10 != 0) {
        lbl_804E6758->fn_vt2C(unk10, unk2C + unk30);
    }
}

// 0x80047C7C
void Struct_800477D4::fn_80047C7C(float volume) {
    unk34 = volume;
    if (unk10 != 0) {
        lbl_804E6758->fn_vt30(unk10, unk34);
    }
}

// 0x80047CC4
void Struct_800477D4::fn_80047CC4(float level) {
    if (unk10 != 0) {
        lbl_804E6758->fn_vt34(unk10, level);
    }
}

// 0x80047D00
gmUserObject* Struct_800477D4::fn_80047D00() {
    if (unk50 == 0) {
        unk50 = lbl_804E6770->AllocUserObject(this, lbl_804E67B8);
    }
    return unk50;
}

// 0x80047D4C
void Struct_800477D4::fn_80047D4C(Struct_80071684_Playing* voice, int x) {
    switch (x) {
    case 0:
        unk14 = false;
        unk10 = 0;
        if (unk50 != 0) {
            lbl_804E6770->Signal(gmVariable(lbl_804E67B8, (gmptr)unk50), 0, 0);
        }
        break;
    case 1:
    case 2:
        break;
    }
    if (unk54 != 0) {
        unk54(this, unk58, x);
        if (x == 0) {
            unk54 = 0;
            unk58 = 0;
        }
    }
}

// 0x80047DF8
Struct_80047DF8::~Struct_80047DF8() {
}

// 0x80047E7C
void Struct_80047DF8::fn_vt0C() {
    fn_800482F4();
    if (Struct_80008A8C::unk0 != 0) {
        Struct_80008A8C::unk0->unk4 = Struct_80008A8C::unk4;
        Struct_80008A8C::unk4->unk0 = Struct_80008A8C::unk0;
        Struct_80008A8C::unk4 = 0;
        Struct_80008A8C::unk0 = 0;
    }
    this->~Struct_80047DF8();
    fn_80095A24(this);
}

// 0x80047EF4
void Struct_80047DF8::fn_vt10(Struct_80021F3C* o) {
    Struct_80023F8C::unk4 = o;
}

// 0x80047EFC
void Struct_80047DF8::fn_vt18() {
    fn_800482F4();
}

// 0x80047F1C
void Struct_80047DF8::fn_vt1C(bool show) {
    if (show) {
        if (unk14.fn_length() != 0) {
            fn_80047F68(unk14, false, 0.0f);
        }
    } else {
        fn_800482F4();
    }
}

// 0x80047F68
Struct_800477D4* Struct_80047DF8::fn_80047F68(const Struct_8009A2A8& name, bool loop, float start) {
    Struct_800489D8* mgr = fn_manager(Struct_80023F8C::unk4);
    if (mgr == 0) {
        return 0;
    }
    if (Struct_80008A8C::unk0 == 0) {
        mgr->fn_80048E54(this);
    }
    if ((Struct_80023F8C::unk4->unk4C & 2) != 2) {
        return 0;
    }
    Struct_8009A2A8 full;
    unsigned int flags;
    float radius;
    if (unk18.fn_length() > 0 &&
        lbl_804E6758->fn_vt14((unk18 + name).unk0, &flags, 0, &radius, 0, 0, 0)) {
        full = unk18 + name;
    } else {
        if (lbl_804E6758->fn_vt14(name.unk0, &flags, 0, &radius, 0, 0, 0)) {
            full = name;
        } else {
            return 0;
        }
    }
    if (~flags & 0x10) {
        return 0;
    }
    Struct_80007C74 pos(RwFrameGetLTM(Struct_80023F8C::unk4->unk6C)->pos);
    bool heard = mgr->fn_8004A488(radius, &pos);
    bool loops = (flags >> 3) & 1;
    if (loops || (!loops && heard && Struct_80023F8C::unk4->unk10)) {
        Struct_800477D4* s = mgr->fn_80048E90();
        if (s->fn_8004785C(full, !heard || !Struct_80023F8C::unk4->unk10, loop, start)) {
            Struct_80007C74 p;
            p = mgr->fn_8004A514(radius, &pos);
            s->fn_setPosition(p);
            s->fn_addPitch(unk10);
            if (flags & 0x20) {
                s->fn_setVelocity(fn_noMove());
            }
            fn_pushBack(&unk1C, s);
            return s;
        }
        mgr->fn_80048F74(s);
    }
    return 0;
}

// 0x800482F4
void Struct_80047DF8::fn_800482F4() {
    Struct_800489D8* mgr = fn_manager(Struct_80023F8C::unk4);
    Struct_800477D4* s;
    while ((s = fn_popFront<Struct_800477D4>(&unk1C)) != 0) {
        mgr->fn_80048F74(s);
    }
}

// 0x80048390
bool Struct_80047DF8::fn_80048390(float dt) {
    Struct_80021F3C* o = Struct_80023F8C::unk4;
    Struct_800489D8* mgr = fn_manager(o);
    Struct_80007C74 pos(RwFrameGetLTM(o->unk6C)->pos);
    for (Struct_80049D3C_Iter<Struct_800477D4> it(&unk1C); it.fn_valid();) {
        Struct_800477D4* s = *it;
        ++it;
        if (s->unk16) {
            // Waiting to be heard
            if (mgr->fn_8004A488(s->unk38, &pos)) {
                s->fn_80047974(0.0f);
                Struct_80007C74 p = mgr->fn_8004A514(s->unk38, &pos);
                s->fn_setPosition(p);
                if (s->unk1E) {
                    s->fn_setVelocity(fn_noMove());
                }
            }
            continue;
        }
        if (s->unk14 && !s->fn_isPlaying()) {
            bool playing = false;
            if (s->unk14 && s->unk10 != 0 && lbl_804E6758->fn_vt5C(s->unk10)) {
                playing = true;
            }
            if (!playing) {
                if (s->unk19) {
                    s->fn_80047AB4(0.0f, true);
                } else {
                    s->fn_80047AB4(0.0f, false);
                }
            }
        }
        if (s->unk14) {
            Struct_80007C74 p = mgr->fn_8004A514(s->unk38, &pos);
            Struct_80007C74 d = p - s->unk20;
            s->fn_setPosition(p);
            if (dt > 0.01f && s->unk1E) {
                s->fn_setVelocity(d * (1.0f / dt));
            }
        } else if (!s->unk16) {
            fn_unlink(s);
            mgr->fn_80048F74(s);
        }
    }
    if (fn_count(&unk1C) == 0) {
        Struct_80008A8C::unk0->unk4 = Struct_80008A8C::unk4;
        Struct_80008A8C::unk4->unk0 = Struct_80008A8C::unk0;
        Struct_80008A8C::unk4 = 0;
        Struct_80008A8C::unk0 = 0;
        return unk14.fn_length() > 0 || unk18.fn_length() > 0 || unk10 != 0.0f;
    }
    return true;
}

// 0x800489D8
Struct_800489D8::Struct_800489D8() : unk28(sizeof(Struct_800477D4), 0x10), unk64(0x80) {
    unk4 = 0.0f;
    unk8 = 1.0f;
    unkC.z = 0.0f;
    unkC.y = 0.0f;
    unkC.x = 0.0f;
    lbl_804E6758->fn_vt64(&unkC);
}

// 0x80048AAC
Struct_800489D8::~Struct_800489D8() {
    fn_80049AC8();
    fn_8004A318();
    lbl_804E6758->fn_vt78();
}

// 0x80048B6C
// A sound part for o (x is the world's sound manager)
Struct_80023F8C* fn_80048B6C(void* x, Struct_80021F3C* o, void* data) {
    Struct_800489D8* mgr = (Struct_800489D8*)x;
    Struct_80047DF8* p = static_cast<Struct_80047DF8*>(fn_800959F4(sizeof(Struct_80047DF8), 0));
    new (p) Struct_80047DF8;
    p->fn_vt10(o);
    if (data != 0) {
        const char** names = (const char**)data;
        p->unk14 = names[0];
        p->unk18 = Struct_8009A2A8(names[1]);
    }
    fn_pushBack(&mgr->unk40, p);
    return p;
}

// The sound part a link in the list of parts is in
static inline Struct_80047DF8* fn_part(Struct_80008A8C* n) {
    return static_cast<Struct_80047DF8*>(n);
}

// 0x80048CC4
void Struct_800489D8::fn_80048CC4(float dt) {
    unk4 += dt;
    for (Struct_80049D3C_Iter<Struct_80047DF8> it(&unk40); it.fn_valid();) {
        Struct_80047DF8* p = *it;
        ++it;
        if (!p->fn_80048390(dt)) {
            p->Struct_80023F8C::unk4->fn_80022B14();
        }
    }
    fn_80048DAC();
    fn_800491BC();
}

// 0x80048DAC
// Frees the sounds not from anywhere that have finished
void Struct_800489D8::fn_80048DAC() {
    for (Struct_80049D3C_Iter<Struct_800477D4> it(&unk48); it.fn_valid();) {
        Struct_800477D4* s = *it;
        it++;
        if (!s->unk14) {
            fn_unlink(s);
            fn_80048F74(s);
        }
    }
}

// 0x80048E54
void Struct_800489D8::fn_80048E54(Struct_80047DF8* p) {
    fn_pushBack(&unk40, p);
}

// 0x80048E90
Struct_800477D4* Struct_800489D8::fn_80048E90() {
    Struct_800477D4* s = (Struct_800477D4*)unk28.fn_alloc();
    new (s) Struct_800477D4;
    return s;
}

// 0x80048F74
void Struct_800489D8::fn_80048F74(Struct_800477D4* s) {
    s->~Struct_800477D4();
    unk28.fn_free(s);
}

// 0x80048FD4
Struct_800477D4* Struct_800489D8::fn_80048FD4(const Struct_8009A2A8& name, bool loop, float start) {
    unsigned int flags;
    if (!lbl_804E6758->fn_vt14(name.unk0, &flags, 0, 0, 0, 0, 0)) {
        return 0;
    }
    if (flags & 0x10) {
        return 0;
    }
    Struct_800477D4* s = fn_80048E90();
    if (s->fn_8004785C(name, false, loop, start)) {
        fn_pushBack(&unk48, s);
        return s;
    }
    fn_80048F74(s);
    return 0;
}

// 0x800491BC
void Struct_800489D8::fn_800491BC() {
    for (Struct_80049D3C_Iter<Struct_800477D4> it(&unk54); it.fn_valid();) {
        Struct_800477D4* s = *it;
        it++;
        if (!s->unk14) {
            fn_unlink(s);
            fn_80048F74(s);
        }
    }
    // Plays the voice-overs waiting, until one can't play yet
    Struct_8004C6A8* w;
    while (static_cast<Struct_80008A8C*>(w = static_cast<Struct_8004C6A8*>(unk5C.unk0)) != &unk5C) {
        if (unk4 >= w->unkC) {
            unk64.fn_8020D878(w->unk8)->unk0--;
        } else if (!fn_80049338(w->unk8, w->unk10, &w->unk14)) {
            return;
        }
        fn_unlink(w);
        delete w;
    }
}

// 0x80049338
bool Struct_800489D8::fn_80049338(const Struct_8009A2A8& name, int priority, const Struct_80007C74* pos) {
    if (!fn_isEmpty(&unk54) && (unk50 < priority || fn_count(&unk54) >= 2)) {
        return false;
    }
    unk50 = priority;
    Struct_800477D4* s = fn_80048E90();
    if (!s->fn_8004785C(name, false, false, 0.0f)) {
        fn_80048F74(s);
        return false;
    }
    if (s->unk18) {
        s->fn_setPosition(fn_8004A514(s->unk38, pos));
    }
    fn_pushBack(&unk54, s);
    return true;
}

// 0x80049564
void Struct_800489D8::fn_80049564(const Struct_8009A2A8& name, int priority, float wait, const Struct_80026CAC* h) {
    unsigned int flags;
    if (!lbl_804E6758->fn_vt14(name.unk0, &flags, 0, 0, 0, 0, 0)) {
        return;
    }
    Struct_80007C74 pos;
    pos.x = pos.y = pos.z = 0.0f;
    if (flags & 0x10) {
        Struct_80021F3C* o = fn_getObject(*h);
        if (o != 0) {
            pos = RwFrameGetLTM(o->unk6C)->pos;
        } else {
            return;
        }
    }
    // A more important one stops the ones playing
    if (!fn_isEmpty(&unk54) && unk50 > priority) {
        Struct_800477D4* s;
        while ((s = fn_takeFront<Struct_800477D4>(&unk54)) != 0) {
            fn_80048F74(s);
        }
    }
    Struct_8004CB30_Value* v = unk64.fn_8020D878(name);
    if (v != 0) {
        v->unk0++;
        v->unk4 = unk4;
    } else {
        Struct_8004CB30_Value nv(1, unk4);
        unk64.fn_8020D930(name, nv);
    }
    if (fn_80049338(name, priority, &pos)) {
        return;
    }
    if (wait < 1e-06f) {
        return;
    }
    // It waits after the ones as important or more
    Struct_8004C6A8* w = new Struct_8004C6A8(name, unk4 + wait, priority, &pos);
    Struct_80049D3C_Iter<Struct_8004C6A8> it;
    for (it.fn_begin(&unk5C); it.fn_valid(); ++it) {
        if ((*it)->unk10 > priority) {
            break;
        }
    }
    Struct_80008A8C* n = it.unk0;
    w->unk0 = n;
    w->unk4 = n->unk4;
    w->unk4->unk0 = w;
    w->unk0->unk4 = w;
}

// A random number below n
static inline unsigned int fn_random(unsigned int n) {
    return (unsigned int)rand() % n;
}

// 0x80049830
void Struct_800489D8::fn_80049830(const Struct_8004C728& names, int priority, float wait, const Struct_80026CAC* h) {
    if (names.unk4 == 0) {
        return;
    }
    if (names.unk4 == 1) {
        fn_80049564(names.unk0[0], priority, wait, h);
        return;
    }
    // Picks one of the ones played least, but not the one played last
    Struct_8004C728 least;
    int fewest = 0x7FFFFFFF;
    // The cast drops const, so names.unk4 is read again for this loop
    for (unsigned int i = 0; i < ((Struct_8004C728&)names).unk4; i++) {
        Struct_8004CB30_Value* v = unk64.fn_8020D878(names.unk0[i]);
        int n = v != 0 ? v->unk0 : 0;
        if (n < fewest) {
            fewest = n;
            least.fn_resize(0);
            least.fn_add(names.unk0[i]);
        } else if (n == fewest) {
            least.fn_add(names.unk0[i]);
        }
    }
    if (fewest > 0 && least.unk4 == names.unk4) {
        float latest = 0.0f;
        unsigned int last = -1;
        for (unsigned int i = 0; i < names.unk4; i++) {
            Struct_8004CB30_Value* v = unk64.fn_8020D878(names.unk0[i]);
            if (v->unk4 > latest) {
                last = i;
                latest = v->unk4;
            }
        }
        if ((int)last >= 0 && last < least.unk4) {
            for (unsigned int i = last + 1; i < least.unk4; i++) {
                least.unk0[i - 1] = least.unk0[i];
            }
            least.unk4--;
            least.unk0[least.unk4].~Struct_8009A2A8();
        }
    }
    fn_80049564(least.unk0[fn_random(least.unk4)], priority, wait, h);
}

// Frees the sounds in a list
static inline void fn_freeSounds(Struct_800489D8* mgr, Struct_80008A8C* head) {
    Struct_800477D4* s;
    while ((s = fn_takeFront<Struct_800477D4>(head)) != 0) {
        mgr->fn_80048F74(s);
    }
}

// Deletes the sounds waiting in a list
static inline void fn_deleteWaiting(Struct_80008A8C* head) {
    Struct_8004C6A8* w;
    while ((w = fn_takeFront<Struct_8004C6A8>(head)) != 0) {
        delete w;
    }
}

// 0x80049AC8
void Struct_800489D8::fn_80049AC8() {
    Struct_80047DF8* p;
    while ((p = fn_popFront<Struct_80047DF8>(&unk40)) != 0) {
        p->fn_800482F4();
        if (p->unk14.fn_length() == 0 && p->unk10 == 0.0f) {
            p->Struct_80023F8C::unk4->fn_80022B14();
        }
    }
    fn_freeSounds(this, &unk48);
    fn_freeSounds(this, &unk54);
    fn_deleteWaiting(&unk5C);
    lbl_804E6758->fn_vt7C(0.0f);
    unk28.unk0 = 0;
    unk28.unk4.fn_80095F34();
}

// 0x80049D3C
// Pauses the sounds (all, or only the ones that can be paused) one more time: a sound stops when
// it's first paused
void Struct_800489D8::fn_80049D3C(bool all) {
    Struct_80049D3C_Iter<Struct_800477D4> it;
    for (Struct_80049D3C_Iter<Struct_80047DF8> parts(&unk40); parts.fn_valid(); ++parts) {
        for (it.fn_begin(&(*parts)->unk1C); it.fn_valid(); ++it) {
            if (all || !(*it)->unk1A) {
                Struct_800477D4* s = *it;
                if (s->unk14 && !s->fn_isPlaying() && !s->unk1C) {
                    lbl_804E6758->fn_vt20(s->unk10);
                }
                s->unk3C++;
            }
        }
    }
    for (it.fn_begin(&unk48); it.fn_valid(); ++it) {
        if (all || !(*it)->unk1A) {
            Struct_800477D4* s = *it;
            if (s->unk14 && !s->fn_isPlaying() && !s->unk1C) {
                lbl_804E6758->fn_vt20(s->unk10);
            }
            s->unk3C++;
        }
    }
    for (it.fn_begin(&unk54); it.fn_valid(); ++it) {
        Struct_800477D4* s = *it;
        if (s->unk14 && !s->fn_isPlaying() && !s->unk1C) {
            lbl_804E6758->fn_vt20(s->unk10);
        }
        s->unk3C++;
    }
}

// 0x8004A040
// Resumes the sounds once: a sound plays again once it's been resumed as often as it was paused
void Struct_800489D8::fn_8004A040() {
    Struct_80049D3C_Iter<Struct_800477D4> it;
    for (Struct_80049D3C_Iter<Struct_80047DF8> parts(&unk40); parts.fn_valid(); ++parts) {
        for (it.fn_begin(&(*parts)->unk1C); it.fn_valid(); ++it) {
            Struct_800477D4* s = *it;
            if (s->unk3C != 0) {
                s->unk3C--;
                if (s->unk14 && !s->fn_isPlaying()) {
                    lbl_804E6758->fn_vt24(s->unk10);
                }
            }
        }
    }
    for (it.fn_begin(&unk48); it.fn_valid(); ++it) {
        Struct_800477D4* s = *it;
        if (s->unk3C != 0) {
            s->unk3C--;
            if (s->unk14 && !s->fn_isPlaying()) {
                lbl_804E6758->fn_vt24(s->unk10);
            }
        }
    }
    for (it.fn_begin(&unk54); it.fn_valid(); ++it) {
        Struct_800477D4* s = *it;
        if (s->unk3C != 0) {
            s->unk3C--;
            if (s->unk14 && !s->fn_isPlaying()) {
                lbl_804E6758->fn_vt24(s->unk10);
            }
        }
    }
}

// 0x8004A2E4
void Struct_800489D8::fn_8004A2E4(float volume) {
    unk8 = volume;
    lbl_804E6758->fn_vtA4(volume);
}

// 0x8004A318
void Struct_800489D8::fn_8004A318() {
    unk18.fn_resize(0);
}

// 0x8004A364
void Struct_800489D8::fn_8004A364(const Struct_80007BC8* m) {
    if (unk18.unk4 == 0) {
        unkC.x = m->unk30.x;
        unkC.y = m->unk30.y;
        unkC.z = m->unk30.z;
        lbl_804E6758->fn_vt70(m);
    }
    unk18.fn_80009A94(*m);
}

// 0x8004A488
bool Struct_800489D8::fn_8004A488(float radius, const Struct_80007C74* pos) {
    for (int i = 0; i < (int)unk18.unk4; i++) {
        const Struct_80007BC8& l = unk18.unk0[i];
        float d = Struct_80007C74(l.unk30.x - pos->x, l.unk30.y - pos->y, l.unk30.z - pos->z)
                      .fn_lengthSq();
        if (d < radius * radius) {
            return true;
        }
    }
    return false;
}

// A 4x4 matrix copied as a whole
struct Struct_800489D8_Copy {
    /* 0x00 */ RwMatrixTag unk0;
};

// A listener's matrix; its flags are cleared when it's made
struct Struct_800489D8_Matrix : public Struct_80007BC8 {
    Struct_800489D8_Matrix() { unkC = 0; }
    Struct_800489D8_Matrix(const Struct_80007BC8& m) {
        *reinterpret_cast<Struct_800489D8_Copy*>(this) = reinterpret_cast<const Struct_800489D8_Copy&>(m);
    }
    Struct_800489D8_Matrix& operator=(const Struct_80007BC8& m) {
        *reinterpret_cast<Struct_800489D8_Copy*>(this) = reinterpret_cast<const Struct_800489D8_Copy&>(m);
        return *this;
    }
    Struct_80007C74 fn_position() const { return Struct_80007C74(unk30.x, unk30.y, unk30.z); }
    void fn_clearPosition() {
        unk30.x = lbl_804C0F60.x;
        unk30.y = lbl_804C0F60.y;
        unk30.z = lbl_804C0F60.z;
    }
};

// v turned by m
static inline Struct_80007C74 fn_turned(const Struct_80007C74& v, const Struct_80007BC8& m) {
    return Struct_80007C74(v.x * m.unk0.x + v.y * m.unk10.x + v.z * m.unk20.x,
                           v.x * m.unk0.y + v.y * m.unk10.y + v.z * m.unk20.y,
                           v.x * m.unk0.z + v.y * m.unk10.z + v.z * m.unk20.z);
}

// Makes v a unit vector (a zero one stays zero)
static inline void fn_normalize(Struct_80007C74& v) {
    float len = sqrtf(v.fn_lengthSq());
    if (len == 0.0f) {
        v.x = v.y = v.z = 0.0f;
    } else {
        v *= 1.0f / len;
    }
}

// 0x8004A514
Struct_80007C74 Struct_800489D8::fn_8004A514(float radius, const Struct_80007C74* pos) {
    int heard[4];
    float weights[4];
    int n = 0;
    float nearest = radius;
    for (int i = 0; i < (int)unk18.unk4; i++) {
        const Struct_80007BC8& l = unk18[i];
        float d = Struct_80007C74(l.unk30.x - pos->x, l.unk30.y - pos->y, l.unk30.z - pos->z)
                      .fn_lengthSq();
        if (d < radius * radius) {
            d = sqrtf(d);
            if (d < nearest) {
                nearest = d;
            }
            heard[n] = i;
            weights[n] = (radius - d) * (radius - d);
            n++;
        }
    }
    Struct_80007C74 result;
    if (n == 0) {
        result = *pos;
    } else if (n == 1) {
        if (heard[0] == 0) {
            result = *pos;
        } else {
            // Where it is from that listener, seen from the first one
            Struct_800489D8_Matrix l = unk18[heard[0]];
            Struct_80007C74 lAt = l.fn_position();
            Struct_800489D8_Matrix f = unk18[0];
            Struct_80007C74 fAt = f.fn_position();
            l.fn_clearPosition();
            f.fn_clearPosition();
            Struct_800489D8_Matrix m;
            fn_80094840((RwMatrixTag*)&l);
            fn_80095608(&m, &f, &l);
            Struct_80007C74 d(pos->x - lAt.x, pos->y - lAt.y, pos->z - lAt.z);
            result = fAt + fn_turned(d, m);
        }
    } else {
        // Between the listeners that hear it, weighted by how near each is
        Struct_800489D8_Matrix f = unk18[0];
        Struct_80007C74 fAt = f.fn_position();
        f.fn_clearPosition();
        Struct_80007C74 sum;
        sum.x = sum.y = sum.z = 0.0f;
        float total = 0.0f;
        Struct_800489D8_Matrix l;
        Struct_800489D8_Matrix m;
        for (int i = 0; i < n; i++) {
            total += weights[i];
            if (heard[i] == 0) {
                sum += *pos * weights[i];
            } else {
                l = unk18[heard[i]];
                Struct_80007C74 lAt;
                lAt.x = l.unk30.x;
                lAt.y = l.unk30.y;
                lAt.z = l.unk30.z;
                l.fn_clearPosition();
                fn_80094840((RwMatrixTag*)&l);
                fn_80095608(&m, &f, &l);
                Struct_80007C74 d(pos->x - lAt.x, pos->y - lAt.y, pos->z - lAt.z);
                Struct_80007C74 p = fAt + fn_turned(d, m);
                sum += p * weights[i];
            }
        }
        Struct_80007C74 d = sum * (1.0f / total);
        d -= fAt;
        fn_normalize(d);
        result = fAt + d * nearest;
    }
    return result;
}

// 0x8004AD80
// A sound's user object is being freed
void fn_8004AD80(gmMachine* a_machine, gmUserObject* a_object, gmuint32 a_mark) {
    if (a_object->m_user == 0) {
        return;
    }
    ((Struct_800477D4*)a_object->m_user)->unk50 = 0;
}

// An object's sound part
static inline Struct_80047DF8* fn_soundPart(Struct_80021F3C* o) {
    return static_cast<Struct_80047DF8*>(o->unk44);
}

// The world's sound manager
static inline Struct_800489D8* fn_sounds() {
    return lbl_804E67C8->unk64;
}

// 0x8004AD98
// IsValid()
int fn_8004AD98(gmThread* a_thread) {
    Struct_800477D4* s = (Struct_800477D4*)a_thread->ThisUserCheckType(lbl_804E67B8);
    if (s != 0) {
        a_thread->PushInt(1);
    } else {
        a_thread->PushInt(0);
    }
    return GM_OK;
}

// 0x8004AE50
// Stop(fade = 0)
int fn_8004AE50(gmThread* a_thread) {
    Struct_800477D4* s = (Struct_800477D4*)a_thread->ThisUserCheckType(lbl_804E67B8);
    if (s != 0) {
        GM_FLOAT_PARAM(fade, 0, 0.0f);
        s->fn_80047AB4(fade, false);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8004B03C
// Pause()
int fn_8004B03C(gmThread* a_thread) {
    Struct_800477D4* s = (Struct_800477D4*)a_thread->ThisUserCheckType(lbl_804E67B8);
    if (s != 0) {
        s->fn_80047BA4();
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8004B0DC
// Resume()
int fn_8004B0DC(gmThread* a_thread) {
    Struct_800477D4* s = (Struct_800477D4*)a_thread->ThisUserCheckType(lbl_804E67B8);
    if (s != 0) {
        s->fn_80047BE8();
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8004B17C
// SetPitch(pitch = 0)
int fn_8004B17C(gmThread* a_thread) {
    Struct_800477D4* s = (Struct_800477D4*)a_thread->ThisUserCheckType(lbl_804E67B8);
    if (s != 0) {
        GM_FLOAT_PARAM(pitch, 0, 0.0f);
        s->fn_80047C2C(pitch);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8004B284
// SetPitchAdjust(pitch = 0)
int fn_8004B284(gmThread* a_thread) {
    Struct_800477D4* s = (Struct_800477D4*)a_thread->ThisUserCheckType(lbl_804E67B8);
    if (s != 0) {
        GM_FLOAT_PARAM(pitch, 0, 0.0f);
        s->unk30 = pitch;
        if (s->unk10 != 0) {
            lbl_804E6758->fn_vt2C(s->unk10, s->unk2C + s->unk30);
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8004B38C
// SetVolume(volume)
int fn_8004B38C(gmThread* a_thread) {
    Struct_800477D4* s = (Struct_800477D4*)a_thread->ThisUserCheckType(lbl_804E67B8);
    if (s != 0) {
        GM_CHECK_FLOAT_PARAM(volume, 0);
        s->fn_80047C7C(volume);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8004B484
// LevelAdjust(level)
int fn_8004B484(gmThread* a_thread) {
    Struct_800477D4* s = (Struct_800477D4*)a_thread->ThisUserCheckType(lbl_804E67B8);
    if (s != 0) {
        GM_CHECK_FLOAT_PARAM(level, 0);
        s->fn_80047CC4(level);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8004B574
// SetReverb(n, a = 0.5, b = 1, c = 0)
int fn_8004B574(gmThread* a_thread) {
    Struct_800477D4* s = (Struct_800477D4*)a_thread->ThisUserCheckType(lbl_804E67B8);
    if (s != 0) {
        GM_CHECK_INT_PARAM(n, 0);
        GM_FLOAT_PARAM(a, 1, 0.5f);
        GM_FLOAT_PARAM(b, 2, 1.0f);
        GM_FLOAT_PARAM(c, 3, 0.0f);
        s->fn_setReverb(n, a, b, c);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8004B744
// GetLength()
int fn_8004B744(gmThread* a_thread) {
    Struct_800477D4* s = (Struct_800477D4*)a_thread->ThisUserCheckType(lbl_804E67B8);
    if (s != 0) {
        float length = 0.0f;
        if (s->unkC.fn_length() != 0) {
            lbl_804E6758->fn_vt14(s->unkC.unk0, 0, 0, 0, &length, 0, 0);
        }
        a_thread->PushFloat(length);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8004B840
// ISoundPlay(name, start = 0, loop = 0): plays a sound from the object, and returns it
int fn_8004B840(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0) {
        if ((o->unk4C & 2) != 2) {
            return GM_OK;
        }
        GM_CHECK_STRING_PARAM(name, 0);
        GM_FLOAT_PARAM(start, 1, 0.0f);
        GM_INT_PARAM(loop, 2, 0);
        Struct_80047DF8* p = o->fn_80022EF4();
        Struct_800477D4* s = p->fn_80047F68(Struct_8009A2A8(name), loop != 0, start);
        if (s != 0) {
            a_thread->PushUser(s->fn_80047D00());
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8004BA24
// ISoundPlayVO(priority, wait, names...): plays one of the voice-overs from the object
int fn_8004BA24(gmThread* a_thread) {
    Struct_800489D8* mgr = fn_sounds();
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o != 0 && mgr != 0) {
        GM_CHECK_NUM_PARAMS(3);
        GM_CHECK_INT_PARAM(priority, 0);
        GM_CHECK_INT_PARAM(wait, 1);
        Struct_8004C728 names;
        for (int i = 2; i < a_thread->GetNumParams(); i++) {
            GM_CHECK_STRING_PARAM(s, i);
            if (s != 0 && *s != '\0') {
                names.fn_add(s);
            }
        }
        const Struct_80026CAC* from = &o->unk58;
        mgr->fn_80049830(names, priority, wait > 0 ? 2.0f : 0.0f, from);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8004BBD0
// ISoundStopAll()
int fn_8004BBD0(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    Struct_80047DF8* p = fn_soundPart(o);
    if (p != 0) {
        p->fn_800482F4();
    }
    return GM_OK;
}

// 0x8004BCC8
// ISoundPitchAdjustAll(pitch = 0)
int fn_8004BCC8(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    GM_FLOAT_PARAM(pitch, 0, 0.0f);
    Struct_80047DF8* p = static_cast<Struct_80047DF8*>(o->unk44);
    if (p != 0) {
        p->unk10 = pitch;
        for (Struct_80049D3C_Iter<Struct_800477D4> it(&p->unk1C); it.fn_valid();) {
            Struct_800477D4* s = *it;
            ++it;
            s->fn_addPitch(pitch);
        }
    }
    return GM_OK;
}

// 0x8004BE0C
// ISoundSetPrefix(prefix)
int fn_8004BE0C(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    GM_CHECK_STRING_PARAM(prefix, 0);
    Struct_8009A2A8 s(prefix);
    o->fn_80022EF4()->unk18 = s;
    return GM_OK;
}

// 0x8004BEAC
// ISoundGetPrefix()
int fn_8004BEAC(gmThread* a_thread) {
    Struct_80021F3C* o = (Struct_80021F3C*)a_thread->ThisUser_NoChecks();
    if (o == 0) {
        return GM_EXCEPTION;
    }
    Struct_80047DF8* p = static_cast<Struct_80047DF8*>(o->unk44);
    if (p != 0) {
        a_thread->PushNewString(p->unk18.unk0);
    }
    return GM_OK;
}

// 0x8004BF4C
// PlaySound(name, start = 0, loop = 0)
int fn_8004BF4C(gmThread* a_thread) {
    Struct_800489D8* mgr = fn_sounds();
    if (mgr != 0) {
        GM_CHECK_STRING_PARAM(name, 0);
        GM_FLOAT_PARAM(start, 1, 0.0f);
        GM_INT_PARAM(loop, 2, 0);
        Struct_800477D4* s = mgr->fn_80048FD4(Struct_8009A2A8(name), loop != 0, start);
        if (s != 0) {
            a_thread->PushUser(s->fn_80047D00());
        }
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8004C100
// PlaySoundVO(priority, wait, names...)
int fn_8004C100(gmThread* a_thread) {
    Struct_800489D8* mgr = fn_sounds();
    if (mgr != 0) {
        GM_CHECK_NUM_PARAMS(3);
        GM_CHECK_INT_PARAM(priority, 0);
        GM_CHECK_INT_PARAM(wait, 1);
        Struct_8004C728 names;
        for (int i = 2; i < a_thread->GetNumParams(); i++) {
            GM_CHECK_STRING_PARAM(s, i);
            if (s != 0 && *s != '\0') {
                names.fn_add(s);
            }
        }
        Struct_80026CAC h;
        const Struct_80026CAC* from = &h;
        mgr->fn_80049830(names, priority, wait > 0 ? 2.0f : 0.0f, from);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8004C298
// StopAllSounds()
int fn_8004C298(gmThread* a_thread) {
    if (lbl_804E67C8->unk64 != 0) {
        lbl_804E67C8->unk64->fn_80049AC8();
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8004C2D4
// PushPauseAllSounds(all = 0)
int fn_8004C2D4(gmThread* a_thread) {
    if (lbl_804E67C8->unk64 != 0) {
        GM_INT_PARAM(all, 0, 0);
        lbl_804E67C8->unk64->fn_80049D3C(all != 0);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8004C35C
// PopPauseAllSounds()
int fn_8004C35C(gmThread* a_thread) {
    if (lbl_804E67C8->unk64 != 0) {
        lbl_804E67C8->unk64->fn_8004A040();
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8004C398
// LevelAdjustAllSounds(volume)
int fn_8004C398(gmThread* a_thread) {
    if (lbl_804E67C8->unk64 != 0) {
        GM_CHECK_FLOAT_PARAM(volume, 0);
        lbl_804E67C8->unk64->fn_8004A2E4(volume);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

// 0x8004C448
// GetSoundLength(name)
int fn_8004C448(gmThread* a_thread) {
    if (lbl_804E67C8->unk64 != 0) {
        GM_CHECK_STRING_PARAM(name, 0);
        float length = 0.0f;
        lbl_804E6758->fn_vt14(name, 0, 0, 0, &length, 0, 0);
        a_thread->PushFloat(length);
        return GM_OK;
    }
    return GM_EXCEPTION;
}

gmFunctionEntry lbl_80393FB0[] = {
    {"IsValid", fn_8004AD98},
    {"Stop", fn_8004AE50},
    {"Pause", fn_8004B03C},
    {"Resume", fn_8004B0DC},
    {"SetPitch", fn_8004B17C},
    {"SetPitchAdjust", fn_8004B284},
    {"SetVolume", fn_8004B38C},
    {"LevelAdjust", fn_8004B484},
    {"SetReverb", fn_8004B574},
    {"GetLength", fn_8004B744},
};

gmFunctionEntry lbl_80394000[] = {
    {"ISoundPlay", fn_8004B840},
    {"ISoundPlayVO", fn_8004BA24},
    {"ISoundStopAll", fn_8004BBD0},
    {"ISoundPitchAdjustAll", fn_8004BCC8},
    {"ISoundSetPrefix", fn_8004BE0C},
    {"ISoundGetPrefix", fn_8004BEAC},
};

gmFunctionEntry lbl_80394030[] = {
    {"PlaySound", fn_8004BF4C},
    {"PlaySoundVO", fn_8004C100},
    {"StopAllSounds", fn_8004C298},
    {"PushPauseAllSounds", fn_8004C2D4},
    {"PopPauseAllSounds", fn_8004C35C},
    {"LevelAdjustAllSounds", fn_8004C398},
    {"GetSoundLength", fn_8004C448},
};

// 0x8004C520
void fn_8004C520(gmMachine* a_machine, int a_type) {
    lbl_804E67B8 = a_machine->CreateUserType("SoundInstance");
    a_machine->RegisterUserCallbacks(lbl_804E67B8, 0, fn_8004AD80, 0);
    a_machine->RegisterTypeLibrary(lbl_804E67B8, lbl_80393FB0, 10);
    a_machine->RegisterTypeLibrary(a_type, lbl_80394000, 6);
    a_machine->RegisterLibrary(lbl_80394030, 7, 0);
}
