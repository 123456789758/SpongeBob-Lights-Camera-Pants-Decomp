// The file name is made up (the original's isn't known).
// The screen manager: it makes screens (also from layout files), shows one at a time, steps and draws
// it, and is the view it's drawn in. The names are made up.
// NON-MATCHING: 4 functions
#include "game/ui/unk_801E47AC.h"
#include "game/rendering/unk_80175B84.h"
#include "game/rendering/unk_801786C8.h"
#include "engine/system/unk_80020014.h"
#include "gmThread.h"
#include <string.h>

// what the engine's draw state starts with: it has the renderer
struct Struct_801E4B0C_Graphics {
    /* 0x00 */ int unk0[6];
    /* 0x18 */ Struct_801788E0* unk18;
};

// the debug level select module (nothing makes one: see fn_801E5920)
struct Struct_801E5920_Module {
    /* 0x00 */ char unk0[0x9C];
    /* 0x9C */ bool unk9C;
};

// unk_801E5EB4.cpp
extern gmType lbl_804E6A60;

// 0x801E47AC
Struct_801E47AC::Struct_801E47AC()
    : unk34(0x20), unk50(0), unk54(0), unk58(0), unk5C("__ExitDisplay__")
{
    unk70.unk0.x = 0.0f;
    unk70.unk10.x = 0.0f;
    unk70.unk20.x = 0.0f;
    unk70.unk30.x = 0.0f;
    unk70.unk0.y = 0.0f;
    unk70.unk10.y = 0.0f;
    unk70.unk20.y = 0.0f;
    unk70.unk30.y = 0.0f;
    unk70.unk0.z = 0.0f;
    unk70.unk10.z = 0.0f;
    unk70.unk20.z = 0.0f;
    unk70.unk30.z = 0.0f;
    unk70.unkC = 0;
    unk70.unk1C = 0;
    unk70.unk2C = 0;
    unk70.unk3C = 0;
    unk60 = false;
    unkB0.unk0 = 640.0f;
    unkB0.unk4 = 480.0f;
    unkB8 = false;
}

// 0x801E4910
Struct_801E47AC::~Struct_801E47AC()
{
    for (unsigned int i = 0; i < unk40.unk4; i++) {
        if (unk40.unk0[i] != 0) {
            unk40.unk0[i]();
        }
    }
}

// 0x801E4A28
// Steps the screen shown on by dt, going to the next one once it has faded out
bool Struct_801E47AC::fn_vt10(float dt)
{
    if (!unk60) {
        fn_vt94();
    } else if (unk54 != 0) {
        if (unk54->unk3C == 3) {
            unk54->fn_vt10();
            if (unk58 != 0) {
                unk54 = unk58;
                unk58 = 0;
                unk54->fn_vt0C(unk54->unk5C);
            } else {
                fn_8006CA64("layoutactive");
            }
        }
        return unk54->fn_vt1C(dt);
    }
    return true;
}

// 0x801E4B0C
// Draws the screen shown
bool Struct_801E47AC::fn_vt14(float dt)
{
    Struct_801788E0* r =
        reinterpret_cast<Struct_801E4B0C_Graphics*>(fn_80176014()->unk0.unk0)->unk18;
    r->fn_80178CFC(10, 5);
    r->fn_80178CFC(11, 6);
    r->fn_80178CFC(12, 1);
    r->fn_80178CFC(20, 1);
    r->fn_80178CFC(8, 0);
    r->fn_80178CFC(6, 1);
    if (unk54 != 0) {
        return unk54->fn_vt20(&unk70);
    }
    return true;
}

// 0x801E4BD0
bool Struct_801E47AC::fn_vt0C()
{
    return Struct_80061FC8::fn_vt0C();
}

// 0x801E4BF4
// Releases and deletes the screens
bool Struct_801E47AC::fn_vt18()
{
    // NON-MATCHING: first draft
    bool ok = true;
    for (Struct_80126020_Iter<Struct_801E1A2C*> it(unk34); it.unk8 != 0; it.fn_next()) {
        ok = ok && it.unk8->unk4->fn_vt24();
    }
    ok = ok && fn_vt64();
    unk60 = false;
    fn_801E5A14();
    return ok && Struct_80061FC8::fn_vt18();
}

