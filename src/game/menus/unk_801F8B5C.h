#ifndef GAME_UNK_801F8B5C_H
#define GAME_UNK_801F8B5C_H

#include "engine/objects/unk_80021BB0.h"

#include "game/ui/unk_801F65A4.h"
#include "game/ui/unk_801F8A00.h"
#include "game/ui/widgets/unk_801F377C.h"
#include "game/ui/widgets/unk_801F4F98.h"
#include "game/system/unk_800C5BDC.h"
#include "game/system/unk_800DA9D0.h"
#include "game/ui/widgets/unk_80262F40.h"
#include "engine/sound/unk_8004C728.h"
#include "engine/util/unk_8009C08C.h"

class Struct_801F4F98;
class gmThread;
class gmUserObject;
class gmMachine;
class Struct_800477D4;

// The classes of the loading screen module and the game's system (unk_801F8B5C.cpp), with local
// declarations of the menu classes they use. The names are made up.

extern int lbl_804E674C;  // unk_8002096C.cpp

// A colour made from its parts
struct Struct_801F8B5C_Color : public RwRGBAReal {
    Struct_801F8B5C_Color(float r, float g, float b, float a) {
        red = r;
        green = g;
        blue = b;
        alpha = a;
    }
    Struct_801F8B5C_Color(const Struct_801F8B5C_Color& c) {
        red = c.red;
        green = c.green;
        blue = c.blue;
        alpha = c.alpha;
    }
};

// The rehearsal menu's widgets
struct Struct_801F8B5C_Widgets {
    Struct_801F8B5C_Widgets() {
        unk8 = 0;
        unk0 = 0;
        unkC[0] = 0;
        unkC[1] = 0;
    }

    /* 0x00 */ Struct_801E8300* unk0;
    /* 0x04 */ Struct_801F4F98* unk4;
    /* 0x08 */ int unk8;
    /* 0x0C */ Struct_801E8300* unkC[2];
};

// The loading screen module
class Struct_801F8B5C : public Struct_801F8A00, public Struct_8006C9A0 {
public:
    Struct_801F8B5C();
    virtual ~Struct_801F8B5C();
    virtual bool fn_vt0C();
    virtual bool fn_vt10(float dt);
    virtual bool fn_vt14(float dt);
    virtual bool fn_vt18();

    bool fn_801F92E4(float minTime);
    void fn_801F9A18(float dt);
    void fn_801F9B64(float dt);
    void fn_801F9EC0(float dt);
    void fn_801F9FA4(float dt);
    bool fn_801FA0A8();
    Struct_801E1A2C* fn_801FA140();
    static Struct_801F65A4* fn_801FA1B0();
    void fn_801FA1D0(Struct_801E1A2C* screen);
    bool fn_801FA6AC();
    void fn_801FA6D4(int mode);
    void fn_801FB390();
    bool fn_801FB41C();
    void fn_801FB468(bool flag);
    void fn_801FB4B0();
    void fn_801FB540(bool show);
    bool fn_801FB80C(const char* path, int screenId);
    void fn_801FBFFC();
    void fn_801FC110(bool set);
    int fn_801FC12C();
    // Whether the rehearsal menu or the continue prompt is up
    bool fn_isWaiting() const { return unk84 == 2 || unk88 == 1; }
    // Whether the game may be told that it can be skipped
    bool fn_isSkippable() const { return !unk110 && unk88 >= 4 && unk84 == 2; }
    // Whether its screen is the one that's up
    bool fn_isShown() {
        int screen = lbl_804E674C;
        return screen == fn_801FC12C();
    }
    void fn_801FC150();
    void fn_801FC5B8(int choice);
    void fn_801FC5F8();
    bool fn_801FC5FC();
    bool fn_801FCA10();
    bool fn_801FCAE8(bool check);

