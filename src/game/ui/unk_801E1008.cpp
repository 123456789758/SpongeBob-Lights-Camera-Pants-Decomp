// The file name is made up (the original's isn't known).
// The team manager's script functions that ask whether the two tray players can swap roles and
// swap them, and the screen: it makes, orders, lays out, steps, draws and fades its widgets and
// holds the resources they use. The names are made up.
#include "game/ui/unk_801E1008.h"
#include "game/minigames/krustykrab/thebouncers/unk_801DFD70.h"
#include "game/minigames/krustykrab/thebouncers/unk_801DC55C.h"
#include "game/minigames/krustykrab/thebouncers/unk_801DDCD0.h"
#include "game/ui/widgets/unk_801F4F98.h"
#include "game/ui/widgets/unk_801F2C78.h"
#include "game/ui/widgets/unk_801F377C.h"
#include "engine/files/unk_80063AFC.h"
#include "gmThread.h"
#include "gmMachine.h"
#include <math.h>
#include <string.h>
#include "game/ui/unk_801E2EF4.h"
#include "game/ui/unk_801E47AC.h"
#include "game/ui/widgets/unk_80262F40.h"
#include "game/minigames/goolagoon/surfrescgoo/unk_8021877C.h"
#include "game/ui/widgets/unk_80212DD4.h"
#include "game/ui/widgets/unk_80262414.h"
#include "game/ui/widgets/unk_8026DB58.h"

// unk_80020014.cpp
extern char* lbl_804E6728;

#pragma explicit_zero_data on
float lbl_804E5DE8 = 0.0f;
float lbl_804E5DEC = 1.0f;
#pragma explicit_zero_data off

// Puts w in at index (at the end if that's past it)
static inline void fn_insertWidget(Struct_801EAE78& widgets, Struct_801E8300* w, unsigned int index)
{
    if (index >= widgets.unk4) {
        widgets.fn_add(w);
    } else {
        if (widgets.unk4 >= widgets.unk8) {
            widgets.fn_801E2CA8(widgets.unk4 + 1, false);
        }
        memmove(&widgets.unk0[index + 1], &widgets.unk0[index],
                (widgets.unk4 - index) * sizeof(Struct_801E8300*));
        widgets.unk0[index] = w;
        widgets.unk4++;
    }
}

// unk_8002096C.cpp
extern int lbl_804E674C;
// unk_801EB138.cpp
extern gmType lbl_804E6A6C;

// 0x801E1008
Struct_801E1A2C::Struct_801E1A2C(const Struct_8009A2A8& name)
{
    unk1C = 0;
    unk18 = name;
    unk14 = 0;
    unk34 = -1;
    unk38 = -1;
    unk68 = true;
    unk69 = false;
    unk6A = false;
    unk3C = 0;
    unk44 = 0;
    unk48 = 0;
    unk4C = 0.02f;
    unk50 = 1.0f;
    unk58 = 0.0f;
    unk54 = 0.0f;
    unk60 = 0;
    unk5C = 0;
    unk64 = 0;
}

// 0x801E10F8
// Sets the widgets up
bool Struct_801E1A2C::fn_vt18()
{
    bool ok = true;
    if ((int)unk4.unk4 > 0) {
        for (unsigned int i = 0; i < unk4.unk4; i++) {
            ok = ok & unk4.unk0[i]->fn_vt10();
        }
    }
    return true;
}

// 0x801E11A0
Struct_801E1A2C::~Struct_801E1A2C()
{
    fn_vt24();
}

// 0x801E1250
// Steps the fade and the widgets on by dt
bool Struct_801E1A2C::fn_vt1C(float dt)
{
    if (unk3C == 2) {
        fn_vt2C();
    } else if (unk3C == 3) {
        fn_801E2C34(0);
    }
    fn_vt30(dt);
    for (unsigned int i = 0; i < unk4.unk4; i++) {
        if (!unk4.unk0[i]->fn_vt14(dt)) {
            return false;
        }
    }
    return true;
}