// 0x801E4D40
bool Struct_801E47AC::fn_vt54()
{
    // NON-MATCHING: first draft
    bool ok = true;
    for (Struct_80126020_Iter<Struct_801E1A2C*> it(unk34); it.unk8 != 0; it.fn_next()) {
        ok = ok && it.unk8->unk4->fn_vt18();
    }
    return true;
}

// 0x801E4E30
// Sets the matrix the screens are drawn with: up is turned over and the origin moved to the corner
void Struct_801E47AC::fn_801E4E30(const RwMatrix* m)
{
    unk70 = *m;
    Struct_80007C74 up(unk70.unk10.x, unk70.unk10.y, unk70.unk10.z);
    unk70.unk10.x = -up.x;
    unk70.unk10.y = -up.y;
    unk70.unk10.z = -up.z;
    Struct_80007C74 pos(unk70.unk30.x, unk70.unk30.y, unk70.unk30.z);
    float left = -0.5f;
    float half = 0.5f;
    pos.x += unk70.unk0.x * left;
    pos.y += unk70.unk0.y * left;
    pos.z += unk70.unk0.z * left;
    pos.x += up.x * half;
    pos.y += up.y * half;
    pos.z += up.z * half;
    unk70.unk30.x = pos.x;
    unk70.unk30.y = pos.y;
    unk70.unk30.z = pos.z;
}

// 0x801E4F1C
// Makes a screen and adds it (0 if it can't)
Struct_801E1A2C* Struct_801E47AC::fn_vt58(const Struct_8009A2A8& name, const Struct_8009A2A8& back)
{
    Struct_801E1A2C* s = new Struct_801E1A2C(name);
    if (s != 0 && fn_vt5C(s, back)) {
        return s;
    }
    if (s != 0) {
        delete s;
    }
    return 0;
}

// 0x801E4FDC
// Adds a screen
bool Struct_801E47AC::fn_vt5C(Struct_801E1A2C* screen, const Struct_8009A2A8& back)
{
    screen->unk30 = back;
    screen->unk1C = this;
    unk34.fn_insert(screen->unk18, screen);
    return true;
}

// 0x801E5034
// Deletes the screen with that name
bool Struct_801E47AC::fn_vt60(const Struct_8009A2A8& name)
{
    Struct_801E1A2C** p = unk34.fn_find(name);
    if (p != 0) {
        Struct_801E1A2C* s = *p;
        if (s != 0) {
            if (unk34.fn_find(s->unk18) != 0) {
                unk34.fn_remove(s->unk18);
            }
            fn_delete(s);
            return true;
        }
        return false;
    }
    return false;
}

// 0x801E5114
// Deletes every screen
bool Struct_801E47AC::fn_vt64()
{
    // NON-MATCHING: first draft
    bool ok = true;
    for (Struct_80126020_Iter<Struct_801E1A2C*> it(unk34); it.unk8 != 0; it.fn_next()) {
        ok = ok && fn_release(it.unk8->unk4);
    }
    unk34.fn_clear();
    return ok;
}

