// The file name is made up (the original's isn't known).
// The screens' base widget: it sets itself up from its element of a screen's file, steps its
// effects, deletes itself with its children, and starts the effects that fade, colour, move,
// turn, scale and blink it over time. The names are made up.
// NON-MATCHING: 3 functions
#include "game/ui/widgets/unk_801EB138.h"
#include "game/ui/unk_801E1008.h"
#include "game/ui/widgets/unk_8026E87C.h"
#include "game/ui/widgets/unk_8026E97C.h"
#include "game/ui/widgets/unk_8026EAA4.h"
#include "game/ui/widgets/unk_8026EC58.h"
#include "game/ui/widgets/unk_8026F2A0.h"
#include "game/movies/unk_802B5EFC.h"
#include "game/minigames/jail/rubblerabble/unk_80117940.h"
#include "engine/sound/unk_8004C728.h"
#include <math.h>
#include <stdlib.h>
#include "engine/objects/unk_80021BB0.h"
#include "gmMachine.h"
#include "gmUserObject.h"
#include <new>

// The alpha's limits
float lbl_804E5E10 = 0.0f;
float lbl_804E5E14 = 1.0f;

// Puts an effect on the end of a widget's list
static inline void fn_addEffect(Struct_80008A8C* head, Struct_80008A8C* effect)
{
    // NON-MATCHING: first draft
    effect->unk4 = head->unk4;
    effect->unk0 = head;
    head->unk4->unk0 = effect;
    head->unk4 = effect;
}

// The widget's effect of the given kind and sub-kind, started if it isn't running (stopping
// another of that kind)
template <class T>
static inline T* fn_getEffect(Struct_801E8300* w, int kind, int subKind)
{
    // NON-MATCHING: first draft
    Struct_801EB0E0* e = w->fn_801EAB98(kind);
    if (e != 0) {
        if (e->fn_vt0C() == subKind && e->fn_vt10()) {
            return static_cast<T*>(e);
        }
        fn_8026E824(e);
    }
    T* effect = new T(w);
    fn_addEffect(&w->unk5C, effect);
    return effect;
}

// 0x801EB130
// Its alpha
inline float Struct_801E1A2C::fn_801EB130() const {
    return unk50;
}

// 0x801EAE78
// Sets the count
inline void Struct_801EAE78::fn_801EAE78(unsigned int n) {
    if (n > unk8) {
        fn_801E2CA8(n, false);
    }
    unk4 = n;
}

// 0x801EAEC4
// Empties it
inline void Struct_801EAE78::fn_801EAEC4() {
    fn_801EAE78(0);
}

// 0x801EAF0C
// The count
inline unsigned int Struct_801EAE78::fn_801EAF0C() const {
    return unk4;
}

// 0x801EAF14
// The i'th entry
inline Struct_801E8300** Struct_801EAE78::fn_801EAF14(int i) {
    return &unk0[i];
}

// 0x801EAF24
// Its screen
inline Struct_801E1A2C* Struct_801E8300::fn_801EAF24() const {
    return unk4;
}

// 0x801EAF2C
// Sets its size
inline void Struct_801E8300::fn_vt24(const Struct_801F_Size* size) {
    unk40 = *size;
}

// 0x801EB128
// Not held, unless an effect says otherwise
inline bool Struct_801EB0E0::fn_vt10() {
    return false;
}

// 0x801E8300
Struct_801E8300::Struct_801E8300(const Struct_8009A2A8& name) : unk20(name)
{
    unk5C.unk0 = &unk5C;
    unk5C.unk4 = &unk5C;
    unk4 = 0;
    unk8 = 0;
    unk1C = 0;
    unk24 = 0.5f;
    unk28 = 0.5f;
    unk2C = unk24;
    unk30 = unk28;
    unk34 = unk38 = 0.0f;
    unk3C = 0.0f;
    unk40.unk0 = 0.8f;
    unk40.unk4 = 0.1f;
    unk48 = unk4C = 1.0f;
    unk50.unk0 = 0xFF;
    unk50.unk1 = 0xFF;
    unk50.unk2 = 0xFF;
    unk50.unk3 = 0;
    unk54 = 1.0f;
    unk58 = 1.0f;
    unk68 = 0;
    unk64 = 2;
    unk70 = false;
    unk6D = true;
    unk6C = false;
    unk6F = true;
    unk6E = true;
    unk73 = false;
    unk71 = false;
    unk72 = false;
}

// 0x801E8404
Struct_801E8300::~Struct_801E8300()
{
    if (unk70) {
        fn_vt1C();
    }
}