// 0x801E132C
// Lays the widgets out and draws the visible ones
bool Struct_801E1A2C::fn_vt20(RwMatrixTag* m)
{
    bool ok = true;
    unsigned int n = unk4.fn_count();
    if (unk68 && n != 0) {
        fn_801E2608();
        for (unsigned int i = 0; i < n; i++) {
            Struct_801E8300* w = unk4.unk0[i];
            if (w->unk6D && !w->unk6C) {
                bool drawn;
                if (!unk1C->fn_vt90()) {
                    drawn = w->fn_vt18(m, 0);
                } else {
                    drawn = w->fn_vt18(m, n - i + 1);
                }
                if (!drawn) {
                    ok = false;
                }
            }
        }
    }
    return ok;
}

// 0x801E1420
// Releases the resources and the widgets, and deletes them
bool Struct_801E1A2C::fn_vt24()
{
    bool ok = true;
    unk1C = 0;
    fn_801E2C8C();
    for (unsigned int i = 0; i < unk20.unk4; i++) {
        unk20.unk0[i]->fn_80067BCC();
    }
    unk20.fn_free();
    for (unsigned int i = 0; i < unk4.unk4; i++) {
        ok = ok & unk4.unk0[i]->fn_vt1C();
    }
    ok = ok & fn_801E1DAC();
    unk4.fn_free();
    unk6A = false;
    return ok;
}

// 0x801E155C
// Makes a widget of the given type and puts it in at index (0 if it can't)
Struct_801E8300* Struct_801E1A2C::fn_801E155C(const Struct_8009A2A8& name, int type, int index)
{
    Struct_801E8300* w = 0;
    switch (type) {
    case 0:
        w = new Struct_801F377C(name);
        break;
    case 1:
        w = new Struct_801F4F98(name);
        break;
    case 2:
        w = new Struct_801F2C78(name);
        break;
    case 3:
        w = new Struct_80212DD4(name);
        break;
    case 4:
        w = new Struct_801E8300(name);
        break;
    case 5:
        w = new Struct_8021877C(name);
        break;
    case 6:
        w = new Struct_80262414(name);
        break;
    case 7:
        w = new Struct_80262F40(name);
        break;
    case 8:
        w = new Struct_8026DB58(name);
        break;
    }
    if (w != 0 && fn_801E1A2C(w, index) && w->fn_vt10()) {
        return w;
    }
    if (w != 0) {
        delete w;
    }
    return 0;
}

// 0x801E1774
// The same, putting it in where the widget named before is
Struct_801E8300* Struct_801E1A2C::fn_801E1774(const Struct_8009A2A8& name, int type,
                                              const Struct_8009A2A8& before)
{
    Struct_801E8300* w = 0;
    switch (type) {
    case 0:
        w = new Struct_801F377C(name);
        break;
    case 1:
        w = new Struct_801F4F98(name);
        break;
    case 2:
        w = new Struct_801F2C78(name);
        break;
    case 3:
        w = new Struct_80212DD4(name);
        break;
    case 4:
        w = new Struct_801E8300(name);
        break;
    case 5:
        w = new Struct_8021877C(name);
        break;
    case 6:
        w = new Struct_80262414(name);
        break;
    case 7:
        w = new Struct_80262F40(name);
        break;
    case 8:
        w = new Struct_8026DB58(name);
        break;
    }
    if (w != 0 && fn_801E198C(w, before) && w->fn_vt10()) {
        return w;
    }
    if (w != 0) {
        delete w;
    }
    return 0;
}

// 0x801E198C
// Puts w in where the widget with that name is (at the end if there's none)
bool Struct_801E1A2C::fn_801E198C(Struct_801E8300* w, const Struct_8009A2A8& name)
{
    if (name.fn_size() != 0) {
        for (unsigned int i = 0; i < unk4.unk4; i++) {
            if (strcmp(unk4.unk0[i]->unk20.fn_80069074(), name.fn_80069074()) == 0) {
                return fn_801E1A2C(w, i);
            }
        }
    }
    return fn_801E1A2C(w, -1);
}