    /* 0x84 */ int unk84;  // the mode (0 loading, 1 rehearsal, 2 continue)
    /* 0x88 */ int unk88;  // the phase
    /* 0x8C */ bool unk8C;
    /* 0x8D */ bool unk8D;
    /* 0x8E */ bool unk8E;
    /* 0x8F */ char unk8F[0x98 - 0x8F];
    /* 0x98 */ Struct_801F8B5C_Color unk98;
    /* 0xA8 */ Struct_801F8B5C_Color unkA8;
    /* 0xB8 */ Struct_8009A2A8 unkB8;  // the sound to play
    /* 0xBC */ Struct_800477D4* unkBC;
    /* 0xC0 */ bool unkC0[3];  // which of the fonts it loaded
    /* 0xC3 */ bool unkC3;
    /* 0xC4 */ Struct_80009A94<Struct_8006477C_Item> unkC4;
    /* 0xD4 */ Struct_8004C728 unkD4;
    /* 0xE4 */ int unkE4;  // the minigame's number
    /* 0xE8 */ int unkE8;  // the screen
    /* 0xEC */ Struct_8009A2A8 unkEC;
    /* 0xF0 */ Struct_8009A2A8 unkF0;
    /* 0xF4 */ Struct_8009A2A8 unkF4;
    /* 0xF8 */ Struct_8009A2A8 unkF8;  // the string file
    /* 0xFC */ Struct_8009A2A8 unkFC;
    /* 0x100 */ bool unk100;
    /* 0x101 */ bool unk101;
    /* 0x104 */ int unk104;
    /* 0x108 */ int unk108;
    /* 0x10C */ int unk10C;  // the kind of screen
    /* 0x110 */ bool unk110;
    /* 0x114 */ Struct_801E1A2C* unk114;  // the rehearsal menu
    /* 0x118 */ Struct_80262F40* unk118;
    /* 0x11C */ Struct_801F8B5C_Widgets unk11C;  // its widgets
    /* 0x130 */ bool unk130;
    /* 0x131 */ bool unk131;
    /* 0x132 */ bool unk132;
    /* 0x133 */ bool unk133;
    /* 0x134 */ bool unk134;
    /* 0x135 */ bool unk135;
    /* 0x136 */ bool unk136;
    /* 0x137 */ bool unk137;
    /* 0x138 */ Struct_8009C0AC unk138;
    /* 0x158 */ Struct_80009A94<int> unk158;  // the tips not shown yet
    /* 0x168 */ int unk168;
    /* 0x16C */ int unk16C;
};

// Whether the loading screen is up and not finished
bool fn_801FC768();
// Shows the boot loading screen for some frames
bool fn_801FC7F0(unsigned int frames);
// Frees what the boot loading screen kept
void fn_801FC9DC();

// The game's systems while it loads: the HUD and the loading screen
class Struct_800C8CCC : public Struct_800C8D3C {
public:
    Struct_800C8CCC();
    // 0x800C8CCC
    virtual ~Struct_800C8CCC() {}
    virtual void fn_8002A754();
    virtual bool fn_vt0C();
    virtual bool fn_vt10(float dt);
    virtual bool fn_vt14(float dt);
    virtual bool fn_vt18();
    virtual int fn_vt20();

    bool fn_801FD0E4(int screen);
    int fn_801FD134() const;
    Struct_801F8B5C* fn_801FD16C();
    Struct_801F65A4* fn_801FD1B8();

    /* 0x10 */ Struct_801F65A4* unk10;
    /* 0x14 */ int unk14;  // the screen
    /* 0x18 */ Struct_801F8B5C* unk18;
    /* 0x1C */ char unk1C[4];
};

// Which kind of screen an id is
int fn_801FD158(int id);
// Links a menu's items up and down, wrapping round
void fn_801FD20C(Struct_80262F40* menu, Struct_801E8300** items, unsigned int count);
// The name of a string id ("group-index")
Struct_8009A2A8 fn_801FD298(unsigned int id);

#endif