// 0x801E849C
bool Struct_801E8300::fn_vt10()
{
    unk70 = true;
    return true;
}

// 0x801E84AC
// Leaves its screen and parent and drops its children and effects
bool Struct_801E8300::fn_vt1C()
{
    fn_vt30(0);
    fn_801EAE5C();
    if (unk8 != 0) {
        unk8->fn_vt40(this);
    }
    fn_vt44();
    fn_801EAD84();
    unk70 = false;
    return true;
}

// 0x801E8538
// Deletes it (through its screen, if it's on one), after its children if asked
void Struct_801E8300::fn_801E8538(bool children)
{
    // NON-MATCHING: first draft
    if (children) {
        for (unsigned int i = 0; i < unkC.fn_801EAF0C(); i++) {
            (*unkC.fn_801EAF14(i))->fn_vt4C();
            (*unkC.fn_801EAF14(i))->fn_801E8538(true);
        }
        unkC.fn_801EAEC4();
    }
    if (fn_801EAF24() != 0) {
        fn_801EAF24()->fn_801E1C90(this);
    } else {
        delete this;
    }
}

// 0x801E8868
// Steps its effects on by dt
bool Struct_801E8300::fn_vt14(float dt)
{
    if (!unk6C) {
        if (unk5C.unk0 != &unk5C) {
            Struct_80049D3C_Iter<Struct_80008A8C> it(&unk5C);
            while (it.fn_valid()) {
                Struct_801EB0E0* e = static_cast<Struct_801EB0E0*>(it.unk0);
                ++it;
                e->fn_vt14(dt);
            }
        }
    }
    return true;
}

// 0x801E8904
bool Struct_801E8300::fn_vt18(RwMatrix* m, unsigned int depth)
{
    return true;
}

// 0x801E890C
// Reads its position and justification
bool Struct_801E8300::fn_vt0C(Struct_801E890C_Element* e)
{
    Struct_8009EB0C* attributes = &e->unk8;
    Struct_801EAF40 position;
    if (!fn_801E8BAC(attributes, "position", &position)) {
        return false;
    }
    if (position.unk4 == 2) {
        fn_801E8F3C(position.unk0[0], position.unk0[1], 0.0f, 3);
    } else {
        return false;
    }

    Struct_801EAF40 justify;
    if (!fn_801E8BAC(attributes, "justify", &justify)) {
        return false;
    }
    if (justify.unk4 == 2) {
        int x = justify.unk0[0];
        int y = justify.unk0[1];
        if (x == 0 && y == 0) {
            unk68 = 0;
        } else if (x == 0 && y == 1) {
            unk68 = 1;
        } else if (x == 0 && y == 2) {
            unk68 = 2;
        } else if (x == 1 && y == 0) {
            unk68 = 3;
        } else if (x == 1 && y == 1) {
            unk68 = 4;
        } else if (x == 1 && y == 2) {
            unk68 = 5;
        } else if (x == 2 && y == 0) {
            unk68 = 6;
        } else if (x == 2 && y == 1) {
            unk68 = 7;
        } else if (x == 2 && y == 2) {
            unk68 = 8;
        }
    } else {
        return false;
    }
    return true;
}

// 0x801E8BAC
// Reads an attribute that's a list of numbers
bool Struct_801E8300::fn_801E8BAC(Struct_8009EB0C* attributes, const Struct_8009A2A8& name,
                                  Struct_801EAF40* out)
{
    Struct_8004C728 parts;
    parts.fn_8004C728();
    fn_80117940(attributes->fn_8009EB0C(name.fn_80069074()), &parts, ",");
    out->fn_801EAF40();
    for (unsigned int i = 0; i < parts.unk4; i++) {
        float v = atof(parts.unk0[i].fn_80069074());
        out->fn_add(v);
    }
    return true;
}

// 0x801E8CDC
// Fades to alpha over time
void Struct_801E8300::fn_801E8CDC(float alpha, float time)
{
    if (time > 0.000001f) {
        fn_getEffect<Struct_8026E87C>(this, 0, 9)->fn_8026E87C(alpha, time);
    } else {
        fn_801EACD8(0);
        unk54 = fn_clamp(alpha, lbl_804E5E10, lbl_804E5E14);
    }
}

// 0x801E8E20
// Changes its colour over time
void Struct_801E8300::fn_801E8E20(const Struct_801F_Color* color, float time)
{
    if (time > 0.000001f) {
        fn_getEffect<Struct_8026E97C>(this, 1, 8)->fn_8026E97C(color, time);
    } else {
        fn_801EACD8(1);
        unk50 = *color;
    }
}