// 0x801E1A2C
// Puts w in at index (at the end if it's -1)
bool Struct_801E1A2C::fn_801E1A2C(Struct_801E8300* w, int index)
{
    if (index != -1 && index <= (int)unk4.unk4) {
        fn_insertWidget(unk4, w, index);
    } else {
        unk4.fn_add(w);
    }
    w->fn_vt30(this);
    unk6A = false;
    return true;
}

// 0x801E1B80
// Deletes the widget with that name
bool Struct_801E1A2C::fn_801E1B80(const Struct_8009A2A8& name)
{
    for (unsigned int i = 0; i < unk4.unk4; i++) {
        if (strcmp(unk4.unk0[i]->unk20.fn_80069074(), name.fn_80069074()) == 0) {
            Struct_801E8300* w = unk4.unk0[i];
            if (w != 0) {
                delete w;
                unk4.unk0[i] = 0;
            }
            unk4.fn_eraseOrdered(i);
            if (i == unk34) {
                unk34--;
            }
            return true;
        }
    }
    return false;
}

// 0x801E1C90
// Deletes the widget
bool Struct_801E1A2C::fn_801E1C90(Struct_801E8300* w)
{
    if (w != 0) {
        if (unk34 >= 0 && unk4.unk0[unk34] == w) {
            unk34--;
        }
        unk4.fn_remove(w);
        if (w != 0) {
            delete w;
        }
        return true;
    }
    return false;
}

// 0x801E1DAC
// Deletes every widget
bool Struct_801E1A2C::fn_801E1DAC()
{
    for (unsigned int i = 0; i < unk4.unk4; i++) {
        Struct_801E8300* w = unk4.unk0[i];
        if (w != 0) {
            delete w;
            unk4.unk0[i] = 0;
        }
    }
    unk4.fn_free();
    unk38 = -1;
    unk34 = -1;
    return true;
}

// 0x801E1E74
void Struct_801E1A2C::fn_vt14(bool b, bool x)
{
    unk69 = b;
}

// 0x801E1E7C
// The widget with that name (0 if there's none)
Struct_801E8300* Struct_801E1A2C::fn_801E1E7C(const Struct_8009A2A8& name) const
{
    Struct_801E8300** p = unk4.unk0;
    for (unsigned int i = 0; i < unk4.unk4; p++, i++) {
        if (strcmp((*p)->unk20.fn_80069074(), name.fn_80069074()) == 0) {
            return unk4.unk0[i];
        }
    }
    return 0;
}

// 0x801E1EF4
// The index of the widget with that name (-1 if there's none)
int Struct_801E1A2C::fn_801E1EF4(const Struct_8009A2A8& name) const
{
    unsigned int n = unk4.unk4;
    Struct_801E8300** p = unk4.unk0;
    for (unsigned int i = 0; i < n; p++, i++) {
        if (strcmp((*p)->unk20.fn_80069074(), name.fn_80069074()) == 0) {
            return i;
        }
    }
    return -1;
}

// 0x801E1F78
// Steps the fade on by dt
void Struct_801E1A2C::fn_vt30(float dt)
{
    if (!unk58) {
        return;
    }
    unk50 += unk58 * dt;
    if (unk58 > 0.0f) {
        if (unk50 > unk54) {
            unk50 = unk54;
            unk58 = 0.0f;
        }
    } else {
        if (unk50 < unk54) {
            unk50 = unk54;
            unk58 = 0.0f;
        }
    }
}

// 0x801E1FD8
// Changes the alpha to value over time
void Struct_801E1A2C::fn_801E1FD8(float value, float time)
{
    if (time < 0.01f) {
        unk50 = value;
        unk58 = 0.0f;
        return;
    }
    float target =
        value < lbl_804E5DE8 ? lbl_804E5DE8 : (value > lbl_804E5DEC ? lbl_804E5DEC : value);
    unk54 = target;
    unk58 = (target - unk50) / time;
}

