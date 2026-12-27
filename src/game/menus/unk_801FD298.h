#ifndef GAME_UNK_801FD298_H
#define GAME_UNK_801FD298_H

#include "game/rendering/unk_801786C8.h"
#include "game/menus/unk_801F8B5C.h"
#include "game/ui/widgets/unk_80262F40.h"

// The pause menu (unk_801FD298.cpp). The names are made up.

class Struct_801F377C;
class Struct_801FD934;

// Which of the menu's items a confirm callback is for
struct Struct_801FD310_Data {
    /* 0x00 */ Struct_801FD934* unk0;
    /* 0x04 */ int unk4;
};

// An item of the pause menu: its text and confirm prompt, what it does and, if it's confirmed
// first, what it does then
struct Struct_801FD310_Item {
    /* 0x00 */ unsigned int unk0;
    /* 0x04 */ unsigned int unk4;
    /* 0x08 */ void (*unk8)(void* data);
    /* 0x0C */ void (*unkC)(void* data);
    /* 0x10 */ Struct_801E8300* unk10;
    /* 0x14 */ Struct_801FD310_Data unk14;
};

// The menu buttons pressed, repeating a held direction
struct Struct_801FED00 {
    void fn_clear() {
        unk0 = 0;
        unk4[0] = false;
        unk4[1] = false;
        unk4[2] = false;
        unk4[3] = false;
        unk8 = 0.0f;
    }
    // Reads the pad
    bool fn_801FED00(float dt, int port, int mask);
    // Whether one of unk0's buttons was pressed
    bool fn_isDown(unsigned int button) const { return unk0 & button ? true : false; }

    /* 0x00 */ unsigned int unk0;  // 1 up, 2 down, 4 left, 8 right, 0x2000 select, ...
    /* 0x04 */ bool unk4[4];       // the directions held
    /* 0x08 */ float unk8;         // how long since the held one last repeated
};

// The menu itself
struct Struct_801FD934_Menu {
    Struct_801FD310_Item& fn_item(unsigned int i) { return unk14.unk0[i]; }

    /* 0x00 */ Struct_801E1A2C* unk0;    // its screen
    /* 0x04 */ Struct_801E8300* unk4;    // its full screen background
    /* 0x08 */ Struct_801E8300* unk8;    // its panel
    /* 0x0C */ Struct_80262F40* unkC;    // its items' tree
    /* 0x10 */ Struct_801F377C* unk10;   // its heading
    /* 0x14 */ Struct_80009A94<Struct_801FD310_Item> unk14;
};

// The prompt that confirms an item
struct Struct_801FD934_Prompt {
    /* 0x00 */ Struct_801E1A2C* unk0;    // its screen
    /* 0x04 */ Struct_801E8300* unk4;    // its full screen background
    /* 0x08 */ Struct_801E8300* unk8;    // its panel
    /* 0x0C */ Struct_801F377C* unkC;    // its question
    /* 0x10 */ Struct_801F377C* unk10;   // yes
    /* 0x14 */ Struct_801F377C* unk14;   // no
    /* 0x18 */ Struct_801F377C* unk18;   // its heading
    /* 0x1C */ Struct_80262F40* unk1C;   // its yes and no
};

// The pause menu
class Struct_801FD934 : public Struct_8002A6E8 {
public:
    Struct_801FD934();
    virtual ~Struct_801FD934();
    virtual bool fn_vt0C();
    virtual bool fn_vt10(float dt);
    virtual bool fn_vt14(float dt);
    virtual bool fn_vt18();

    // The screen it's a system of
    Struct_8017990C* fn_owner() { return reinterpret_cast<Struct_8017990C*>(unk10); }

    // Makes the confirm prompt
    bool fn_801FE220();
    void fn_801FEC14();
    // Opens it, and closes it
    void fn_801FEC18();
    void fn_801FECBC();
    void fn_801FECF4();
    void fn_801FF210(int i);
    // Closes the confirm prompt
    void fn_801FF2F4();
    // Sets which item is being confirmed (-1 for none)
    void fn_801FF6C0(int i);
    // Sizes the panel to what's shown
    void fn_801FF6E4();
    // Gives a screen the input
    void fn_801FF8A4(Struct_801E1A2C* screen);
    void fn_801FD310(int type);
    // Adds an item
    void fn_addItem(unsigned int text, void (*func)(void*)) {
        Struct_801FD310_Item item;
        item.unk0 = 0;
        item.unk4 = 0;
        item.unk8 = 0;
        item.unkC = 0;
        item.unk10 = 0;
        item.unk14.unk0 = 0;
        item.unk14.unk4 = 0;
        item.unk0 = text;
        item.unk8 = func;
        item.unk10 = 0;
        unk18.unk14.fn_80009A94(item);
    }
    // Adds an item that's confirmed first
    void fn_addItem(unsigned int text, unsigned int prompt, void (*func)(void*),
                    void (*confirm)(void*)) {
        Struct_801FD310_Item item;
        item.unk0 = 0;
        item.unk4 = 0;
        item.unk8 = 0;
        item.unkC = 0;
        item.unk10 = 0;
        item.unk14.unk0 = 0;
        item.unk14.unk4 = 0;
        item.unk0 = text;
        item.unk4 = prompt;
        item.unk8 = func;
        item.unkC = confirm;
        item.unk10 = 0;
        unk18.unk14.fn_80009A94(item);
    }

    /* 0x18 */ Struct_801FD934_Menu unk18;
    /* 0x3C */ Struct_801FD934_Prompt unk3C;
    /* 0x5C */ Struct_801FED00 unk5C;
    /* 0x68 */ int unk68;                 // which items it has
    /* 0x6C */ Struct_801F65A4* unk6C;    // the HUD
    /* 0x70 */ int unk70;                 // the item being confirmed (-1 if none)
    /* 0x74 */ int unk74;                 // the controller's port
    /* 0x78 */ bool unk78;                // whether it was just opened
    /* 0x7C */ int unk7C;                 // the controller's mask
    /* 0x80 */ bool unk80;
    /* 0x81 */ bool unk81;
    /* 0x82 */ bool unk82;
    /* 0x83 */ bool unk83;
    /* 0x84 */ char unk84[4];
};

// The items' callbacks
void fn_801FF1E4(void* data);
void fn_801FF340(void* screen);
void fn_801FF364(void* screen);
void fn_801FF570(void* screen);
void fn_801FF5A0(void* screen);
void fn_801FF628(void* screen);
void fn_801FF674(void* menu);

#endif