// 0x801E8F3C
// Moves it over time
void Struct_801E8300::fn_801E8F3C(float x, float y, float time, int mode)
{
    if (time > 0.000001f) {
        fn_getEffect<Struct_8026EAA4>(this, 4, 1)->fn_8026EAA4(x, y, time, mode);
    } else {
        fn_801EACD8(4);
        unk24 = x;
        unk28 = y;
        unk2C = x;
        unk30 = y;
    }
}

// 0x801E9090
// Turns it over time
void Struct_801E8300::fn_801E9090(float angle, float time, int mode)
{
    if (time > 0.000001f) {
        fn_getEffect<Struct_8026EC58>(this, 3, 2)->fn_8026EC58(angle, time, mode);
    } else {
        fn_801EACD8(3);
        unk3C = angle;
    }
}

// 0x801E91C0
// Spins it
void Struct_801E8300::fn_801E91C0(float speed, float time)
{
    if (fabsf(speed) > 0.000001f || time > 0.000001f) {
        fn_getEffect<Struct_8026ED78>(this, 3, 3)->fn_8026ED78(speed, time);
    } else {
        fn_801EACD8(3);
    }
}

// 0x801E930C
// Stops it spinning over time
void Struct_801E8300::fn_801E930C(float time)
{
    if (fn_801EAC38(3)) {
        fn_getEffect<Struct_8026ED78>(this, 3, 3)->fn_8026EDE4(time);
    }
}

// 0x801E9428
// Wobbles it
void Struct_801E8300::fn_801E9428(float angle, float period, float time)
{
    if (fabsf(angle) > 0.000001f || time > 0.000001f) {
        fn_getEffect<Struct_8026EF30>(this, 3, 4)->fn_8026EF30(angle, period, time);
    } else {
        fn_801EACD8(3);
    }
}

// 0x801E9594
// Stops it wobbling over time
void Struct_801E8300::fn_801E9594(float time)
{
    if (fn_801EAC38(4)) {
        fn_getEffect<Struct_8026EF30>(this, 3, 4)->fn_8026EFC8(time);
    }
}

// 0x801E96B8
// Scales it over time
void Struct_801E8300::fn_801E96B8(float x, float y, float time, int mode)
{
    if (time > 0.000001f) {
        fn_getEffect<Struct_8026F2A0>(this, 2, 5)->fn_8026F2A0(x, y, time, mode);
    } else {
        fn_801EACD8(2);
        unk48 = x;
        unk4C = y;
    }
}

// 0x801E9830
// Scales its width over time
void Struct_801E8300::fn_801E9830(float x, float time, int mode)
{
    if (time > 0.000001f || fn_801EAC38(5)) {
        fn_getEffect<Struct_8026F2A0>(this, 2, 5)->fn_8026F2E0(x, time, mode);
    } else {
        fn_801EACD8(2);
        unk48 = x;
    }
}

// 0x801E99A4
// Scales its height over time
void Struct_801E8300::fn_801E99A4(float y, float time, int mode)
{
    if (time > 0.000001f || fn_801EAC38(5)) {
        fn_getEffect<Struct_8026F2A0>(this, 2, 5)->fn_8026F36C(y, time, mode);
    } else {
        fn_801EACD8(2);
        unk4C = y;
    }
}

// 0x801E9B18
// Throbs it
void Struct_801E8300::fn_801E9B18(float min, float max, float period, float time)
{
    fn_getEffect<Struct_8026F5F4>(this, 2, 6)->fn_8026F5F4(min, max, period, time);
}

// 0x801E9C80
// Stops it throbbing over time
void Struct_801E8300::fn_801E9C80(float time)
{
    if (fn_801EAC38(6)) {
        fn_getEffect<Struct_8026F5F4>(this, 2, 6)->fn_8026F6AC(time);
    }
}

// 0x801E9DB4
// Throbs it the other way
void Struct_801E8300::fn_801E9DB4(float min, float max, float period, float time)
{
    fn_getEffect<Struct_8026F8C8>(this, 2, 7)->fn_8026F8C8(min, max, period, time);
}

// 0x801E9F1C
// Stops the other throb over time
void Struct_801E8300::fn_801E9F1C(float time)
{
    if (fn_801EAC38(7)) {
        fn_getEffect<Struct_8026F8C8>(this, 2, 7)->fn_8026F980(time);
    }
}

// 0x801EA050
// Blinks it
void Struct_801E8300::fn_801EA050(float period)
{
    fn_getEffect<Struct_802B5EFC>(this, 5, 10)->fn_802B5EFC(period);
}