// 0x801E2030
// Shows or hides every widget
void Struct_801E1A2C::fn_801E2030(bool visible)
{
    for (unsigned int i = 0; i < unk4.unk4; i++) {
        unk4.unk0[i]->fn_vt28(visible);
    }
}

// 0x801E20B0
// How many widgets are visible
int Struct_801E1A2C::fn_801E20B0()
{
    int n = 0;
    for (unsigned int i = 0; i < unk4.unk4; i++) {
        if (unk4.unk0[i]->unk6D) {
            n++;
        }
    }
    return n;
}

// 0x801E20F0
// Moves w to the back of the drawing order
void Struct_801E1A2C::fn_801E20F0(Struct_801E8300* w)
{
    if (w != 0 && w->unk4 == this) {
        if (unk4.fn_remove(w)) {
            unk4.fn_add(w);
        }
    }
}

// 0x801E220C
// Moves w to the front of the drawing order
void Struct_801E1A2C::fn_801E220C(Struct_801E8300* w)
{
    if (w != 0 && w->unk4 == this) {
        if (unk4.fn_remove(w)) {
            fn_insertWidget(unk4, w, 0);
        }
    }
}

// 0x801E2378
// Whether everything it needs has loaded
bool Struct_801E1A2C::fn_vt28()
{
    if (unk3C != 1) {
        unk40 = unk3C;
        fn_801E2C34(1);
    }
    for (int i = 0; i < (int)unk4.unk4; i++) {
        Struct_801E8300* w = unk4[i];
        if (!w->unk6F && !w->fn_vt34()) {
            unk6A = false;
            return false;
        }
    }
    unk6A = true;
    fn_801E2C34(unk40);
    return true;
}

// 0x801E243C
// Loads a resource (of the given type, if one is named) and holds it
bool Struct_801E1A2C::fn_801E243C(const char* name, const char* type)
{
    Struct_8009A2A8 file(name);
    Struct_8009A2A8 ext(file.fn_8009B880());
    if (strcmp(ext.fn_80069074(), "fon") == 0) {
        if (lbl_804E6728 != 0) {
            return true;
        }
        fn_80068914(true);
    }
    Struct_8006784C* r;
    if (strlen(type) != 0) {
        r = fn_80067744(name, fn_800674C8(type), 0);
    } else {
        r = fn_80067588(name, 0);
    }
    if (r != 0) {
        r->fn_80067C00();
        if (r->fn_80067BF8() != 0) {
            return false;
        }
    } else {
        return false;
    }
    if (strcmp(ext.fn_80069074(), "fon") == 0) {
        fn_80068914(false);
    }
    unk20.fn_add(r);
    return true;
}

// The x and y of a widget's anchor point as an offset from its corner
static inline void fn_anchorOffset(const Struct_801E8300* p, float& x, float& y)
{
    int column = p->unk68 / 3;
    if (column == 2) {
        x -= p->unk40.unk0;
    } else if (column == 1) {
        x -= p->unk40.unk0 / 2.0f;
    }
    int row = p->unk68 % 3;
    if (row == 2) {
        y -= p->unk40.unk4;
    } else if (row == 1) {
        y -= p->unk40.unk4 / 2.0f;
    }
}

// Where a widget stands from its parent: from the parent's anchor point if it's fixed to it, and
// turned with it
static inline void fn_follow(const Struct_801E8300* w, float& px, float& py, float aspect, float invAspect)
{
    Struct_801F_Size at(0.0f, 0.0f);
    Struct_801F_Size size(0.0f, 0.0f);
    Struct_801E8300* p = w->unk8;
    if (w->unk73) {
        fn_anchorOffset(p, at.unk0, at.unk4);
        size.unk0 = p->unk40.unk0 * w->unk34;
        size.unk4 = p->unk40.unk4 * w->unk38;
    }
    px = w->unk24 + (at.unk0 + size.unk0);
    py = w->unk28 + (at.unk4 + size.unk4);
    if (w->unk72) {
        float s;
        float c;
        float angle = p->unk3C;
        s = sin(angle);
        c = cos(angle);
        float x = px;
        px = p->unk2C + (x * c - invAspect * (py * s));
        py = p->unk30 + (aspect * (x * s) + py * c);
    } else {
        px = p->unk2C + px;
        py = p->unk30 + py;
    }
}