// 0x801E5260
// Reads a layout file: its Layout elements make screens, and its Texture, String and Slider
// elements widgets in the last one
bool Struct_801E47AC::fn_vt68(const char* name)
{
    Struct_80099910 file;
    if (!file.fn_800999C8(name, 1)) {
        return false;
    }
    Struct_8009F1C0 doc;
    if (doc.fn_8009F884(&file)) {
        Struct_8009F0C0* root = doc.unk0;
        if (strcmp(root->unk14.unk0, "Hud") != 0) {
            return false;
        }
        Struct_801E1A2C* screen = 0;
        for (Struct_8009F0C0* e = root->fn_800A0220(); e != 0; e = e->fn_8009F0C0()) {
            if (strcmp(e->unk14.unk0, "Layout") == 0) {
                screen = fn_vt58(e->unk8.fn_8009EB0C("name"), unk5C);
                if (screen == 0) {
                    return false;
                }
            } else if (strcmp(e->unk14.unk0, "Texture") == 0 ||
                       strcmp(e->unk14.unk0, "String") == 0 ||
                       strcmp(e->unk14.unk0, "Slider") == 0) {
                if (screen == 0) {
                    screen = fn_vt6C("Layout01");
                    if (screen == 0) {
                        screen = fn_vt58("Layout01", unk5C);
                    }
                    if (screen == 0) {
                        return false;
                    }
                    fn_vt70(screen->unk18);
                    screen->unk68 = false;
                }
                Struct_801E8300* w = 0;
                if (strcmp(e->unk14.unk0, "Texture") == 0) {
                    w = screen->fn_801E155C(e->unk8.fn_8009EB0C("name"), 1, -1);
                } else if (strcmp(e->unk14.unk0, "String") == 0) {
                    w = screen->fn_801E155C(e->unk8.fn_8009EB0C("name"), 0, -1);
                } else if (strcmp(e->unk14.unk0, "Slider") == 0) {
                    w = screen->fn_801E155C(e->unk8.fn_8009EB0C("name"), 2, -1);
                }
                if (w != 0) {
                    w->unk6E = false;
                    w->fn_vt0C(reinterpret_cast<Struct_801E890C_Element*>(e));
                } else {
                    return false;
                }
            }
        }
    }
    unk60 = false;
    return true;
}

// 0x801E56BC
// The screen with that name (0 if there's none)
Struct_801E1A2C* Struct_801E47AC::fn_vt6C(const Struct_8009A2A8& name)
{
    Struct_801E1A2C** p = unk34.fn_find(name);
    return p != 0 ? *p : 0;
}

// 0x801E56F4
// Shows the screen with that name (after the one shown has faded out)
bool Struct_801E47AC::fn_vt70(const Struct_8009A2A8& name)
{
    Struct_801E1A2C** p = unk34.fn_find(name);
    if (p != 0) {
        if (unk54 != 0) {
            unk58 = *p;
            unk54->fn_vt0C(unk54->unk60);
        } else {
            unk54 = *p;
        }
        return true;
    }
    return false;
}

// 0x801E5770
// Moves a screen to another manager
bool Struct_801E47AC::fn_801E5770(const Struct_8009A2A8& name, Struct_801E47AC* other)
{
    if (name.fn_80069074() != 0 && other != 0) {
        Struct_801E1A2C** p = unk34.fn_find(name);
        if (p != 0) {
            (*p)->unk1C = other;
            other->fn_vt5C(*p, (*p)->unk30);
            unk34.fn_remove(name);
            return true;
        }
    }
    return false;
}

// 0x801E5810
void Struct_801E47AC::fn_vt74(const Struct_8009A2A8& name)
{
    unk5C = name;
}

// 0x801E5834
// Whether every screen has loaded
bool Struct_801E47AC::fn_vt94()
{
    // NON-MATCHING: first draft
    for (Struct_80126020_Iter<Struct_801E1A2C*> it(unk34); it.unk8 != 0; it.fn_next()) {
        if (!it.unk8->unk4->unk6A && !it.unk8->unk4->fn_vt28()) {
            return false;
        }
    }
    unk60 = true;
    return true;
}

// 0x801E5920
// Shows or hides the debug level select. It's left over from development and can't be reached or
// shown in this version:
// - Nothing makes the "DebugLevelSelectModule" this looks for (this is the only place with its
//   name), so m is always 0 and this always returns false.
// - The main menu's script (scr_1000_displayBigTV.gm, in mg_1000.pak) still has a "Levels" screen
//   that calls this through ShowDebugLevelSelect, but no button on the main menu opens it: the
//   function for that, OnWidgetSelectLevels, isn't used.
// - The function that should fill that screen, SetupLevelsWidgets, adds nothing to it (it only has
//   the comment "NOTHING YET!").
// The mini-game select the game does use is another module, "LevelSelectModule" (unk_8026FD28.cpp).
bool Struct_801E47AC::fn_801E5920(bool on)
{
    Struct_80061FC8* game = reinterpret_cast<Struct_80061FC8*>(fn_800213F0(lbl_804E674C));
    if (game != 0) {
        Struct_801E5920_Module* m =
            reinterpret_cast<Struct_801E5920_Module*>(game->fn_8006202C("DebugLevelSelectModule"));
        if (on && !unkB8) {
            if (m != 0) {
                m->unk9C = true;
                unkB8 = true;
                return true;
            }
        } else if (m != 0) {
            m->unk9C = false;
            unkB8 = false;
            return true;
        }
    }
    return false;
}