// 0x801EA134
// Shows or hides it (the blink keeps track, if it's blinking)
void Struct_801E8300::fn_801EA134(bool on)
{
    if (fn_801EAC38(10)) {
        fn_getEffect<Struct_802B5EFC>(this, 5, 10)->fn_802B5F84(on);
    } else {
        fn_vt28(on);
    }
}

// 0x801EA248
// Changes its justification, keeping it where it is
void Struct_801E8300::fn_801EA248(int justify)
{
    // NON-MATCHING: first draft
    fn_801EACD8(4);
    if (justify != unk68) {
        float x = unk24;
        float y = unk28;
        if (unk68 / 3 != justify / 3) {
            x -= unk48 * (unk40.unk0 * (0.5f * (unk68 / 3)));
            x += unk48 * (unk40.unk0 * (0.5f * (justify / 3)));
        }
        if (unk68 % 3 != justify % 3) {
            y -= unk4C * (unk40.unk4 * (0.5f * (unk68 % 3)));
            y += unk4C * (unk40.unk4 * (0.5f * (justify % 3)));
        }
        unk24 = x;
        unk28 = y;
        unk68 = justify;
    }
}

// The smallest capacity of a float array
unsigned int lbl_804E5E18 = 2;

inline void Struct_801E8300::fn_setAlpha(float alpha) {
    // NON-MATCHING: first draft
    fn_801EACD8(0);
    unk54 = fn_clamp(alpha, lbl_804E5E10, lbl_804E5E14);
}

// 0x801EA3AC
// Its alpha with its parents' and its screen's
float Struct_801E8300::fn_801EA3AC() {
    if (unk8 != 0) {
        return unk58 * unk8->fn_801EA3AC();
    }
    return unk58 * unk4->fn_801EB130();
}

// 0x801EA540
// Copies it onto dst
bool Struct_801E8300::fn_vt20(Struct_801E8300* dst) {
    // NON-MATCHING: first draft
    if (dst == 0) {
        return false;
    }
    dst->unk64 = unk64;
    dst->fn_setPosition(unk24, unk28);
    dst->fn_vt24(&unk40);
    dst->fn_setColor(unk50);
    dst->fn_setAlpha(unk54);
    dst->unk58 = unk58;
    dst->fn_setScale(unk48, unk4C);
    dst->fn_vt28(unk6D);
    dst->unk6C = unk6C;
    dst->fn_vt30(unk4);
    dst->unk68 = unk68;
    dst->unk6E = unk6E;
    if (dst->unk8 != 0) {
        dst->unk8->fn_vt40(dst);
    }
    if (unk8 != 0) {
        unk8->fn_vt38(dst);
    }
    dst->fn_801EAACC(unk71, unk73);
    dst->unk34 = unk34;
    dst->unk38 = unk38;
    return true;
}

// 0x801EA708
// Draws it after its screen's other widgets
void Struct_801E8300::fn_801EA708() {
    if (unk4 != 0) {
        unk4->fn_801E20F0(this);
    }
}

// 0x801EA738
// Draws it before its screen's other widgets
void Struct_801E8300::fn_801EA738() {
    if (unk4 != 0) {
        unk4->fn_801E220C(this);
    }
}

// 0x801EA768
// Adds a child (taking it from its old parent)
bool Struct_801E8300::fn_vt38(Struct_801E8300* child) {
    if (child->fn_vt48()) {
        if (child->unk8 == this) {
            return true;
        }
        child->unk8->fn_vt40(child);
    }
    unkC.fn_add(child);
    child->fn_vt50(this);
    return true;
}

// 0x801EA834
// Takes out the child with the given name
bool Struct_801E8300::fn_vt3C(const Struct_8009A2A8& name) {
    for (unsigned int i = 0; i < unkC.unk4; i++) {
        if (strcmp(unkC.unk0[i]->unk20.unk0, name.unk0) == 0) {
            unkC.unk0[i]->fn_vt4C();
            unkC.fn_eraseOrdered(i);
            return true;
        }
    }
    return false;
}

// 0x801EA914
// Takes out a child
bool Struct_801E8300::fn_vt40(Struct_801E8300* child) {
    if (child->unk8 == this) {
        if (unkC.fn_remove(child)) {
            child->fn_vt4C();
            return true;
        }
    }
    return false;
}

// 0x801EAA14
// Takes out every child
bool Struct_801E8300::fn_vt44() {
    for (unsigned int i = 0; i < unkC.unk4; i++) {
        unkC.unk0[i]->fn_vt4C();
    }
    unkC.fn_free();
    return true;
}