// 0x801E2608
// Places the widgets: those in the layout one under another, justified as the screen says, and
// the others where they are (from their parent, if they're fixed to it)
void Struct_801E1A2C::fn_801E2608()
{
    float height = 0.0f;
    int n = 0;
    for (unsigned int i = 0; i < unk4.unk4; i++) {
        Struct_801E8300* w = unk4.unk0[i];
        if (w->unk6E && w->unk6D && !w->unk6C) {
            n++;
            height += w->unk40.unk4;
        }
    }
    if (n > 1) {
        height += (n - 1) * unk4C;
    }

    float y;
    float x;
    switch (unk48) {
    case 1:
    case 4:
    case 7:
        x = 0.5f;
        y = 0.5f - 0.5f * height;
        break;
    case 2:
    case 5:
    case 8: {
        float a = 0.5f;
        if (unk48 == 2) {
            a = 0.0f;
        } else if (unk48 == 8) {
            a = 1.0f;
        }
        x = a;
        y = 1.0f - height;
        break;
    }
    default:
        x = 0.5f;
        if (unk48 == 0) {
            x = 0.0f;
        } else if (unk48 == 6) {
            x = 1.0f;
        }
        y = 0.0f;
        break;
    }

    float aspect = unk1C->fn_vt8C();
    float invAspect = 1.0f / aspect;
    for (unsigned int i = 0; i < unk4.unk4; i++) {
        Struct_801E8300* w = unk4.unk0[i];
        if (w->unk6E) {
            w->unk68 = unk48;
            if (w->unk6D && !w->unk6C) {
                float h = w->unk40.unk4;
                int align = unk48 % 3;
                if (align == 1) {
                    w->unk2C = x;
                    w->unk30 = 0.5f * h + y;
                } else if (align == 2) {
                    w->unk2C = x;
                    w->unk30 = y + h;
                } else {
                    w->unk2C = x;
                    w->unk30 = y;
                }
                y += h + unk4C;
            }
        } else if (w->fn_vt48() && w->unk71) {
            float px;
            float py;
            fn_follow(w, px, py, aspect, invAspect);
            w->unk2C = px;
            w->unk30 = py;
        } else {
            w->unk2C = w->unk24;
            w->unk30 = w->unk28;
        }
    }
}

// 0x801E2A20
// Starts a fade: 1 in, 2 out
void Struct_801E1A2C::fn_vt0C(int mode)
{
    fn_801E2C34(2);
    unk64 = mode;
    switch (unk64) {
    case 1:
        unk50 = 0.0f;
        unk58 = 0.0f;
        fn_801E1FD8(1.0f, 0.2f);
        break;
    case 2:
        unk50 = 1.0f;
        unk58 = 0.0f;
        fn_801E1FD8(0.0f, 0.2f);
        break;
    case 3:
        break;
    }
}

// 0x801E2B1C
// Marks the fade done once the alpha gets there
bool Struct_801E1A2C::fn_vt2C()
{
    if (unk3C == 2) {
        switch (unk64) {
        case 1:
            if (unk50 == 1.0) {
                fn_801E2C34(3);
            }
            break;
        case 2:
            if (unk50 == 0.0) {
                fn_801E2C34(3);
            }
            break;
        case 0:
        case 3:
        default:
            fn_801E2C34(3);
            break;
        }
        return true;
    }
    return false;
}