// 0x801E59C4
// The manager's script object (made the first time)
gmUserObject* Struct_801E47AC::fn_801E59C4()
{
    if (unk50 != 0) {
        return unk50;
    }
    unk50 = lbl_804E6770->AllocUserObject(this, lbl_804E6A60);
    return unk50;
}

// 0x801E5A14
// Forgets the script object
void Struct_801E47AC::fn_801E5A14()
{
    if (unk50 != 0) {
        unk50->m_user = 0;
        unk50 = 0;
    }
}

// 0x801E5A30
bool Struct_801E47AC::fn_vt50()
{
    return false;
}

// 0x801E5A38
// Sets the view's size
void Struct_801E47AC::fn_vt78(const Struct_801F_Size* size)
{
    unkB0 = *size;
}

// 0x801E5A4C
// The view's height
float Struct_801E47AC::fn_vt84()
{
    Struct_801F_Size size;
    fn_vt7C(&size);
    return size.unk4;
}

// The table of screens (the engine's template; its code is also in unk_80125664.cpp, which
// keeps it to itself)

// 0x801E5A80
template <class T>
Struct_80126020<T>::Struct_80126020(unsigned int buckets)
{
    unk8 = buckets;
    unk0 = new Node*[buckets];
    for (int i = unk8; i-- != 0;) {
        unk0[i] = 0;
    }
    unk4 = 0;
}

// 0x801E5AF0
template <class T>
Struct_80126020<T>::~Struct_80126020()
{
    fn_clear();
    delete[] unk0;
}

// 0x801E5B48
template <class T>
T* Struct_80126020<T>::fn_find(const Struct_8009A2A8& name)
{
    Node** p = &unk0[(unk8 - 1) & fn_hash(name.fn_80069074())];
    while (*p != 0) {
        int c = strcmp((*p)->unk0.fn_80069074(), name.fn_80069074());
        if (c == 0) {
            return &(*p)->unk4;
        }
        if (c > 0) {
            return 0;
        }
        p = &(*p)->unk8;
    }
    return 0;
}

// 0x801E5C00
template <class T>
bool Struct_80126020<T>::fn_remove(const Struct_8009A2A8& name)
{
    Node** p = &unk0[(unk8 - 1) & fn_hash(name.fn_80069074())];
    while (*p != 0) {
        int c = strcmp((*p)->unk0.fn_80069074(), name.fn_80069074());
        if (c == 0) {
            unk4--;
            Node* n = *p;
            *p = n->unk8;
            n->~Node();
            fn_80095A24(n);
            return true;
        }
        if (c > 0) {
            return false;
        }
        p = &(*p)->unk8;
    }
    return false;
}

// 0x801E5CF4
template <class T>
bool Struct_80126020<T>::fn_insert(const Struct_8009A2A8& name, const T& value)
{
    Node** p = &unk0[(unk8 - 1) & fn_hash(name.fn_80069074())];
    while (*p != 0) {
        int c = strcmp(name.fn_80069074(), (*p)->unk0.fn_80069074());
        if (c == 0) {
            return false;
        }
        if (c < 0) {
            break;
        }
        p = &(*p)->unk8;
    }
    Node* n = new (fn_800959F4(sizeof(Node), 0)) Node;
    n->unk0 = name;
    n->unk4 = value;
    n->unk8 = *p;
    *p = n;
    unk4++;
    return true;
}

// 0x801E5DF8
template <class T>
void Struct_80126020<T>::fn_clear()
{
    for (int i = unk8; i-- != 0;) {
        Node* n = unk0[i];
        while (n != 0) {
            Node* next = n->unk8;
            n->~Node();
            fn_80095A24(n);
            n = next;
        }
        unk0[i] = 0;
    }
    unk4 = 0;
}