// 0x801EAAAC
// Clears its parent
void Struct_801E8300::fn_vt4C() {
    if (unk8 != 0) {
        unk8 = 0;
    }
}

// 0x801EAAC4
// Sets its parent
void Struct_801E8300::fn_vt50(Struct_801E8300* parent) {
    unk8 = parent;
}

// 0x801EAACC
// Sets whether it's positioned relative to its parent
void Struct_801E8300::fn_801EAACC(bool a, bool b) {
    unk71 = a;
    unk73 = b;
}

// 0x801EAAD8
// The child with the given name (0 if none)
Struct_801E8300* Struct_801E8300::fn_801EAAD8(const Struct_8009A2A8& name) {
    for (unsigned int i = 0; i < unkC.unk4; i++) {
        if (strcmp(unkC.unk0[i]->unk20.unk0, name.unk0) == 0) {
            return unkC.unk0[i];
        }
    }
    return 0;
}

// 0x801EAB6C
// The i'th child (0 if there isn't one)
Struct_801E8300* Struct_801E8300::fn_801EAB6C(int i) {
    if (i >= 0 && i <= (int)unkC.unk4) {
        return unkC.unk0[i];
    }
    return 0;
}

// 0x801EAB98
// The running effect of the given kind (0 if none)
Struct_801EB0E0* Struct_801E8300::fn_801EAB98(int kind) {
    Struct_80049D3C_Iter<Struct_80008A8C> it(&unk5C);
    for (it.fn_begin(&unk5C); it.fn_valid(); ++it) {
        if (static_cast<Struct_801EB0E0*>(it.unk0)->fn_vt08() == kind) {
            return static_cast<Struct_801EB0E0*>(it.unk0);
        }
    }
    return 0;
}

// 0x801EAC38
// Whether an effect of the given sub-kind is running
bool Struct_801E8300::fn_801EAC38(int kind) {
    Struct_80049D3C_Iter<Struct_80008A8C> it(&unk5C);
    for (it.fn_begin(&unk5C); it.fn_valid(); ++it) {
        if (static_cast<Struct_801EB0E0*>(it.unk0)->fn_vt0C() == kind) {
            return true;
        }
    }
    return false;
}

// 0x801EACD8
// Stops the running effect of the given kind
void Struct_801E8300::fn_801EACD8(int kind) {
    Struct_801EB0E0* e = fn_801EAB98(kind);
    if (e != 0) {
        fn_8026E824(e);
    }
}

// 0x801EAD84
// Frees every effect
void Struct_801E8300::fn_801EAD84() {
    while (unk5C.unk0 != &unk5C) {
        Struct_80008A8C* first = unk5C.unk0;
        if (first == &unk5C) {
            first = 0;
        } else {
            first->unk0->unk4 = first->unk4;
            first->unk4->unk0 = first->unk0;
        }
        delete static_cast<Struct_801EB0E0*>(first);
    }
}

// 0x801EAE0C
// Its script object (made the first time it's asked for)
gmUserObject* Struct_801E8300::fn_801EAE0C() {
    if (unk1C != 0) {
        return unk1C;
    }
    unk1C = lbl_804E6770->AllocUserObject(this, lbl_804E6A68);
    return unk1C;
}

// 0x801EAE5C
// Cuts its script object loose
void Struct_801E8300::fn_801EAE5C() {
    if (unk1C != 0) {
        unk1C->m_user = 0;
        unk1C = 0;
    }
}

// 0x801EAF40
// Frees the entries
void Struct_801EAF40::fn_801EAF40() {
    if (unk0 != 0) {
        for (unsigned int i = 0; i < unk4; i++) {
        }
        operator delete[](unk0);
        unk0 = 0;
    }
    unk8 = 0;
    unk4 = 0;
}

// 0x801EAFD8
// Grows the capacity to at least n
void Struct_801EAF40::fn_801EAFD8(unsigned int n, bool) {
    if (unk8 < n) {
        unsigned int capacity;
        if (unkC != 0) {
            capacity = unkC * (n / unkC + 1);
        } else {
            unsigned int v = n + 1;
            if (lbl_804E5E18 > v) {
                v = lbl_804E5E18;
            }
            v--;
            v |= v >> 16;
            v |= v >> 8;
            v |= v >> 4;
            v |= v >> 2;
            v |= v >> 1;
            capacity = v + 1;
        }
        float* p = (float*)operator new[](capacity * sizeof(float));
        if (unk0 != 0) {
            for (unsigned int i = 0; i < unk4; i++) {
                new (&p[i]) float(unk0[i]);
            }
            operator delete[](unk0);
        }
        unk0 = p;
        unk8 = capacity;
    }
}