// 0x801E2BB4
// Ends a finished fade
bool Struct_801E1A2C::fn_vt10()
{
    if (unk3C == 3) {
        fn_801E2C34(0);
        switch (unk64) {
        case 1:
        case 2:
            unk50 = 1.0f;
            break;
        case 0:
        case 3:
        case 4:
        default:
            fn_801E2C34(3);
            break;
        }
        return true;
    }
    return false;
}

// The first capacities of the screen's arrays
unsigned int lbl_804E5DF0 = 4;
unsigned int lbl_804E5DF4 = 4;

// 0x801E2C34
// Sets the state
void Struct_801E1A2C::fn_801E2C34(int state)
{
    unk3C = state;
}

// 0x801E2C3C
// The screen's script object (made the first time)
gmUserObject* Struct_801E1A2C::fn_801E2C3C()
{
    if (unk14 != 0) {
        return unk14;
    }
    unk14 = lbl_804E6770->AllocUserObject(this, lbl_804E6A50);
    return unk14;
}

// 0x801E2C8C
// Forgets the script object
void Struct_801E1A2C::fn_801E2C8C()
{
    if (unk14 != 0) {
        unk14->m_user = 0;
        unk14 = 0;
    }
}

// 0x801E2CA8
// Grows the capacity to at least n
void Struct_801EAE78::fn_801E2CA8(unsigned int n, bool)
{
    if (unk8 < n) {
        unsigned int cap;
        if (unkC != 0) {
            cap = unkC * (n / unkC + 1);
        } else {
            unsigned int v = n + 1;
            if (lbl_804E5DF4 > v) {
                v = lbl_804E5DF4;
            }
            v--;
            v |= v >> 16;
            v |= v >> 8;
            v |= v >> 4;
            v |= v >> 2;
            v |= v >> 1;
            cap = v + 1;
        }
        Struct_801E8300** p = (Struct_801E8300**)operator new[](cap * sizeof(Struct_801E8300*));
        if (unk0 != 0) {
            memcpy(p, unk0, unk4 * sizeof(Struct_801E8300*));
            operator delete[](unk0);
        }
        unk0 = p;
        unk8 = cap;
    }
}

// 0x801E2D80
// Grows the capacity to at least n
void Struct_801E2D80::fn_801E2D80(unsigned int n, bool)
{
    if (unk8 < n) {
        unsigned int cap;
        if (unkC != 0) {
            cap = unkC * (n / unkC + 1);
        } else {
            unsigned int v = n + 1;
            if (lbl_804E5DF0 > v) {
                v = lbl_804E5DF0;
            }
            v--;
            v |= v >> 16;
            v |= v >> 8;
            v |= v >> 4;
            v |= v >> 2;
            v |= v >> 1;
            cap = v + 1;
        }
        Struct_8006784C** p = (Struct_8006784C**)operator new[](cap * sizeof(Struct_8006784C*));
        if (unk0 != 0) {
            memcpy(p, unk0, unk4 * sizeof(Struct_8006784C*));
            operator delete[](unk0);
        }
        unk0 = p;
        unk8 = cap;
    }
}

// 0x801E2E58
// Widgets aren't drawn at depths
bool Struct_801E47AC::fn_vt90()
{
    return false;
}

// 0x801E2E60
float Struct_801E47AC::fn_vt8C()
{
    return fn_vt88();
}

// 0x801E2E8C
// The view's aspect ratio
float Struct_801E47AC::fn_vt88()
{
    Struct_801F_Size size;
    fn_vt7C(&size);
    return size.unk0 / size.unk4;
}

// 0x801E2EC8
// (the widget's)
void Struct_801E8300::fn_vt30(Struct_801E1A2C* screen)
{
    unk4 = screen;
}

// 0x801E2ED0
// (the widget's)
bool Struct_801E8300::fn_vt34()
{
    unk6F = true;
    return true;
}

// 0x801E2EE0
// (the widget's)
bool Struct_801E8300::fn_vt48()
{
    return unk8 != 0;
}
